#include "field/ghost_actor.h"

#include "field/ghost_manager.h"
#include "game_protos.h"
#include "globals.h"
#include "math/clamp_float.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_ghost_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGhost_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_ghost_free_arena_slot0(void *ptr) {
    enb_ghost_ensure_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_ghost_reset_type_id(void **type_id_slot) {
    if (EnbTypeId_IsDefaultSentinel(*type_id_slot) == 0) {
        EnbTypeId_Release(*type_id_slot);
        *type_id_slot = EnbTypeId_GetDefault();
    }
}

static void enb_ghost_actor_teardown_base(EnbGhostActor *actor) {
    actor->vtable = kEnbGhostModelNodeBase_Vtable;
    actor->sub_vtable = kEnbGhostModelNodeSub_Vtable;
    EnbRefCountedTarget_Release(&actor->ref_target_14);
    enb_ghost_reset_type_id(&actor->type_id_0c);
    actor->sub_vtable = kEnbDrawBase_Vtable;
    actor->vtable = kEnbBaseSceneObject_Vtable;
    actor->vtable = kEnbBaseSceneObject_AltVtable;
}

static void enb_ghost_sub1a8_teardown(EnbGhostSub1A8 *sub) {
    sub->vtable = kEnbGhostSoundSubB_Vtable;
    sub->mgr_link = NULL;
    sub->sub_vtable = kEnbGhostSoundSubA_Vtable;
    sub->sub_vtable = kEnbMapGridSlot_Vtable;
}

static void enb_ghost_render_hook_teardown(EnbGhostRenderHook *hook) {
    hook->vtable = kEnbGhostRenderHook_Vtable;
    hook->sub_vtable = kEnbGhostRenderHookEx_Vtable;
    hook->vtable = kEnbGhostRenderHookBase_Vtable;
    hook->sub_vtable = kEnbGhostRenderHookSub_Vtable;
    hook->sub_vtable = kEnbDrawBase_Vtable;
    hook->vtable = &kEnbMiBase_Vtable;
}

/* 0x00146550 */
void *EnbGhostScriptSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostActor *actor = self_raw;

    if (actor == NULL) {
        return NULL;
    }

    actor->vtable = &kEnbGhostActor_Vtable;
    actor->sub_vtable = &kEnbGhostActorSub_Vtable;

    if (actor->model_obj_1a4 != NULL) {
        const EnbGhostObjVtable *vt = actor->model_obj_1a4->vtable;
        vt->destroy(actor->model_obj_1a4, 1);
    }
    if (actor->vmd_ctrl_ec != NULL) {
        const EnbGhostObjVtable *vt = actor->vmd_ctrl_ec->vtable;
        vt->destroy(actor->vmd_ctrl_ec, 1);
    }
    actor->vmd_ctrl_ec = NULL;
    actor->model_obj_1a4 = NULL;
    actor->speed_scale_40 = 1.0f;

    enb_ghost_sub1a8_teardown(&actor->sub_1a8);
    enb_ghost_render_hook_teardown(&actor->render_hook_190);

    if (actor->sound_array_f0.owned != 0U) {
        CRT____destroy_new_array(actor->sound_array_f0.data, EnbGhostSoundRef_Destroy);
        actor->sound_array_f0.owned = 0U;
    }
    actor->sound_array_f0.data = NULL;
    actor->sound_array_f0.capacity = 0;

    if (actor->mi3_array_e0.owned != 0U) {
        CRT____destroy_new_array3(
            actor->mi3_array_e0.data, EnbMi3Obj_ConstructThunk, EnbMi3Obj_DeleteThunk, 0);
        actor->mi3_array_e0.owned = 0U;
    }
    actor->mi3_array_e0.data = NULL;
    actor->mi3_array_e0.capacity = 0;

    enb_ghost_actor_teardown_base(actor);

    if (delete_flag > 0) {
        enb_ghost_free_arena_slot0(actor);
    }
    return actor;
}

/* 0x00146810 */
void *EnbGhostSoundRef_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj == NULL) {
        return NULL;
    }

    obj->vtable_address = kEnbGhostSoundRef_Vtable;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(obj);
    }
    return obj;
}

/* 0x00146860 */
void *EnbGhostVmdModel_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostVmdModel *model = self_raw;

    if (model == NULL) {
        return NULL;
    }

    model->vtable = kEnbGhostVmdModel_Vtable;
    EnbGhostVmdModel_Cleanup(model);

    model->rig_sub_vtable = kEnbGhostVmdRigSubA_Vtable;
    model->rig_sub_vtable = kEnbGhostVmdRigSubB_Vtable;
    model->rig_sub_vtable = kEnbDrawBase_Vtable;

    EnbGhostVmdFilter_Destroy(model->filter_400, -1);

    model->vmd_track_sub_vtable = kEnbGhostVmdTrackSub_Vtable;
    model->vmd_track_sub_vtable = kEnbDrawBase_Vtable;

    model->vmd_slot_sub_vtable = kEnbGhostVmdSlotSub_Vtable;
    model->vmd_slot_sub_vtable = kEnbDrawBase_Vtable;

    model->vmd_temp_vtable = kEnbVmdTempObject_Vtable;
    EnbVmdMeshPktList_Destroy(model->vmd_pkt_list, -1);
    EnbPrintOwnedBufSub_Destroy(model->owned_buf, -1);
    EnbVmdMeshPktArray_Destroy(model->vmd_pkt_arr, -1);
    EnbMi3Obj_BaseDestroy(&model->vmd_temp_vtable, 0);

    EnbGhostPacketSub_Destroy(model->packet_sub, -1);

    model->sound_slot_vtable = kEnbGhostSoundSlot_Vtable;
    EnbGhostSoundSlot_Destroy(&model->sound_slot, -1);
    EnbGhostSoundSub_Destroy(&model->sound_sub, -1);
    EnbMi3Obj_BaseDestroy(&model->sound_slot_vtable, 0);

    model->vtable = kEnbDrawBase_Vtable;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(model);
    }
    return model;
}

/* 0x001469F0 */
void *EnbGhostSoundSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *storage = self_raw;

    if (storage == NULL) {
        return NULL;
    }

    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            EnbNewArrayHeader *hdr = storage->data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(storage);
    }
    return storage;
}

/* 0x00146A70 */
void *EnbGhostSoundSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbMi3Player *player = self_raw;
    const void *base_vt = &kEnbMiBase_Vtable;

    if (player == NULL) {
        return NULL;
    }

    player->vtable = &kEnbGhostSoundSlotBase_Vtable;
    EnbMi3Player_Release(player);
    player->vtable = base_vt;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(player);
    }
    return player;
}

/* 0x00146B30 */
void *EnbGhostSceneObj_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSceneObj *scene_obj = self_raw;

    if (scene_obj == NULL) {
        return NULL;
    }

    scene_obj->vtable = kEnbGhostSceneObj_Vtable;
    scene_obj->tail_vtable = kEnbGhostSceneObjTail_Vtable;
    EnbGhostSceneObj_Cleanup(scene_obj);

    enb_ghost_reset_type_id(&scene_obj->type_id_14c);

    scene_obj->scene_sub_a_vtable = kEnbGhostSceneSubA_Vtable;
    scene_obj->link_fc = NULL;
    scene_obj->scene_sub_b_vtable = kEnbGhostSceneSubB_Vtable;
    scene_obj->scene_sub_b_vtable = kEnbMapGridSlot_Vtable;

    scene_obj->vtable = kEnbGhostSceneObjBase_Vtable;
    EnbOwnedMemBuf_Destroy(&scene_obj->mem_buf, -1);
    EnbGhostFilterObj_Destroy(&scene_obj->filter_08, -1);
    EnbDocument_DestroyBase(scene_obj, 0);

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(scene_obj);
    }
    return scene_obj;
}

/* 0x00146C40 */
void *EnbGhostFilterObj_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostFilterObj *filter = self_raw;

    if (filter == NULL) {
        return NULL;
    }

    filter->vtable = kEnbGhostFilterObj_Vtable;
    EnbGhostFilterBase_Cleanup(filter);
    EnbGhostFilterSlot_Release(filter->sub_70);
    EnbGhostFilterSlot_Release(filter->sub_18);
    EnbGhostFilterSlot_Cleanup(filter->sub_10);

    filter->vtable = kEnbBaseSceneObject_Vtable;
    filter->vtable = kEnbBaseSceneObject_AltVtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(filter);
    }
    return filter;
}

/* 0x00146D00 */
const char *EnbGhostActor_GetNamePtr(void *actor_raw) {
    EnbGhostActor *actor = actor_raw;
    return actor->name_1c.text;
}

/* 0x00147280 */
void *EnbGhostSub1A8_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSub1A8 *sub = self_raw;

    if (sub == NULL) {
        return NULL;
    }

    enb_ghost_sub1a8_teardown(sub);
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(sub);
    }
    return sub;
}

/* 0x00147300 */
void *EnbGhostRenderHook_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRenderHook *hook = self_raw;

    if (hook == NULL) {
        return NULL;
    }

    enb_ghost_render_hook_teardown(hook);
    if (delete_flag > 0) {
        enb_ghost_free_arena_slot0(hook);
    }
    return hook;
}

/* 0x001473F0 */
void *EnbGhostTrackSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *storage = self_raw;

    if (storage == NULL) {
        return NULL;
    }

    if (storage->owned != 0U) {
        CRT____destroy_new_array(storage->data, EnbGhostSoundRef_Destroy);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(storage);
    }
    return storage;
}

/* 0x00147470 */
void *EnbWorldTrackSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostActor *actor = self_raw;

    if (actor == NULL) {
        return NULL;
    }

    enb_ghost_actor_teardown_base(actor);
    if (delete_flag > 0) {
        enb_ghost_free_arena_slot0(actor);
    }
    return actor;
}

/* 0x001475A0 */
void *EnbGhostSub1A8_Construct(void *sub_raw) {
    EnbGhostSub1A8 *sub = sub_raw;

    sub->vtable = kEnbGhostSoundSubB_Vtable;
    sub->sub_vtable = kEnbMapGridSlot_Vtable;
    sub->owner_cursor = sub->tail_14;
    sub->mgr_link = NULL;
    sub->state_10 = 4U;
    sub->sub_vtable = kEnbGhostSoundSubA_Vtable;
    return sub;
}

/* 0x001475F0 */
void *EnbGhostSub1AC_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj == NULL) {
        return NULL;
    }

    obj->vtable_address = kEnbGhostSoundSubA_Vtable;
    obj->vtable_address = kEnbMapGridSlot_Vtable;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(obj);
    }
    return obj;
}

/* 0x00147650 */
void *EnbGhostRenderHook_Construct(void *hook_raw) {
    EnbGhostRenderHook *hook = hook_raw;

    hook->vtable = &kEnbMiBase_Vtable;
    hook->sub_vtable = kEnbDrawBase_Vtable;
    hook->vtable = kEnbGhostRenderHookBase_Vtable;
    hook->sub_vtable = kEnbGhostRenderHookSub_Vtable;
    hook->vtable = kEnbGhostRenderHook_Vtable;
    hook->sub_vtable = kEnbGhostRenderHookEx_Vtable;
    EnbGhostRenderHook_Init(hook);
    return hook;
}

/* 0x001476C0 */
void *EnbGhostRenderHookBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRenderHook *hook = self_raw;

    if (hook == NULL) {
        return NULL;
    }

    hook->vtable = kEnbGhostRenderHookBase_Vtable;
    hook->sub_vtable = kEnbGhostRenderHookSub_Vtable;
    hook->sub_vtable = kEnbDrawBase_Vtable;
    hook->vtable = &kEnbMiBase_Vtable;

    if (delete_flag > 0) {
        enb_ghost_free_arena_slot0(hook);
    }
    return hook;
}

/* 0x00147790 */
void *EnbGhostSoundArray_ResetZero(void *storage_raw) {
    EnbArrayStorage *storage = storage_raw;
    storage->data = NULL;
    storage->capacity = 0;
    storage->owned = 0U;
    return storage;
}

/* 0x001477B0 */
void *EnbGhostMi3Array_ResetZero(void *storage_raw) {
    EnbArrayStorage *storage = storage_raw;
    storage->data = NULL;
    storage->capacity = 0;
    storage->owned = 0U;
    return storage;
}

/* 0x001477D0 */
void *EnbGhostSub_IdentityPtr(void *sub) {
    return sub;
}

/* 0x001477E0 */
void *EnbGhostActor_ConstructBase(void *actor_raw) {
    EnbGhostActor *actor = actor_raw;

    actor->vtable = kEnbBaseSceneObject_AltVtable;
    actor->vtable = kEnbBaseSceneObject_Vtable;
    actor->sub_vtable = kEnbDrawBase_Vtable;
    actor->vtable = kEnbGhostModelNodeBase_Vtable;
    actor->sub_vtable = kEnbGhostModelNodeSub_Vtable;
    actor->type_id_0c = EnbTypeId_GetDefault();
    EnbRefCountedTarget_Init(&actor->ref_target_14);
    EnbGhostActorSub_Init(actor);
    return actor;
}

/* 0x00147F30 */
s32 EnbGhostActor_GetField18(const void *actor_raw) {
    const EnbGhostActor *actor = actor_raw;
    return actor->ghost_id_18;
}

/* 0x001484E0 */
void EnbGhost_Noop(void) {
}

/* 0x00148B80 */
void EnbGhostActor_InitRuntimeState(void *actor_raw) {
    EnbGhostActor *actor = actor_raw;
    actor->vmd_ctrl_ec = NULL;
    actor->model_obj_1a4 = NULL;
    actor->speed_scale_40 = 1.0f;
}

/* 0x00148BA0 */
s32 EnbGhostActor_SetSpeedPercent(void *actor_raw, s32 percent) {
    EnbGhostActor *actor = actor_raw;
    f32 raw_scale = (f32)percent * 0.01f;
    const f32 *clamped = EnbMath_ClampF32Ptr(&kEnbGhost_SpeedMinF32, &raw_scale, &kEnbGhost_SpeedMaxF32);

    actor->speed_scale_40 = *clamped;
    return 1;
}

/* 0x00148C10 */
s32 EnbGhostActor_SetEventArea(void *actor_raw, u32 area_id) {
    EnbGhostActor *actor = actor_raw;

    if (area_id < ENB_GHOST_EVENT_AREA_COUNT) {
        actor->event_a_44 = &actor->route_tbl_3c->entries_a[area_id];
        actor->event_b_48 = &actor->route_tbl_3c->entries_b[area_id];
    } else if (gEnbGhost_WarnEventArea != 0U) {
        s32 choice = EnbDebug_AssertPrompt(
            kEnbStr_EN3_Enemy_cpp, ENB_GHOST_WARN_EVENT_AREA_LINE, kEnbStr_Ghost_SetEventArea_ID_d_);
        gEnbGhost_WarnEventArea = ((choice & 0xFF) == 1) ? 1U : 0U;
    }
    return 1;
}

/* 0x00148CB0 */
s32 EnbGhostActor_TriggerModelAction(void *actor_raw) {
    EnbGhostActor *actor = actor_raw;
    EnbGhostModelObj_TriggerAction(actor->model_obj_1a4);
    return 1;
}

/* 0x00148CD0 */
s32 EnbGhostActor_LookCamera(void *actor_raw, u32 cam_id) {
    EnbGhostActor *actor = actor_raw;
    EnbGhostLayout *layout = actor->scene_10;
    const u8 *region_bytes;
    EnbMat44 cam_target;

    if (layout == NULL) {
        return 0;
    }

    if (cam_id >= (u32)layout->array_4ca0.capacity) {
        if (gEnbGhost_WarnLookCam != 0U) {
            const EnbGhostActorSubVtable *sub_vt = actor->sub_vtable;
            const char *name = sub_vt->get_name(actor);
            s32 choice = EnbDebug_AssertPrompt(
                kEnbStr_EN3_Enemy_cpp, ENB_GHOST_WARN_LOOK_CAM_LINE, kEnbGhost_WarnLookCamMsg, name, cam_id);
            gEnbGhost_WarnLookCam = ((choice & 0xFF) == 1) ? 1U : 0U;
        }
        return 0;
    }

    region_bytes = layout->array_4ca0.data;
    EnbGhostCamRegion_ExtractTarget(&cam_target, &region_bytes[cam_id * ENB_GHOST_CAM_REGION_STRIDE]);
    EnbGhostModelObj_SetLookTarget(actor->model_obj_1a4, &cam_target);
    return 1;
}

/* 0x00148DC0 */
s32 EnbGhostActor_HandleEventCode(void *actor_raw, s32 code) {
    EnbGhostActor *actor = actor_raw;

    if (code == ENB_GHOST_EVENT_CODE_SPECIAL) {
        EnbGhostModelObj_OnEvent99(actor->model_obj_1a4);
    }
    return 1;
}

/* 0x00148DF0 */
void EnbGhostActor_TriggerVmdMode9(void *actor_raw) {
    EnbGhostActor *actor = actor_raw;

    if (actor->vmd_ctrl_ec != NULL) {
        EnbVmdCtrl_TriggerAction(actor->vmd_ctrl_ec, ENB_GHOST_VMD_ACTION_MODE9);
    }
}

/* 0x00148E20 */
void EnbGhostActor_TriggerVmdMode3(void *actor_raw) {
    EnbGhostActor *actor = actor_raw;

    if (actor->vmd_ctrl_ec != NULL) {
        EnbVmdCtrl_TriggerAction(actor->vmd_ctrl_ec, ENB_GHOST_VMD_ACTION_MODE3);
    }
}

/* 0x00148E50 */
s32 EnbGhostActor_DispatchSlot10(void *actor_raw, s32 p1, s32 p2, s32 p3, s32 p4) {
    EnbGhostActor *actor = actor_raw;

    if (actor->model_obj_1a4 != NULL) {
        const EnbGhostObjVtable *vt = actor->model_obj_1a4->vtable;
        if (vt->dispatch_slot10(actor->model_obj_1a4, p1, p2, p3, p4) != 0) {
            return 1;
        }
    }
    return Crt_PureVirtualCallTrap(actor, p1, p2, p3, p4);
}

/* 0x00148EE0 */
s32 EnbGhostActor_SetVmdAlphaMode(void *actor_raw, u8 mode) {
    EnbGhostActor *actor = actor_raw;

    if (actor->vmd_ctrl_ec != NULL) {
        EnbVmdCtrl_SetAlphaBlendMode(actor->vmd_ctrl_ec, mode, 2.0f);
    }
    return 1;
}

/* 0x00148F10 */
void EnbGhostActor_DrawDebugOverlay(void *actor_raw, s32 x, s32 y) {
    EnbGhostActor *actor = actor_raw;
    const EnbGhostActorSubVtable *sub_vt = actor->sub_vtable;
    EnbWorld *world = gEnbWorld_ActiveInstance;
    void *doc_core = world->doc_cache->body;
    EnbSceneInstance *scene = actor->scene_10;
    const char *scene_name = (scene != NULL) ? scene->id_str : kEnbStr_Text_14;
    EnbGhostDebugWriter writer;
    s32 flag_pair[2];
    s32 actor_id;
    const char *name;

    EnbDebugTextWriter_Construct(&writer);

    actor_id = sub_vt->get_id(actor);
    EnbDocCore_GetFlagPair(flag_pair, doc_core, (u32)actor_id);

    name = sub_vt->get_name(actor);
    EnbDebugTextWriter_DrawFormatted(&writer, kEnbStr_s_2, (f32)x, (f32)y, name);
    EnbDebugTextWriter_DrawFormatted(
        &writer, kEnbStr_Map_5d_Route_d, (f32)x, (f32)(y + ENB_GHOST_LINE_STEP_Y), flag_pair[0], flag_pair[1]);
    EnbDebugTextWriter_DrawFormatted(
        &writer, kEnbStr_Scene_s, (f32)x, (f32)(y + (ENB_GHOST_LINE_STEP_Y * 2)), scene_name);
    EnbDebugTextWriter_DrawFormatted(
        &writer, kEnbStr_f_f_f, (f32)x, (f32)(y + (ENB_GHOST_LINE_STEP_Y * 3)),
        (f64)actor->pos_170.x, (f64)actor->pos_170.y, (f64)actor->pos_170.z);

    EnbDebugTextWriter_Destroy(&writer, -1);
}
