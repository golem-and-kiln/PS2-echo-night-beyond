/* PS2 projection matrices, camera setup, VU0/VIF lighting & matrix uploads, and cylinder/tex helpers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "render/draw_proj.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void EnbDrawProj_PushVifUnpack4(EnbGifStreamCursor *cursor, u32 vif_unpack_cmd,
                                       const EnbMat44 *mat) {
    cursor->write_ptr[0] = 0x10000004ULL;
    cursor->write_ptr[1] = (u64)vif_unpack_cmd << 32;
    cursor->write_ptr += 2;

    sceVu0CopyMatrix(cursor->write_ptr, mat);
    cursor->write_ptr += 8;
}

static u32 EnbDrawProj_CalcGuardbandAdc(const s32 *fixed_xy, const u32 *rgba_ptr, s32 z_val,
                                        u32 *adc_history) {
    u32 out_of_range = 0U;

    if (z_val < 0 || z_val >= 0x1000000 || (((u32)fixed_xy[0] | (u32)fixed_xy[1]) & 0xFFFF0000U) != 0U) {
        out_of_range = 1U;
    }
    *adc_history = (*adc_history << 1) | (out_of_range & 0xFFU);
    (void)rgba_ptr;
    return (*adc_history != 0U) ? 0x8000U : 0U;
}

static void EnbDrawProj_EmitCylinderVertex(EnbGifStreamCursor *cursor, const EnbMat44 *mvp,
                                           const EnbVec4f *pos, const u32 *rgba_ptr,
                                           u32 *adc_history) {
    EnbVec4f xf;
    s32 fixed_xy[2];
    s32 z_val;
    u32 adc_flag;
    u32 *q_words;
    f32 inv_w;
    f32 x_f;
    f32 y_f;
    f32 z_f;

    xf.x = (mvp->m[0][0] * pos->x) + (mvp->m[1][0] * pos->y) +
           (mvp->m[2][0] * pos->z) + (mvp->m[3][0] * pos->w);
    xf.y = (mvp->m[0][1] * pos->x) + (mvp->m[1][1] * pos->y) +
           (mvp->m[2][1] * pos->z) + (mvp->m[3][1] * pos->w);
    xf.z = (mvp->m[0][2] * pos->x) + (mvp->m[1][2] * pos->y) +
           (mvp->m[2][2] * pos->z) + (mvp->m[3][2] * pos->w);
    xf.w = (mvp->m[0][3] * pos->x) + (mvp->m[1][3] * pos->y) +
           (mvp->m[2][3] * pos->z) + (mvp->m[3][3] * pos->w);

    inv_w = 1.0f / xf.w;
    x_f = xf.x * inv_w * 16.0f;
    y_f = xf.y * inv_w * 16.0f;
    z_f = xf.z * inv_w * 16.0f;

    fixed_xy[0] = (s32)x_f;
    fixed_xy[1] = (s32)y_f;
    z_val = (s32)z_f;

    adc_flag = EnbDrawProj_CalcGuardbandAdc(fixed_xy, rgba_ptr, z_val, adc_history);
    {
        void *q_raw = cursor->write_ptr;
        q_words = q_raw;
    }
    q_words[0] = (u32)fixed_xy[0];
    q_words[1] = (u32)fixed_xy[1];
    q_words[2] = (u32)z_val;
    q_words[3] = adc_flag;
    cursor->write_ptr += 2;
}

static s32 EnbDrawProj_Log2Ceil(s32 dim) {
    s32 shift = 0;
    s32 bound = 1;

    while (bound < dim) {
        bound <<= 1;
        shift += 1;
    }
    return shift;
}

s32 EnbDrawViewport_SubmitDebugSlot(EnbDrawViewport *viewport, s32 slot_index,
                                    const void *render_opts, const u8 *rgba_bytes) {
    void *slot = EnbDebugDrawList_GetSlot(gEnbDraw_DebugListStorage, slot_index);
    EnbDrawLightRig saved_rig;
    s32 i;

    if (slot == NULL) {
        return 0;
    }

    for (i = 0; i < 3; i++) {
        saved_rig.dirs[i].x = viewport->light_dirs[i].x;
        saved_rig.dirs[i].y = viewport->light_dirs[i].y;
        saved_rig.dirs[i].z = viewport->light_dirs[i].z;
        saved_rig.dirs[i].w = 1.0f;
    }
    sceVu0CopyMatrix(&saved_rig.colors, viewport->light_colors);

    for (i = 0; i < 3; i++) {
        viewport->light_colors[i].x = 0.0f;
        viewport->light_colors[i].y = 0.0f;
        viewport->light_colors[i].z = 0.0f;
        viewport->light_colors[i].w = 0.0f;
    }

    viewport->ambient_color.x = (f32)rgba_bytes[0] / 255.0f;
    viewport->ambient_color.y = (f32)rgba_bytes[1] / 255.0f;
    viewport->ambient_color.z = (f32)rgba_bytes[2] / 255.0f;
    viewport->ambient_color.w = 0.5f;

    {
        const void *vp_rig_raw = viewport->light_dirs;
        EnbDrawViewport_SetLightRig(viewport, vp_rig_raw);
    }
    EnbDrawRenderTarget_SubmitSlot(slot, 4, viewport, render_opts, 1);
    EnbDrawViewport_SetLightRig(viewport, &saved_rig);
    return 1;
}

s32 EnbDrawViewport_DrawCylinder(EnbDrawViewport *viewport, const EnbMat44 *local_mat,
                                 const f32 *start_angle_ptr, const f32 *end_angle_ptr,
                                 const u32 *rgba_ptr, f32 radius, f32 half_height) {
    EnbMat44 work_mat_a;
    EnbMat44 work_mat_b;
    EnbMat44 basis_mat;
    EnbMat44 light_mat;
    EnbGifStreamCursor *cursor;
    EnbPackedWord32 col_bytes;
    EnbVec4f vert;
    f32 start_ang = *start_angle_ptr;
    f32 end_ang = *end_angle_ptr;
    f32 deg10_rad;
    f32 span;
    f32 step_rad;
    s32 steps;
    s32 pass;
    s32 i;
    s32 k;
    u32 adc_history;

    if (end_ang < start_ang) {
        return 0;
    }

    deg10_rad = 10.0f * kEnbMath_DegToRadF32;
    span = end_ang - start_ang;
    steps = (s32)(span / deg10_rad) + 1;
    step_rad = span / (f32)steps;

    cursor = viewport->gif_cursor;
    EnbVu0_CopyMat44(&work_mat_b, EnbDrawViewport_GetWorkMatrixPtr(viewport));
    EnbVu0_MulMatrices(&work_mat_b, &viewport->work_mat_120, &work_mat_b);
    EnbVu0_CopyMat44(&viewport->work_mat_160, &work_mat_b);

    EnbVu0_LoadWorkMatrix(&viewport->work_mat_160);
    EnbVu0_ApplyTransformToMat(&basis_mat, local_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&basis_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&basis_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&basis_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&basis_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);

    {
        const void *light_dirs_raw = viewport->light_dirs;
        EnbVu0_CopyMat3x3Rows(&light_mat, light_dirs_raw);
    }
    EnbVu0_MulMatrices(&work_mat_a, &basis_mat, &light_mat);
    EnbVu0_CopyMat44(&viewport->work_mat_1a0, &work_mat_a);

    col_bytes.u = *rgba_ptr;

    {
        u32 cap_qwc = (u32)(((steps + 3) << 1) + 3);

        cursor->write_ptr[0] = 0x10000000ULL | (u64)cap_qwc;
        cursor->write_ptr[1] = (u64)(0x50000000U | (cap_qwc & 0xFFFFU)) << 32;
        cursor->write_ptr += 2;

        cursor->write_ptr[0] = ((u64)0x10000000ULL << 32) | 0x01ULL;
        cursor->write_ptr[1] = 1ULL;
        cursor->write_ptr += 2;

        {
            void *rgbaq_raw = cursor->write_ptr;
            u32 *rgbaq_words = rgbaq_raw;
            rgbaq_words[0] = (u32)col_bytes.ub[0];
            rgbaq_words[1] = (u32)col_bytes.ub[1];
            rgbaq_words[2] = (u32)col_bytes.ub[2];
            rgbaq_words[3] = (u32)col_bytes.ub[3];
            cursor->write_ptr += 2;
        }
    }

    for (pass = 0; pass < 2; pass++) {
        f32 theta = (90.0f * kEnbMath_DegToRadF32) + start_ang;
        u64 fan_prim = (col_bytes.ub[3] < 0x80U) ? 0x1022C000ULL : 0x1002C000ULL;

        cursor->write_ptr[0] = (fan_prim << 32) | 0x8000ULL | (u64)(u32)(steps + 2);
        cursor->write_ptr[1] = 5ULL;
        cursor->write_ptr += 2;

        adc_history = 0U;
        vert.x = 0.0f;
        vert.y = (f32)(-pass) * half_height;
        vert.z = 0.0f;
        vert.w = 1.0f;
        EnbDrawProj_EmitCylinderVertex(cursor, &viewport->work_mat_160, &vert, rgba_ptr, &adc_history);

        for (i = 0; i <= steps; i++) {
            vert.x = -radius * CRT__cosf(theta);
            vert.y = (f32)(-pass) * half_height;
            vert.z = radius * CRT__sinf(theta);
            vert.w = 1.0f;
            EnbDrawProj_EmitCylinderVertex(cursor, &viewport->work_mat_160, &vert, rgba_ptr, &adc_history);
            theta += step_rad;
        }
    }

    {
        f32 theta = (90.0f * kEnbMath_DegToRadF32) + start_ang;
        u64 strip_prim = (col_bytes.ub[3] < 0x80U) ? 0x10224000ULL : 0x10024000ULL;

        cursor->write_ptr[0] = (strip_prim << 32) | 0x8000ULL | (u64)(u32)((steps + 3) << 1);
        cursor->write_ptr[1] = 5ULL;
        cursor->write_ptr += 2;

        adc_history = 0U;
        for (k = 1; k >= 0; k--) {
            vert.x = 0.0f;
            vert.y = (f32)(-k) * half_height;
            vert.z = 0.0f;
            vert.w = 1.0f;
            EnbDrawProj_EmitCylinderVertex(cursor, &viewport->work_mat_160, &vert, rgba_ptr, &adc_history);
        }

        for (i = 0; i <= steps; i++) {
            for (k = 1; k >= 0; k--) {
                vert.x = -radius * CRT__cosf(theta);
                vert.y = (f32)(-k) * half_height;
                vert.z = radius * CRT__sinf(theta);
                vert.w = 1.0f;
                EnbDrawProj_EmitCylinderVertex(cursor, &viewport->work_mat_160, &vert, rgba_ptr, &adc_history);
            }
            theta += step_rad;
        }

        for (k = 1; k >= 0; k--) {
            vert.x = 0.0f;
            vert.y = (f32)(-k) * half_height;
            vert.z = 0.0f;
            vert.w = 1.0f;
            EnbDrawProj_EmitCylinderVertex(cursor, &viewport->work_mat_160, &vert, rgba_ptr, &adc_history);
        }
    }

    return 1;
}

void EnbDrawViewport_DrawCylinderScaled(EnbDrawViewport *viewport, const EnbVec3f *pos,
                                        const u32 *rgba_ptr, f32 scale_xz, f32 scale_y) {
    EnbMat44 mat;
    u32 color_val = *rgba_ptr;
    u8 rgba_bytes[4];

    sceVu0UnitMatrix(&mat);
    mat.m[3][0] = pos->x;
    mat.m[3][1] = pos->y;
    mat.m[3][2] = pos->z;
    mat.m[3][3] = 1.0f;

    mat.m[0][0] *= scale_xz;
    mat.m[0][1] *= scale_xz;
    mat.m[0][2] *= scale_xz;

    mat.m[1][0] *= scale_y;
    mat.m[1][1] *= scale_y;
    mat.m[1][2] *= scale_y;

    mat.m[2][0] *= scale_xz;
    mat.m[2][1] *= scale_xz;
    mat.m[2][2] *= scale_xz;

    rgba_bytes[0] = (u8)(color_val & 0xFFU);
    rgba_bytes[1] = (u8)((color_val >> 8) & 0xFFU);
    rgba_bytes[2] = (u8)((color_val >> 16) & 0xFFU);
    rgba_bytes[3] = (u8)((color_val >> 24) & 0xFFU);

    EnbDrawViewport_SubmitDebugSlot(viewport, 2, &mat, rgba_bytes);
}

void EnbDrawViewport_SetTex0Packet(EnbDrawViewport *viewport, const EnbScreenTexDesc *tex_desc) {
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    s32 log2_h = EnbDrawProj_Log2Ceil(tex_desc->height);
    s32 log2_w = EnbDrawProj_Log2Ceil(tex_desc->width);
    s32 tbp0 = (s32)(((s32)(tex_desc->tex0 & 0x1FFULL) << 13) / 256);
    s32 tbw = (s32)((tex_desc->tex0 >> 16) & 0x3FULL);
    s32 psm = (s32)((tex_desc->tex0 >> 24) & 0x3FULL);
    u64 tex0_val = ((u64)(u32)tbp0) |
                   (((u64)(u32)tbw) << 14) |
                   (((u64)(u32)psm) << 20) |
                   (((u64)(u32)log2_w) << 26) |
                   (((u64)(u32)log2_h) << 30) |
                   (0xCULL << 32);

    cursor->write_ptr[0] = 0x10000004ULL;
    cursor->write_ptr[1] = 0x50000004ULL << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = ((u64)0x10000004ULL << 32) | 0x03ULL;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0ULL;
    cursor->write_ptr[1] = ENB_GS_REG_TEXFLUSH;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x60ULL;
    cursor->write_ptr[1] = ENB_GS_REG_TEX1_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = tex0_val;
    cursor->write_ptr[1] = ENB_GS_REG_TEX0_1;
    cursor->write_ptr += 2;
}

void EnbDrawViewport_UploadAndBindTex(EnbDrawViewport *viewport,
                                      const EnbDrawTexBinding *tex_binding) {
    EnbGifStreamCursor *cursor;
    u64 tex0_val;
    u64 tex1_val;
    u8 top_byte;

    EnbGsTex_UploadImageAndClut(viewport->gif_cursor, &tex_binding->gs_tex, 1U);

    cursor = viewport->gif_cursor;
    cursor->write_ptr[0] = 0x10000004ULL;
    cursor->write_ptr[1] = 0x50000004ULL << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = ((u64)0x10000004ULL << 32) | 0x8003ULL;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0ULL;
    cursor->write_ptr[1] = ENB_GS_REG_TEXFLUSH;
    cursor->write_ptr += 2;

    tex0_val = tex_binding->gs_tex.tex0;
    top_byte = (u8)((tex0_val >> 56) & 0xFFULL);
    top_byte = (u8)((top_byte & 0x1FU) | 0x20U);
    tex0_val = (tex0_val & 0x00FFFFFFFFFFFFFFULL) | ((u64)top_byte << 56);

    {
        const u64 *tex_qwords = &tex_binding->gs_tex.tex0;
        tex1_val = tex_qwords[1];
    }

    cursor->write_ptr[0] = tex1_val;
    cursor->write_ptr[1] = ENB_GS_REG_TEX1_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = tex0_val;
    cursor->write_ptr[1] = ENB_GS_REG_TEX0_1;
    cursor->write_ptr += 2;
}

void EnbDrawViewport_SetLightRig(EnbDrawViewport *viewport, const EnbDrawLightRig *light_rig) {
    EnbMat44 rot_mat;
    EnbMat44 trans_mat;
    s32 i;

    for (i = 0; i < 3; i++) {
        viewport->light_dirs[i].x = light_rig->dirs[i].x;
        viewport->light_dirs[i].y = light_rig->dirs[i].y;
        viewport->light_dirs[i].z = light_rig->dirs[i].z;
        viewport->light_dirs[i].w = 1.0f;
    }

    sceVu0CopyMatrix(viewport->light_colors, &light_rig->colors);
    EnbDrawProj_PushVifUnpack4(viewport->gif_cursor, 0x6C04003BU, &light_rig->colors);

    {
        EnbGifStreamCursor *cursor = viewport->gif_cursor;
        cursor->write_ptr[0] = 0x10000004ULL;
        cursor->write_ptr[1] = 0x6C040038ULL << 32;
        cursor->write_ptr += 2;
        EnbMat44_ConstructSelf(&rot_mat);

        {
            const void *rig_mat_raw = light_rig;
            EnbDrawMat_Copy3x3ZeroRow3(rig_mat_raw, &rot_mat);
        }
        EnbVu0_ApplyTransformToMat(&trans_mat, &rot_mat);

        sceVu0CopyMatrix(cursor->write_ptr, &trans_mat);
        cursor->write_ptr += 8;
    }
}

void EnbDrawMat_Copy3x3ZeroRow3(const EnbMat44 *src, EnbMat44 *dst) {
    s32 r;
    s32 c;

    for (r = 0; r < 3; r++) {
        for (c = 0; c < 4; c++) {
            dst->m[r][c] = src->m[r][c];
        }
    }
    dst->m[3][0] = 0.0f;
    dst->m[3][1] = 0.0f;
    dst->m[3][2] = 0.0f;
    dst->m[3][3] = 0.0f;
}

void EnbDrawViewport_UpdateProjection(EnbDrawViewport *viewport, f32 fog_x, f32 fog_y, f32 fog_z) {
    EnbMat44 cam_copy;
    EnbMat44 view_scale_mat;
    EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    void *sys_raw = gEnbScene_MapEnvSystemPtr;
    EnbDrawCore *draw_core = sys_raw;
    void *root_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    EnbDrawEnvView *env_view = root_view_raw;
    EnbDrawEnvSub *env_sub = env_view->sub_view;
    f32 fov_tan;
    f32 aspect_inv;
    f32 cx;
    f32 cy;

    cur_tex->origin_pos.x = fog_x;
    cur_tex->origin_pos.y = fog_y;
    cur_tex->origin_pos.z = fog_z;

    sceVu0CopyMatrix(&cam_copy, &viewport->camera.cam_mat);
    EnbDrawProj_PushVifUnpack4(viewport->gif_cursor, 0x6C040000U, &cam_copy);

    fov_tan = CRT__tanf(viewport->camera.fov_rad * 0.5f);
    aspect_inv = 1.0f / draw_core->aspect_ratio;
    cx = EnbBits_U32ToF32(0x3F70A3D7U) * aspect_inv * viewport->camera.aspect_scale;
    cy = 1.0f * viewport->camera.fog_coeff;

    EnbDrawProjection_BuildMatrices(&viewport->view_mat, &viewport->proj_mat, &viewport->screen_mat,
                                    256.0f / fov_tan, cx, cy,
                                    viewport->camera.viewport_cx, viewport->camera.viewport_cy,
                                    (f32)env_sub->screen_width,
                                    (f32)env_sub->screen_height * draw_core->aspect_ratio,
                                    0.0f, EnbBits_U32ToF32(0x477FFF00U),
                                    env_sub->near_z, env_sub->far_z);

    sceVu0UnitMatrix(&view_scale_mat);
    view_scale_mat.m[0][0] = viewport->camera.view_scale;
    view_scale_mat.m[1][1] = viewport->camera.view_scale;
    sceVu0MulMatrix(&viewport->view_mat, &viewport->view_mat, &view_scale_mat);
    EnbDrawProj_PushVifUnpack4(viewport->gif_cursor, 0x6C040004U, &viewport->view_mat);

    sceVu0MulMatrix(&viewport->view_proj_mat, &viewport->view_mat, &cam_copy);
    EnbDrawProj_PushVifUnpack4(viewport->gif_cursor, 0x6C040008U, &viewport->view_proj_mat);

    sceVu0MulMatrix(&viewport->world_screen_mat, &viewport->proj_mat, &cam_copy);
}

void EnbDrawProjection_BuildMatrices(EnbMat44 *view_out, EnbMat44 *proj_out, EnbMat44 *screen_out,
                                     f32 scale, f32 cx, f32 cy, f32 center_x, f32 center_y,
                                     f32 clip_w, f32 clip_h, f32 fog_min,
                                     f32 z_max, f32 near_z, f32 far_z) {
    EnbMat44 tmp_mat;
    f32 half_w = (near_z * clip_w) / scale;
    f32 half_h = (near_z * clip_h) / scale;
    f32 z_span = far_z - near_z;
    f32 neg_zmax = -z_max;

    sceVu0UnitMatrix(view_out);
    view_out->m[0][0] = scale;
    view_out->m[1][1] = scale;
    view_out->m[2][2] = 0.0f;
    view_out->m[2][3] = 1.0f;
    view_out->m[3][2] = 1.0f;
    view_out->m[3][3] = 0.0f;

    sceVu0UnitMatrix(&tmp_mat);
    tmp_mat.m[0][0] = cx;
    tmp_mat.m[1][1] = cy;
    tmp_mat.m[2][2] = (far_z * near_z * (z_max - fog_min)) / z_span;
    tmp_mat.m[3][0] = center_x;
    tmp_mat.m[3][1] = center_y;
    tmp_mat.m[3][2] = ((far_z * fog_min) - (z_max * near_z)) / z_span;
    sceVu0MulMatrix(view_out, &tmp_mat, view_out);

    sceVu0UnitMatrix(proj_out);
    proj_out->m[0][0] = (2.0f * near_z) / (half_w + half_w);
    proj_out->m[1][1] = (2.0f * near_z) / (half_h + half_h);
    proj_out->m[2][2] = (far_z + near_z) / z_span;
    proj_out->m[2][3] = 1.0f;
    proj_out->m[3][2] = (-2.0f * near_z * far_z) / z_span;
    proj_out->m[3][3] = 0.0f;

    sceVu0UnitMatrix(screen_out);
    screen_out->m[0][0] = (half_w * (scale * cx)) / near_z;
    screen_out->m[1][1] = (half_h * (scale * cy)) / near_z;
    screen_out->m[2][2] = (neg_zmax + fog_min) / 2.0f;
    screen_out->m[3][0] = center_x;
    screen_out->m[3][1] = center_y;
    screen_out->m[3][2] = (z_max + fog_min) / 2.0f;
    screen_out->m[3][3] = 1.0f;
}

void EnbDrawViewport_ApplyCamera(EnbDrawViewport *viewport, const EnbDrawCamera *cam) {
    viewport->camera.fov_rad = cam->fov_rad;
    viewport->camera.aspect_scale = cam->aspect_scale;
    viewport->camera.fog_coeff = cam->fog_coeff;
    viewport->camera.viewport_cx = cam->viewport_cx;
    viewport->camera.viewport_cy = cam->viewport_cy;
    viewport->camera.view_scale = cam->view_scale;

    sceVu0CopyMatrix(&viewport->camera.view_mat, &cam->view_mat);
    sceVu0CopyMatrix(&viewport->camera.cam_mat, &cam->cam_mat);

    {
        const EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
        EnbDrawViewport_UpdateProjection(viewport, cur_tex->origin_pos.x,
                                         cur_tex->origin_pos.y, cur_tex->origin_pos.z);
    }
    EnbVu0_LoadMatrix(&viewport->view_proj_mat);
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
