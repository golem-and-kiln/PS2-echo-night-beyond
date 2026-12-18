#include "field/ghost_subsystems.h"
#include "field/ghost_layout_init.h"
#include "globals.h"
#include "game_protos.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_ghost_subsys_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(
            &gEnbMemoryArena,
            EnbMemoryArena_Destroy,
            &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_destroy_array_storage(
    EnbArrayStorage *storage,
    void *(*elem_dtor)(void *, s16)) {
    if (storage->owned != 0U) {
        CRT____destroy_new_array(storage->data, elem_dtor);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

static void enb_clear_array_storage(EnbArrayStorage *storage) {
    storage->data = NULL;
    storage->capacity = 0;
    storage->owned = 0U;
}

static void *enb_destroy_vtable_leaf(
    EnbAudioSlotBase *obj,
    const void *vtable_ptr,
    s16 delete_flag) {
    if (obj != NULL) {
        obj->vtable = vtable_ptr;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

static void *enb_destroy_tracked_vtable_leaf(
    EnbAudioSlotBase *obj,
    const void *vtable_a,
    const void *vtable_b,
    const void *vtable_c,
    s16 delete_flag) {
    if (obj != NULL) {
        obj->vtable = vtable_a;
        obj->vtable = vtable_b;
        if (vtable_c != NULL) {
            obj->vtable = vtable_c;
        }
        if (delete_flag > 0) {
            enb_ghost_subsys_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0, obj);
        }
    }
    return obj;
}

void *EnbWorld_FindEntityById(void *world_raw, s32 target_id) {
    EnbWorldCore *world = world_raw;
    s32 scene_idx;

    if (target_id == ENB_WORLD_VOICE_ENTITY_ID) {
        return &world->voice_sub;
    }
    for (scene_idx = 0; scene_idx < world->scene_ptrs.count; scene_idx++) {
        EnbGhostSceneAccessView *scene = world->scene_ptrs.items[scene_idx];
        s32 obj_idx;

        for (obj_idx = 0; obj_idx < scene->dispatch_count; obj_idx++) {
            EnbGhostDispatchObj *item = scene->dispatch_items[obj_idx];
            if (item->vtable->get_id(item) == target_id) {
                return item;
            }
        }
    }
    return EnbGhostManager_FindById(&world->state_list, target_id);
}

s32 EnbWorld_DispatchEntityMsg(
    void *world_raw,
    s32 target_id,
    s32 msg_id,
    s32 param3) {
    void *target = EnbWorld_FindEntityById(world_raw, target_id);

    if (target == NULL) {
        return 0;
    }
    EnbGhostActor_OnSpawnOrUpdateFlag(target, msg_id, param3);
    return 1;
}

void *EnbSfxManagerObj_Destroy(void *sfx_raw, s16 delete_flag) {
    EnbSfxManagerObj *sfx = sfx_raw;

    if (sfx != NULL) {
        const void *slot_vt = kEnbSceneLinkCursor_Vtable;

        sfx->vtable = kEnbSfxEmitterSlot_Vtable;
        EnbGhostActiveSlot_Cleanup(sfx);
        sfx->slot_28.items.vtable = slot_vt;
        EnbOwnedMemBuf_Clear(&sfx->slot_28.items);
        enb_destroy_array_storage(&sfx->array_1c, EnbSceneTable7c_Destroy);
        if (sfx->array_10.owned != 0U) {
            CRT____destroy_new_array3(
                sfx->array_10.data,
                EnbSceneVmdModelSlot_Destroy,
                EnbMi3Obj_DeleteThunk,
                0);
            sfx->array_10.owned = 0U;
        }
        sfx->array_10.data = NULL;
        sfx->array_10.capacity = 0;
        enb_destroy_array_storage(&sfx->array_04, EnbOwnedMemBuf_Destroy);
        gEnbWorld_SceneTrailMgr = NULL;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(sfx);
        }
    }
    return sfx;
}

void *EnbSfxActiveSlot_Construct(void *sfx_raw) {
    EnbSfxManagerObj *sfx = sfx_raw;
    const void *slot_vt = kEnbSceneLinkCursor_Vtable;

    gEnbWorld_SceneTrailMgr = sfx;
    sfx->vtable = kEnbSfxEmitterSlot_Vtable;
    enb_clear_array_storage(&sfx->array_04);
    enb_clear_array_storage(&sfx->array_10);
    enb_clear_array_storage(&sfx->array_1c);
    EnbFileMgrHandle_Init(&sfx->slot_28);
    sfx->slot_28.items.vtable = slot_vt;
    sfx->slot_28.items.data = NULL;
    sfx->slot_28.items.size = 0U;
    sfx->slot_28.items.owned = 0U;
    EnbSfxActiveSlot_InitHook(sfx);
    return sfx;
}

void *EnbArrayStorage_ResetZero(void *arr_raw) {
    EnbArrayStorage *arr = arr_raw;

    enb_clear_array_storage(arr);
    return arr;
}

void *EnbSfxManager_SetActiveGlobal(void *mgr_raw) {
    gEnbGhost_ActiveEmitterMgr = mgr_raw;
    return mgr_raw;
}

void *EnbWorldSceneRef_Destroy(void *ref_raw, s16 delete_flag) {
    EnbWorldSceneRef *ref = ref_raw;

    if (ref != NULL) {
        ref->vtable = kEnbWorldSceneSlotD_Vtable;
        EnbWorldSceneRef_Cleanup(ref);
        ref->vtable = kEnbWorldSceneSlotC_Vtable;
        ref->slot_08.count = 0;
        ref->slot_08.vtable = kEnbWorldSceneSlotB_Vtable;
        ref->slot_08.vtable = kEnbWorldSceneSlotA_Vtable;
        if (delete_flag > 0) {
            enb_ghost_subsys_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3, ref);
        }
    }
    return ref;
}

void *EnbWorldSceneSlotC_Destroy(void *slot_raw, s16 delete_flag) {
    EnbWorldSceneRef *ref = slot_raw;

    if (ref != NULL) {
        ref->vtable = kEnbWorldSceneSlotC_Vtable;
        ref->slot_08.count = 0;
        ref->slot_08.vtable = kEnbWorldSceneSlotB_Vtable;
        ref->slot_08.vtable = kEnbWorldSceneSlotA_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(ref);
        }
    }
    return ref;
}

void *EnbWorldSceneSlotB_Destroy(void *slot_raw, s16 delete_flag) {
    EnbWorldSceneSlotB *slot = slot_raw;

    if (slot != NULL) {
        slot->vtable = kEnbWorldSceneSlotB_Vtable;
        slot->vtable = kEnbWorldSceneSlotA_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(slot);
        }
    }
    return slot;
}

void *EnbWorldSceneSlotA_Destroy(void *slot_raw, s16 delete_flag) {
    return enb_destroy_vtable_leaf(slot_raw, kEnbWorldSceneSlotA_Vtable, delete_flag);
}

void *EnbWorldAudioBankGroup_Destroy(void *group_raw, s16 delete_flag) {
    EnbWorldAudioBankGroup *group = group_raw;

    if (group != NULL) {
        EnbWorldSoundChannel_Cleanup(group);
        group->slot_54.vtable = kEnbAudioEmitterHolder_Vtable;
        group->slot_54.count_0c = 0;
        group->slot_54.sub_vtable = kEnbGhostActiveSlot_Vtable;
        group->slot_54.sub_vtable = kEnbMapGridSlot_Vtable;
        EnbVoiceBankSlot_Cleanup(&group->sub_10);
        EnbWorldAudioSub38_Destroy(&group->sub_10.sub_0c, -1);
        EnbGhostTrailSlot_Destroy(&group->sub_10, -1);
        enb_destroy_array_storage(&group->array_04, EnbVoiceMemory_Destroy);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(group);
        }
    }
    return group;
}

void *EnbWorldAudioSub38_Destroy(void *sub_raw, s16 delete_flag) {
    EnbWorldAudioSub38 *sub = sub_raw;

    if (sub != NULL) {
        sub->emitter.vtable = kEnbAudioVoiceSlot_Vtable;
        if (sub->emitter.owned != 0U) {
            EnbMemoryArena_Delete(sub->emitter.data);
            sub->emitter.owned = 0U;
        }
        sub->emitter.data = NULL;
        sub->emitter.count = 0;
        sub->emitter.vtable = kEnbAudioEmitterSlot_Vtable;
        sub->voice.vtable = kEnbAudioEmitterNode_Vtable;
        if (sub->voice.owned != 0U) {
            if (sub->voice.data != NULL) {
                EnbNewArrayHeader *hdr = sub->voice.data;
                EnbMemoryArena_Delete(hdr - 1);
            }
            sub->voice.owned = 0U;
        }
        sub->voice.data = NULL;
        sub->voice.count = 0;
        sub->voice.vtable = kEnbAudioVoiceSub_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(sub);
        }
    }
    return sub;
}

void *EnbWorldTrackSubB_Destroy(void *sub_raw, s16 delete_flag) {
    EnbAudioSlotBase *sub = sub_raw;

    if (sub != NULL) {
        sub->vtable = kEnbWorldTrackSubB_Vtable;
        sub->vtable = kEnbWorldTrackSubA_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(sub);
        }
    }
    return sub;
}

void *EnbWorldTrackSubA_Destroy(void *sub_raw, s16 delete_flag) {
    return enb_destroy_vtable_leaf(sub_raw, kEnbWorldTrackSubA_Vtable, delete_flag);
}

void *EnbGhostModelBundle_Destroy(void *bundle_raw, s16 delete_flag) {
    EnbGhostModelBundle *bundle = bundle_raw;

    if (bundle != NULL) {
        bundle->vtable = kEnbGhostRenderUnit_BaseVtable;
        bundle->sub_vtable_04 = kEnbGhostRenderUnit_SubA_Vtable;
        bundle->track_group.vtable = kEnbGhostRenderUnit_SubB_Vtable;
        EnbAudioReverbSub_Cleanup(bundle);
        enb_destroy_array_storage(
            &bundle->trail_slots_20e0,
            EnbGhostSoundRef_Destroy);

        bundle->render_unit_1690.vtable = kEnbGhostRenderUnit_Vtable;
        EnbGhostRenderUnit_Cleanup(&bundle->render_unit_1690);
        EnbDrawViewportBase_Destroy(bundle->viewport_2040, -1);
        EnbRefCountedHandle_Destroy(bundle->ref_list_2034, -1);
        EnbSceneLoaderSubObj_Destroy(bundle->stay_sub_2014, -1);
        EnbSceneDataLoader_BaseCleanupDestroy(bundle->render_unit_1690.inner_04, -1);
        EnbDocument_DestroyBase(&bundle->render_unit_1690, 0);

        bundle->effect_holder_af0.vtable = kEnbGhostEffectHolder_Vtable;
        EnbGhostEffectHolder_Cleanup(&bundle->effect_holder_af0);
        EnbGhostEffectHolderSub_Destroy(bundle->sub_1628, -1);
        EnbGhostSoundPairSub_Destroy(&bundle->sound_pair_15d4, -1);
        EnbGhostEffectTableCore_Destroy(&bundle->effect_table_b00, -1);
        EnbDocument_DestroyBase(&bundle->effect_holder_af0, 0);

        bundle->model_bind_a80.vtable = kEnbGhostModelBind_Vtable;
        EnbGhostModelBind_Cleanup(&bundle->model_bind_a80);
        bundle->model_bind_a80.sub_vtable = kEnbGhostModelBind_SubVtable;
        bundle->model_bind_a80.sub_vtable = kEnbDrawBase_Vtable;
        bundle->model_bind_a80.vtable = kEnbGhostEffectSlot_Vtable;

        bundle->ui_vtable_80 = kEnbGhostModelNode_Vtable;
        bundle->ui_sub_84 = kEnbGhostModelNode_SubVtable;
        EnbGhostEffectSub_Destroy(bundle->ui_sub_a50, -1);
        EnbGhostSoundSlotNode_Destroy(bundle->ui_track_a14, -1);
        EnbSceneLoaderSubObj_Destroy(bundle->ui_archive_9f4, -1);
        EnbSceneDataLoader_BaseCleanupDestroy(bundle->ui_loader_88, -1);
        EnbGhostUiSlot_Destroy(&bundle->ui_sub_84, 0);
        EnbDocument_DestroyBase(&bundle->ui_vtable_80, 0);

        bundle->track_group.vtable = kEnbWorldTrackGroup_Vtable;
        bundle->track_group.track_state = 0U;
        bundle->track_group.sub_vtable = kEnbGhostModelNodeB_Vtable;
        bundle->track_group.sub_vtable = kEnbGhostModelNodeA_Vtable;

        bundle->vtable = kEnbGhostModelNodeBase_Vtable;
        bundle->sub_vtable_04 = kEnbGhostModelNodeSub_Vtable;
        EnbRefCountedTarget_Release(&bundle->ref_target);
        if (EnbTypeId_IsDefaultSentinel(bundle->type_desc) == 0) {
            EnbTypeId_Release(bundle->type_desc);
            bundle->type_desc = EnbTypeId_GetDefault();
        }
        bundle->sub_vtable_04 = kEnbDrawBase_Vtable;
        bundle->vtable = kEnbBaseSceneObject_Vtable;
        bundle->vtable = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            enb_ghost_subsys_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0, bundle);
        }
    }
    return bundle;
}

void *EnbGhostEffectSub_Destroy(void *sub_raw, s16 delete_flag) {
    EnbAudioSlotBase *sub = sub_raw;

    if (sub != NULL) {
        sub->vtable = kEnbGhostEffectHolder_SubVtable;
        sub->vtable = kEnbGhostEffectSub_Vtable;
        sub->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(sub);
        }
    }
    return sub;
}

void *EnbGhostEffectTableCore_Destroy(void *core_raw, s16 delete_flag) {
    EnbGhostEffectTableCore *core = core_raw;

    if (core != NULL) {
        const void *loader_vt = &kEnbSceneDataLoader_BaseVtable;

        core->sound_slot_988[0] = 0U;
        EnbGhostSoundSlot_Destroy(core->pad_998, -1);
        EnbGhostSoundSub_Destroy(core->sound_sub_98c, -1);
        EnbMi3Obj_BaseDestroy(core->sound_slot_988, 0);
        {
            void *slot_vt_holder = &core->mi3_obj_1c;
            EnbMi3ObjSlot *mi3 = slot_vt_holder;

            mi3->vtable = loader_vt;
            mi3->vtable->destroy_inner(mi3);
        }
        EnbSceneStreamSlot_Destroy(core->stream_slots_108[7], -1);
        EnbSceneStreamSlotAlt1_Destroy(core->stream_slots_108[6], -1);
        EnbSceneStreamSlotAlt2_Destroy(core->stream_slots_108[5], -1);
        EnbSceneStreamSlotAlt3_Destroy(core->stream_slots_108[4], -1);
        EnbSceneStreamSlotAlt4_Destroy(core->stream_slots_108[3], -1);
        EnbVmdObject_Destroy(core->stream_slots_108[2], -1);
        EnbSceneStreamSlotAlt6_Destroy(core->stream_slots_108[1], -1);
        EnbVmdObject_Destroy(core->stream_slots_108[0], -1);
        EnbSceneTable7c_Destroy(core->table_94, -1);
        EnbSceneArchive4c_Destroy(core->archive_64, -1);
        EnbOwnedMemBuf_Destroy(core->mem_buf_50, -1);
        EnbOwnedMemBuf_Destroy(core->mem_buf_40, -1);
        EnbOwnedMemBuf_Destroy(core->mem_buf_30, -1);
        EnbOwnedMemBuf_Destroy(core->mem_buf_20, -1);
        EnbMi3Obj_BaseDestroy(&core->mi3_obj_1c, 0);
        core->vtable = kEnbGhostEffectTable_Vtable;
        core->table_state = 0U;
        core->sub_vtable_04 = kEnbVoiceBankSlot_Vtable;
        core->sub_vtable_04 = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(core);
        }
    }
    return core;
}

void *EnbGhostSoundPairSub_Destroy(void *sub_raw, s16 delete_flag) {
    EnbGhostSoundPairSub *sub = sub_raw;

    if (sub != NULL) {
        sub->slot_30.vtable = kEnbGhostSoundSubB_Vtable;
        sub->slot_30.count_0c = 0;
        sub->slot_30.sub_vtable = kEnbGhostSoundSubA_Vtable;
        sub->slot_30.sub_vtable = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(sub);
        }
    }
    return sub;
}

void *EnbGhostEffectHolderSub_Destroy(void *sub_raw, s16 delete_flag) {
    return enb_destroy_tracked_vtable_leaf(
        sub_raw,
        kEnbGhostEffectHolder_BaseVtable,
        kEnbBaseSceneObject_Vtable,
        kEnbBaseSceneObject_AltVtable,
        delete_flag);
}

void *EnbWorldAudioBankGroup_Construct(void *slot_raw) {
    EnbWorldAudioTailSlot *slot = slot_raw;

    slot->vtable = kEnbAudioEmitterHolder_Vtable;
    slot->sub_vtable = kEnbMapGridSlot_Vtable;
    slot->items = slot->inline_buf;
    slot->count_0c = 0;
    slot->cap_10 = 2;
    slot->sub_vtable = kEnbGhostActiveSlot_Vtable;
    return slot;
}

void *EnbGhostActiveSlot_Destroy(void *slot_raw, s16 delete_flag) {
    EnbAudioSlotBase *slot = slot_raw;

    if (slot != NULL) {
        slot->vtable = kEnbGhostActiveSlot_Vtable;
        slot->vtable = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(slot);
        }
    }
    return slot;
}

void *EnbWorldAudioSub38_Construct(void *sub_raw) {
    EnbWorldAudioSub10 *sub = sub_raw;

    sub->slot_data_word = 0U;
    sub->slot_capacity = 0U;
    sub->slot_owned = 0U;
    sub->sub_0c.voice.vtable = kEnbAudioVoiceSub_Vtable;
    sub->sub_0c.voice.data = NULL;
    sub->sub_0c.voice.count = 0;
    sub->sub_0c.voice.pad_04[0] = 0U;
    sub->sub_0c.voice.vtable = kEnbAudioEmitterNode_Vtable;
    sub->sub_0c.voice.pad_04[1] = 0U;
    sub->sub_0c.voice.pad_04[2] = 0U;
    sub->sub_0c.voice.owned = 0U;
    sub->sub_0c.emitter.vtable = kEnbAudioEmitterSlot_Vtable;
    sub->sub_0c.emitter.header_words[0] = 0U;
    sub->sub_0c.emitter.header_words[1] = 0U;
    sub->sub_0c.emitter.header_words[2] = 0U;
    sub->sub_0c.emitter.vtable = kEnbAudioVoiceSlot_Vtable;
    sub->sub_0c.emitter.data = NULL;
    sub->sub_0c.emitter.count = 0;
    sub->sub_0c.emitter.owned = 0U;
    return sub;
}

void *EnbAudioEmitterSlot_DestroyBase(void *slot_raw, s16 delete_flag) {
    return enb_destroy_vtable_leaf(slot_raw, kEnbAudioEmitterSlot_Vtable, delete_flag);
}

void *EnbAudioVoiceSub_DestroyBase(void *slot_raw, s16 delete_flag) {
    return enb_destroy_vtable_leaf(slot_raw, kEnbAudioVoiceSub_Vtable, delete_flag);
}

void *EnbWorldAudioBankGroup_InitSlot(void *slot_raw) {
    EnbWorldAudioSub10 *slot = slot_raw;

    slot->slot_data_word = 0U;
    slot->slot_capacity = 0U;
    slot->slot_owned = 0U;
    return slot;
}

void *EnbGhostStateSub_Construct(void *sub_raw) {
    EnbGhostStateSub *sub = sub_raw;

    sub->vtable = &kEnbGhostPtrArrayBase_Vtable;
    sub->data = sub->inline_buf;
    sub->count = 0;
    sub->capacity = 0x10;
    sub->vtable = &kEnbGhostPtrArraySub_Vtable;
    return sub;
}

void *EnbGhostStateEntry_Construct(void *entry_raw) {
    EnbGhostStateEntryInit *entry = entry_raw;
    const void *arr_vt = &kEnbArrayStorageName32_Vtable;
    const void *dyn_vt = &kEnbDynArrayPtr_Vtable;

    entry->vtable = arr_vt;
    entry->primary_head_a = 0U;
    entry->primary_head_b = 0U;
    entry->primary_head_c = 0U;
    entry->vtable = dyn_vt;
    entry->array_a_data = 0U;
    entry->array_a_capacity = 0U;
    entry->array_a_owned = 0U;
    entry->sub_vtable_1c = kEnbGhostTrackNode_Vtable;
    entry->secondary_head_a = 0U;
    entry->secondary_head_b = 0U;
    entry->secondary_head_c = 0U;
    entry->sub_vtable_1c = kEnbGhostTrackSlot_Vtable;
    entry->array_b_data = 0U;
    entry->array_b_capacity = 0U;
    entry->array_b_owned = 0U;
    return entry;
}

const char *EnbGhostDraw_GetDefaultText(void *unused_obj) {
    (void)unused_obj;
    return kEnbStr_Text_18;
}

s32 EnbGhostDrawRef_Eval(
    void *ref_raw,
    const EnbVec3f *local_pos,
    const EnbVec4f *ray_dir) {
    EnbGhostDrawRef *ref = ref_raw;
    EnbVec4f ray_origin;

    ray_origin.x = local_pos->x;
    ray_origin.y = local_pos->y;
    ray_origin.z = local_pos->z;
    ray_origin.w = 1.0f;
    ref->hit_a = NULL;

    if (ref->target != NULL) {
        EnbGhostRayQuery query;

        query.target = ref->target;
        query.scale_1c = 1.0f;
        query.scale_2c = 1.0f;
        query.hit_flag = 0U;
        query.hit_a = NULL;
        query.out_pos.x = 0.0f;
        query.out_pos.y = 0.0f;
        query.out_pos.z = 0.0f;
        query.scale_4c = 1.0f;
        query.hit_idx = -1;
        query.hit_b = NULL;

        EnbGhostDraw_RaycastQuery(&query, &ray_origin, ray_dir);
        ray_origin.x = query.out_pos.x;
        ray_origin.y = query.out_pos.y;
        ray_origin.z = query.out_pos.z;
        ray_origin.w = 1.0f;
        if (query.hit_a != NULL) {
            ref->hit_a = query.hit_a;
            ref->hit_b = query.hit_b;
        }
    }

    ref->pos.x = ray_origin.x;
    ref->pos.y = ray_origin.y;
    ref->pos.z = ray_origin.z;
    ref->pos.w = 1.0f;
    return 1;
}

void *EnbGhostDrawRef_Init(void *ref_raw, void *target) {
    EnbGhostDrawRef *ref = ref_raw;

    ref->target = target;
    ref->pos.x = 0.0f;
    ref->pos.y = 0.0f;
    ref->pos.z = 0.0f;
    ref->pos.w = 1.0f;
    ref->hit_a = NULL;
    ref->hit_b = NULL;
    return ref;
}

void EnbGhostScene_NotifyRenderPass(void *scene_raw, void *render_ctx) {
    EnbGhostSceneAccessView *scene = scene_raw;
    s32 i;

    for (i = 0; i < scene->dispatch_count; i++) {
        EnbGhostDispatchObj *item = scene->dispatch_items[i];
        item->vtable->on_render_pass(item, render_ctx);
    }
}

void EnbGhostScene_SetFogDensity(void *scene_raw, s32 flag, f32 duration) {
    EnbGhostSceneAccessView *scene = scene_raw;
    s32 target_pct;

    if (flag == 0) {
        s32 cur_pct = (s32)scene->fog_ctrl.params.cur_level;
        s32 tier;

        if (cur_pct >= 99) {
            tier = 3;
        } else if (cur_pct >= 66) {
            tier = 2;
        } else if (cur_pct >= 33) {
            tier = 1;
        } else {
            tier = 0;
        }
        if (tier != 0) {
            s32 i;
            for (i = 0; i < scene->dispatch_count; i++) {
                EnbGhostDispatchObj *item = scene->dispatch_items[i];
                item->vtable->dispatch_msg(
                    item,
                    ENB_FOG_STAT_MSG_ID,
                    ENB_FOG_STAT_PARAM,
                    0,
                    0);
            }
        }
    }

    target_pct = flag * 33;
    if (target_pct >= 99) {
        target_pct = 100;
    } else if (target_pct < 0) {
        target_pct = 0;
    }
    scene->fog_ctrl.params.elapsed_time = 0.0f;
    scene->fog_ctrl.params.fade_duration = duration;
    scene->fog_ctrl.params.start_density = scene->fog_ctrl.params.cur_level;
    scene->fog_ctrl.params.target_density = (f32)target_pct;
}
