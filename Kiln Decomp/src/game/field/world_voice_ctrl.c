#include "field/world_voice_ctrl.h"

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
#include <string.h>

extern void EnbHelmetRenderUnit_ResetHeadAngles(void *unit_raw);
extern void EnbGhostModelNode_StepPose(void *node_raw, const void *parent_mtx_raw);
extern void *EnbPadAdapter_SampleAndDispatch(void *out_raw, s32 adapter_mode, const void *sample_raw);
extern void EnbPlayerCoord_AccumVisionStress(void *coord_raw, const void *list_raw, f32 scale);
extern void EnbPlayerCoord_AddStress(void *coord_raw, f32 delta);
extern void EnbPlayerCoord_FaceTargetPoint(void *coord_raw, const void *look_target_raw);
extern void EnbPlayerCoord_SetTimeScale(void *coord_raw, f32 time_scale);
extern void EnbPlayerCoord_ResetMotionState(void *coord_raw);
extern void EnbPlayerCoord_BindTargetNode(void *coord_raw, void *target_node);
extern void EnbPlayerCoord_GetViewOrigin(EnbVec4f *out_pos, void *coord_raw);
extern void EnbPlayerCoord_InitTransform(void *coord_raw, const void *pos_raw, const void *rot_raw);
extern void EnbGhostModelBind_InitSmoothers(void *bind_raw);
extern void EnbMonitorCamInput_Reset(void *cam_input);
extern s32 EnbWorldCamCtrl_IsReady(void *cam_ctrl);
extern void EnbWorldCamCtrl_Step(void *cam_ctrl);
extern void EnbWorldCamCtrl_ApplyMtx(void *cam_ctrl, const EnbMat44 *mtx);

static f32 enb_world_voice_wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    s32 turns = (s32)(angle / two_pi);
    f32 wrapped = angle - (two_pi * (f32)turns);

    if (wrapped > pi) {
        wrapped -= two_pi;
    }
    if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

static void enb_world_voice_vu0_apply_matrix(EnbVec4f *out_vec, const EnbMat44 *mtx, const EnbVec4f *in_vec) {
    out_vec->x = (mtx->m[0][0] * in_vec->x) + (mtx->m[1][0] * in_vec->y)
        + (mtx->m[2][0] * in_vec->z) + (mtx->m[3][0] * in_vec->w);
    out_vec->y = (mtx->m[0][1] * in_vec->x) + (mtx->m[1][1] * in_vec->y)
        + (mtx->m[2][1] * in_vec->z) + (mtx->m[3][1] * in_vec->w);
    out_vec->z = (mtx->m[0][2] * in_vec->x) + (mtx->m[1][2] * in_vec->y)
        + (mtx->m[2][2] * in_vec->z) + (mtx->m[3][2] * in_vec->w);
    out_vec->w = (mtx->m[0][3] * in_vec->x) + (mtx->m[1][3] * in_vec->y)
        + (mtx->m[2][3] * in_vec->z) + (mtx->m[3][3] * in_vec->w);
}

static void *enb_world_voice_select_pad_cfg(const EnbWorldVoiceCtrlObj *sub) {
    s32 use_ctrl = (sub->ctrl_lock != 0U && ((sub->pose_state.state_flags >> 1) & 1U) == 0U);

    if (use_ctrl != 0) {
        return &gEnbPad_SpriteCtrlPtr->sprite_cfg;
    }

    if (gEnbGp_State_31 == 0) {
        EnbPadSpriteCfg_Construct((EnbSpriteDrawConfig *)gEnbGp_State_30);
        if (gEnbPad_DefaultSpriteCfgInit == 0U) {
            EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
            gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
            Crt_InternalHelper_103(
                &gEnbPad_DefaultSpriteCfg,
                (void *)EnbPadDefaultSprite_Destroy,
                gEnbBss_Buffer_509);
            gEnbPad_DefaultSpriteCfgInit = 1U;
        }
        EnbPadSpriteCtrl_AttachSprite(
            (EnbSpriteDrawConfig *)gEnbGp_State_30,
            &gEnbPad_DefaultSpriteCfg,
            0,
            0);
        Crt_InternalHelper_103(
            gEnbGp_State_30,
            (void *)EnbPadSpriteCfg_BaseDestroy,
            gEnbBss_Buffer_508);
        gEnbGp_State_31 = 1;
    }
    return gEnbGp_State_30;
}

/* 0x0020B1D0 */
void *EnbWorldVoiceSub_ConstructNode(void *self_raw, void *owner_raw) {
    EnbWorldVoiceFilterNode *node = (EnbWorldVoiceFilterNode *)self_raw;

    EnbBaseSceneObject_Init(node);
    node->vtable = kEnbGhostSceneObjBase_Vtable;
    node->owner_node = owner_raw;
    EnbGhostFilterObj_Construct(node->filter_state);
    EnbSceneLinkCursor_Init(node->link_cursor);
    node->vtable = gEnbData_Table_435;
    node->node_owner = owner_raw;
    node->actor_proxy = NULL;
    return node;
}

/* 0x0020B240 */
const char *EnbWorldVoiceNode_GetTypeName(void) {
    return kEnbStr_Text_30;
}

/* 0x0020B250 */
s32 EnbWorldVoiceSub_StepControl(void *sub_raw) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;

    EnbWorldCamCtrl_Step(sub->cam_ctrl_obj);
    return 1;
}

/* 0x0020B270 */
s32 EnbWorldVoiceSub_SyncYawFromEnv(void *sub_raw) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    const EnbWorldVoiceEnvView *env_view =
        (const EnbWorldVoiceEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;

    EnbPlayerCoord_AddStress(&sub->actor_core, env_view->params_yaw->yaw_sync_param);
    return 1;
}

/* 0x0020B2B0 */
s32 EnbWorldVoiceSub_UpdateWeight(void *sub_raw, s32 flag) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    f32 weight = 1.0f;

    if (flag != 0) {
        const EnbWorldVoiceEnvView *env_view =
            (const EnbWorldVoiceEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
        weight = env_view->params_blend->blend_weight;
    }
    EnbPlayerCoord_SetTimeScale(&sub->actor_core, weight);
    return 1;
}

/* 0x0020B300 */
s32 EnbWorldVoiceSub_NotifyEnter(void *sub_raw) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;

    sub->actor_core.vtable->send_msg(&sub->actor_core, 0x63, 0x004E0006U, 0, 0);
    return 1;
}

/* 0x0020B340 */
s32 EnbWorldVoiceSub_NotifyMsg(void *sub_raw, s32 msg_arg) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;

    sub->actor_core.vtable->send_msg(&sub->actor_core, 0x63, 0x004E0005U, msg_arg, 0);
    return 1;
}

/* 0x0020B380 */
void EnbWorld_SamplePadInput(void *out_input, void *world_sub) {
    const EnbWorldVoiceCtrlObj *sub = (const EnbWorldVoiceCtrlObj *)world_sub;
    void *pad_cfg = enb_world_voice_select_pad_cfg(sub);

    EnbPadAdapter_SampleAndDispatch(out_input, (s32)(s8)gEnbGp_State_66, pad_cfg);
}

/* 0x0020B4A0 */
s32 EnbFieldEntity_IsActiveReady(void *entity) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)entity;

    return EnbWorldCamCtrl_IsReady(sub->cam_ctrl_obj);
}

/* 0x0020B4B0 */
void EnbWorldVoiceSub_UpdateWorldPose(void *sub_raw) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;

    EnbGhostModelNode_StepPose(&sub->render_body, &sub->pose_owner->eye_base);
}

/* 0x0020B4C0 */
void EnbWorldVoiceSub_ResetState(void *sub_raw, void *pos_arg, const f32 *angle_ptr) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    f32 angle = *angle_ptr;

    EnbPlayerCoord_InitTransform(&sub->actor_core, pos_arg, &angle);
    EnbWorldVoiceSub_UpdateWorldPose(sub);
    EnbHelmetRenderUnit_ResetHeadAngles(&sub->extra_unit);
    EnbGhostModelBind_InitSmoothers(&sub->model_bind);
    EnbMonitorCamInput_Reset(sub->cam_input);
    sub->voice_state = 0;
}

/* 0x0020B520 */
void EnbWorldVoiceSub_ComputeViewRay(EnbVec4f *out_vecs2, void *sub_raw, f32 eye_drop) {
    const EnbWorldVoiceCtrlObj *sub = (const EnbWorldVoiceCtrlObj *)sub_raw;
    const EnbWorldVoiceEnvView *env_view =
        (const EnbWorldVoiceEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    EnbMat44 rot_mat;
    EnbVec4f local_dir;
    EnbVec4f world_offset;
    f32 forward_x;
    f32 forward_y;
    f32 forward_z;
    f32 len;
    f32 forward_scale;

    sceVu0UnitMatrix(&rot_mat);
    sceVu0RotMatrixX(&rot_mat, &rot_mat, sub->pose_state.view_pitch);
    sceVu0RotMatrixY(&rot_mat, &rot_mat, enb_world_voice_wrap_angle_pi(sub->pose_state.view_yaw));

    local_dir.x = 0.0f;
    local_dir.y = 0.0f;
    local_dir.z = env_view->params_cam->view_dist;
    local_dir.w = 1.0f;
    enb_world_voice_vu0_apply_matrix(&world_offset, &rot_mat, &local_dir);

    out_vecs2[0].x = sub->pose_state.eye_base.x + world_offset.x;
    out_vecs2[0].y = (sub->pose_state.eye_base.y + world_offset.y) - eye_drop;
    out_vecs2[0].z = sub->pose_state.eye_base.z + world_offset.z;
    out_vecs2[0].w = 1.0f;

    forward_x = rot_mat.m[2][0];
    forward_y = rot_mat.m[2][1];
    forward_z = rot_mat.m[2][2];
    len = sqrtf((forward_x * forward_x) + (forward_y * forward_y) + (forward_z * forward_z));
    if (len > 0.0f) {
        forward_x /= len;
        forward_y /= len;
        forward_z /= len;
    }

    forward_scale = env_view->params_cam->forward_scale;
    out_vecs2[1].x = forward_x * forward_scale;
    out_vecs2[1].y = forward_y * forward_scale;
    out_vecs2[1].z = forward_z * forward_scale;
    out_vecs2[1].w = 1.0f;
}

/* 0x0020B7E0 */
void EnbWorldVoiceSub_EnterScene(void *sub_raw, void *scene_raw) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    EnbGhostSceneState *scene = (EnbGhostSceneState *)scene_raw;
    EnbSpanFrustumState frustum;

    EnbVisionFrustum_Construct(&frustum, 0.0f);
    EnbDrawTargetPool_CopyFrustumView((EnbDrawTargetPool *)scene->target_pool, &frustum);
    EnbVisionFrustum_Destroy(&frustum, -1);
    EnbPlayerCoord_ResetMotionState(&sub->actor_core);
    sub->los_hit_obj = NULL;
    sub->los_hit_flag = 0U;
    sub->voice_cue_id = 0U;
    sub->voice_cue_weight = 0.0f;
    EnbGhostActor_StepSlot20(sub);
}

/* 0x0020B860 */
void EnbWorldVoiceSub_SpawnAtFacing(void *sub_raw, void *scene_raw) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    f32 yaw;

    sub->ctrl_lock = 1U;
    yaw = enb_world_voice_wrap_angle_pi(
        Crt_InternalHelper_763(sub->pose_state.spawn_dir.x, sub->pose_state.spawn_dir.z));
    EnbWorldVoiceSub_ResetState(sub, &sub->pose_state.eye_base, &yaw);
    EnbPlayerCoord_BindTargetNode(&sub->actor_core, scene_raw);
}

/* 0x0020B970 */
s32 EnbWorldVoiceSub_DispatchRelay(void *sub_raw, s32 a1, s32 a2, s32 a3, s32 a4) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    EnbWorldVoiceRelayHost *relay = (EnbWorldVoiceRelayHost *)sub->relay_obj;

    if (relay != NULL && relay->vtable->dispatch_check(relay) != 0) {
        return 1;
    }
    return Crt_PureVirtualCallTrap(sub, a1, a2, a3, a4);
}

/* 0x0020BA00 */
void *EnbWorldVoiceSub_GetRelay70(void *sub_raw) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;

    return sub->relay_obj;
}

/* 0x0020BA10 */
void EnbWorldVoiceSub_TriggerCue(void *voice_sub, s32 cue_id, f32 param) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)voice_sub;
    const EnbWorldVoicePoseState *owner;

    if (param <= 0.0f) {
        sub->voice_cue_id = 0U;
        sub->voice_cue_weight = 0.0f;
        return;
    }

    owner = sub->pose_owner;
    sub->voice_cue_id = (u8)cue_id;
    sub->voice_cue_pos.x = owner->eye_base.x;
    sub->voice_cue_pos.y = owner->eye_base.y;
    sub->voice_cue_pos.z = owner->eye_base.z;
    sub->voice_cue_pos.w = 1.0f;
    sub->voice_cue_timer = 100.0f;
    sub->voice_cue_limit = 100.0f;
    sub->voice_cue_weight = param;
}

/* 0x0020BA70 */
void EnbWorldVoiceSub_ApplyEnv(void *voice_sub, void *env_args) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)voice_sub;
    f32 env_scale = 1.0f;

    if (sub->voice_state != 0) {
        const EnbWorldVoiceEnvView *env_view =
            (const EnbWorldVoiceEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
        env_scale = env_view->params_blend->env_scale;
    }
    EnbPlayerCoord_AccumVisionStress(&sub->actor_core, env_args, env_scale);
}

/* 0x0020BAA0 */
void EnbWorldVoiceSub_PushEchoPos(void *voice_sub, const void *pos_vec) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)voice_sub;

    EnbPlayerCoord_FaceTargetPoint(&sub->actor_core, pos_vec);
}

/* 0x0020BAB0 */
void EnbWorld_SetControlLock(void *world_sub, s32 lock_flag) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)world_sub;

    sub->ctrl_lock = (u8)lock_flag;
    EnbMonitorCamInput_Reset(sub->cam_input);
}

/* 0x0020BAC0 */
void EnbWorldVoiceSub_InvokeCallbacks(void *sub_raw, f32 dt) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    const u8 *src_ptmf = (sub->voice_state <= 0)
        ? (const u8 *)kEnbRoData_Table_828
        : (const u8 *)kEnbRoData_Table_829;
    u8 ptmf[12];
    s32 i;

    memcpy(ptmf, src_ptmf, sizeof(ptmf));
    sub->cb_iter_active = 1U;
    for (i = 0; i < sub->cb_count; i++) {
        CRT____ptmf_scall(sub->cb_array[i], dt, ptmf);
    }
    sub->cb_iter_active = 0U;
    EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, 6, 1);
    sub->voice_state = 2;
}

/* 0x0020BC00 */
void EnbWorldVoiceSub_GetEntranceRay(EnbVec4f *out_vecs2, void *sub_raw, f32 scale) {
    EnbMat44 ent_mat;
    f32 forward_x;
    f32 forward_y;
    f32 forward_z;
    f32 len;

    EnbMapObj_GetEntranceTransform(&ent_mat, sub_raw);
    forward_x = ent_mat.m[2][0];
    forward_y = ent_mat.m[2][1];
    forward_z = ent_mat.m[2][2];
    len = sqrtf((forward_x * forward_x) + (forward_y * forward_y) + (forward_z * forward_z));
    if (len > 0.0f) {
        forward_x /= len;
        forward_y /= len;
        forward_z /= len;
    }

    out_vecs2[0].x = ent_mat.m[3][0];
    out_vecs2[0].y = ent_mat.m[3][1];
    out_vecs2[0].z = ent_mat.m[3][2];
    out_vecs2[0].w = 1.0f;

    out_vecs2[1].x = forward_x * scale;
    out_vecs2[1].y = forward_y * scale;
    out_vecs2[1].z = forward_z * scale;
    out_vecs2[1].w = 1.0f;
}

/* 0x0020BD20 */
void EnbMapObj_GetEntranceTransform(EnbMat44 *out_mat, void *world_sub) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)world_sub;
    const EnbWorldVoiceEnvView *env_view =
        (const EnbWorldVoiceEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    EnbVec4f probe_pos;
    EnbVec4f ray[2];
    EnbMat44 work_mat;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz;
    f32 pitch;
    f32 yaw;

    EnbPlayerCoord_GetViewOrigin(&probe_pos, &sub->actor_core);
    EnbWorldVoiceSub_ComputeViewRay(ray, sub, env_view->params_cam->cam_eye_drop);

    dx = (ray[0].x + ray[1].x) - probe_pos.x;
    dy = (ray[0].y + ray[1].y) - probe_pos.y;
    dz = (ray[0].z + ray[1].z) - probe_pos.z;
    horiz = sqrtf((dx * dx) + (dz * dz));

    sceVu0CopyMatrix(&work_mat, (const void *)kEnbStr_EmptySceneName);

    pitch = enb_world_voice_wrap_angle_pi(Crt_InternalHelper_763(-dy, horiz));
    sceVu0RotMatrixX(&work_mat, &work_mat, pitch);

    yaw = enb_world_voice_wrap_angle_pi(Crt_InternalHelper_763(dx, dz));
    sceVu0RotMatrixY(&work_mat, &work_mat, yaw);

    work_mat.m[3][0] = probe_pos.x;
    work_mat.m[3][1] = probe_pos.y;
    work_mat.m[3][2] = probe_pos.z;
    work_mat.m[3][3] = 1.0f;

    sceVu0CopyMatrix(out_mat, &work_mat);
}

/* 0x0020BFA0 */
void EnbWorldVoiceSub_RenderStep(void *sub_raw, void *draw_target, void *camera_obj) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    EnbWorldVoiceCameraHost *cam = (EnbWorldVoiceCameraHost *)camera_obj;
    EnbGhostSceneState *scene = sub->bound_scene;
    u8 draw_mode = gEnbDebug_PlayerDrawMode;

    if (draw_mode == 0U) {
        void *cam_node = cam->vtable->query_target(cam, sub);

        if (cam_node != NULL) {
            const EnbVec3f *cam_pos = (const EnbVec3f *)((const u8 *)cam_node + 0x30);

            if (gEnbGp_State_305 == 1U) {
                EnbDrawZOrderTable_EnqueueProjected(
                    (u8 *)draw_target + 0x190,
                    3,
                    (void *)&sub->render_body.draw_sub_vtable,
                    (const EnbVec4f *)cam_pos);
            }
            if (gEnbGp_State_306 == 1U) {
                EnbShadowMapMng_AddCaster(
                    (u8 *)draw_target + 0xA0,
                    sub->shadow_caster,
                    cam_pos);
            }
            EnbHelmetSprite_SubmitProjected(
                sub->render_unit,
                draw_target,
                3,
                cam_pos,
                &sub->render_body,
                kEnbRoData_Table_809,
                &scene->tail_4e60);
        }
    } else if (draw_mode == 1U) {
        u32 color_red = (1U << 31) | 0x00FF0000U;
        u32 color_gray = (1U << 31) | 0x00808080U;
        EnbMat44 ent_mat;

        EnbGhostScene_AddEnvLightSlotA(
            draw_target,
            &sub->pose_state.light_bounds,
            &color_red,
            sub->pose_state.light_scale_y,
            sub->pose_state.light_scale_xz);
        EnbMapObj_GetEntranceTransform(&ent_mat, sub);
        EnbGhostScene_AddEnvLightSlotC(draw_target, &ent_mat, &color_gray);
    }

    if (gEnbDebug_PlayerLosVisible != 0U) {
        const EnbWorldVoiceEnvView *env_view =
            (const EnbWorldVoiceEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
        u32 los_color = (sub->los_hit_flag != 0U)
            ? ((1U << 31) | 0xFFU)
            : ((1U << 31) | 0x00808080U);
        EnbVec4f ray[2];

        EnbWorldVoiceSub_GetEntranceRay(ray, sub, env_view->params_cam->forward_scale);
        EnbGhostScene_SubmitModelSubLight(draw_target, ray, &sub->los_hit_pos, &los_color);
        EnbGhostScene_AddEnvLightSlotB(draw_target, &sub->los_hit_pos, &los_color, 0.1f);
    }

    if (sub->cam_ctrl_obj != NULL) {
        uptr query_res = (uptr)cam->vtable->query_target(cam, sub);

        if ((query_res & 0xFFU) == 1U) {
            const EnbWorldVoiceModelPos *model_pos =
                (const EnbWorldVoiceModelPos *)sub->anim_ctrl.matrix_array.matrices;

            EnbWorldCamCtrl_ApplyMtx(sub->cam_ctrl_obj, &model_pos->cam_mtx_4c0);
            EnbDrawTargetPool_CopyFrustumView(
                (EnbDrawTargetPool *)scene->target_pool,
                &sub->cam_ctrl_obj->frustum_30);
        }
    }
}
