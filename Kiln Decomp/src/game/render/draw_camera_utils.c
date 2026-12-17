/* Draw camera initialization, matrix construction, and fog projection scaling. */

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
#include "render/draw_camera_utils.h"

/* 0x001382E0 */
f32 EnbRender_CalcFogProjScale(const void *proj_obj) {
    const EnbDrawCamera *cam = proj_obj;
    f32 tan_half_fov;

    if (cam->view_scale == 1.0f) {
        return 0.0f;
    }

    tan_half_fov = CRT__tanf(cam->fov_rad / 2.0f);
    return (cam->view_scale - 1.0f) / tan_half_fov;
}

/* 0x00138360 */
void EnbDrawCamera_BuildMatrix(void *cam_raw) {
    EnbDrawCamera *cam = cam_raw;
    sceVu0CameraMatrix(cam->cam_mat.m, cam->view_mat.m[3], cam->view_mat.m[2], cam->view_mat.m[1]);
}

/* 0x00138380 */
void *EnbDrawCamera_Construct(void *cam_raw) {
    EnbDrawCamera *cam = cam_raw;

    cam->fov_rad = 80.0f * kEnbMath_DegToRadF32;
    cam->aspect_scale = 1.0f;
    cam->fog_coeff = 0.94f;
    cam->viewport_cx = 2048.0f;
    cam->viewport_cy = 2048.0f;
    cam->view_scale = 1.0f;
    sceVu0UnitMatrix(cam->view_mat.m);
    sceVu0CameraMatrix(cam->cam_mat.m, cam->view_mat.m[3], cam->view_mat.m[2], cam->view_mat.m[1]);
    return cam;
}
