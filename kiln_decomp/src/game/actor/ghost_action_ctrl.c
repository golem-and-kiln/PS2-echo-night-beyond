#include "actor/ghost_action_ctrl.h"
#include "actor/ghost_action_host.h"
#include "actor/ghost_action_states.h"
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

extern void EnbGhostAimIk_Solve(void *ik_raw, s32 bone_idx, const EnbVec3f *target_pos, f32 weight);
extern s32 EnbGhostAimIk_DisableBone(void *ik_raw, s32 bone_idx, f32 blend_rate);
extern s32 EnbGhostAimIk_EnableBone(void *ik_raw, s32 bone_idx, f32 blend_rate);
extern void EnbGhostAimIk_Cleanup(void *ik_raw);
extern s32 EnbGhostAimIk_InitBones(void *ik_raw, const void *bone_desc_raw, const void *skin_mats_raw);
extern void *EnbGhostAimIk_Destroy(void *ik_raw, s16 delete_flag);
extern void *EnbGhostAimIk_Construct(void *ik_raw);

static const EnbMat44 kEnbGhostCtrl_IdentityMat = {{
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 1.0f},
}};

static f32 enb_ghost_ctrl_get_env_blend_rate(void) {
    const EnbGhostEnvViewBlend *env_view =
        (const EnbGhostEnvViewBlend *)(const void *)gEnbScene_DefaultEnvRootPtr->env_view;
    return env_view->timer_slot->blend_rate;
}

static f32 enb_ghost_ctrl_wrap_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    f32 wrapped = angle - (two_pi * (f32)(s32)(angle / two_pi));

    if (wrapped > pi) {
        wrapped -= two_pi;
    } else if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

/* 0x00230A60 */
void EnbGhostActionHostCtrl_SetRootMatrix(void *ctrl_raw, const EnbMat44 *mtx) {
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)ctrl_raw;
    EnbMat44 local_copy;
    EnbMat44 world_copy;
    EnbGhostMatrixNode *matrix_node;

    sceVu0CopyMatrix(local_copy.m, mtx->m);
    sceVu0CopyMatrix(world_copy.m, mtx->m);
    matrix_node = ctrl->aim_driver.matrix_node;
    sceVu0CopyMatrix(matrix_node->local_mat.m, local_copy.m);
    sceVu0CopyMatrix(matrix_node->world_mat.m, world_copy.m);
    matrix_node->parent = NULL;

    EnbGhostVmdCtrl_UpdateWorldPose(ctrl->vmd_ctrl, mtx);
    EnbGhostAimDriver_SyncFromDefault(&ctrl->aim_driver);
}

/* 0x00230AF0 */
void EnbGhostActionHostCtrl_Step(void *ctrl_raw, f32 dt) {
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)ctrl_raw;
    const EnbGhostActionSubVtable *action_vtable;
    EnbGhostMatrixNode *matrix_node;

    if (ctrl->cur_action_type != ctrl->next_action_type) {
        EnbOwnedMemBuf placement_buf;
        EnbGhostActionVtableBase *cur_action = (EnbGhostActionVtableBase *)ctrl->active_action;

        action_vtable = (const EnbGhostActionSubVtable *)cur_action->vtable;
        action_vtable->destroy(cur_action, -1);

        ctrl->cur_action_type = ctrl->next_action_type;
        placement_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbSceneLinkCursor_Vtable;
        placement_buf.data = ctrl->action_storage;
        placement_buf.size = 0x100U;
        placement_buf.owned = 0U;

        ctrl->active_action = EnbGhostAction_CreateInPlace(ctrl->next_action_type, &placement_buf);
        placement_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear(&placement_buf);

        cur_action = (EnbGhostActionVtableBase *)ctrl->active_action;
        action_vtable = (const EnbGhostActionSubVtable *)cur_action->vtable;
        action_vtable->init_req(cur_action, ctrl, &ctrl->next_req);
    }

    action_vtable = (const EnbGhostActionSubVtable *)
        ((EnbGhostActionVtableBase *)ctrl->active_action)->vtable;
    action_vtable->update(ctrl->active_action, dt);

    EnbGhostVmdCtrl_StepModel(ctrl->vmd_ctrl, dt);

    if (ctrl->track_player.motion_ptr != NULL) {
        EnbMi2TrackPlayer probe_track;
        EnbGhostTrackEvalVec prev_vals;
        EnbGhostTrackEvalVec cur_vals;
        s32 triggered = 0;

        EnbMi2TrackPlayer_Copy(&probe_track, &ctrl->track_player);
        prev_vals.ch3 = 1.0f;
        EnbMi2TrackPlayer_EvalScalarChannel(&probe_track, &prev_vals.ch0, 0, 0);

        if (EnbMi2TrackPlayer_Advance(&ctrl->track_player, 60.0f * dt) != 0) {
            s32 step_count = 0;

            for (step_count = 0; step_count < 10; step_count++) {
                cur_vals.ch3 = 1.0f;
                EnbMi2TrackPlayer_EvalScalarChannel(&probe_track, &cur_vals.ch0, 0, 0);
                if (cur_vals.ch1 != 1.0f && prev_vals.ch1 == 1.0f) {
                    triggered = 1;
                    break;
                }
                if (probe_track.cur_keyframe == ctrl->track_player.cur_keyframe) {
                    break;
                }
                EnbMi2TrackPlayer_StepNextKey(&probe_track, 1);
            }

            if (triggered != 0) {
                EnbGhostActorOwnerDetailView *actor =
                    (EnbGhostActorOwnerDetailView *)ctrl->actor_owner;
                void *scene_obj = actor->vtable->get_scene_obj(actor);

                EnbSceneObj_SyncKeyframeTimers(scene_obj, 0x17U);
            }
        }
    }

    matrix_node = ctrl->aim_driver.matrix_node;
    if (matrix_node->parent != NULL) {
        EnbMat44 combined_mat;

        sceVu0MulMatrix(combined_mat.m, matrix_node->parent->world_mat.m, matrix_node->world_mat.m);
        sceVu0CopyMatrix(matrix_node->local_mat.m, combined_mat.m);
    } else {
        sceVu0CopyMatrix(matrix_node->local_mat.m, matrix_node->world_mat.m);
    }

    EnbGhostVmdCtrl_UpdateWorldPose(ctrl->vmd_ctrl, &matrix_node->local_mat);
    EnbGhostAimDriver_Step(&ctrl->aim_driver, dt);
}

/* 0x00230DC0 */
void *EnbGhostActionBase_CleanupVtable(void *action_raw) {
    EnbGhostActionVtableBase *action = (EnbGhostActionVtableBase *)action_raw;

    if (action != NULL) {
        action->vtable = gEnbData_Table_513;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return action_raw;
}

/* 0x00230E00 */
void EnbGhostActionHostCtrl_ResetAimDriver(void *ctrl_raw) {
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)ctrl_raw;
    const EnbGhostVmdAnimDescView *anim_desc =
        (const EnbGhostVmdAnimDescView *)ctrl->vmd_ctrl;

    EnbGhostAimDriver_InitFromAnim(&ctrl->aim_driver, anim_desc);
}

/* 0x00230E10 */
void *EnbGhostActionHostCtrl_Construct(void *ctrl_raw, void *actor_raw, void *matrix_node_raw) {
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)ctrl_raw;
    EnbGhostActorOwnerDetailView *actor = (EnbGhostActorOwnerDetailView *)actor_raw;
    EnbGhostMatrixNode *matrix_node = (EnbGhostMatrixNode *)matrix_node_raw;
    EnbOwnedMemBuf placement_buf;
    const EnbGhostActionSubVtable *action_vtable;
    EnbGhostActionVtableBase *init_action;

    ctrl->vtable = kEnbBaseSceneObject_AltVtable;
    ctrl->vtable = kEnbBaseSceneObject_Vtable;
    ctrl->vtable = gEnbData_Table_503;
    ctrl->actor_owner = actor_raw;
    ctrl->vmd_ctrl = actor->vmd_ctrl;

    ctrl->track_player.cur_frame = 0.0f;
    ctrl->track_player.start_frame = 0.0f;
    ctrl->track_player.end_frame = 0.0f;
    ctrl->track_player.total_frames = 0;
    ctrl->track_player.node_index = -1;
    ctrl->track_player.motion_ptr = NULL;
    ctrl->track_player.node_track_ptr = NULL;
    ctrl->track_player.cur_keyframe = NULL;
    ctrl->track_player.loop_flag = 0U;

    EnbGhostAimTarget_Reset(&ctrl->aim_driver);
    EnbGhostAimIk_Construct(ctrl->aim_driver.aim_ik);
    EnbGhostAimDriver_InitVtables(&ctrl->aim_driver);

    ctrl->aim_driver.matrix_node = matrix_node;
    ctrl->event_vtable_23c = kEnbGhostSoundSubB_Vtable;
    ctrl->event_vtable_240 = kEnbMapGridSlot_Vtable;
    ctrl->listener_items = ctrl->inline_listeners;
    ctrl->listener_count = 0;
    ctrl->listener_cap = 4;
    ctrl->event_vtable_240 = kEnbGhostSoundSubA_Vtable;

    CRT__memset(&ctrl->next_req, 0, 0x14U);

    sceVu0UnitMatrix(matrix_node->local_mat.m);
    matrix_node->parent = NULL;

    ctrl->cur_clip_id = -1;

    placement_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbSceneLinkCursor_Vtable;
    placement_buf.data = ctrl->action_storage;
    placement_buf.size = 0x100U;
    placement_buf.owned = 0U;

    ctrl->active_action = EnbGhostAction_CreateInPlace(0, &placement_buf);
    placement_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf_Clear(&placement_buf);

    init_action = (EnbGhostActionVtableBase *)ctrl->active_action;
    action_vtable = (const EnbGhostActionSubVtable *)init_action->vtable;
    action_vtable->init_req(init_action, ctrl, &ctrl->next_req);

    ctrl->cur_action_type = 0;
    ctrl->next_action_type = 0;
    return ctrl_raw;
}

/* 0x00230F90 */
void *EnbGhostAimTarget_Reset(void *target_raw) {
    EnbGhostAimTargetView *target = (EnbGhostAimTargetView *)target_raw;

    target->solved_w = 1.0f;
    target->target_w = 1.0f;
    target->cur_pitch = 0.0f;
    target->cur_yaw = 0.0f;
    target->solved_pos.x = 0.0f;
    target->solved_pos.y = 0.0f;
    target->solved_pos.z = 0.0f;
    target->target_pos.x = 0.0f;
    target->target_pos.y = 0.0f;
    target->target_pos.z = 0.0f;
    target->pos_ref = &target->target_pos;
    target->blend_duration = 0.0f;
    return target_raw;
}

/* 0x00230FD0 */
void EnbGhostLookSub_ApplyAim(void *sub_raw, void *target_raw) {
    EnbGhostLookSub *sub = (EnbGhostLookSub *)sub_raw;
    EnbGhostAimTargetView *target = (EnbGhostAimTargetView *)target_raw;
    const EnbVec3f *src_pos = (const EnbVec3f *)sub->target_obj;

    target->target_pos.x = src_pos->x;
    target->target_pos.y = src_pos->y + sub->blend_rate;
    target->target_pos.z = src_pos->z;
    target->target_w = 1.0f;
    target->pos_ref = &target->target_pos;
    target->blend_duration = 1.0f * enb_ghost_ctrl_get_env_blend_rate();
}

/* 0x00231030 */
void *EnbGhostAimDriver_InitVtables(void *driver_raw) {
    EnbGhostAimTargetView *driver = (EnbGhostAimTargetView *)driver_raw;

    driver->default_mat = &kEnbGhostCtrl_IdentityMat;
    driver->look_sub.vtable = (const EnbGhostLookSubVtable *)(const void *)gEnbData_Table_505;
    driver->look_sub.vtable = (const EnbGhostLookSubVtable *)(const void *)gEnbData_Table_502;
    driver->look_sub_ptr = &driver->look_sub;
    driver->ik_active = 0U;
    return driver_raw;
}

/* 0x00231080 */
void EnbGhostAimDriver_SetLookTarget(void *driver_raw, const void *pos_raw) {
    EnbGhostAimTargetView *driver = (EnbGhostAimTargetView *)driver_raw;
    const EnbVec3f *pos = (const EnbVec3f *)pos_raw;

    if (driver->ik_active == 0U) {
        driver->ik_active = 1U;
        EnbGhostAimIk_EnableBone(driver->aim_ik, 0, enb_ghost_ctrl_get_env_blend_rate());
    }

    driver->target_pos.x = pos->x;
    driver->target_pos.y = pos->y;
    driver->target_pos.z = pos->z;
    driver->target_w = 1.0f;
    driver->pos_ref = &driver->target_pos;
    driver->blend_duration = 1.0f * enb_ghost_ctrl_get_env_blend_rate();

    driver->look_sub.vtable = (const EnbGhostLookSubVtable *)(const void *)gEnbData_Table_505;
    driver->look_sub.vtable = (const EnbGhostLookSubVtable *)(const void *)gEnbData_Table_502;
    driver->look_sub_ptr = &driver->look_sub;
}

/* 0x00231160 */
void EnbGhostAimDriver_SyncFromDefault(void *driver_raw) {
    EnbGhostAimTargetView *driver = (EnbGhostAimTargetView *)driver_raw;

    EnbGhostAimDriver_ResetFromMatrix(driver_raw, driver->default_mat);
}

/* 0x00231170 */
void EnbGhostAimDriver_Step(void *driver_raw, f32 dt) {
    EnbGhostAimTargetView *driver = (EnbGhostAimTargetView *)driver_raw;

    if (driver->ik_active != 0U) {
        EnbMat44 shifted_mat;
        EnbGhostLookSub *look_sub = (EnbGhostLookSub *)driver->look_sub_ptr;

        sceVu0CopyMatrix(shifted_mat.m, driver->default_mat->m);
        shifted_mat.m[3][0] += 0.0f;
        shifted_mat.m[3][1] += -1.3f;
        shifted_mat.m[3][2] += 0.0f;

        look_sub->vtable->apply_aim(look_sub, driver_raw);
        EnbGhostAimDriver_StepAngles(driver_raw, &shifted_mat, dt);
        EnbGhostAimIk_Solve(driver->aim_ik, 0, &driver->solved_pos, dt);
    }
}

/* 0x00231230 */
void EnbGhostLookSub_Noop(void *sub_raw) {
    (void)sub_raw;
}

/* 0x00231240 */
s32 EnbGhostAimDriver_InitFromAnim(void *driver_raw, const void *anim_desc_raw) {
    EnbGhostAimTargetView *driver = (EnbGhostAimTargetView *)driver_raw;
    const EnbGhostVmdAnimDescView *anim_desc = (const EnbGhostVmdAnimDescView *)anim_desc_raw;

    driver->default_mat = (anim_desc->has_default_mat != 0U) ? anim_desc->default_mat : NULL;
    if (driver->default_mat == NULL) {
        driver->default_mat = &kEnbGhostCtrl_IdentityMat;
    }

    EnbGhostAimDriver_ResetFromMatrix(driver_raw, driver->default_mat);
    EnbGhostAimIk_InitBones(driver->aim_ik, anim_desc->bone_desc, anim_desc->skin_obj->skin_mats);

    if (driver->ik_active != 0U) {
        EnbGhostAimIk_DisableBone(driver->aim_ik, 0, enb_ghost_ctrl_get_env_blend_rate());
        driver->ik_active = 0U;
    }
    return 1;
}

/* 0x00231300 */
void EnbGhostAimDriver_StepAngles(void *driver_raw, const EnbMat44 *base_mat, f32 dt) {
    EnbGhostAimTargetView *driver = (EnbGhostAimTargetView *)driver_raw;
    f32 dx = driver->target_pos.x - base_mat->m[3][0];
    f32 dy = driver->target_pos.y - base_mat->m[3][1];
    f32 dz = driver->target_pos.z - base_mat->m[3][2];
    f32 horiz_dist = sqrtf((dx * dx) + (dz * dz));
    f32 target_pitch = enb_ghost_ctrl_wrap_pi(Crt_InternalHelper_763(-dy, horiz_dist));
    f32 target_yaw = enb_ghost_ctrl_wrap_pi(Crt_InternalHelper_763(dx, dz));
    f32 alpha;
    f32 delta_pitch;
    f32 delta_yaw;
    f32 remaining;
    f32 total_dist;
    f32 cos_pitch;
    f32 cos_yaw;
    f32 sin_pitch;
    f32 sin_yaw;

    if (driver->blend_duration > 0.0f) {
        alpha = dt / driver->blend_duration;
    } else {
        alpha = 1.0f;
    }

    delta_pitch = enb_ghost_ctrl_wrap_pi(target_pitch - driver->cur_pitch) * alpha;
    driver->cur_pitch = enb_ghost_ctrl_wrap_pi(driver->cur_pitch + delta_pitch);

    delta_yaw = enb_ghost_ctrl_wrap_pi(target_yaw - driver->cur_yaw) * alpha;
    driver->cur_yaw = enb_ghost_ctrl_wrap_pi(driver->cur_yaw + delta_yaw);

    remaining = driver->blend_duration - dt;
    driver->blend_duration =
        *EnbMath_MaxF32Ptr(&remaining, (const f32 *)(const void *)kEnbRoData_Table_1040);

    total_dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    cos_pitch = CRT__cosf(driver->cur_pitch);
    cos_yaw = CRT__cosf(driver->cur_yaw);
    sin_pitch = CRT__sinf(driver->cur_pitch);
    sin_yaw = CRT__sinf(driver->cur_yaw);

    driver->solved_pos.x = base_mat->m[3][0] + ((cos_pitch * sin_yaw) * total_dist);
    driver->solved_pos.y = base_mat->m[3][1] + ((-sin_pitch) * total_dist);
    driver->solved_pos.z = base_mat->m[3][2] + ((cos_pitch * cos_yaw) * total_dist);
    driver->solved_w = 1.0f;
}

/* 0x00231860 */
void EnbGhostAimDriver_ResetFromMatrix(void *driver_raw, const EnbMat44 *mat) {
    EnbGhostAimTargetView *driver = (EnbGhostAimTargetView *)driver_raw;
    f32 fx = mat->m[2][0];
    f32 fy = mat->m[2][1];
    f32 fz = mat->m[2][2];
    f32 horiz_len = sqrtf((fx * fx) + (fz * fz));
    EnbVec4f local_probe;
    EnbVec4f world_probe;

    driver->cur_pitch = enb_ghost_ctrl_wrap_pi(Crt_InternalHelper_763(-fy, horiz_len));
    driver->cur_yaw = enb_ghost_ctrl_wrap_pi(Crt_InternalHelper_763(fx, fz));

    local_probe.x = 0.0f;
    local_probe.y = 0.0f;
    local_probe.z = 10000.0f;
    local_probe.w = 1.0f;
    sceVu0ApplyMatrix(&world_probe.x, mat->m, &local_probe.x);

    driver->target_pos.x = world_probe.x;
    driver->target_pos.y = world_probe.y;
    driver->target_pos.z = world_probe.z;
    driver->target_w = 1.0f;

    driver->solved_pos.x = driver->target_pos.x;
    driver->solved_pos.y = driver->target_pos.y;
    driver->solved_pos.z = driver->target_pos.z;
    driver->solved_w = 1.0f;

    driver->pos_ref = &driver->target_pos;
    driver->blend_duration = 0.0f;
}

/* 0x00231AB0 */
void *EnbGhostAimTarget_CleanupVtable(void *target_raw) {
    EnbGhostAimTargetView *target = (EnbGhostAimTargetView *)target_raw;
    EnbGhostActionVtableBase *base = (EnbGhostActionVtableBase *)(void *)target;

    if (base != NULL) {
        base->vtable = gEnbData_Table_502;
        base->vtable = gEnbData_Table_505;
    }
    return target_raw;
}

/* 0x00231AE0 */
void EnbGhostAimTarget_Noop(void *target_raw) {
    (void)target_raw;
}

/* 0x00231AF0 */
void *EnbGhostActionHostCtrl_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)self_raw;

    if (ctrl != NULL) {
        EnbGhostAimTargetView *aim = (EnbGhostAimTargetView *)(void *)&ctrl->aim_driver;

        ctrl->vtable = gEnbData_Table_503;
        EnbGhostAimIk_Cleanup(aim->aim_ik);
        ctrl->event_vtable_23c = kEnbGhostSoundSubB_Vtable;
        ctrl->listener_count = 0;
        ctrl->event_vtable_240 = kEnbGhostSoundSubA_Vtable;
        ctrl->event_vtable_240 = kEnbMapGridSlot_Vtable;

        EnbGhostAimIk_Destroy(aim->aim_ik, -1);
        ctrl->vtable = kEnbBaseSceneObject_Vtable;
        ctrl->vtable = kEnbBaseSceneObject_AltVtable;

        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(ctrl);
        }
    }
    return self_raw;
}

/* 0x00231BD0 */
void *EnbGhostLookHost_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostLookHost *host = (EnbGhostLookHost *)self_raw;

    if (host != NULL) {
        host->vtable = gEnbData_Table_504;
        host->event_vtable_04 = kEnbGhostSoundSubB_Vtable;
        host->listener_count = 0;
        host->event_vtable_08 = kEnbGhostSoundSubA_Vtable;
        host->event_vtable_08 = kEnbMapGridSlot_Vtable;

        host->vtable = kEnbBaseSceneObject_Vtable;
        host->vtable = kEnbBaseSceneObject_AltVtable;

        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(host);
        }
    }
    return self_raw;
}

/* 0x00231C80 */
void *EnbGhostLookSub_CleanupVtable(void *sub_raw) {
    EnbGhostLookSub *sub = (EnbGhostLookSub *)sub_raw;

    if (sub != NULL) {
        sub->vtable = (const EnbGhostLookSubVtable *)(const void *)gEnbData_Table_506;
        sub->vtable = (const EnbGhostLookSubVtable *)(const void *)gEnbData_Table_505;
    }
    return sub_raw;
}

/* 0x00231CB0 */
void EnbGhostEventSource_RemoveListener(void *src_raw, void *listener_raw) {
    EnbGhostEventArrayOwner *owner = (EnbGhostEventArrayOwner *)src_raw;
    s32 *items = owner->listeners.items;
    s32 count = owner->listeners.count;
    s32 idx;
    s32 target_word = (s32)(sptr)listener_raw;

    for (idx = 0; idx < count; idx++) {
        if (items[idx] == target_word) {
            EnbDynArrayS32_EraseAt(&owner->listeners, idx);
            break;
        }
    }
}
