#include "camera/ghost_cam_ctrl.h"

#include <stdarg.h>

#include "field/ghost_scene_obj.h"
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

static f32 enb_cam_wrap_angle_rad(f32 angle) {
    f32 q = (f32)(s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * q);

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static s32 enb_cam_parse_scene_sub_id(const EnbSceneInstance *scene_inst) {
    s32 map_id = 0;
    s32 sub_id = 0;

    if (SCE__sscanf(scene_inst->id_str, kEnbStr_m_03d_02d, &map_id, &sub_id) == 2) {
        return (map_id % 100) + (sub_id * 100);
    }
    return 0;
}

/* 0x00154B10 */
void EnbGhostCamRegion_ExtractTarget(void *out_mat_raw, const void *cam_ctrl_raw) {
    const EnbGhostCamCtrl *ctrl = cam_ctrl_raw;
    EnbMat44 mat;
    f32 pitch;
    f32 yaw;

    sceVu0UnitMatrix(mat.m);
    pitch = enb_cam_wrap_angle_rad(ctrl->pitch + ctrl->axis_x_142c.output);
    sceVu0RotMatrixX(mat.m, mat.m, pitch);
    yaw = enb_cam_wrap_angle_rad(ctrl->yaw + ctrl->axis_y_1440.output);
    sceVu0RotMatrixY(mat.m, mat.m, yaw);
    mat.m[3][0] = ctrl->preset->origin.x;
    mat.m[3][1] = ctrl->preset->origin.y;
    mat.m[3][2] = ctrl->preset->origin.z;
    mat.m[3][3] = 1.0f;
    sceVu0CopyMatrix(out_mat_raw, mat.m);
}

/* 0x00154D50 */
void *EnbGhostCamCtrl_UpdateInput(void *ctrl_raw, const EnbGhostCamStickInput *input, f32 dt) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;
    f32 saved_pitch = ctrl->pitch;
    f32 saved_yaw = ctrl->yaw;
    f32 saved_fov = ctrl->fov_scale;
    f32 full_circle = 360.0f * kEnbMath_DegToRadF32;
    s32 pose_changed;
    s32 fov_changed;
    EnbMat44 cam_mat;
    EnbGhostCamRayQuery ray_query;
    s32 hit;

    if (ctrl->state_ed1 <= 0) {
        f32 turn_scale = 20.0f * kEnbMath_DegToRadF32;
        f32 next_pitch = ctrl->pitch + (turn_scale * dt * input->pitch_axis);
        f32 next_yaw;

        ctrl->pitch = *EnbMath_ClampF32Ptr(&ctrl->preset->pitch_min, &next_pitch, &ctrl->preset->pitch_max);

        next_yaw = ctrl->yaw + (turn_scale * dt * input->yaw_axis);
        ctrl->yaw = *EnbMath_ClampF32Ptr(&ctrl->preset->yaw_min, &next_yaw, &ctrl->preset->yaw_max);

        if ((ctrl->preset->yaw_max - ctrl->preset->yaw_min) >= full_circle) {
            ctrl->yaw = enb_cam_wrap_angle_rad(ctrl->yaw);
        }
    }

    {
        f32 next_fov = ctrl->fov_scale + (ctrl->fov_scale * input->zoom_axis * dt);
        ctrl->fov_scale = *EnbMath_ClampF32Ptr(&ctrl->preset->fov_min, &next_fov, &ctrl->preset->fov_max);
    }

    if (ctrl->fov_scale != saved_fov || ctrl->pitch != saved_pitch || ctrl->yaw != saved_yaw) {
        EnbWorldCore *world = gEnbWorld_ActiveInstance;
        EnbDocCore *doc_core = &world->doc_ptr->core;
        s32 packed_sub = enb_cam_parse_scene_sub_id(ctrl->scene_obj);
        EnbVec3f rot_delta;

        rot_delta.x = ctrl->pitch - ctrl->preset->default_pitch;
        rot_delta.y = ctrl->yaw - ctrl->preset->default_yaw;
        rot_delta.z = 0.0f;
        EnbDocCore_LogPoseSample(
            doc_core,
            ctrl->preset->doc_id,
            packed_sub,
            &rot_delta,
            ctrl->fov_scale - ctrl->preset->default_fov);
    }

    fov_changed = (saved_fov != ctrl->fov_scale) ? 1 : 0;
    EnbGhostCamCtrl_BindTypeMsg(ctrl, &ctrl->type_ec8, 0x65,
        (fov_changed != 0 || ctrl->pitch != saved_pitch || ctrl->yaw != saved_yaw) ? 1 : 0);

    pose_changed = (ctrl->pitch != saved_pitch || ctrl->yaw != saved_yaw) ? 1 : 0;
    EnbGhostCamCtrl_BindTypeMsg(ctrl, &ctrl->type_ecc, 0x64, pose_changed);
    if (pose_changed != 0) {
        EnbGhostScene_BroadcastMsg(ctrl->scene_obj, ctrl->preset->room_id + 90, 0x4E0001, 0);
    }

    ray_query.vtable = gEnbData_Table_161;
    ray_query.scene_obj = ctrl->scene_obj;
    ray_query.hit_dir.w = 1.0f;
    ray_query.hit_origin.w = 1.0f;
    ray_query.vec_40.w = 1.0f;
    ray_query.hit_flag = 0U;
    ray_query.hit_actor = NULL;
    ray_query.actor_override_word = 0U;
    ray_query.hit_slot_id = 1U;

    EnbGhostCamRegion_ExtractTarget(cam_mat.m, ctrl);
    hit = EnbGhostCam_RayQuery(&ray_query, cam_mat.m, ctrl->fov_scale);
    ctrl->flags_1470 = (ctrl->flags_1470 & 0xFEU) | ((u32)hit & 1U);

    if ((ctrl->flags_1470 & 1U) != 0U) {
        ctrl->ray_hit_pos.x = ray_query.hit_origin.x + ray_query.hit_dir.x;
        ctrl->ray_hit_pos.y = ray_query.hit_origin.y + ray_query.hit_dir.y;
        ctrl->ray_hit_pos.z = ray_query.hit_origin.z + ray_query.hit_dir.z;
        ctrl->ray_hit_pos.w = 1.0f;
    }

    if (ray_query.hit_actor != NULL) {
        EnbGhostActorNameVtable *actor_vt = *ray_query.hit_actor;
        EnbDebugTextWriterStorage writer;
        const char *actor_name;

        actor_vt->on_msg(ray_query.hit_actor, ctrl->preset->room_id + 90, 0x4E0002, 0, 0);
        EnbDebugTextWriter_Construct(&writer);
        actor_vt = *ray_query.hit_actor;
        actor_name = actor_vt->get_name(ray_query.hit_actor);
        EnbDebugTextWriter_DrawFormatted(&writer, kEnbStr_GhostHitPrompt, 320.0f, 240.0f, actor_name);
        EnbDebugTextWriter_Destroy(&writer, -1);
    }

    return ray_query.hit_actor;
}

/* 0x00155380 */
const char *EnbGhostCamCtrl_GetDefaultLabel(void *ctrl_raw) {
    (void)ctrl_raw;
    return kEnbStr_GhostDefaultLabel;
}

/* 0x00155390 */
void EnbGhostCamCtrl_Noop(void *ctrl_raw) {
    (void)ctrl_raw;
}

/* 0x001553A0 */
void EnbGhostCamCtrl_ApplyCamera(void *ctrl_raw, void *viewport_raw) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;
    EnbDrawViewport *viewport = viewport_raw;
    EnbDrawCamera cam;
    EnbMat44 cam_mat;
    EnbGhostEnvViewLayout *env_view;
    void *env_view_raw;
    EnbScreenTexDesc *tex;

    if (ctrl->scene_obj == NULL) {
        return;
    }

    EnbDrawCamera_Construct(&cam);
    EnbGhostCamRegion_ExtractTarget(cam_mat.m, ctrl);
    sceVu0CopyMatrix(cam.view_mat.m, cam_mat.m);
    cam.view_scale = ctrl->fov_scale;

    env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    env_view = env_view_raw;
    cam.fov_rad = env_view->cam_cfg_b4->fov_rad;
    EnbDrawCamera_BuildMatrix(&cam);
    EnbDrawViewport_ApplyCamera(viewport, &cam);

    EnbGhostScene_Render(ctrl->scene_obj, viewport_raw, &ctrl->unused_18);

    tex = viewport->tex_stack_top;
    gEnbCam_HudScreenLeft = tex->viewport_rect.x0;
    gEnbCam_HudScreenTop = tex->viewport_rect.y0;
    gEnbCam_HudScaleX = (f32)(tex->viewport_rect.x1 - tex->viewport_rect.x0) / 512.0f;
    gEnbCam_HudScaleY = (f32)(tex->viewport_rect.y1 - tex->viewport_rect.y0) / 448.0f;
    EnbSceneCamTimer_Tick(&ctrl->cam_file, viewport_raw);

    tex = viewport->tex_stack_top;
    ctrl->screen_rect = tex->viewport_rect;
    ctrl->cam_draw_28.vtable->update(&ctrl->cam_draw_28, viewport_raw);

    tex = viewport->tex_stack_top;
    EnbScreenNoiseLayer_Draw(&ctrl->cam_view_dd8, viewport_raw, &tex->viewport_rect);
}

/* 0x00155510 */
void EnbGhostCamCtrl_DrawDebugLos(void *ctrl_raw, void *viewport_raw) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;
    EnbMat44 cam_mat;
    u8 line_rgba[4];
    u8 ray_rgba[4];

    if (gEnbDebug_CameraLosVisible == 0U || (ctrl->flags_1470 & 1U) == 0U) {
        return;
    }

    EnbGhostCamRegion_ExtractTarget(cam_mat.m, ctrl);
    line_rgba[0] = 0xFFU;
    line_rgba[1] = 0x00U;
    line_rgba[2] = 0x00U;
    line_rgba[3] = 0x80U;
    EnbGhostScene_SubmitModelSubLight(viewport_raw, cam_mat.m[3], &ctrl->ray_hit_pos, line_rgba);

    ray_rgba[0] = 0xFFU;
    ray_rgba[1] = 0x00U;
    ray_rgba[2] = 0x00U;
    ray_rgba[3] = 0x80U;
    EnbGhostScene_AddEnvLightSlotB(viewport_raw, &ctrl->ray_hit_pos, ray_rgba, 0.1f);
}

/* 0x001555B0 */
void EnbGhostCamCtrl_Step(void *ctrl_raw, f32 dt) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;

    EnbSceneCamFile_Update(&ctrl->cam_file, dt);
    EnbCamAxisSmoother_Step(&ctrl->axis_x_142c, dt);
    EnbCamAxisSmoother_Step(&ctrl->axis_y_1440, dt);
    EnbScreenFilter_Step(&ctrl->cam_draw_28, dt);
    EnbGhostCamView_Step(&ctrl->cam_view_dd8, dt);

    if (ctrl->state_ed0 != 0) {
        ctrl->state_ed0 -= 1;
        if (ctrl->state_ed0 <= 0) {
            EnbScreenFilter_SyncEnvParams(&ctrl->cam_draw_28);
            ctrl->state_ed0 = 0;
            ctrl->axis_x_142c.flags &= 0xFEU;
            ctrl->axis_x_142c.timer = 0.0f;
            ctrl->axis_y_1440.flags &= 0xFEU;
            ctrl->axis_y_1440.timer = 0.0f;
        }
    }

    ctrl->state_ed1 -= 1;
    if (ctrl->state_ed1 < 0) {
        ctrl->state_ed1 = 0;
    }
}

/* 0x001556A0 */
void EnbGhostCamCtrl_ConfigureRegion(void *ctrl_raw, const void *scene_raw, const void *preset_raw) {
    const EnbGhostCamPreset *preset = preset_raw;
    EnbGhostCamCtrl *ctrl = ctrl_raw;
    const EnbSceneInstance *scene_inst = scene_raw;
    char path_buf[128];
    EnbWorldCore *world;
    EnbDocCore *doc_core;
    s32 packed_sub;
    EnbDocPoseSample pose;
    f32 full_circle = 360.0f * kEnbMath_DegToRadF32;
    EnbGhostEnvViewLayout *env_view;
    void *env_view_raw;

    EnbSceneCamFile_Clear(&ctrl->cam_file);
    ctrl->pitch = 0.0f;
    ctrl->yaw = 0.0f;
    ctrl->fov_scale = 1.0f;
    ctrl->preset = &kEnbGhostCam_DefaultPreset;
    ctrl->state_ed0 = 0;
    ctrl->state_ed1 = 0;
    ctrl->flags_1470 &= 0xFEU;
    ctrl->preset = preset;

    EnbPath128_Format(path_buf, kEnbStr_scene_s_cam_cam_02d_mnu, scene_inst->id_str, preset->room_id);
    EnbSceneCamFile_Load(&ctrl->cam_file, path_buf);

    ctrl->pitch = ctrl->preset->default_pitch;
    ctrl->yaw = ctrl->preset->default_yaw;
    ctrl->fov_scale = ctrl->preset->default_fov;

    world = gEnbWorld_ActiveInstance;
    doc_core = &world->doc_ptr->core;
    packed_sub = enb_cam_parse_scene_sub_id(scene_inst);
    EnbDocCore_GetPoseSample(&pose, doc_core, preset->doc_id, packed_sub);

    {
        f32 next_pitch = ctrl->pitch + ((0.01f * (f32)pose.rot_x_centideg) * kEnbMath_DegToRadF32);
        f32 next_yaw = ctrl->yaw + ((0.01f * (f32)pose.rot_y_centideg) * kEnbMath_DegToRadF32);
        f32 next_fov = ctrl->fov_scale + (0.01f * (f32)pose.yaw_centirad);

        ctrl->pitch = *EnbMath_ClampF32Ptr(&ctrl->preset->pitch_min, &next_pitch, &ctrl->preset->pitch_max);
        ctrl->yaw = *EnbMath_ClampF32Ptr(&ctrl->preset->yaw_min, &next_yaw, &ctrl->preset->yaw_max);
        if ((ctrl->preset->yaw_max - ctrl->preset->yaw_min) >= full_circle) {
            ctrl->yaw = enb_cam_wrap_angle_rad(ctrl->yaw);
        }
        ctrl->fov_scale = *EnbMath_ClampF32Ptr(&ctrl->preset->fov_min, &next_fov, &ctrl->preset->fov_max);
    }

    env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    env_view = env_view_raw;
    EnbScreenFilter_Init(&ctrl->cam_draw_28, env_view->cam_track_e4);
}

/* 0x00155A50 */
char *EnbPath128_Format(char *dst, const char *fmt, ...) {
    if (fmt != NULL) {
        va_list ap;
        char *end_ptr;

        va_start(ap, fmt);
        SCE__vsnprintf(dst, 0x80, fmt, ap);
        va_end(ap);
        end_ptr = EnbStr_Advance128(dst, 0x7F);
        *end_ptr = '\0';
    } else {
        char *end_ptr = EnbStr_Advance128(dst, 0);
        *end_ptr = '\0';
    }
    return dst;
}
