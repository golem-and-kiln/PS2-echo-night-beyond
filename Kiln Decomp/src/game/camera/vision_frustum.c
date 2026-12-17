/* Camera vision/projection frustum matrix and world-space corner builder. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "camera/vision_frustum.h"

static f32 enb_wrap_angle_pi(f32 angle) {
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * (f32)(s32)(angle / kEnbMath_TwoPiF32));

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static void enb_vision_transform_add(const EnbMat44 *mat, const EnbVec4f *vec, const EnbVec4f *offset, EnbVec4f *out) {
    EnbVec4f xf;

    xf.x = (mat->m[0][0] * vec->x) + (mat->m[1][0] * vec->y) + (mat->m[2][0] * vec->z) + (mat->m[3][0] * vec->w);
    xf.y = (mat->m[0][1] * vec->x) + (mat->m[1][1] * vec->y) + (mat->m[2][1] * vec->z) + (mat->m[3][1] * vec->w);
    xf.z = (mat->m[0][2] * vec->x) + (mat->m[1][2] * vec->y) + (mat->m[2][2] * vec->z) + (mat->m[3][2] * vec->w);
    out->x = offset->x + xf.x;
    out->y = offset->y + xf.y;
    out->z = offset->z + xf.z;
    out->w = 1.0f;
}

void EnbVisionFrustum_Build(EnbSpanFrustumState *frustum, const EnbVec4f *eye_pos, const EnbVec2f *rot_xy, s32 has_corners, const EnbVec4f *corner_a, const EnbVec4f *corner_b, const EnbVec4f *corner_c) {
    const void *metrics_raw = gEnbScene_DefaultEnvRootPtr->env_view->sub_metrics;
    const EnbVisionEnvMetrics *env_m = metrics_raw;
    EnbMat44 rot_x;
    EnbMat44 rot_y;
    EnbMat44 trans_eye;
    EnbMat44 trans_corner;
    EnbMat44 view_rot;
    EnbMat44 proj_local;
    EnbMat44 proj_copy;
    EnbMat44 rot_fwd_x;
    EnbMat44 rot_fwd_y;
    EnbMat44 cam_rot;
    EnbVec4f fwd_unit;
    EnbVec4f fwd_xf;
    f32 fov_deg;
    f32 near_z;
    f32 far_z;
    f32 scale_x;
    f32 scale_y;
    f32 aspect;
    f32 half_fov_rad;
    f32 tan_val;

    sceVu0UnitMatrix(rot_x.m);
    sceVu0RotMatrixX(rot_x.m, rot_x.m, -rot_xy->x);

    sceVu0UnitMatrix(rot_y.m);
    sceVu0RotMatrixY(rot_y.m, rot_y.m, -rot_xy->y);

    sceVu0UnitMatrix(trans_eye.m);
    trans_eye.m[3][0] = -eye_pos->x;
    trans_eye.m[3][1] = -eye_pos->y;
    trans_eye.m[3][2] = -eye_pos->z;
    trans_eye.m[3][3] = 1.0f;

    sceVu0UnitMatrix(trans_corner.m);
    if (has_corners != 0) {
        trans_corner.m[3][0] = -corner_a->x;
        trans_corner.m[3][1] = -corner_a->y;
        trans_corner.m[3][2] = -corner_a->z;
        trans_corner.m[3][3] = 1.0f;
    }

    sceVu0MulMatrix(view_rot.m, rot_y.m, trans_eye.m);
    sceVu0MulMatrix(view_rot.m, rot_x.m, view_rot.m);
    sceVu0MulMatrix(frustum->inv_view_mat.m, trans_corner.m, view_rot.m);

    fov_deg = env_m->fov_deg;
    aspect = env_m->aspect;
    scale_x = env_m->scale_x;
    scale_y = env_m->scale_y;
    near_z = env_m->near_z;
    far_z = env_m->far_z;

    half_fov_rad = ((3.1415927f * fov_deg) / 180.0f) / 2.0f;
    sceVu0UnitMatrix(proj_local.m);
    tan_val = CRT__tanf(half_fov_rad);
    proj_local.m[0][0] = scale_x / (aspect * tan_val);

    tan_val = CRT__tanf(half_fov_rad);
    proj_local.m[1][1] = scale_y / tan_val;
    proj_local.m[2][0] = near_z;
    proj_local.m[2][1] = far_z;
    proj_local.m[2][2] = 1.0f;

    sceVu0CopyMatrix(proj_copy.m, proj_local.m);
    sceVu0CopyMatrix(frustum->proj_mat.m, proj_copy.m);
    sceVu0MulMatrix(frustum->view_proj_mat.m, frustum->proj_mat.m, frustum->inv_view_mat.m);

    sceVu0UnitMatrix(rot_fwd_x.m);
    sceVu0RotMatrixX(rot_fwd_x.m, rot_fwd_x.m, rot_xy->x);
    sceVu0UnitMatrix(rot_fwd_y.m);
    sceVu0RotMatrixY(rot_fwd_y.m, rot_fwd_y.m, rot_xy->y);

    if (has_corners != 0) {
        EnbVec4f origin_pt;

        sceVu0MulMatrix(cam_rot.m, rot_fwd_y.m, rot_fwd_x.m);
        enb_vision_transform_add(&cam_rot, corner_b, eye_pos, &frustum->world_corner_a);

        origin_pt.x = frustum->origin_150.x;
        origin_pt.y = frustum->origin_150.y;
        origin_pt.z = frustum->origin_150.z;
        origin_pt.w = 1.0f;
        enb_vision_transform_add(&cam_rot, &origin_pt, eye_pos, &frustum->world_corner_b);
        enb_vision_transform_add(&cam_rot, corner_c, eye_pos, &frustum->world_corner_c);
    } else {
        frustum->world_corner_a.x = eye_pos->x;
        frustum->world_corner_a.y = eye_pos->y;
        frustum->world_corner_a.z = eye_pos->z;
        frustum->world_corner_a.w = 1.0f;

        frustum->world_corner_b.x = eye_pos->x;
        frustum->world_corner_b.y = eye_pos->y;
        frustum->world_corner_b.z = eye_pos->z;
        frustum->world_corner_b.w = 1.0f;

        frustum->world_corner_c.x = eye_pos->x;
        frustum->world_corner_c.y = eye_pos->y;
        frustum->world_corner_c.z = eye_pos->z;
        frustum->world_corner_c.w = 1.0f;
    }

    sceVu0UnitMatrix(rot_fwd_x.m);
    sceVu0RotMatrixX(rot_fwd_x.m, rot_fwd_x.m, rot_xy->x);
    sceVu0UnitMatrix(rot_fwd_y.m);
    sceVu0RotMatrixY(rot_fwd_y.m, rot_fwd_y.m, rot_xy->y);
    sceVu0MulMatrix(cam_rot.m, rot_fwd_y.m, rot_fwd_x.m);

    fwd_unit.x = 0.0f;
    fwd_unit.y = 0.0f;
    fwd_unit.z = 1.0f;
    fwd_unit.w = 0.0f;
    fwd_xf.x = (cam_rot.m[0][0] * fwd_unit.x) + (cam_rot.m[1][0] * fwd_unit.y) + (cam_rot.m[2][0] * fwd_unit.z) + (cam_rot.m[3][0] * fwd_unit.w);
    fwd_xf.y = (cam_rot.m[0][1] * fwd_unit.x) + (cam_rot.m[1][1] * fwd_unit.y) + (cam_rot.m[2][1] * fwd_unit.z) + (cam_rot.m[3][1] * fwd_unit.w);
    fwd_xf.z = (cam_rot.m[0][2] * fwd_unit.x) + (cam_rot.m[1][2] * fwd_unit.y) + (cam_rot.m[2][2] * fwd_unit.z) + (cam_rot.m[3][2] * fwd_unit.w);

    frustum->axis_vec.x = fwd_xf.x;
    frustum->axis_vec.y = fwd_xf.y;
    frustum->axis_vec.z = fwd_xf.z;
    frustum->axis_w = 1.0f;
}

void EnbVisionFrustum_BuildFromPresetCorners(EnbSpanFrustumState *frustum, const EnbVec4f *eye_pos, const EnbVec2f *rot_xy, s32 has_corners, s32 use_preset_corners) {
    EnbVec4f corner_a;
    EnbVec4f corner_b;
    EnbVec4f corner_c;

    corner_a.w = 1.0f;
    corner_b.w = 1.0f;
    corner_c.w = 1.0f;

    if (use_preset_corners != 0) {
        const void *metrics_raw = gEnbScene_DefaultEnvRootPtr->env_view->sub_metrics;
        const EnbVisionEnvMetrics *env_m = metrics_raw;

        corner_a.x = env_m->default_eye.x;
        corner_a.y = env_m->default_eye.y;
        corner_a.z = env_m->default_eye.z;

        corner_b.x = frustum->anchor_140.x;
        corner_b.y = frustum->anchor_140.y;
        corner_b.z = frustum->anchor_140.z;

        corner_c.x = frustum->extent_160.x;
        corner_c.y = frustum->extent_160.y;
        corner_c.z = frustum->extent_160.z;
    } else {
        corner_a.x = frustum->origin_150.x;
        corner_a.y = frustum->origin_150.y;
        corner_a.z = frustum->origin_150.z;

        corner_b.x = frustum->origin_150.x;
        corner_b.y = frustum->origin_150.y;
        corner_b.z = frustum->origin_150.z;

        corner_c.x = frustum->extent_160.x;
        corner_c.y = frustum->extent_160.y;
        corner_c.z = frustum->extent_160.z;
    }

    EnbVisionFrustum_Build(frustum, eye_pos, rot_xy, has_corners, &corner_a, &corner_b, &corner_c);
}

void EnbVisionFrustum_BuildFromMatrix(EnbSpanFrustumState *frustum, const EnbMat44 *cam_mat, s32 has_corners, s32 use_preset_corners) {
    EnbVec2f rot_xy;
    EnbVec4f eye_pos;
    f32 fx = cam_mat->m[2][0];
    f32 fy = cam_mat->m[2][1];
    f32 fz = cam_mat->m[2][2];
    f32 horiz_len;

    rot_xy.y = enb_wrap_angle_pi(CRT____ieee754_atan2f(fx, fz));
    horiz_len = CRT____ieee754_sqrtf((fx * fx) + (fz * fz));
    rot_xy.x = enb_wrap_angle_pi(CRT____ieee754_atan2f(-fy, horiz_len));

    eye_pos.x = cam_mat->m[3][0];
    eye_pos.y = cam_mat->m[3][1];
    eye_pos.z = cam_mat->m[3][2];
    eye_pos.w = cam_mat->m[3][3];

    EnbVisionFrustum_BuildFromPresetCorners(frustum, &eye_pos, &rot_xy, has_corners, use_preset_corners);
}

void *EnbVisionFrustum_Destroy(void *self_raw, s16 delete_flag) {
    EnbSpanFrustumState *frustum = self_raw;

    if (frustum != NULL) {
        frustum->vtable = kEnbVisionFrustum_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(frustum);
        }
    }
    return frustum;
}
