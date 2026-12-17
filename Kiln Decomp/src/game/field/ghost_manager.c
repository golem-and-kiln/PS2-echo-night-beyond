#include "field/ghost_manager.h"

#include <stdarg.h>

#include "core/fixed_string.h"
#include "field/ghost_actor.h"
#include "game_protos.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_ghost_mgr_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGhost_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_ghost_mgr_free_slot0(void *ptr) {
    enb_ghost_mgr_ensure_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_ghost_mgr_format_name32(char *buf, const char *fmt, ...) {
    const char *empty_str = kEnbStr_Empty;
    char *nul_slot;
    va_list args;

    if (empty_str != NULL) {
        CRT__strncpy(buf, empty_str, 31);
        nul_slot = Crt_InternalHelper_091(buf, 31);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(buf, 0);
        *nul_slot = '\0';
    }

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(buf, 32, fmt, args);
        nul_slot = Crt_InternalHelper_091(buf, 31);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(buf, 0);
        *nul_slot = '\0';
    }
    va_end(args);
}

static void enb_ghost_mgr_set_flag(EnbGhostManager *mgr, s32 ghost_id, s8 flag_val) {
    s32 *ids_begin = EnbDynArrayS32_GetData(&mgr->id_array_10);
    s32 *ids_end = EnbDynArrayS32_GetEnd(&mgr->id_array_10);
    s32 *pos = Crt_InternalHelper_093(ids_begin, ids_end, &ghost_id);
    s32 idx = (s32)(pos - EnbDynArrayS32_GetData(&mgr->id_array_10));
    EnbGhostIterPair iter_pair;

    if (pos != EnbDynArrayS32_GetEnd(&mgr->id_array_10) && *pos == ghost_id) {
        s8 *slot = EnbGhostByteArray_At(&mgr->flag_array_2c, idx);
        *slot = flag_val;
    } else {
        EnbDynArrayS32_InsertAt(&mgr->id_array_10, idx, &ghost_id);
        EnbGhostByteArray_InsertAt(&mgr->flag_array_2c, idx, &flag_val);
    }
    EnbGhostIterPair_Set(&iter_pair, pos, EnbGhostByteArray_GetEnd(&mgr->flag_array_2c) + idx);
}

static void enb_ghost_mgr_release_all_actors(EnbGhostManager *mgr) {
    EnbWorld *world = gEnbWorld_ActiveInstance;
    void **slot = mgr->actor_array_48.items;

    while (slot != (mgr->actor_array_48.items + mgr->actor_array_48.count)) {
        EnbGhostActor *actor = *slot;
        const EnbGhostActorSubVtable *sub_vt = actor->sub_vtable;
        const EnbGhostObjVtable *vt = actor->vtable;
        s32 parsed_id = 0;

        SCE__sscanf(sub_vt->get_name(actor), kEnbStr_c_e_03d, &parsed_id);
        EnbWorldSoundChannel_ReleaseGhost(world->sound_chan_2280, parsed_id);
        if (actor != NULL) {
            vt->destroy(actor, 1);
        }
        slot = EnbGhostU32Array_EraseAt(&mgr->actor_array_48, (s32)(slot - mgr->actor_array_48.items));
    }

    if (mgr->res_mgr_0c != NULL) {
        const EnbGhostObjVtable *res_vt = mgr->res_mgr_0c->vtable;
        res_vt->destroy(mgr->res_mgr_0c, 1);
    }

    mgr->world_or_scene_08 = NULL;
    mgr->res_mgr_0c = NULL;
    mgr->state_04 = 0U;
    mgr->actor_array_48.count = 0;
}

static s32 enb_ghost_mgr_parse_scene_num(const EnbSceneInstance *scene) {
    s32 sub_id = 0;
    s32 main_id = 0;

    if (SCE__sscanf(scene->id_str, kEnbStr_m_03d_02d, &sub_id, &main_id) == 2) {
        return (main_id * 100) + (sub_id % 100);
    }
    return 0;
}

static void enb_ghost_mgr_format_scene_name(char *out_buf, s32 map_value) {
    char fmt_buf[16];
    char mid_buf[16];

    EnbString_InitEmpty(fmt_buf);
    EnbString_Format(fmt_buf, kEnbStr_m_03d_02d_2, map_value / 100, map_value % 100);
    EnbString_AssignCStr(mid_buf, EnbString_CStr(fmt_buf));
    EnbString_AssignCStr(out_buf, EnbString_CStr(mid_buf));
}

/* 0x00146150 */
void *EnbGhostMi3ObjArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *storage = self_raw;

    if (storage == NULL) {
        return NULL;
    }

    if (storage->owned != 0U) {
        CRT____destroy_new_array3(storage->data, EnbMi3Obj_ConstructThunk, EnbMi3Obj_DeleteThunk, 0);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(storage);
    }
    return storage;
}

/* 0x001461D0 */
void *EnbGhostManager_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostManager *mgr = self_raw;

    if (mgr == NULL) {
        return NULL;
    }

    mgr->vtable = kEnbGhostStateEntry_BaseVtable;
    enb_ghost_mgr_release_all_actors(mgr);

    mgr->actor_array_48.vtable = &kEnbGhostPtrArraySub_Vtable;
    mgr->actor_array_48.vtable = &kEnbGhostPtrArrayBase_Vtable;

    EnbGhostByteArray_Destroy(&mgr->flag_array_2c, -1);
    EnbDynArrayPtr_Destroy(&mgr->id_array_10, -1);

    mgr->vtable = kEnbBaseSceneObject_Vtable;
    mgr->vtable = kEnbBaseSceneObject_AltVtable;

    if (delete_flag > 0) {
        enb_ghost_mgr_free_slot0(mgr);
    }
    return mgr;
}

/* 0x001463C0 */
void *EnbGhostByteArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostByteArray *arr = self_raw;

    if (arr == NULL) {
        return NULL;
    }

    arr->vtable = kEnbGhostTrackSlot_Vtable;
    if (arr->storage.owned != 0U) {
        EnbMemoryArena_Delete(arr->storage.data);
        arr->storage.owned = 0U;
    }
    arr->storage.data = NULL;
    arr->storage.capacity = 0;

    if (arr->storage.owned != 0U) {
        EnbMemoryArena_Delete(arr->storage.data);
        arr->storage.owned = 0U;
    }
    arr->storage.data = NULL;
    arr->storage.capacity = 0;

    arr->vtable = kEnbGhostTrackNode_Vtable;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(arr);
    }
    return arr;
}

/* 0x00146470 */
void *EnbGhostResManager_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostResManager *res = self_raw;

    if (res == NULL) {
        return NULL;
    }

    res->vtable = &kEnbGhostResManager_Vtable;
    EnbGhostResManager_Cleanup(res);

    res->ref_list_vtable_04 = kEnbGhostResRefListSub_Vtable;
    res->ref_list_vtable_04 = kEnbGhostResRefListBase_Vtable;
    res->vtable = &kEnbMiBase_Vtable;

    if (delete_flag > 0) {
        enb_ghost_mgr_free_slot0(res);
    }
    return res;
}

/* 0x00146D10 */
void EnbGhostManager_ResetHeader(void *mgr_raw) {
    EnbGhostManager *mgr = mgr_raw;
    mgr->world_or_scene_08 = NULL;
    mgr->res_mgr_0c = NULL;
    mgr->state_04 = 0U;
    mgr->actor_array_48.count = 0;
}

/* 0x00146D30 */
s8 EnbGhostManager_GetFlagForId(void *mgr_raw, s32 ghost_id) {
    EnbGhostManager *mgr = mgr_raw;
    s32 *ids_begin = mgr->id_array_10.items;
    s32 *ids_end = ids_begin + mgr->id_array_10.count;
    s32 *pos = Crt_InternalHelper_093(ids_begin, ids_end, &ghost_id);

    ids_begin = mgr->id_array_10.items;
    ids_end = ids_begin + mgr->id_array_10.count;
    if (pos != ids_end && *pos == ghost_id) {
        s32 idx = (s32)(pos - ids_begin);
        return mgr->flag_array_2c.items[idx];
    }
    return ENB_GHOST_STATE_MISSING;
}

/* 0x00146DE0 */
s32 EnbGhostManager_SpawnGhost(void *mgr_raw, void *layout_raw, s32 ghost_id, s32 param3) {
    EnbGhostManager *mgr = mgr_raw;
    void *actor = EnbGhostManager_AllocActor(mgr, ghost_id, layout_raw);

    if (actor == NULL) {
        return 0;
    }

    enb_ghost_mgr_set_flag(mgr, ghost_id, 1);
    EnbGhostActor_OnSpawnOrUpdateFlag(actor, 0x600, param3);
    EnbScene_AttachGhostActor(layout_raw, actor);
    return 1;
}

/* 0x00146F40 */
void *EnbGhostIterPair_Set(void *pair_raw, void *first, void *second) {
    EnbGhostIterPair *pair = pair_raw;
    pair->id_ptr = first;
    pair->flag_ptr = second;
    return pair;
}

/* 0x00146F50 */
s8 *EnbGhostByteArray_GetEnd(void *arr_raw) {
    EnbGhostByteArray *arr = arr_raw;
    return arr->items;
}

/* 0x00146F60 */
void EnbGhostByteArray_InsertAt(void *arr_raw, s32 index, const s8 *val_ptr) {
    EnbGhostByteArray *arr = arr_raw;
    s32 i;

    for (i = arr->count; index < i; i--) {
        arr->items[i] = arr->items[i - 1];
    }
    arr->items[index] = *val_ptr;
    arr->count += 1;
}

/* 0x00146FB0 */
s8 *EnbGhostByteArray_At(void *arr_raw, s32 index) {
    EnbGhostByteArray *arr = arr_raw;
    return &arr->items[index];
}

/* 0x00146FC0 */
void *EnbGhostManager_AllocActor(void *mgr_raw, s32 ghost_id, void *layout_raw) {
    EnbGhostManager *mgr = mgr_raw;
    EnbSceneInstance *scene = layout_raw;
    const void *entry_raw = EnbItemTable_FindEntry(gEnbScene_ActiveDataLoader, ghost_id);
    const EnbGhostTableEntry *entry = entry_raw;
    EnbWorld *world = gEnbWorld_ActiveInstance;
    EnbHeapScopeGuard scope_guard;
    u32 tracker_scope[4];
    char res_name[32];
    void *res_handle;
    EnbGhostActor *actor;

    enb_ghost_mgr_format_name32(res_name, kEnbStr_c_e_03d, entry->ghost_res_id);
    EnbMemTracker_TagPtr(&tracker_scope[3], kEnbGhost_MemTrackTagFmt, res_name);
    EnbHeapScopeGuard_Init(&scope_guard, 0, 1);

    EnbWorldSoundChannel_RegisterGhost(world->sound_chan_2280, entry->ghost_res_id);
    res_handle = EnbGhostResManager_LoadByName(mgr->res_mgr_0c, res_name);
    if (res_handle == NULL) {
        if (gEnbGhost_WarnResLoadFail != 0U) {
            s32 choice = EnbDebug_AssertPrompt(
                kEnbStr_EN3_Enemy_cpp, ENB_GHOST_WARN_RES_LOAD_LINE, kEnbGhost_WarnResLoadFailMsg, res_name);
            gEnbGhost_WarnResLoadFail = ((choice & 0xFF) == 1) ? 1U : 0U;
        }
        EnbHeapScopeGuard_Destroy(&scope_guard, -1);
        EnbMemTracker_DetachScope(&tracker_scope[3], -1);
        return NULL;
    }

    enb_ghost_mgr_ensure_arena();
    actor = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, ENB_GHOST_ACTOR_ALLOC_SIZE, res_name);
    if (actor != NULL) {
        EnbGhostActor_ConstructBase(actor);
        actor->vtable = &kEnbGhostActor_Vtable;
        actor->sub_vtable = &kEnbGhostActorSub_Vtable;
        EnbName32_InitEmpty(&actor->name_1c);
        EnbGhostSub_IdentityPtr(actor->sub_50);
        EnbGhostMi3Array_ResetZero(&actor->mi3_array_e0);
        EnbGhostSoundArray_ResetZero(&actor->sound_array_f0);
        EnbGhostSub_IdentityPtr(actor->sub_100);
        EnbGhostRenderHook_Construct(&actor->render_hook_190);
        EnbGhostSub1A8_Construct(&actor->sub_1a8);
        EnbGhostActor_InitRuntimeState(actor);
    }

    if (actor != NULL &&
        EnbGhostActor_InitFromTableAndConfig(actor, ghost_id, &scene->head[0xEBC], &scene->head[8]) != 0) {
        mgr->actor_array_48.items[mgr->actor_array_48.count] = actor;
        mgr->actor_array_48.count += 1;
        EnbGhostU32Buf_Append(&actor->sub_1a8, mgr);
    } else {
        if (actor != NULL) {
            const EnbGhostObjVtable *vt = actor->vtable;
            vt->destroy(actor, 1);
        }
        actor = NULL;
    }

    EnbHeapScopeGuard_Destroy(&scope_guard, -1);
    EnbMemTracker_DetachScope(&tracker_scope[3], -1);
    return actor;
}

/* 0x00147860 */
void *EnbGhostManager_UpdateSlot(void *mgr_raw, void **slot_ptr, void *layout_raw, f32 dt) {
    EnbGhostManager *mgr = mgr_raw;
    EnbGhostActor *actor = *slot_ptr;
    const EnbGhostObjVtable *vt = actor->vtable;
    const EnbGhostActorSubVtable *sub_vt = actor->sub_vtable;
    EnbWorld *world = gEnbWorld_ActiveInstance;
    void *doc_core = world->doc_cache->body;
    s32 actor_id = sub_vt->get_id(actor);
    u8 state = (u8)EnbGhostManager_GetFlagForId(mgr, actor_id);
    s32 flag_pair[2];
    void *prev_scene;
    void *target_scene;
    char target_name[16];

    EnbDocCore_GetFlagPair(flag_pair, doc_core, (u32)sub_vt->get_id(actor));
    prev_scene = actor->scene_10;
    enb_ghost_mgr_format_scene_name(target_name, flag_pair[0]);
    target_scene = EnbWorld_FindSceneByName(gEnbWorld_ActiveInstance, EnbString_CStr(target_name));

    if (state == ENB_GHOST_STATE_MISSING) {
        if (actor != NULL) {
            vt->destroy(actor, 1);
        }
        return EnbGhostU32Array_EraseAt(&mgr->actor_array_48, (s32)(slot_ptr - mgr->actor_array_48.items));
    }

    if (state == 0U || state == 2U) {
        EnbGhostActor_OnSpawnOrUpdateFlag(actor, 0x600, flag_pair[1]);
        enb_ghost_mgr_set_flag(mgr, sub_vt->get_id(actor), 1);
    }

    if (prev_scene != NULL && prev_scene != target_scene) {
        EnbScene_DetachGhostActor(prev_scene, actor);
        prev_scene = NULL;
    }

    if (target_scene != NULL && prev_scene == NULL) {
        EnbScene_AttachGhostActor(target_scene, actor);
    }

    if (prev_scene != layout_raw) {
        sub_vt->update(actor, dt);
    }

    if (prev_scene == NULL && prev_scene == target_scene && state == 1U) {
        s32 global_pair[2];
        EnbWorld *active_world = gEnbWorld_ActiveInstance;
        void *active_doc = active_world->doc_cache->body;
        EnbDocCore_GetGlobalPair99(global_pair, active_doc);

        if ((global_pair[0] / 100) != (flag_pair[0] / 100)) {
            EnbName32 name_buf;
            s32 parsed_id = 0;
            s32 erase_id;
            s32 *ids_begin;
            s32 *ids_end;
            s32 *pos;

            EnbName32_FormatArg(&name_buf, sub_vt->get_name(actor));
            SCE__sscanf(name_buf.text, kEnbStr_c_e_03d, &parsed_id);
            EnbWorldSoundChannel_ReleaseGhost(active_world->sound_chan_2280, parsed_id);

            erase_id = sub_vt->get_id(actor);
            ids_begin = EnbDynArrayS32_GetData(&mgr->id_array_10);
            ids_end = EnbDynArrayS32_GetEnd(&mgr->id_array_10);
            pos = Crt_InternalHelper_093(ids_begin, ids_end, &erase_id);
            if (pos != EnbDynArrayS32_GetEnd(&mgr->id_array_10) && *pos == erase_id) {
                void *id_arr_raw = &mgr->id_array_10;
                s32 idx = (s32)(pos - EnbDynArrayS32_GetData(&mgr->id_array_10));
                EnbDynArrayPtr_RemoveAt(id_arr_raw, idx);
                EnbGhostU8Array_EraseAt(&mgr->flag_array_2c, idx);
            }

            if (actor != NULL) {
                vt->destroy(actor, 1);
            }
            EnbGhostResManager_UnloadByName(mgr->res_mgr_0c, name_buf.text);
            return EnbGhostU32Array_EraseAt(&mgr->actor_array_48, (s32)(slot_ptr - mgr->actor_array_48.items));
        }
    }

    return slot_ptr + 1;
}

/* 0x00147F40 */
void EnbGhostManager_NotifyFogChanged(void *mgr_raw, const s32 *param) {
    EnbGhostManager *mgr = mgr_raw;

    if (param == NULL) {
        if (gEnbGhost_WarnFogParamNull != 0U) {
            s32 choice = EnbDebug_AssertPrompt(
                kEnbStr_EN3_Enemy_cpp, ENB_GHOST_WARN_FOG_PARAM_LINE, kEnbStr_GhostManager_OnNotify_Fo);
            gEnbGhost_WarnFogParamNull = ((choice & 0xFF) == 1) ? 1U : 0U;
        }
        return;
    }

    if (param[1] == 0) {
        EnbWorld *world = gEnbWorld_ActiveInstance;
        void *doc_core = world->doc_cache->body;
        s32 i;

        for (i = 0; i < mgr->actor_array_48.count; i++) {
            EnbGhostActor *actor = mgr->actor_array_48.items[i];
            const EnbGhostActorSubVtable *sub_vt = actor->sub_vtable;
            const EnbGhostObjVtable *vt = actor->vtable;
            u32 actor_id = (u32)sub_vt->get_id(actor);

            if (EnbDocCore_GetKeyValueFlagAlt(doc_core, ((actor_id & 0xFFFFU) << 16) | 2U, 0) == param[0]) {
                vt->dispatch_slot10(actor, ENB_GHOST_FOG_NOTIFY_ARG1, ENB_GHOST_FOG_NOTIFY_ARG2, 0, 0);
            }
        }
    }
}

/* 0x00148070 */
void EnbGhostManager_MarkIdActive(void *mgr_raw, s32 ghost_id) {
    EnbGhostManager *mgr = mgr_raw;
    enb_ghost_mgr_set_flag(mgr, ghost_id, 2);
}

/* 0x00148170 */
void EnbGhostManager_OnLoadScene(void *mgr_raw, void *scene_raw) {
    EnbGhostManager *mgr = mgr_raw;
    const EnbSceneInstance *scene = scene_raw;
    EnbWorld *world = gEnbWorld_ActiveInstance;
    void *doc_core;
    s32 scene_num;
    s32 i;
    s32 ghost_id;

    if (scene == NULL) {
        if (gEnbGhost_WarnLoadSceneNull != 0U) {
            s32 choice = EnbDebug_AssertPrompt(
                kEnbStr_EN3_Enemy_cpp, ENB_GHOST_WARN_LOAD_SCENE_LINE, kEnbStr_GhostManager_OnNotify_Lo);
            gEnbGhost_WarnLoadSceneNull = ((choice & 0xFF) == 1) ? 1U : 0U;
        }
        return;
    }

    doc_core = world->doc_cache->body;
    scene_num = enb_ghost_mgr_parse_scene_num(scene);

    for (i = 0; i < mgr->actor_array_48.count; i++) {
        EnbGhostActor *actor = mgr->actor_array_48.items[i];
        const EnbGhostActorSubVtable *sub_vt = actor->sub_vtable;
        u32 actor_id = (u32)sub_vt->get_id(actor);
        s32 target_scene_num = EnbDocCore_GetKeyValueFlagAlt(doc_core, ((actor_id & 0xFFFFU) << 16) | 2U, 0);
        s32 cur_scene_num = enb_ghost_mgr_parse_scene_num(scene);

        if (target_scene_num == cur_scene_num) {
            if (actor->scene_10 == NULL) {
                EnbScene_AttachGhostActor(scene_raw, actor);
            } else if (actor->scene_10 != scene_raw && gEnbGhost_WarnSceneMismatch != 0U) {
                s32 choice = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_Enemy_cpp, ENB_GHOST_WARN_SCENE_MISMATCH_LINE, kEnbGhost_WarnSceneMismatchMsg);
                gEnbGhost_WarnSceneMismatch = ((choice & 0xFF) == 1) ? 1U : 0U;
            }
        }
    }

    for (ghost_id = ENB_GHOST_ID_MIN; ghost_id <= ENB_GHOST_ID_MAX; ghost_id++) {
        s32 *ids_begin = mgr->id_array_10.items;
        s32 *ids_end = ids_begin + mgr->id_array_10.count;
        s32 *pos = Crt_InternalHelper_093(ids_begin, ids_end, &ghost_id);

        ids_end = mgr->id_array_10.items + mgr->id_array_10.count;
        if (pos == ids_end || *pos != ghost_id) {
            u32 key_base = ((u32)(u16)ghost_id) << 16;
            if (EnbDocCore_GetKeyValueFlagAlt(doc_core, key_base, 0) != 0x14 &&
                EnbDocCore_GetKeyValueFlagAlt(doc_core, key_base | 2U, 0) == scene_num) {
                s32 param3 = EnbDocCore_GetKeyValueFlagAlt(doc_core, key_base | 3U, 0);
                EnbGhostManager_SpawnGhost(mgr, scene_raw, ghost_id, param3);
            }
        }
    }
}

/* 0x001484F0 */
void *EnbGhostManager_FindById(void *mgr_raw, s32 ghost_id) {
    EnbGhostManager *mgr = mgr_raw;
    s32 i;

    if (ghost_id < ENB_GHOST_ID_MIN || ghost_id >= ENB_GHOST_ID_SPAN_END) {
        return NULL;
    }

    for (i = 0; i < mgr->actor_array_48.count; i++) {
        EnbGhostActor *actor = mgr->actor_array_48.items[i];
        const EnbGhostActorSubVtable *sub_vt = actor->sub_vtable;
        if (sub_vt->get_id(actor) == ghost_id) {
            return actor;
        }
    }
    return NULL;
}

/* 0x001485A0 */
void EnbGhostManager_UpdateAll(void *mgr_raw, void *layout_raw, f32 dt) {
    EnbGhostManager *mgr = mgr_raw;
    void **slot = mgr->actor_array_48.items;

    while (slot != (mgr->actor_array_48.items + mgr->actor_array_48.count)) {
        slot = EnbGhostManager_UpdateSlot(mgr, slot, layout_raw, dt);
    }
}

/* 0x00148620 */
void EnbGhostStateList_Clear(void *list_obj) {
    EnbGhostManager *mgr = list_obj;
    enb_ghost_mgr_release_all_actors(mgr);
}

/* 0x00148730 */
s32 EnbGhostManager_Init(void *mgr_raw, void *world_or_scene) {
    EnbGhostManager *mgr = mgr_raw;
    EnbGhostResManager *res;

    enb_ghost_mgr_release_all_actors(mgr);
    mgr->world_or_scene_08 = world_or_scene;

    enb_ghost_mgr_ensure_arena();
    res = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 0U, ENB_GHOST_RES_MGR_ALLOC_SIZE, kEnbStr_GhostResManager);
    if (res != NULL) {
        res->vtable = &kEnbMiBase_Vtable;
        res->vtable = &kEnbGhostResManager_Vtable;
        res->ref_list_vtable_04 = kEnbGhostResRefListBase_Vtable;
        res->owner_cursor_08 = res->tail_14;
        res->reserved_0c = NULL;
        res->state_10 = 4U;
        res->ref_list_vtable_04 = kEnbGhostResRefListSub_Vtable;
        EnbGhostResManager_Init(res);
    }

    mgr->res_mgr_0c = res;
    EnbDynArrayS32_InitWithCapacity(&mgr->id_array_10, ENB_GHOST_MGR_INIT_CAP);
    EnbGhostByteArray_InitWithCapacity(&mgr->flag_array_2c, ENB_GHOST_MGR_INIT_CAP);
    return 1;
}

/* 0x00148920 */
void *EnbGhostResRefListSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj == NULL) {
        return NULL;
    }

    obj->vtable_address = kEnbGhostResRefListSub_Vtable;
    obj->vtable_address = kEnbGhostResRefListBase_Vtable;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(obj);
    }
    return obj;
}

/* 0x00148980 */
void *EnbGhostResRefListBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj == NULL) {
        return NULL;
    }

    obj->vtable_address = kEnbGhostResRefListBase_Vtable;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(obj);
    }
    return obj;
}

/* 0x001489D0 */
void EnbGhostByteArray_InitWithCapacity(void *arr_raw, s32 capacity) {
    EnbGhostByteArray *arr = arr_raw;

    EnbGhostArrayStorage_AllocBytes(&arr->storage, capacity, kEnbStr_TMemory_d_8, capacity);
    if (capacity > 0) {
        arr->items = arr->storage.data;
        arr->count = 0;
        arr->capacity = capacity;
    }
}

/* 0x00148A30 */
s32 EnbGhostArrayStorage_AllocBytes(void *storage_raw, s32 byte_count, const char *fmt, ...) {
    EnbArrayStorage *storage = storage_raw;
    char tag_buf[64];
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (byte_count > 0) {
        const char *empty_str = kEnbStr_Empty;
        char *nul_slot;
        if (empty_str != NULL) {
            CRT__strncpy(tag_buf, empty_str, 31);
            nul_slot = Crt_InternalHelper_091(tag_buf, 31);
            *nul_slot = '\0';
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 32, fmt, args);
            nul_slot = Crt_InternalHelper_091(tag_buf, 31);
            *nul_slot = '\0';
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        storage->data = EnbMemoryArena_OpNew((u32)byte_count, tag_buf);
        storage->capacity = byte_count;
        storage->owned = 1U;
    }
    va_end(args);

    return (storage->data != NULL) ? 1 : 0;
}

/* 0x00148B70 */
const void *EnbGhostManager_GetMessageMap(void) {
    return kEnbGhostMgr_MessageMap;
}
