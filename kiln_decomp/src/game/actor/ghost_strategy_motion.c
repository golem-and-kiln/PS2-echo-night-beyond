#include "actor/ghost_strategy_motion.h"
#include "actor/ghost_strategy_states.h"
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

extern s32 EnbSolarPanelGhostSync_UpdateTarget(void *sync_raw, void *out_state_raw);
extern void EnbSolarPanelMi2_TriggerAnim04(void *obj_raw, const void *track_raw);
extern void EnbSolarPanelMi2_TriggerAnim00(void *obj_raw);
extern void *EnbGhostActionHostCtrl_GetSceneRef(const void *ctrl_raw);
extern s32 EnbGhostActionHostCtrl_IsClipFinished(const void *ctrl_raw, s32 clip_id);
extern void EnbGhostActionHostCtrl_ForcePlayClip(void *ctrl_raw, s32 clip_id, s32 notify_slot);
extern void EnbGhostActionHostCtrl_RequestAttack(void *ctrl_raw, s32 clip_id, const void *pos_raw);
extern void EnbGhostActionHostCtrl_RequestFly(void *ctrl_raw, s32 down_clip_id, s32 up_clip_id, const void *pos_raw);
extern void EnbGhostActionHostCtrl_RequestAnimMove(void *ctrl_raw, s32 clip_id);
extern void EnbGhostActionHostCtrl_RequestWalk(void *ctrl_raw, s32 clip_id, const void *pos_raw);
extern void EnbGhostActionHostCtrl_SetVmdFade(void *ctrl_raw, s32 enable_flag, f32 duration);
extern void EnbGhostActionHostCtrl_RequestWait(void *ctrl_raw, s32 clip_id);
extern void EnbGhostActionHostCtrl_SetRootMatrix(void *ctrl_raw, const EnbMat44 *mtx);
extern void EnbGhostAimDriver_SetLookTarget(void *driver_raw, const void *pos_raw);

static void EnbGhostStrategy_CopyPtmf(u8 *dst, const u32 *src_words) {
    u32 *dst_words = (u32 *)dst;
    dst_words[0] = src_words[0];
    dst_words[1] = src_words[1];
    dst_words[2] = src_words[2];
}

static f32 EnbGhostStrategy_WrapAngle(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    s32 turns = (s32)(angle / two_pi);
    f32 wrapped = angle - (two_pi * (f32)turns);

    if (wrapped > pi) {
        wrapped -= two_pi;
    } else if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

/* 0x00234790 */
void EnbGhostStrategy_BuildCamTargetMatPair(void *out_pair_raw, void *task_raw) {
    EnbGhostStrategyMatNode *out_pair = (EnbGhostStrategyMatNode *)out_pair_raw;
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    void *cam_slot = EnbGhostStrategy_FindClosestCamSlot(task);
    EnbGhostStrategyBodyView *body;
    EnbMat44 cam_mtx;
    EnbMat44 env_cam_mtx;
    EnbVec3f target_pos;
    EnbVec3f rot_vec;
    EnbGhostStrategyMatNode built_pair;
    const EnbGhostStrategyEnvRoot *env_root;
    const EnbGhostStrategyEnvSubView *cam_cfg;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_xz;
    f32 len;
    f32 angle;
    f32 wrapped_y;
    f32 slot_x;
    f32 slot_z;
    f32 step;
    f32 *rot_x_ptr;
    f32 *rot_y_ptr;
    f32 *rot_z_ptr;
    f32 tmp_y;
    f32 tmp_x;
    f32 tmp_z;

    if (cam_slot == NULL) {
        EnbGhostStrategyBodyView *fallback_body = task->owner_04->sync_28->body_110;
        const EnbGhostStrategyMatNode *src_node = (const EnbGhostStrategyMatNode *)fallback_body;
        sceVu0CopyMatrix(&out_pair->world_mat, (void *)&src_node->world_mat);
        sceVu0CopyMatrix(&out_pair->local_mat, (void *)&src_node->local_mat);
        out_pair->parent_80 = src_node->parent_80;
        return;
    }

    body = task->owner_04->sync_28->body_110;
    EnbGhostCamRegion_ExtractTarget(&cam_mtx, cam_slot);
    dx = cam_mtx.m[3][0] - body->pos_70.x;
    dy = 0.0f;
    dz = cam_mtx.m[3][2] - body->pos_70.z;
    dist_xz = sqrtf((dx * dx) + (dz * dz));
    len = sqrtf((dx * dx) + (dz * dz));
    if (len > 0.0f) {
        dx /= len;
        dy /= len;
        dz /= len;
    }

    angle = Crt_InternalHelper_763(dx, dz);
    wrapped_y = EnbGhostStrategy_WrapAngle(angle);

    target_pos.x = body->pos_70.x;
    target_pos.y = body->pos_70.y;
    target_pos.z = body->pos_70.z;

    env_root = (const EnbGhostStrategyEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    cam_cfg = env_root->env_view->cam_cfg_74;
    EnbGhostCamRegion_ExtractTarget(&env_cam_mtx, cam_cfg);

    target_pos.y = env_cam_mtx.m[3][1] + cam_cfg->y_offset_3c;
    step = dist_xz - cam_cfg->cam_dist_40;
    target_pos.x += dx * step;
    target_pos.y += dy * step;
    target_pos.z += dz * step;

    slot_x = 0.0f;
    slot_z = 0.0f;
    rot_x_ptr = (f32 *)EnbPlayerFloatSlot_Set(&tmp_x, slot_x);
    rot_y_ptr = EnbFloat_AssignPtr(&tmp_y, &wrapped_y);
    rot_z_ptr = (f32 *)EnbPlayerFloatSlot_Set(&tmp_z, slot_z);
    EnbVec3_SetFromPtrs(&rot_vec, rot_x_ptr, rot_y_ptr, rot_z_ptr);
    EnbGhostActor_BuildTransformMatPair((EnbGhostRenderMatrixPair *)&built_pair, &target_pos, &rot_vec);

    sceVu0CopyMatrix(&out_pair->world_mat, &built_pair.world_mat);
    sceVu0CopyMatrix(&out_pair->local_mat, &built_pair.local_mat);
    out_pair->parent_80 = built_pair.parent_80;
}

/* 0x00234AB0 */
void *EnbGhostStrategy_FindClosestCamSlot(void *task_raw) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    const EnbGhostStrategyCamListView *cam_list =
        (const EnbGhostStrategyCamListView *)EnbGhostActionHostCtrl_GetSceneRef(task->owner_04->sync_28);
    void *best_slot = NULL;
    f32 best_dist_sq = 3.4028234663852886e+38f;
    s32 i;

    if (cam_list == NULL) {
        return NULL;
    }

    for (i = 0; i < cam_list->count_4ca4; i++) {
        EnbGhostStrategyCamSlotEntry *slots = (EnbGhostStrategyCamSlotEntry *)cam_list->items_4ca0;
        void *candidate = &slots[i];
        EnbMat44 cam_mtx;
        const EnbGhostStrategyBodyView *body;
        f32 dx;
        f32 dz;
        f32 dist_sq;

        EnbGhostCamRegion_ExtractTarget(&cam_mtx, candidate);
        body = task->owner_04->sync_28->body_110;
        dx = cam_mtx.m[3][0] - body->pos_70.x;
        dz = cam_mtx.m[3][2] - body->pos_70.z;
        dist_sq = (dx * dx) + (dz * dz);
        if (dist_sq < best_dist_sq) {
            best_dist_sq = dist_sq;
            best_slot = candidate;
        }
    }

    return best_slot;
}

/* 0x00234BC0 */
void EnbGhostStrategy_ResetClipState(void *task_raw) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    EnbSolarPanelMi2_TriggerAnim00(task->owner_04);
}

/* 0x00234BD0 */
void EnbGhostStrategy_StepMoveAndReveal(void *task_raw) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    EnbGhostStrategySyncView *sync;

    if (task->step_phase_c8 == 0) {
        EnbGhostActionHostCtrl_SetVmdFade(task->owner_04->sync_28, 0, 0.5f);
        task->step_phase_c8 += 1;
    } else if (task->step_phase_c8 != 1) {
        return;
    }

    sync = task->owner_04->sync_28;
    EnbGhostActionHostCtrl_RequestFly(sync, task->anim_a_20, task->anim_c_28, &task->target_pos_10);
    if (task->step_timer_cc > 1.0f) {
        const EnbGhostStrategyMatNode *body_node = (const EnbGhostStrategyMatNode *)task->owner_04->sync_28->body_110;
        EnbGhostStrategyMatNode work_node;

        sceVu0CopyMatrix(&work_node.world_mat, (void *)&body_node->world_mat);
        sceVu0CopyMatrix(&work_node.local_mat, (void *)&body_node->local_mat);
        work_node.parent_80 = body_node->parent_80;

        EnbGhostStep_SetMatTranslation(&work_node.world_mat, &task->target_pos_10);
        EnbGhostStep_SyncNodeWorld((EnbGhostMatrixNode *)&work_node);
        EnbGhostActionHostCtrl_SetRootMatrix(task->owner_04->sync_28, &work_node.world_mat);
        EnbGhostActionHostCtrl_SetVmdFade(task->owner_04->sync_28, 1, 0.5f);

        task->step_state_c0 = 4;
        task->step_timer_c4 = 0.0f;
        task->step_phase_c8 = 0;
        task->step_timer_cc = 0.0f;
    }
}

/* 0x00234D00 */
void EnbGhostStrategy_StepWaitOrAlert(void *task_raw, f32 dt) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    void *cam_slot = EnbGhostStrategy_FindClosestCamSlot(task);
    s32 phase;

    if (cam_slot != NULL) {
        const EnbAnimCtrl *anim_ctrl = (const EnbAnimCtrl *)task->owner_04->sync_28->anim_ctrl_08;
        const EnbVec3f *attached = (const EnbVec3f *)EnbAnimCtrl_FindAttachedTarget(anim_ctrl, 1);

        if (attached != NULL) {
            EnbVec4f pos;
            f32 msg_pos[4];

            pos.x = attached->x;
            pos.y = attached->y - 0.3f;
            pos.z = attached->z;
            msg_pos[0] = pos.x;
            msg_pos[1] = pos.y;
            msg_pos[2] = pos.z;
            msg_pos[3] = dt;
            EnbGhostActor_OnSpawnOrUpdateFlag(cam_slot, 0x533, (s32)(sptr)msg_pos);
        }
    }

    phase = task->step_phase_c8;
    if (phase == 0) {
        EnbGhostActionHostCtrl_ForcePlayClip(task->owner_04->sync_28, 0x1F, -1);
        EnbGhostActionHostCtrl_RequestAnimMove(task->owner_04->sync_28, 0x1F);
        task->step_phase_c8 += 1;
    } else if (phase == 1) {
        if (EnbGhostActionHostCtrl_IsClipFinished(task->owner_04->sync_28, 0x1F) == 0) {
            EnbGhostActionHostCtrl_ForcePlayClip(task->owner_04->sync_28, task->anim_b_24, -1);
            EnbGhostActionHostCtrl_RequestAnimMove(task->owner_04->sync_28, task->anim_b_24);
            task->step_phase_c8 += 1;
        }
    } else if (phase == 2) {
        s32 msg_param = 0;
        if (cam_slot != NULL) {
            EnbGhostActor_OnSpawnOrUpdateFlag(cam_slot, 0x534, (s32)(sptr)&msg_param);
        }
        if (task->step_timer_cc > 5.0f) {
            task->step_state_c0 = 3;
            task->step_timer_c4 = 0.0f;
            task->step_phase_c8 = 0;
            task->step_timer_cc = 0.0f;
        }
    }
}

/* 0x00234ED0 */
void EnbGhostStrategy_StepWarpByCam(void *task_raw) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    EnbGhostStrategyMatNode built;
    EnbGhostStrategySyncView *sync;

    EnbGhostStrategy_BuildCamTargetMatPair(&built, task);
    sceVu0CopyMatrix(&task->mat_node_30.world_mat, &built.world_mat);
    sceVu0CopyMatrix(&task->mat_node_30.local_mat, &built.local_mat);
    task->mat_node_30.parent_80 = built.parent_80;

    if (task->step_phase_c8 == 0) {
        EnbGhostActionHostCtrl_SetVmdFade(task->owner_04->sync_28, 0, 0.5f);
        task->step_phase_c8 += 1;
    } else if (task->step_phase_c8 != 1) {
        return;
    }

    sync = task->owner_04->sync_28;
    EnbGhostActionHostCtrl_RequestFly(sync, task->anim_a_20, task->anim_c_28, task->mat_node_30.world_mat.m[3]);
    if (task->step_timer_cc > 1.0f) {
        EnbGhostActionHostCtrl_SetRootMatrix(task->owner_04->sync_28, &task->mat_node_30.world_mat);
        EnbGhostActionHostCtrl_SetVmdFade(task->owner_04->sync_28, 1, 0.5f);
        task->step_state_c0 = 2;
        task->step_timer_c4 = 0.0f;
        task->step_phase_c8 = 0;
        task->step_timer_cc = 0.0f;
    }
}

/* 0x00234FF0 */
void EnbGhostStrategy_StepLookAtCam(void *task_raw) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    EnbGhostStrategyMatNode built;
    const EnbGhostStrategyEnvRoot *env_root;
    const EnbGhostStrategyEnvSubView *cam_cfg;
    EnbVec4f local_vec;
    EnbVec4f look_pos;
    const EnbMat44 *w;

    EnbGhostStrategy_BuildCamTargetMatPair(&built, task);
    sceVu0CopyMatrix(&task->mat_node_30.world_mat, &built.world_mat);
    sceVu0CopyMatrix(&task->mat_node_30.local_mat, &built.local_mat);
    task->mat_node_30.parent_80 = built.parent_80;

    env_root = (const EnbGhostStrategyEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    cam_cfg = env_root->env_view->cam_cfg_74;

    local_vec.x = 0.0f;
    local_vec.y = -cam_cfg->y_offset_3c;
    local_vec.z = cam_cfg->cam_dist_40;
    local_vec.w = 1.0f;

    w = &task->mat_node_30.world_mat;
    look_pos.x = (w->m[0][0] * local_vec.x) + (w->m[1][0] * local_vec.y) +
                 (w->m[2][0] * local_vec.z) + (w->m[3][0] * local_vec.w);
    look_pos.y = (w->m[0][1] * local_vec.x) + (w->m[1][1] * local_vec.y) +
                 (w->m[2][1] * local_vec.z) + (w->m[3][1] * local_vec.w);
    look_pos.z = (w->m[0][2] * local_vec.x) + (w->m[1][2] * local_vec.y) +
                 (w->m[2][2] * local_vec.z) + (w->m[3][2] * local_vec.w);
    look_pos.w = 1.0f;

    EnbGhostAimDriver_SetLookTarget(task->owner_04->sync_28->look_ctrl_40, &look_pos);
}

/* 0x002350E0 */
void EnbGhostStrategy_DispatchWarpStep(void *task_raw, f32 dt) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    s32 prev_state;
    s32 prev_phase;
    u8 *ptmf_entry;

    if (gEnbBss_Buffer_635 == 0U) {
        EnbGhostStrategy_CopyPtmf(gEnbBss_Buffer_630, kEnbRoData_Table_1056);
        EnbGhostStrategy_CopyPtmf(gEnbBss_Buffer_631, kEnbRoData_Table_1057);
        EnbGhostStrategy_CopyPtmf(gEnbBss_Buffer_632, kEnbRoData_Table_1058);
        EnbGhostStrategy_CopyPtmf(gEnbBss_Buffer_633, kEnbRoData_Table_1059);
        EnbGhostStrategy_CopyPtmf(gEnbBss_Buffer_634, kEnbRoData_Table_1060);
        gEnbBss_Buffer_635 = 1U;
    }

    prev_state = task->step_state_c0;
    prev_phase = task->step_phase_c8;
    if (prev_state == 0) {
        ptmf_entry = gEnbBss_Buffer_630;
    } else if (prev_state == 1) {
        ptmf_entry = gEnbBss_Buffer_631;
    } else if (prev_state == 2) {
        ptmf_entry = gEnbBss_Buffer_632;
    } else if (prev_state == 3) {
        ptmf_entry = gEnbBss_Buffer_633;
    } else {
        ptmf_entry = gEnbBss_Buffer_634;
    }

    (void)CRT____ptmf_scall(task, dt, ptmf_entry);

    if (task->step_state_c0 == prev_state) {
        task->step_timer_c4 += dt;
        if (task->step_phase_c8 == prev_phase) {
            task->step_timer_cc += dt;
        } else {
            task->step_timer_cc = 0.0f;
        }
    }
}

/* 0x00235260 */
void EnbGhostStrategy_BindWarpTask(void *task_raw, void *owner_raw, const void *desc_raw) {
    EnbGhostStrategyWarpBodyTask *task = (EnbGhostStrategyWarpBodyTask *)task_raw;
    const EnbGhostStrategyWarpDesc *desc = (const EnbGhostStrategyWarpDesc *)desc_raw;
    const EnbGhostStrategyBodyView *body;
    EnbGhostStrategyMatNode built;

    task->owner_04 = (EnbGhostStrategyOwnerView *)owner_raw;
    body = task->owner_04->sync_28->body_110;
    task->target_pos_10.x = body->pos_70.x;
    task->target_pos_10.y = body->pos_70.y;
    task->target_pos_10.z = body->pos_70.z;
    task->anim_a_20 = desc->anim_a_30;
    task->anim_b_24 = desc->anim_b_34;
    task->anim_c_28 = desc->anim_c_38;

    EnbGhostStrategy_BuildCamTargetMatPair(&built, task);
    sceVu0CopyMatrix(&task->mat_node_30.world_mat, &built.world_mat);
    sceVu0CopyMatrix(&task->mat_node_30.local_mat, &built.local_mat);
    task->mat_node_30.parent_80 = built.parent_80;

    task->step_state_c0 = 1;
    task->step_timer_c4 = 0.0f;
    task->step_phase_c8 = 0;
    task->step_timer_cc = 0.0f;
}

/* 0x00235310 */
void *EnbGhostStrategy_GetWarpName(void) {
    return (void *)(uptr)kEnbStr_Text_38;
}

/* 0x00235320 */
s32 EnbGhostStrategy_BindPatrolAnim(void *task_raw, const void *desc_raw) {
    EnbGhostStrategyPatrolTask *task = (EnbGhostStrategyPatrolTask *)task_raw;
    const EnbGhostStrategyMoveInitDesc *desc = (const EnbGhostStrategyMoveInitDesc *)desc_raw;
    s32 mode = desc->mode_00;

    task->anim_id_94 = desc->anim_id_04;
    if (mode == 0) {
        EnbGhostActionHostCtrl_RequestWait(task->owner_04->sync_28, task->anim_id_94);
        task->ready_90 = 1U;
    } else if (mode == 1) {
        task->ready_90 = 0U;
    }
    return 1;
}

/* 0x002353A0 */
void EnbGhostStrategy_StepPatrolTrack(void *task_raw) {
    EnbGhostStrategyPatrolTask *task = (EnbGhostStrategyPatrolTask *)task_raw;
    const EnbGhostStrategyPatrolOverlay *overlay = (const EnbGhostStrategyPatrolOverlay *)task_raw;
    const EnbVec3f *body_pos = &task->owner_04->sync_28->body_110->pos_70;
    EnbGhostStrategyVec4 track_pos;
    EnbGhostStrategyVec4 scaled_dir;
    EnbGhostStrategyVec4 target_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 step_val;
    const f32 *clamped_step;

    EnbGhostStrategy_EvalTrackVec4(&track_pos, task->track_state_10);
    EnbGhostStrategyVec4_ScaleXYZWithWOne(&scaled_dir, &task->dir_70, task->scale_84);
    EnbGhostStrategyVec4_AddWithWOne(&target_pos, &track_pos, &scaled_dir);

    dx = target_pos.x - body_pos->x;
    dy = target_pos.y - body_pos->y;
    dz = target_pos.z - body_pos->z;
    step_val = 0.5f - sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    clamped_step = EnbMath_ClampF32Ptr((const f32 *)kEnbRoData_Table_1053, &step_val,
                                       (const f32 *)kEnbRoData_Table_1054);

    if (task->ready_90 == 0U) {
        EnbGhostStrategyStates_AdvanceTrack(task->track_state_10, *clamped_step);
        EnbGhostStrategy_EvalTrackVec4(&track_pos, task->track_state_10);
        EnbGhostStrategyVec4_ScaleXYZWithWOne(&scaled_dir, &task->dir_70, task->scale_84);
        EnbGhostStrategyVec4_AddWithWOne(&target_pos, &track_pos, &scaled_dir);
        EnbGhostActionHostCtrl_RequestWalk(task->owner_04->sync_28, task->anim_id_94, &target_pos);

        if (overlay->track_time_14 >= overlay->track_duration_1c && overlay->loop_flag_38 == 0U) {
            EnbPlayerSubsysGroup_Broadcast(task->owner_04->subsys_group_04, 0x526DU, 0x64U,
                                           (void *)(sptr)task->broadcast_param_98);
        }
    }
}

/* 0x00235510 */
void EnbGhostStrategyVec4_AddWithWOne(void *out_vec_raw, const void *lhs_raw, const void *rhs_raw) {
    EnbGhostStrategyVec4 *out_vec = (EnbGhostStrategyVec4 *)out_vec_raw;
    const EnbGhostStrategyVec4 *lhs = (const EnbGhostStrategyVec4 *)lhs_raw;
    const EnbGhostStrategyVec4 *rhs = (const EnbGhostStrategyVec4 *)rhs_raw;

    out_vec->x = lhs->x + rhs->x;
    out_vec->y = lhs->y + rhs->y;
    out_vec->z = lhs->z + rhs->z;
    out_vec->w = 1.0f;
}

/* 0x00235550 */
void EnbGhostStrategyVec4_ScaleXYZWithWOne(void *out_vec_raw, const void *src_raw, f32 scale) {
    EnbGhostStrategyVec4 *out_vec = (EnbGhostStrategyVec4 *)out_vec_raw;
    const EnbGhostStrategyVec4 *src = (const EnbGhostStrategyVec4 *)src_raw;

    out_vec->x = src->x * scale;
    out_vec->y = src->y * scale;
    out_vec->z = src->z * scale;
    out_vec->w = 1.0f;
}

/* 0x00235580 */
void EnbGhostStrategy_EvalTrackVec4(void *out_vec_raw, void *track_player_raw) {
    EnbGhostStrategyVec4 *out_vec = (EnbGhostStrategyVec4 *)out_vec_raw;
    EnbMi2TrackPlayer *player = (EnbMi2TrackPlayer *)track_player_raw;
    EnbGhostStrategyVec4 sample;

    sample.w = 1.0f;
    EnbMi2TrackPlayer_EvalScalarChannel(player, &sample.x, 0, 0);
    out_vec->x = sample.x;
    out_vec->y = sample.y;
    out_vec->z = sample.z;
    out_vec->w = 1.0f;
}

/* 0x002355E0 */
void EnbGhostStrategy_BindPatrolTask(void *task_raw, void *owner_raw, const void *desc_raw) {
    EnbGhostStrategyPatrolTask *task = (EnbGhostStrategyPatrolTask *)task_raw;
    const EnbGhostStrategyPatrolDesc *desc = (const EnbGhostStrategyPatrolDesc *)desc_raw;

    task->owner_04 = (EnbGhostStrategyOwnerView *)owner_raw;
    EnbGhostStrategyStates_InitTrackFromDesc(task->track_state_10, desc_raw);
    EnbGhostStrategyStates_AdvanceTrack(task->track_state_10, 1.0f);
    task->broadcast_param_98 = desc->broadcast_param_2c;
    task->anim_id_94 = desc->anim_id_28;
    task->ready_90 = 0U;
}

/* 0x00235640 */
void *EnbGhostStrategy_GetPatrolName(void) {
    return (void *)(uptr)kEnbStr_Text_37;
}

/* 0x00235650 */
void EnbGhostStrategy_StepTrackPlayerToPos(void *task_raw) {
    EnbGhostStrategySeekTask *task = (EnbGhostStrategySeekTask *)task_raw;
    EnbGhostStrategyPlayerState player_state;
    u8 has_state;
    u8 has_slot;

    has_state = (u8)EnbSolarPanelGhostSync_UpdateTarget(task->owner_04, &player_state);
    has_slot = (u8)EnbGhostActionHostCtrl_IsClipFinished(task->owner_04->sync_28, task->clip_id_1c);

    if (has_state != 0U && player_state.active_flag_40 != 0U) {
        EnbGhostActionHostCtrl_RequestAttack(task->owner_04->sync_28, task->clip_id_1c, &player_state.pos_30);
    } else if (has_slot != 0U) {
        if (has_state != 0U) {
            EnbGhostActionHostCtrl_RequestAttack(task->owner_04->sync_28, task->clip_id_1c, &player_state.pos_30);
        }
    } else {
        task->state_0c = 0U;
        task->sub_state_10 = 0;
        task->timer_14 = 0.0f;
    }
}

/* 0x00235710 */
void EnbGhostStrategy_StepApproachPlayer(void *task_raw) {
    EnbGhostStrategySeekTask *task = (EnbGhostStrategySeekTask *)task_raw;
    EnbGhostStrategyPlayerState player_state;
    EnbGhostStrategyVec4 target_pos;

    if (EnbSolarPanelGhostSync_UpdateTarget(task->owner_04, &player_state) == 0) {
        EnbGhostActionHostCtrl_RequestWait(task->owner_04->sync_28, task->clip_id_1c);
        return;
    }

    target_pos.x = player_state.pos_30.x;
    target_pos.y = player_state.pos_30.y;
    target_pos.z = player_state.pos_30.z;
    target_pos.w = 1.0f;
    if (task->keep_y_20 == 0) {
        target_pos.y = task->owner_04->sync_28->body_110->pos_70.y;
    }

    EnbGhostActionHostCtrl_RequestWalk(task->owner_04->sync_28, task->anim_id_18, &target_pos);
    if (player_state.active_flag_40 != 0U) {
        task->state_0c = 1U;
        task->sub_state_10 = 0;
        task->timer_14 = 0.0f;
    }
}

/* 0x002357E0 */
void EnbGhostStrategy_DispatchSeekStep(void *task_raw, f32 dt) {
    EnbGhostStrategySeekTask *task = (EnbGhostStrategySeekTask *)task_raw;
    u8 prev_state;
    s32 prev_sub_state;
    EnbGhostStrategyPlayerState player_state;
    u8 *ptmf_entry;

    if (gEnbBss_Buffer_629 == 0U) {
        EnbGhostStrategy_CopyPtmf(gEnbBss_Buffer_627, kEnbRoData_Table_1047);
        EnbGhostStrategy_CopyPtmf(gEnbBss_Buffer_628, kEnbRoData_Table_1048);
        gEnbBss_Buffer_629 = 1U;
    }

    prev_state = task->state_0c;
    prev_sub_state = task->sub_state_10;

    if (EnbSolarPanelGhostSync_UpdateTarget(task->owner_04, &player_state) != 0) {
        f32 dist = sqrtf((player_state.rel_x_44 * player_state.rel_x_44) +
                         (player_state.rel_z_48 * player_state.rel_z_48));
        EnbGhostStrategySyncSub *sync_sub = task->owner_04->sync_28->sub_04;
        f32 min_dist = *sync_sub->min_dist_ptr_44;
        f32 max_dist = sync_sub->range_cfg_3c->max_dist_38;
        f32 volume;
        u8 *assert_enabled = (u8 *)kEnbRoData_Table_1049;

        if (min_dist > max_dist && *assert_enabled != 0U) {
            const char *name = sync_sub->vtable->get_name(sync_sub);
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_GhostStrategy_cpp, 0x11E,
                                             (const char *)kEnbRoData_Table_2559, name);
            *assert_enabled = ((u8)keep == 1U) ? 1U : 0U;
        }

        if (dist <= min_dist) {
            volume = 1.0f;
        } else if (dist >= max_dist) {
            volume = 0.0f;
        } else {
            f32 ratio = (dist - min_dist) / (max_dist - min_dist);
            const f32 *clamped = EnbMath_ClampF32Ptr((const f32 *)kEnbRoData_Table_1050, &ratio,
                                                     (const f32 *)kEnbRoData_Table_1051);
            volume = 1.0f - *clamped;
        }

        {
            EnbGhostStrategyWorldHost *world_host = (EnbGhostStrategyWorldHost *)gEnbWorld_ActiveInstance;
            EnbWorldVoiceSub_InvokeCallbacks(world_host->voice_sub_10, volume);
        }
    }

    ptmf_entry = (task->state_0c == 0U) ? gEnbBss_Buffer_627 : gEnbBss_Buffer_628;
    (void)CRT____ptmf_scall(task, dt, ptmf_entry);

    if (task->sub_state_10 == prev_sub_state && task->state_0c == prev_state) {
        task->timer_14 += dt;
    }
}

/* 0x00235A20 */
void EnbGhostStrategy_BindSeekTask(void *task_raw, void *owner_raw, const void *desc_raw) {
    EnbGhostStrategySeekTask *task = (EnbGhostStrategySeekTask *)task_raw;
    const EnbGhostStrategySeekDesc *desc = (const EnbGhostStrategySeekDesc *)desc_raw;

    task->owner_04 = (EnbGhostStrategyOwnerView *)owner_raw;
    task->state_0c = 0U;
    task->sub_state_10 = 0;
    task->timer_14 = 0.0f;
    task->anim_id_18 = desc->anim_id_3c;
    task->clip_id_1c = desc->clip_id_40;
    task->keep_y_20 = desc->keep_y_44;
}

/* 0x00235A50 */
void EnbGhostStrategy_StepSeekNoop(void) {
}

/* 0x00235A60 */
void EnbGhostStrategy_SetOwnerA(void *task_raw, void *owner_raw) {
    EnbGhostStrategySeekTask *task = (EnbGhostStrategySeekTask *)task_raw;
    task->owner_04 = (EnbGhostStrategyOwnerView *)owner_raw;
}

/* 0x00235A70 */
void EnbGhostStrategy_SetOwnerB(void *task_raw, void *owner_raw) {
    EnbGhostStrategySeekTask *task = (EnbGhostStrategySeekTask *)task_raw;
    task->owner_04 = (EnbGhostStrategyOwnerView *)owner_raw;
}
