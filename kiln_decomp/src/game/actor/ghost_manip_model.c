#include "actor/ghost_manip_model.h"
#include "actor/ghost_scr_cmd_eval.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include <math.h>

extern void *EnbGhostLookHost_Construct(void *host_raw, void *actor_raw);
extern void EnbGhostActionHostCtrl_RequestWalk(void *ctrl_raw, s32 clip_id, const void *pos_raw);
extern void EnbGhostActionHostCtrl_RequestWait(void *ctrl_raw, s32 clip_id);
extern void EnbGhostActionHostCtrl_ResetAimDriver(void *ctrl_raw);
extern void *EnbGhostActionHostCtrl_Construct(void *ctrl_raw, void *actor_raw, void *matrix_node_raw);

static void EnbGhostManip_CopyPtmfEntry(u8 *dst, const u32 *src_words) {
    u32 *dst_words = (u32 *)dst;
    dst_words[0] = src_words[0];
    dst_words[1] = src_words[1];
    dst_words[2] = src_words[2];
}

/* 0x00234160 */
void EnbGhostManipModel_Construct(void *manip_mem, void *actor_raw) {
    EnbGhostManipModelWork *model = (EnbGhostManipModelWork *)manip_mem;
    void *scr_cmd_buf;
    void *act_buf;
    void *sync_buf;
    EnbGhostManipOwnerActor *owner_actor;
    const EnbGhostStayEntranceView *entrance;
    char path_buf[0x100];
    const char *formatted_path;

    (void)actor_raw;

    scr_cmd_buf = EnbMemoryArena_OpNewArray(0x30U, kEnbStr_GhostScrCmdList);
    if (scr_cmd_buf != NULL) {
        EnbGhostScrCmdTask_Init(scr_cmd_buf, model);
    }
    model->scr_cmd_task_150 = scr_cmd_buf;

    act_buf = EnbMemoryArena_OpNewArray(0x260U, kEnbStr_GhostActManager);
    if (act_buf != NULL) {
        act_buf = EnbGhostActionHostCtrl_Construct(act_buf, model, model->actor_ec->act_node_100);
    }
    model->act_ctrl_144 = act_buf;
    EnbGhostActionHostCtrl_ResetAimDriver(model->act_ctrl_144);

    sync_buf = EnbMemoryArena_OpNewArray(0x1A0U, kEnbStr_GhostStrategyMng);
    if (sync_buf != NULL) {
        sync_buf = EnbGhostLookHost_Construct(sync_buf, model->act_ctrl_144);
    }
    model->sync_ctrl_148 = (EnbGhostManipSyncView *)sync_buf;
    EnbGhostU32Buf_Append(model->sync_ctrl_148->u32_buf_04, model);

    owner_actor = model->actor_ec;
    entrance = (const EnbGhostStayEntranceView *)EnbStayData_FindEntrance(
        (EnbStayAssetStoreView *)gEnbDraw_DebugListStorage,
        owner_actor->vtable->get_entrance_id(owner_actor));
    if (entrance != NULL) {
        formatted_path = EnbPathStatic_Format(path_buf, 7, kEnbStr_s_scb_2, entrance->name_08);
        EnbSceneObj_LoadFilterTag(model, (void *)formatted_path, model->scr_cmd_task_150);
    }
}

/* 0x00234280 */
void EnbGhostManipModel_SetupCollider(void *model_obj) {
    EnbGhostManipModelWork *model = (EnbGhostManipModelWork *)model_obj;

    EnbBaseSceneObject_Init(model);
    model->vtable = kEnbGhostSceneObjBase_Vtable;
    model->actor_04 = model_obj;
    EnbGhostFilterObj_Construct(model->filter_obj_08);
    EnbSceneLinkCursor_Init(model->link_cursor_d8);

    model->sub_vtable_e8 = gEnbData_Table_400;
    model->vtable = kEnbGhostSceneObj_Vtable;
    model->sub_vtable_e8 = kEnbGhostSceneObjTail_Vtable;
    model->actor_ec = (EnbGhostManipOwnerActor *)model_obj;

    model->ctrl_vtable_f0 = kEnbGhostSceneSubA_Vtable;
    model->sub_vtable_f4 = kEnbMapGridSlot_Vtable;
    model->sub_buf_ptr_f8 = model->sub_inline_buf_104;
    model->sub_count_fc = 0U;
    model->sub_cap_100 = 0x10U;
    model->sub_vtable_f4 = kEnbGhostSceneSubB_Vtable;

    model->type_id_14c = EnbTypeId_GetDefault();
    model->act_ctrl_144 = NULL;
    model->sync_ctrl_148 = NULL;
    model->scr_cmd_task_150 = NULL;
}

/* 0x00234350 */
void *EnbGhostManipSlot_GetName(void) {
    return (void *)(uptr)kEnbStr_Text_36;
}

/* 0x00234360 */
void EnbGhostManipSlot_Noop00(void) {
}

/* 0x00234370 */
void EnbGhostManipSlot_Noop01(void) {
}

/* 0x00234380 */
void EnbGhostManipSlot_StepLookAt(void *slot_raw, void *target_raw) {
    EnbGhostManipSlotWork *slot = (EnbGhostManipSlotWork *)slot_raw;
    EnbGhostManipSlotTarget *target = (EnbGhostManipSlotTarget *)target_raw;
    f32 scale = 0.0f;
    u32 reset_flag = 0U;

    if (target->vtable->eval_scale(target, &scale, &slot->dir_10) != 0) {
        slot->active_30 = 1U;
        slot->scaled_vec_20.x *= scale;
        slot->scaled_vec_20.y *= scale;
        slot->scaled_vec_20.z *= scale;
        slot->reset_state = reset_flag;
    }
}

/* 0x00234410 */
void EnbGhostManipSlot_Noop03(void) {
}

/* 0x00234420 */
void EnbGhostManipSlot_Noop04(void) {
}

/* 0x00234430 */
void EnbGhostManipSlot_Noop05(void) {
}

/* 0x00234440 */
void *EnbGhostGoalFollow_InitBase(void *follow_raw) {
    EnbGhostGoalFollowTask *task = (EnbGhostGoalFollowTask *)follow_raw;

    if (task != NULL) {
        task->vtable = gEnbData_Table_518;
        task->vtable = gEnbData_Table_524;
        task->vtable = kEnbBaseSceneObject_Vtable;
        task->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return task;
}

/* 0x00234490 */
void *EnbGhostGoalFollow_GetTypeDesc(void) {
    return (void *)(uptr)kEnbRoData_Table_2560;
}

/* 0x002344A0 */
void EnbGhostGoalFollow_NoopA(void) {
}

/* 0x002344B0 */
void EnbGhostGoalFollow_NoopB(void) {
}

/* 0x002344C0 */
void EnbGhostGoalFollow_StepUpdate(void *follow_raw) {
    EnbGhostGoalFollowTask *task = (EnbGhostGoalFollowTask *)follow_raw;
    EnbGhostGoalEntity *entity;
    EnbMat44 target_mtx;
    f32 dist = 0.0f;

    entity = (EnbGhostGoalEntity *)EnbWorld_FindEntityById(gEnbWorld_ActiveInstance, task->target_id_58);
    if (entity != NULL) {
        EnbGhostGoalEntitySub *ctrl = entity->vtable->get_ctrl(entity);
        if (ctrl != NULL) {
            const void *src_mtx = ctrl->vtable->get_matrix(ctrl);
            const EnbGhostGoalBodyView *body = task->owner_04->sync_28->body_110;
            f32 dx;
            f32 dy;
            f32 dz;

            sceVu0CopyMatrix(&target_mtx, (void *)src_mtx);
            dx = target_mtx.m[3][0] - body->pos_70.x;
            dy = target_mtx.m[3][1] - body->pos_70.y;
            dz = target_mtx.m[3][2] - body->pos_70.z;
            dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        }
    }

    if (dist > task->outer_dist_70) {
        EnbGhostActionHostCtrl_RequestWalk(task->owner_04->sync_28, task->run_anim_6c, target_mtx.m[3]);
    } else if (dist > task->inner_dist_68) {
        EnbGhostActionHostCtrl_RequestWalk(task->owner_04->sync_28, task->walk_anim_64, target_mtx.m[3]);
    } else {
        EnbGhostActionHostCtrl_RequestWait(task->owner_04->sync_28, task->idle_anim_5c);
    }
}

/* 0x00234610 */
void EnbGhostGoalFollow_DispatchStep(void *follow_raw, f32 dt) {
    EnbGhostGoalFollowTask *task = (EnbGhostGoalFollowTask *)follow_raw;
    u8 prev_state;
    s32 prev_sub_state;
    u8 *ptmf_entry;

    if (gEnbBss_Buffer_639 == 0U) {
        EnbGhostManip_CopyPtmfEntry(gEnbBss_Buffer_636, kEnbRoData_Table_1061);
        EnbGhostManip_CopyPtmfEntry(gEnbBss_Buffer_637, kEnbRoData_Table_1062);
        EnbGhostManip_CopyPtmfEntry(gEnbBss_Buffer_638, kEnbRoData_Table_1063);
        gEnbBss_Buffer_639 = 1U;
    }

    prev_state = task->state_0c;
    prev_sub_state = task->sub_state_10;
    if (prev_state == 0U) {
        ptmf_entry = gEnbBss_Buffer_636;
    } else if (prev_state == 1U) {
        ptmf_entry = gEnbBss_Buffer_637;
    } else {
        ptmf_entry = gEnbBss_Buffer_638;
    }

    (void)CRT____ptmf_scall(task, dt, ptmf_entry);

    if (task->sub_state_10 == prev_sub_state && task->state_0c == prev_state) {
        task->timer_14 += dt;
    }
}

/* 0x00234730 */
void EnbGhostGoalFollow_BindTask(void *follow_raw, void *owner_raw, const void *desc_raw) {
    EnbGhostGoalFollowTask *task = (EnbGhostGoalFollowTask *)follow_raw;
    const EnbGhostGoalFollowDesc *desc = (const EnbGhostGoalFollowDesc *)desc_raw;

    task->owner_04 = (EnbGhostGoalOwnerView *)owner_raw;
    task->state_0c = 0U;
    task->sub_state_10 = 0;
    task->timer_14 = 0.0f;
    task->target_id_58 = desc->target_id_48;
    task->idle_anim_5c = desc->idle_anim_4c;
    task->threshold_60 = desc->threshold_50;
    task->walk_anim_64 = desc->walk_anim_54;
    task->inner_dist_68 = desc->inner_dist_58;
    task->run_anim_6c = desc->run_anim_5c;
    task->outer_dist_70 = desc->outer_dist_60;
}

/* 0x00234780 */
void EnbGhostGoalFollow_StepNoop(void) {
}
