#include "field/world_scene_mgr.h"
#include "field/ghost_dispatch.h"
#include "field/ghost_layout_init.h"
#include "field/ghost_subsystems.h"
#include "menu/world_debug_menu.h"
#include "globals.h"
#include "game_protos.h"
#include <stdarg.h>

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_world_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(
            &gEnbMemoryArena,
            EnbMemoryArena_Destroy,
            &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static s32 enb_world_parse_scene_id(const char *id_str) {
    s32 area_id = 0;
    s32 sub_id = 0;

    if (SCE__sscanf(id_str, kEnbStr_m_03d_02d, &area_id, &sub_id) == 2) {
        return (area_id * 100) + (sub_id % 100);
    }
    return 0;
}

static void enb_world_copy_scene_name(char *dst, const char *scene_name) {
    const char *empty_str = kEnbStr_EmptyVoiceBank;

    if (empty_str != NULL) {
        CRT__strncpy(dst, empty_str, 0x0F);
        *EnbStrBuf_OffsetPtr(dst, 0x0F) = '\0';
    } else {
        *EnbStrBuf_OffsetPtr(dst, 0) = '\0';
    }
    CRT__strcpy(dst, scene_name);
}

static void enb_world_pop_oldest_scene(EnbWorldCore *world) {
    EnbGhostSceneAccessView *oldest = world->scene_ptrs.items[0];
    const void *arg_ptr = oldest;

    EnbWorldDocCache_Dispatch(&world->scene_list_22f4, 0x32, 3, arg_ptr);
    if (world->active_scene == (void *)oldest) {
        world->active_scene = NULL;
    }
    if (oldest != NULL) {
        oldest->vtable->destroy(oldest, 1);
    }
    EnbTaskPtrArray_EraseAt(&world->scene_ptrs, 0);
}

static void enb_world_sync_spawn_pose(EnbWorldCore *world) {
    EnbWorldSpawnPoseOut pose_out;

    EnbWorldSceneMgr_GetSpawnPose(&pose_out, &world->voice_sub);
    world->scene_mgr.spawn_id = pose_out.spawn_id;
    sceVu0CopyMatrix(&world->scene_mgr.spawn_mat, &pose_out.mat);
}

static void enb_world_step_target(
    EnbWorldCore *world,
    EnbGhostSceneState *scene,
    f32 dt) {
    if (scene != NULL) {
        EnbGhostLayout_StepFrame(scene, dt);
        if (world->voice_sub.bound_scene == scene) {
            EnbWorldVoiceSub_ApplyEnv(&world->voice_sub, &scene->obj_group.sub_group);
        }
    }
    EnbGhostManager_UpdateAll(&world->state_list, scene, dt);
    EnbWorldSceneMgr_Update(&world->scene_mgr);
    EnbWorldSoundCore_Update(&world->sound_core, dt);
}

static f32 enb_world_wrap_angle_pi(f32 angle) {
    f32 q = (f32)(s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * q);

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static f32 enb_world_vec3_distance(const EnbVec3f *a, const EnbVec3f *b) {
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;

    return sqrtf((dx * dx) + (dy * dy) + (dz * dz));
}

s32 EnbWorld_OnMsgSetFogStat(void *world_raw, const void *msg_raw) {
    EnbWorldCore *world = world_raw;
    const EnbSceneFogMsg *msg = msg_raw;
    s32 scene_id;
    s32 level_val;

    if (msg == NULL) {
        if (gEnbWorld_WarnSetFogNullParam != 0U) {
            s32 res = EnbDebug_AssertPrompt(
                kEnbStr_EN3_World_cpp,
                ENB_WORLD_SRC_LINE_FOG,
                kEnbStr_OnMsg_SetFogStat_pParam_);
            gEnbWorld_WarnSetFogNullParam = (u8)((res & 0xFF) == 1);
        }
        return 0;
    }

    scene_id = msg->scene_id;
    if (scene_id < 0) {
        scene_id = enb_world_parse_scene_id(world->active_scene->env_layer_a.id_str);
    }

    if (msg->save_flag != 0) {
        EnbSceneFmtStr str_a;
        EnbSceneFmtStr str_b;
        s32 doc_scene_id;
        s32 flag_val;

        EnbString_InitEmpty(&str_a);
        EnbString_Format(
            &str_a,
            kEnbStr_m_03d_02d_2,
            scene_id / 100,
            scene_id % 100);
        EnbString_AssignCStr(&str_b, EnbString_CStr(&str_a));
        doc_scene_id = enb_world_parse_scene_id(str_b.text);
        flag_val = EnbDocCore_GetKeyValueFlagAlt(
            &world->doc_ptr->core,
            ((u32)doc_scene_id & 0xFFFFU) | ENB_FOG_STAT_KEY_BASE,
            0);
        level_val = flag_val + msg->level;
    } else {
        level_val = msg->level;
    }

    EnbWorld_ApplySceneEnvById(world_raw, scene_id, level_val, 1);
    return 1;
}

s32 EnbWorld_HandleSoundMsg(void *world_raw, const void *msg_raw) {
    EnbWorldCore *world = world_raw;
    const EnbSceneSoundMsg *msg = msg_raw;
    s32 cur_area = EnbDocCore_GetAreaState(&world->doc_ptr->core);
    s32 target_id = msg->target_id;
    s32 bound_area = 0;
    s32 sfx_id;
    s32 rand_range;
    EnbGhostVoiceTarget *target;
    EnbVec3f *play_pos = NULL;
    char bank_name[16];

    target = EnbWorld_FindEntityById(world_raw, target_id);
    if ((target != NULL) && (target->scene_ptr != NULL)) {
        EnbGhostSceneState *bound = target->scene_ptr;
        bound_area = enb_world_parse_scene_id(bound->env_layer_a.id_str);
    }

    if (cur_area != bound_area) {
        return 1;
    }

    sfx_id = msg->base_sfx_id;
    rand_range = msg->rand_range;
    if (rand_range != 0) {
        sfx_id += SCE__rand() % rand_range;
    }

    if ((msg->target_id >= 200) && (msg->target_id < 300)) {
        EnbSoundAnchorNode *link_node = target->vtable->get_link_target(target);
        EnbSoundAnchorNode *pos_node = link_node->vtable->get_data(link_node);
        s32 owner_bank = target->owner_ptr->bank_id;

        EnbWorld_FormatSoundBankName(
            bank_name,
            kEnbStr_c_02d_20_d0_vpk,
            owner_bank,
            sfx_id);
        EnbWorldSoundCore_PlayPositional(
            &world->sound_core,
            bank_name,
            &pos_node->pos,
            1,
            (msg->interrupt_flag != 0) ? 1 : 0);
    } else {
        if ((msg->target_id != ENB_WORLD_VOICE_ENTITY_ID) &&
            ((msg->target_id < 15000) || (msg->target_id >= 15004))) {
            play_pos = &target->pos;
        }
        EnbWorld_FormatSoundBankName(bank_name, kEnbStr_rm_06d_vpk, sfx_id);
        EnbWorldSoundCore_PlayPositional(
            &world->sound_core,
            bank_name,
            play_pos,
            1,
            (msg->interrupt_flag != 0) ? 1 : 0);
    }

    EnbGhostActor_OnSpawnOrUpdateFlag(target, ENB_SCENE_MSG_SOUND_NOTIFY, 0);
    return 1;
}

char *EnbWorld_FormatSoundBankName(char *dst, const char *fmt, ...) {
    const char *empty_str = kEnbStr_EmptyVoiceBank;
    va_list args_list;

    if (empty_str != NULL) {
        CRT__strncpy(dst, empty_str, 8);
        *EnbStrBuf_OffsetPtr(dst, 8) = '\0';
    } else {
        *EnbStrBuf_OffsetPtr(dst, 0) = '\0';
    }

    if (fmt != NULL) {
        va_start(args_list, fmt);
        SCE__vsnprintf(dst, 9, fmt, args_list);
        va_end(args_list);
        *EnbStrBuf_OffsetPtr(dst, 8) = '\0';
    }
    return dst;
}

void *EnbWorld_FindSceneByName(void *world_raw, const char *scene_name) {
    EnbWorldCore *world = world_raw;
    s32 i;

    for (i = 0; i < world->scene_ptrs.count; i++) {
        EnbGhostSceneAccessView *scene = world->scene_ptrs.items[i];
        if (strcmp(scene->id_str, scene_name) == 0) {
            return scene;
        }
    }
    return NULL;
}

void *EnbWorld_LoadScene(void *world_raw, const char *scene_name) {
    EnbWorldCore *world = world_raw;
    EnbGhostSceneAccessView *existing;
    EnbGhostSceneState *scene;
    EnbHeapScopeGuard pack_guard;
    EnbHeapScopeGuard load_guard;
    void *scene_scope;
    void *menu_scope;
    char name_buf[16];
    s32 i;

    enb_world_copy_scene_name(name_buf, scene_name);
    existing = EnbWorld_FindSceneByName(world_raw, name_buf);

    if ((world->active_scene != NULL) && ((void *)world->active_scene != (void *)existing)) {
        EnbWorldSceneMgr_Unregister(&world->scene_mgr, world->active_scene);
        EnbWorldSoundCore_StopAll(&world->sound_core, 0.0f);
    }

    EnbHeapScopeGuard_Init(&pack_guard, 1, 1);
    EnbStayFileMgr_LoadScenePack(gEnbStay_FileIoMgrPtr, name_buf);
    EnbHeapScopeGuard_Destroy(&pack_guard, -1);

    if (existing != NULL) {
        for (i = 0; i < world->scene_ptrs.count; i++) {
            if (world->scene_ptrs.items[i] == existing) {
                EnbTaskPtrArray_EraseAt(&world->scene_ptrs, i);
                world->scene_ptrs.items[world->scene_ptrs.count] = existing;
                world->scene_ptrs.count++;
                break;
            }
        }
        return existing;
    }

    if (world->scene_ptrs.count >= 2) {
        enb_world_pop_oldest_scene(world);
    }

    EnbMemTracker_TagPtr(&scene_scope, kEnbStr_SceneTagFmt, name_buf);
    EnbHeapScopeGuard_Init(&load_guard, 1, 1);
    enb_world_ensure_arena();
    EnbSceneHeap_ToggleReverseAlloc(&gEnbMemoryArena);
    enb_world_ensure_arena();
    scene = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena,
        0,
        ENB_GHOST_SCENE_SIZE,
        kEnbStr_CScene);

    if (scene != NULL) {
        const void *scene_vt = kEnbGhostLayout_Vtable;
        void *fog_raw = &scene->fog_params;

        EnbBaseSceneObject_Init((void *)scene);
        scene->vtable = scene_vt;
        EnbGhostModelSystem_Construct(&scene->model_sys);
        EnbDrawTargetPool_Construct(scene->target_pool);
        EnbStayMemBuf_Init(scene->file_mgr_handle);
        EnbMapEnvLayerA_Construct(&scene->env_layer_a);
        EnbGhostFogWrap_ConstructWrap(&scene->fog_wrap_4bf0);
        EnbMapEnvLayerB_Construct(&scene->env_layer_b);
        EnbNavCountPair_Construct(&scene->nav_data);
        EnbNavCountPair_Construct(&scene->doors);
        EnbArrayStorage_ConstructAltB(&scene->array_4c94);
        EnbArrayStorage_ConstructAltA(&scene->array_4ca0);
        EnbMapObjGroupNode_Construct(&scene->obj_group);
        EnbGhostExtra4CE0_Construct(&scene->extra_4ce0);
        EnbArrayStorage_ConstructEmpty(&scene->array_4d54);
        EnbArrayStorage_ConstructEmpty(&scene->array_4d60);
        EnbGhostHandle4D6C_Construct(&scene->debug_handle_head);
        EnbMapEnvLayerC_Construct(&scene->env_layer_c);
        EnbSceneFogController_Reset(fog_raw);
        EnbGhostDrawHookNode_Construct(&scene->draw_hook_4e50);
        EnbGhostSub4E60_Construct(&scene->tail_4e60);
        EnbGhostScene_ResetDebugState(scene);
    }

    {
        void *scene_void = scene;
        EnbSceneLoadArgs load_args;

        world->scene_ptrs.items[world->scene_ptrs.count] = scene_void;
        world->scene_ptrs.count++;
        enb_world_copy_scene_name(load_args.scene_name, name_buf);
        load_args.sfx_mgr = world->sfx_mgr;
        EnbGhostLayout_LoadResources(scene, &load_args);
    }

    EnbMemTracker_TagPtr(&menu_scope, kEnbStr_DebugMenuScope);
    EnbGhostScene_BuildDebugMenu(scene, gEnbMenu_VmdDebugRootPtr);
    EnbMemTracker_DetachScope(&menu_scope, -1);
    EnbHeapScopeGuard_Destroy(&load_guard, -1);
    EnbMemTracker_DetachScope(&scene_scope, -1);
    {
        const void *arg_ptr = scene;
        EnbWorldDocCache_Dispatch(&world->scene_list_22f4, 0x32, 2, arg_ptr);
    }
    return scene;
}

void EnbWorld_SendMsgToActiveScene(void *world_raw, void *viewport_raw, void *renderer_raw) {
    EnbWorldCore *world = world_raw;

    EnbSfxManager_StepHook(world->sfx_mgr, ENB_SFX_STEP_WIDTH, ENB_SFX_STEP_HEIGHT);
    if (world->active_scene != NULL) {
        EnbGhostScene_Render(world->active_scene, viewport_raw, renderer_raw);
    }
}

void EnbWorld_TrimOldestScene(void *world_raw) {
    EnbWorldCore *world = world_raw;

    if (world->scene_ptrs.count >= 2) {
        enb_world_pop_oldest_scene(world);
    }
}

void EnbWorld_UnloadAllScenes(void *world_raw) {
    EnbWorldCore *world = world_raw;
    EnbGhostSceneAccessView **slot = world->scene_ptrs.items;

    world->active_scene = NULL;
    while (slot != world->scene_ptrs.items + world->scene_ptrs.count) {
        EnbGhostSceneAccessView *scene = *slot;
        const void *arg_ptr = scene;
        s32 idx;

        EnbWorldDocCache_Dispatch(&world->scene_list_22f4, 0x32, 3, arg_ptr);
        if (scene != NULL) {
            scene->vtable->destroy(scene, 1);
        }
        idx = (s32)(slot - world->scene_ptrs.items);
        slot = EnbTaskPtrArray_EraseAt(&world->scene_ptrs, idx);
    }
}

void *EnbWorld_SwitchScene(void *world_raw, const char *scene_name) {
    char name_buf[16];

    enb_world_copy_scene_name(name_buf, scene_name);
    return EnbWorld_LoadScene(world_raw, name_buf);
}

void EnbWorld_StepScene(void *world_raw, void *scene_raw, f32 dt) {
    enb_world_step_target(world_raw, scene_raw, dt);
}

void EnbWorld_StepActiveVoiceScene(void *world_raw, f32 dt) {
    EnbWorldCore *world = world_raw;

    enb_world_step_target(world, world->voice_sub.bound_scene, dt);
}

void EnbWorld_DeactivateCurrentScene(void *world_raw) {
    EnbWorldCore *world = world_raw;
    EnbGhostSceneState *active = world->active_scene;

    if ((active != NULL) && (active == world->voice_sub.bound_scene)) {
        void *view_void = active;
        EnbGhostSceneAccessView *view = view_void;
        s32 idx;

        for (idx = 0; idx < view->dispatch_count; idx++) {
            EnbGhostDispatchObj *item = view->dispatch_items[idx];
            if ((void *)item == (void *)&world->voice_sub) {
                item->owner_10 = NULL;
                EnbDispatchArray_EraseAt(&view->dispatch_vtable, idx);
                item->vtable->on_event(item, view);
                break;
            }
        }
        EnbGhostScene_DispatchEvent(world->active_scene, ENB_SCENE_MSG_EXIT, 0);
        world->active_scene = NULL;
    }
}

void *EnbWorld_EnterScene(void *world_raw, const char *scene_name) {
    EnbWorldCore *world = world_raw;
    char name_buf[16];

    enb_world_copy_scene_name(name_buf, scene_name);
    if ((world->voice_sub.bound_scene != NULL) &&
        (strcmp(world->voice_sub.bound_scene->env_layer_a.id_str, name_buf) == 0)) {
        enb_world_sync_spawn_pose(world);
        return world->voice_sub.bound_scene;
    }

    EnbWorld_DeactivateCurrentScene(world_raw);
    world->active_scene = EnbWorld_LoadScene(world_raw, name_buf);
    {
        u32 clear_rgba = world->active_scene->fog_wrap_4bf0.clear_rgba;
        EnbDrawCore_SetClearColorOrFog(gEnbDraw_ActiveCorePtr, &clear_rgba);
    }

    if (world->voice_sub.bound_scene == NULL) {
        void *view_void = world->active_scene;
        EnbGhostSceneAccessView *view = view_void;
        void *voice_void = &world->voice_sub;
        EnbGhostDispatchObj *voice_item = voice_void;

        world->voice_sub.bound_scene = world->active_scene;
        view->dispatch_items[view->dispatch_count] = voice_item;
        view->dispatch_count++;
        world->voice_sub.vtable->on_activate(&world->voice_sub);
    }

    enb_world_sync_spawn_pose(world);
    EnbGhostScene_DispatchEvent(world->active_scene, ENB_SCENE_MSG_ENTER, 0);
    return world->active_scene;
}

void *EnbWorld_TransitionToScene(
    void *world_raw,
    const char *scene_name,
    s32 spawn_idx) {
    EnbWorldCore *world = world_raw;
    EnbGhostSceneState *active;
    void *view_void;
    EnbGhostSceneAccessView *view;
    EnbGhostDispatchObj *anchor_item = NULL;
    char name_buf[16];
    s32 i;

    enb_world_copy_scene_name(name_buf, scene_name);
    EnbWorld_DeactivateCurrentScene(world_raw);
    active = EnbWorld_LoadScene(world_raw, name_buf);
    world->active_scene = active;
    {
        u32 clear_rgba = active->fog_wrap_4bf0.clear_rgba;
        EnbDrawCore_SetClearColorOrFog(gEnbDraw_ActiveCorePtr, &clear_rgba);
    }

    view_void = active;
    view = view_void;
    if (view != NULL) {
        for (i = 0; i < view->dispatch_count; i++) {
            EnbGhostDispatchObj *item = view->dispatch_items[i];
            if (item->vtable->get_id(item) == ENB_SCENE_SPAWN_ANCHOR_ID) {
                anchor_item = item;
                break;
            }
        }
    }

    if (anchor_item != NULL) {
        EnbSoundAnchorNode *anchor_node = anchor_item->vtable->get_anchor_obj(anchor_item);
        EnbMat44 *src_mat = anchor_node->vtable->get_data(anchor_node);
        EnbMat44 mat;
        EnbScenePoseDesc pose;
        f32 raw_yaw;
        f32 wrapped_yaw;
        f32 half_turn = 180.0f * kEnbMath_DegToRadF32;

        sceVu0CopyMatrix(&mat, src_mat);
        pose.pos.x = mat.m[3][0];
        pose.pos.y = mat.m[3][1] + 1.0f;
        pose.pos.z = mat.m[3][2];
        pose.pos.w = 1.0f;
        pose.rot.x = 0.0f;
        pose.rot.z = 0.0f;

        raw_yaw = Crt_InternalHelper_763(mat.m[2][0], mat.m[2][2]);
        wrapped_yaw = enb_world_wrap_angle_pi(raw_yaw);
        pose.rot.y = enb_world_wrap_angle_pi(wrapped_yaw + half_turn);

        EnbGhostLayout_ApplySpawnPose(world->active_scene, &world->voice_sub, &pose);
    } else {
        EnbGhostLayout_ApplySpawnIndex(world->active_scene, &world->voice_sub, spawn_idx);
    }

    enb_world_sync_spawn_pose(world);
    EnbGhostScene_DispatchEvent(world->active_scene, ENB_SCENE_MSG_ENTER, 0);
    return world->active_scene;
}

void *EnbWorld_TransitionToEntry(
    void *world_raw,
    const char *scene_name,
    s32 entry_idx) {
    EnbWorldCore *world = world_raw;
    EnbGhostSceneState *active;
    EnbSceneNavData *nav = NULL;
    EnbSceneSpawnEntry *entry = NULL;
    char name_buf[16];

    enb_world_copy_scene_name(name_buf, scene_name);
    EnbWorld_DeactivateCurrentScene(world_raw);
    active = EnbWorld_LoadScene(world_raw, name_buf);
    world->active_scene = active;
    {
        u32 clear_rgba = active->fog_wrap_4bf0.clear_rgba;
        EnbDrawCore_SetClearColorOrFog(gEnbDraw_ActiveCorePtr, &clear_rgba);
    }

    EnbGhostLayout_ApplySpawnIndex(active, &world->voice_sub, entry_idx);
    enb_world_sync_spawn_pose(world);
    EnbGhostScene_DispatchEvent(world->active_scene, ENB_SCENE_MSG_ENTER, 0);

    active = world->active_scene;
    if (active->env_layer_a.env_groups.capacity > 0) {
        nav = active->env_layer_a.env_groups.data;
    }
    if ((nav != NULL) && ((u32)entry_idx < (u32)nav->entry_count)) {
        entry = &nav->entries[entry_idx];
    }

    if (entry != NULL) {
        const char *placeholder_name = kEnbStr_DUMMY;
        EnbSceneDoor *best_door = NULL;
        f32 best_dist_sq = EnbBits_U32ToF32(ENB_WORLD_DIST_FLT_MAX_BITS);
        s32 i;

        for (i = 0; i < active->door_count; i++) {
            EnbSceneDoor *door = &active->doors[i];
            f32 dx;
            f32 dz;
            f32 dist_sq;

            if (door->vtable->get_id(door) == 0) {
                continue;
            }
            if ((placeholder_name != NULL) && (strcmp(door->info->name, placeholder_name) == 0)) {
                continue;
            }
            dx = entry->pos.x - door->pos.x;
            dz = entry->pos.z - door->pos.z;
            dist_sq = (dx * dx) + (dz * dz);
            if (dist_sq < best_dist_sq) {
                best_dist_sq = dist_sq;
                best_door = door;
            }
        }

        if (best_door != NULL) {
            EnbGhostActor_OnSpawnOrUpdateFlag(best_door, ENB_SCENE_MSG_DOOR_NOTIFY, 0);
        } else if (gEnbWorld_WarnMissingNearestDoor != 0U) {
            s32 res = EnbDebug_AssertPrompt(
                kEnbStr_EN3_World_cpp,
                ENB_WORLD_SRC_LINE_DOOR,
                kEnbStr_NoNearestDoorWarn,
                active->env_layer_a.id_str,
                entry_idx,
                entry->name);
            gEnbWorld_WarnMissingNearestDoor = (u8)((res & 0xFF) == 1);
        }
    }

    return world->active_scene;
}

void *EnbWorld_GetInnerTarget5C(void *holder_raw) {
    EnbWorldSub18Holder *holder = holder_raw;

    return holder->inner_18->value_5c;
}

void EnbWorld_Reset(void *world_raw) {
    EnbWorldCore *world = world_raw;
    EnbGhostActiveMgr *sfx;
    void *scope_tag;
    s32 i;

    EnbWorldSceneRef_Cleanup(&world->scene_ref);
    EnbAudioReverbSub_Cleanup(&world->voice_sub);

    for (i = 0; i < world->scene_ptrs.count; i++) {
        EnbGhostSceneAccessView *scene = world->scene_ptrs.items[i];
        EnbWorldSceneMgr_Unregister(&world->scene_mgr, scene);
        if (scene != NULL) {
            scene->vtable->destroy(scene, 1);
        }
    }
    world->scene_ptrs.count = 0;

    if (world->sfx_mgr != NULL) {
        EnbGhostSceneAccessView *sfx_obj = world->sfx_mgr;
        sfx_obj->vtable->destroy(sfx_obj, 1);
    }

    EnbGhostStateList_Clear(&world->state_list);
    EnbWorldSoundChannel_Cleanup(&world->sound_core);
    EnbWorldSceneMgr_Cleanup(&world->scene_mgr);

    world->scene_ptrs.count = 0;
    world->sfx_mgr = NULL;
    world->active_scene = NULL;
    world->scene_list_22f4.count = 0;

    EnbMemTracker_TagPtr(&scope_tag, kEnbStr_WorldScope);
    sfx = EnbMemoryArena_OpNewArray(0x50, kEnbStr_SfxManager);
    if (sfx != NULL) {
        EnbSfxManager_SetActiveGlobal(sfx);
        sfx->vtable = kEnbGhostActiveMgr_Vtable;
        EnbArrayStorage_ResetZero(&sfx->sfx_array);
        EnbSfxActiveSlot_Construct(&sfx->sub_vtable_14);
        EnbSfxManager_InitHook(sfx);
    }
    world->sfx_mgr = sfx;

    EnbSfxManager_LoadBank(world->sfx_mgr);
    EnbGhostManager_Init(&world->state_list, world);
    EnbWorldSceneMgr_Init(&world->scene_mgr, 0x40);
    EnbWorldSoundCore_Init(&world->sound_core, 0x40);
    EnbWorldVoiceSub_Init(&world->voice_sub);
    {
        void *list_raw = &world->scene_list_22f4;
        EnbPtrArray_Push(list_raw, &world->state_list);
    }
    EnbMemTracker_DetachScope(&scope_tag, -1);
}

void *EnbWorld_Construct(void *world_raw, void *app_raw) {
    EnbWorldCore *world = world_raw;
    EnbWorldAppRef *app = app_raw;

    world->vtable = kEnbBaseSceneObject_AltVtable;
    world->vtable = kEnbBaseSceneObject_Vtable;
    gEnbWorld_ActiveInstance = world;
    world->sub_vtable_04 = kEnbWorldSub_BaseVtable;
    world->vtable = kEnbWorld_Vtable;
    world->sub_vtable_04 = kEnbReverbController_Vtable;

    EnbWorldVoiceSub_Construct(&world->voice_sub, app->voice_init);

    world->scene_ptrs.vtable = kEnbWorldTrackSubA_Vtable;
    world->scene_ptrs.items = world->scene_ptrs.inline_buf;
    world->scene_ptrs.count = 0;
    world->scene_ptrs.capacity = 4;
    world->scene_ptrs.vtable = kEnbWorldTrackSubB_Vtable;

    {
        void *state_void = &world->state_list;
        EnbBaseSceneObject_Init(state_void);
    }
    world->state_list.vtable = kEnbGhostStateEntry_BaseVtable;
    EnbGhostStateEntry_Construct(world->state_list.entry_10);
    EnbGhostStateSub_Construct(world->state_list.sub_48);
    EnbGhostManager_ResetHeader(&world->state_list);

    world->scene_mgr.array_00.data = NULL;
    world->scene_mgr.array_00.capacity = 0;
    world->scene_mgr.array_00.owned = 0U;
    world->scene_mgr.spawn_id = 0;
    sceVu0UnitMatrix(&world->scene_mgr.spawn_mat);
    EnbWorldSceneMgr_ConstructTail(&world->scene_mgr);

    EnbWorldAudioBankGroup_InitSlot(&world->sound_core.array_04);
    EnbWorldAudioSub38_Construct(&world->sound_core.sub_10);
    EnbWorldAudioBankGroup_Construct(&world->sound_core.slot_54);
    EnbWorldSoundCore_ConstructTail(&world->sound_core);

    world->doc_ptr = app_raw;

    world->scene_list_22f4.vtable = kEnbMapGridSet_Vtable;
    world->scene_list_22f4.storage_vtable = kEnbMapGridSlot_Vtable;
    world->scene_list_22f4.data = world->scene_list_22f4.inline_buf;
    world->scene_list_22f4.count = 0;
    world->scene_list_22f4.capacity = 0x20;
    world->scene_list_22f4.storage_vtable = kEnbMapGridLayer_Vtable;

    world->scene_ref.vtable = kEnbWorldSceneSlotC_Vtable;
    world->scene_ref.slot_08.vtable = kEnbWorldSceneSlotA_Vtable;
    world->scene_ref.slot_08.data = world->scene_ref.slot_08.inline_buf;
    world->scene_ref.slot_08.count = 0;
    world->scene_ref.slot_08.capacity = 0x10;
    world->scene_ref.slot_08.vtable = kEnbWorldSceneSlotB_Vtable;
    world->scene_ref.active_flag = 0U;
    world->scene_ref.vtable = kEnbWorldSceneSlotD_Vtable;
    EnbWorldSceneRef_Init(&world->scene_ref);

    world->scene_ptrs.count = 0;
    world->sfx_mgr = NULL;
    world->active_scene = NULL;
    world->scene_list_22f4.count = 0;
    return world;
}

void *EnbGhostScene_FindNearestSpawnPoint(
    void *scene_raw,
    const EnbVec3f *pos,
    f32 max_dist) {
    EnbGhostSceneState *scene = scene_raw;
    EnbSceneNavData *nav;
    EnbSceneSpawnPoint *best = NULL;
    f32 best_dist;
    s32 i;

    if (scene->env_layer_a.env_groups.capacity <= 0) {
        return NULL;
    }
    nav = scene->env_layer_a.env_groups.data;
    if (nav == NULL) {
        return NULL;
    }

    best_dist = EnbBits_U32ToF32(ENB_WORLD_DIST_FLT_MAX_BITS);
    for (i = 0; i < nav->point_count; i++) {
        f32 dist = enb_world_vec3_distance(pos, &nav->points[i].pos);
        if (dist < best_dist) {
            best_dist = dist;
            best = &nav->points[i];
        }
    }
    if (best_dist <= max_dist) {
        return best;
    }
    return NULL;
}

void *EnbGhostScene_FindNearestSpawnEntry(
    void *scene_raw,
    const EnbVec3f *pos,
    f32 max_dist) {
    EnbGhostSceneState *scene = scene_raw;
    EnbSceneNavData *nav;
    EnbSceneSpawnEntry *best = NULL;
    f32 best_dist;
    s32 i;

    if (scene->env_layer_a.env_groups.capacity <= 0) {
        return NULL;
    }
    nav = scene->env_layer_a.env_groups.data;
    if (nav == NULL) {
        return NULL;
    }

    best_dist = EnbBits_U32ToF32(ENB_WORLD_DIST_FLT_MAX_BITS);
    for (i = 0; i < nav->entry_count; i++) {
        f32 dist = enb_world_vec3_distance(pos, &nav->entries[i].pos);
        if (dist < best_dist) {
            best_dist = dist;
            best = &nav->entries[i];
        }
    }
    if (best_dist <= max_dist) {
        return best;
    }
    return NULL;
}
