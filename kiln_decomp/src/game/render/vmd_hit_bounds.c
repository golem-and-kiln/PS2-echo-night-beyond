/* VMD hit-bounds and effect-pass GS packet emission and dry-run sizing helpers. */

#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "render/vmd_effect_group.h"
#include "render/vmd_hit_bounds.h"

static void enb_hit_push_qword(EnbGifStreamCursor *cursor, u64 low, u64 high) {
    u64 *wp = cursor->write_ptr;

    wp[0] = low;
    wp[1] = high;
    cursor->write_ptr = wp + 2;
}

static void enb_hit_push_u64(EnbGifStreamCursor *cursor, u64 value) {
    u64 *wp = cursor->write_ptr;

    wp[0] = value;
    cursor->write_ptr = wp + 1;
}

static void enb_hit_push_vec4f(EnbGifStreamCursor *cursor, const EnbVec4f *vec) {
    void *dst_raw = cursor->write_ptr;
    EnbVec4f *dst = dst_raw;

    *dst = *vec;
    cursor->write_ptr += 2;
}

static void enb_hit_push_mat44(EnbGifStreamCursor *cursor, const EnbMat44 *mat) {
    void *dst_raw = cursor->write_ptr;
    EnbMat44 *dst = dst_raw;

    *dst = *mat;
    cursor->write_ptr += 8;
}

static void enb_hit_push_s32_quad(EnbGifStreamCursor *cursor, s32 v0, s32 v1, s32 v2, s32 v3) {
    s32 vals[4];

    vals[0] = v0;
    vals[1] = v1;
    vals[2] = v2;
    vals[3] = v3;
    CRT__memcpy(cursor->write_ptr, vals, sizeof(vals));
    cursor->write_ptr += 2;
}

static void enb_hit_emit_light_setup_common(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    f32 scale_a,
    f32 scale_b,
    u8 flag_a,
    u8 flag_b,
    const void *light_src_raw,
    const EnbVmdHitBssTargets *bss) {
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    EnbVec4f vec_data;
    EnbVec3f scaled_pos;
    EnbVec4f local_pos;
    EnbVec4f world_pos;
    EnbVec4f light_dir0;
    EnbMat44 mat_dirs;
    EnbMat44 mat_spec_dirs;
    EnbMat44 mat_light_cols;
    EnbMat44 mat_spec_cols;
    void * const *shadow_lights = NULL;
    const void *packed_raw;
    const s16 *packed_vec;
    s32 i;

    if (ctrl->render_state_20 != (u32)gEnbVmd_LastUploadedTexGroup) {
        enb_hit_push_qword(cursor, 0x50000000ULL | ((u64)ctrl->render_state_20 << 32), 0ULL);
        gEnbVmd_LastUploadedTexGroup = (s32)ctrl->render_state_20;
    }

    EnbVmdRenderMode_SetDmaTableTag(gEnbVmd_ActiveDmaModePtr, cursor, 4);

    enb_hit_push_qword(cursor, 0x50000002ULL | ((u64)ctrl->dma_prog_addr << 32), 0ULL);
    enb_hit_push_qword(cursor, 0x10000002ULL, 0x50000002ULL << 32);
    enb_hit_push_qword(cursor, 0x1000000300008001ULL, 0xEULL);
    enb_hit_push_u64(cursor, 0x50000ULL);
    enb_hit_push_u64(cursor, 0x47ULL);
    enb_hit_push_qword(cursor, 0x10000003ULL, 0x6C03003BULL << 32);

    vec_data.x = 1.0f;
    vec_data.y = 1.0f;
    vec_data.z = 1.0f;
    vec_data.w = scale_b;
    enb_hit_push_vec4f(cursor, &vec_data);

    enb_hit_push_s32_quad(cursor, (flag_a != 0U) ? 1 : 0, 0, 0, 0);

    vec_data.x = 0.0f;
    vec_data.y = 0.0f;
    vec_data.z = 0.0f;
    vec_data.w = EnbRender_CalcFogProjScale(render_ctx);
    enb_hit_push_vec4f(cursor, &vec_data);

    packed_raw = ctrl->vmd_data->header->mesh_meta;
    packed_vec = packed_raw;
    EnbVmd_ScalePackedVec3i(ctrl->vmd_data, &scaled_pos, packed_vec);
    local_pos.x = scaled_pos.x;
    local_pos.y = scaled_pos.y;
    local_pos.z = scaled_pos.z;
    local_pos.w = 1.0f;
    EnbVu0_TransformVec4(&render_ctx->view_matrix, &world_pos, &local_pos);

    light_dir0.x = 0.0f;
    light_dir0.y = 0.0f;
    light_dir0.z = 1.0f;
    light_dir0.w = 1.0f;

    if (flag_b == 0U) {
        const EnbVmdHitLightSource *src = light_src_raw;
        EnbMat44 rot_mat;
        EnbMat44 tmp_mat;
        EnbVec4f unit_z;
        EnbVec4f rotated_z;

        sceVu0UnitMatrix(rot_mat.m);
        sceVu0RotMatrixY(rot_mat.m, rot_mat.m, src->rot_y * kEnbMath_DegToRadF32);
        sceVu0RotMatrixX(rot_mat.m, rot_mat.m, src->rot_x * kEnbMath_DegToRadF32);
        sceVu0MulMatrix(tmp_mat.m, render_ctx->view_matrix.m, rot_mat.m);
        sceVu0MulMatrix(tmp_mat.m, render_ctx->proj_matrix.m, tmp_mat.m);

        unit_z.x = 0.0f;
        unit_z.y = 0.0f;
        unit_z.z = 1.0f;
        unit_z.w = 0.0f;
        EnbVu0_TransformVec4(&tmp_mat, &rotated_z, &unit_z);
        light_dir0.x = rotated_z.x;
        light_dir0.y = rotated_z.y;
        light_dir0.z = rotated_z.z;
        light_dir0.w = 1.0f;
    } else {
        shadow_lights = EnbShadow_ProjectPassVolume(render_ctx->render_target, &world_pos, &render_ctx->proj_matrix, 0.0f);
    }

    if (*bss->flag_a == 0) {
        *bss->flag_a = 1;
    }
    if (*bss->flag_b == 0) {
        *bss->flag_b = 1;
    }
    *bss->clear_words[0] = 0;
    *bss->clear_words[1] = 0;
    *bss->clear_words[2] = 0;
    *bss->clear_words[3] = 0;

    CRT__memset(&mat_dirs, 0, sizeof(mat_dirs));
    CRT__memset(&mat_spec_dirs, 0, sizeof(mat_spec_dirs));
    CRT__memset(&mat_light_cols, 0, sizeof(mat_light_cols));
    CRT__memset(&mat_spec_cols, 0, sizeof(mat_spec_cols));

    for (i = 0; i < 4; i++) {
        if (flag_b == 0U) {
            if (i == 0) {
                const EnbVmdHitLightSource *src = light_src_raw;
                s32 one_val = 1;

                mat_dirs.m[0][0] = light_dir0.x;
                mat_dirs.m[1][0] = light_dir0.y;
                mat_dirs.m[2][0] = light_dir0.z;
                mat_dirs.m[3][0] = 0.0f;
                CRT__memcpy(&mat_spec_dirs.m[0][3], &one_val, sizeof(s32));
                mat_light_cols.m[0][0] = src->ambient_spec.x * scale_a;
                mat_light_cols.m[0][1] = src->ambient_spec.y * scale_a;
                mat_light_cols.m[0][2] = src->ambient_spec.z * scale_a;
                mat_light_cols.m[0][3] = 0.0f;
                (void)gEnbVmd_EnableSpecLighting;
            }
        } else {
            const EnbVmdHitLightEntry *entry = shadow_lights[i];
            s32 one_val = 1;

            if (entry == NULL) {
                break;
            }
            mat_dirs.m[0][i] = entry->dir.x;
            mat_dirs.m[1][i] = entry->dir.y;
            mat_dirs.m[2][i] = entry->dir.z;
            mat_dirs.m[3][i] = 0.0f;
            CRT__memcpy(&mat_spec_dirs.m[i][3], &one_val, sizeof(s32));
            mat_light_cols.m[i][0] = entry->diffuse_color.x * scale_a;
            mat_light_cols.m[i][1] = entry->diffuse_color.y * scale_a;
            mat_light_cols.m[i][2] = entry->diffuse_color.z * scale_a;
            mat_light_cols.m[i][3] = 0.0f;
            if (gEnbVmd_EnableSpecLighting != 0) {
                mat_spec_cols.m[i][0] = entry->spec_color.x;
                mat_spec_cols.m[i][1] = entry->spec_color.y;
                mat_spec_cols.m[i][2] = entry->spec_color.z;
                mat_spec_cols.m[i][3] = 0.0f;
            }
        }
    }

    (void)mat_spec_cols;
    enb_hit_push_qword(cursor, 0x1000000BULL, ((u64)(0x6C0B0000U | ctrl->vu1.addr_5c)) << 32);
    for (i = 0; i < 3; i++) {
        EnbVec4f row;
        row.x = mat_dirs.m[i][0];
        row.y = mat_dirs.m[i][1];
        row.z = mat_dirs.m[i][2];
        row.w = mat_dirs.m[i][3];
        enb_hit_push_vec4f(cursor, &row);
    }
    enb_hit_push_mat44(cursor, &mat_spec_dirs);
    enb_hit_push_mat44(cursor, &mat_light_cols);

    if (memcmp(&mat_dirs, bss->mat_snapshot_a, sizeof(mat_dirs)) != 0) {
        CRT__memcpy(bss->mat_snapshot_a, &mat_dirs, sizeof(mat_dirs));
    }
    if (memcmp(&mat_light_cols, bss->mat_snapshot_b, sizeof(mat_light_cols)) == 0) {
        CRT__memcpy(bss->mat_snapshot_b, &mat_light_cols, sizeof(mat_light_cols));
    }

    ctrl->vtable->prepare_dma(ctrl, render_ctx, cursor);
    ctrl->vtable->emit_light_setup(ctrl, render_ctx, cursor, ctrl->vmd_data);
}

/* 0x001BC7C0 */
void EnbVmdHit_DrawUnitBounds(void *ctx_a, void *ctx_b, void *ctx_c, const void *color_or_scale) {
    EnbVmdCtrlObject *ctrl = ctx_a;
    EnbRenderContext *render_ctx = ctx_b;
    const EnbVec3f *color_vec = color_or_scale;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    const EnbScreenTexDesc *tex_desc;
    s32 width;
    s32 height;
    EnbVec4f vec;

    if (ctrl->vmd_data == NULL) {
        return;
    }

    EnbVmdRenderMode_SetDmaTableTag(gEnbVmd_ActiveDmaModePtr, cursor, 5);

    enb_hit_push_qword(cursor, 0x50000003ULL | ((u64)ctrl->dma_prog_addr << 32), 0ULL);
    enb_hit_push_qword(cursor, 0x10000003ULL, 0x50000003ULL << 32);
    enb_hit_push_qword(cursor, 0x1000000300008002ULL, 0xEULL);
    enb_hit_push_u64(cursor, 0x7000DULL);
    enb_hit_push_u64(cursor, 0x47ULL);
    enb_hit_push_u64(cursor, 0x37C004FC00AULL);
    enb_hit_push_u64(cursor, 0x8ULL);
    enb_hit_push_qword(cursor, 0x10000003ULL, 0x6C03003AULL << 32);

    vec.x = color_vec->x;
    vec.y = color_vec->y;
    vec.z = color_vec->z;
    vec.w = 1.0f;
    enb_hit_push_vec4f(cursor, &vec);

    tex_desc = render_ctx->clamp_ptr;
    width = tex_desc->viewport_rect.x1 - tex_desc->viewport_rect.x0;
    height = tex_desc->viewport_rect.y1 - tex_desc->viewport_rect.y0;
    if ((f32)width == 512.0f) {
        vec.x = 1.0f / 512.0f;
        vec.y = 1.0f / 512.0f;
    } else {
        vec.x = (320.0f / (f32)width) / 512.0f;
        vec.y = (224.0f / (f32)height) / 256.0f;
    }
    vec.z = 1.0f;
    vec.w = 1.0f;
    enb_hit_push_vec4f(cursor, &vec);

    vec.x = 2048.0f - (f32)(width / 2);
    vec.y = 2048.0f - (f32)(height / 2);
    vec.z = 1.0f;
    vec.w = 1.0f;
    enb_hit_push_vec4f(cursor, &vec);

    EnbVmd_RenderSubmeshFromDesc(ctrl, render_ctx, ctx_c);
    enb_hit_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
}

/* 0x001BCB30 */
void EnbVmdHit_BindMaterialGsPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat) {
    u32 vu_addr0 = ctrl->vu1.vu1_tex_addr | 0xC000U;
    EnbVec4f vec;
    s32 total_size;
    s32 aligned_size;
    s32 tbp64;
    u64 tex0_val;

    enb_hit_push_qword(cursor, 0x10000002ULL, ((u64)(0x6C020000U | vu_addr0)) << 32);
    EnbVmd_EmitFresnelParamsVector(&vec, mat);
    enb_hit_push_vec4f(cursor, &vec);
    EnbVmd_EmitSpecularColorVector(&vec, mat);
    enb_hit_push_vec4f(cursor, &vec);

    if (mat->tex_name_ptr == NULL) {
        return;
    }
    if (EnbSceneResourceDatabase_FindByStem(ctrl->render_opts_arg, *mat->tex_name_ptr, NULL) == NULL) {
        return;
    }

    {
        u32 vu_addr1 = ctrl->vu1.vu1_tex_alt1_addr | 0xC000U;
        enb_hit_push_qword(cursor, 0x10000006ULL, ((u64)(0x6C060000U | vu_addr1)) << 32);
    }

    enb_hit_push_qword(cursor, 0x8005ULL | (0x10000006ULL << 32), 0xEULL);

    total_size = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    total_size += (s32)(EnbGs_CalcColorBufferSize(512U, 448U, 0U) * 2U);
    total_size += (s32)EnbGs_CalcColorBufferSize(256U, 224U, 0U);
    total_size += (s32)EnbGs_CalcDepthBufferSize(256U, 224U, 0x3AU);

    enb_hit_push_u64(cursor, 0ULL);
    enb_hit_push_u64(cursor, 0x3FULL);
    enb_hit_push_u64(cursor, 0x60ULL);
    enb_hit_push_u64(cursor, 0x14ULL);

    aligned_size = (((total_size + 0x1FFF) >= 0) ? ((total_size + 0x1FFF) >> 13) : ((total_size + 0x3FFE) >> 13)) << 13;
    tbp64 = ((aligned_size + 0xFF) >= 0) ? ((aligned_size + 0xFF) >> 8) : ((aligned_size + 0x1FE) >> 8);
    tex0_val = (u64)(u32)tbp64 | 0x0000000E24014000ULL;

    enb_hit_push_u64(cursor, tex0_val);
    enb_hit_push_u64(cursor, 0x6ULL);
    enb_hit_push_u64(cursor, 0ULL);
    enb_hit_push_u64(cursor, 0x42ULL);
    enb_hit_push_u64(cursor, (mat->fade_disable_flag != 0U) ? 0x5CULL : 0x1CULL);
    enb_hit_push_u64(cursor, 0ULL);
}

/* 0x001BCDF0 */
s32 EnbVmdHit_CalcPacketSize(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts, s32 max_bytes) {
    EnbVmdCtrlObject dry_ctrl;
    const void *base_vt = kEnbSceneVmdEffect_BaseVtable;
    const void *base_vmd_vt = kEnbVmdTempObject_Vtable;
    const void *buf_vt = kEnbPrintOwnedBufSub_Vtable;
    s32 size_bytes;

    (void)ctrl;
    (void)max_bytes;

    CRT__memset(&dry_ctrl, 0, sizeof(dry_ctrl));
    dry_ctrl.vtable = base_vmd_vt;
    dry_ctrl.scratch_buf_38.vtable = buf_vt;
    EnbVmd_InitDefaultRenderOpts(&dry_ctrl.vu1);
    dry_ctrl.dry_run_flag = 1U;
    if (dry_ctrl.vtable != NULL && dry_ctrl.vtable->reset_state != NULL) {
        dry_ctrl.vtable->reset_state(&dry_ctrl);
    }
    dry_ctrl.vtable = base_vt;

    size_bytes = EnbVmd_CalcPacketSizeForCtrl(&dry_ctrl, model_pos, render_opts);
    dry_ctrl.vtable = base_vt;
    EnbVmdObject_Destroy(&dry_ctrl, 0);
    return size_bytes;
}

/* 0x001BCF10 */
void EnbVmdHit_SubmitAltBoundsPass(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *sort_owner,
    void *sort_head,
    void *sort_tail,
    void *bone_mats,
    s32 mat_count,
    s32 mesh_idx) {
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *ghost_env = env_raw;
    EnbVmdHitBssTargets bss;

    if (gEnbVmd_UseBatchPassFlag != 0) {
        EnbVmd_EmitBoneTransformVectors(ctrl, cursor);
    }

    if (ctrl->vmd_data == NULL) {
        return;
    }

    bss.flag_a = &gEnbBss_Buffer_222;
    bss.flag_b = &gEnbBss_Buffer_228;
    bss.clear_words[0] = &gEnbBss_Buffer_224;
    bss.clear_words[1] = &gEnbBss_Buffer_225;
    bss.clear_words[2] = &gEnbBss_Buffer_226;
    bss.clear_words[3] = &gEnbBss_Buffer_227;
    bss.mat_snapshot_a = gEnbBss_Buffer_223;
    bss.mat_snapshot_b = gEnbBss_Buffer_229;

    enb_hit_emit_light_setup_common(
        ctrl,
        render_ctx,
        gEnbBss_Buffer_210,
        gEnbBss_Buffer_211,
        (gEnbBss_Buffer_212 != 0U) ? 1U : 0U,
        gEnbBss_Buffer_213,
        ghost_env->filter_cfg_94,
        &bss);

    EnbVmd_EmitHudPass(ctrl, render_ctx, sort_owner, sort_head, sort_tail, bone_mats, mat_count, mesh_idx);
    enb_hit_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
}

/* 0x001BD7C0 */
void EnbVmdHit_SubmitBoundsPass(
    void *ctx_a,
    void *ctx_b,
    s32 word_a,
    s32 word_b,
    const void *hit_state,
    s32 flag_a,
    s32 flag_b,
    f32 scale_a,
    f32 scale_b) {
    EnbVmdCtrlObject *ctrl = ctx_a;
    EnbRenderContext *render_ctx = ctx_b;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    void *bone_mats = NULL;
    uintptr_t bone_addr = (uintptr_t)(u32)word_a;
    EnbVmdHitBssTargets bss;

    CRT__memcpy(&bone_mats, &bone_addr, sizeof(bone_mats));

    gEnbBss_Buffer_210 = scale_a;
    gEnbBss_Buffer_211 = scale_b;
    gEnbBss_Buffer_212 = (u8)flag_a;
    gEnbBss_Buffer_213 = (u8)flag_b;

    if (ctrl->vmd_data == NULL) {
        return;
    }

    bss.flag_a = &gEnbBss_Buffer_214;
    bss.flag_b = &gEnbBss_Buffer_220;
    bss.clear_words[0] = &gEnbBss_Buffer_216;
    bss.clear_words[1] = &gEnbBss_Buffer_217;
    bss.clear_words[2] = &gEnbBss_Buffer_218;
    bss.clear_words[3] = &gEnbBss_Buffer_219;
    bss.mat_snapshot_a = gEnbBss_Buffer_215;
    bss.mat_snapshot_b = gEnbBss_Buffer_221;

    enb_hit_emit_light_setup_common(
        ctrl,
        render_ctx,
        scale_a,
        scale_b,
        (((u32)flag_a & 0xFFU) == 1U) ? 1U : 0U,
        (u8)((u32)flag_b & 0xFFU),
        hit_state,
        &bss);

    EnbVmd_RenderSubmeshPass(ctrl, render_ctx, bone_mats, word_b);
    enb_hit_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
}

/* 0x001BE030 */
void EnbVmdEffect_PreloadTextures(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor) {
    const void *hdr_raw;
    const EnbVmdHeaderExt *hdr_ext;
    s16 tex_count;
    s16 i;

    ctrl->render_state_20 = (u32)(uintptr_t)cursor->write_ptr;
    hdr_raw = ctrl->vmd_data->header;
    hdr_ext = hdr_raw;
    tex_count = (s16)(hdr_ext->base.mesh_count >> 16);

    for (i = 0; i < tex_count; i++) {
        EnbSceneResourceEntry *tex_entry = EnbSceneResourceDatabase_FindByStem(
            ctrl->render_opts_arg,
            hdr_ext->tex_entries[i].name,
            NULL);
        if (tex_entry != NULL) {
            EnbGsTex_UploadImageAndClut(cursor, &tex_entry->raw_data_ptr, 1U);
        }
    }

    enb_hit_push_qword(cursor, 0x60000000ULL, 0ULL);
}

/* 0x001BE100 */
void EnbVmdEffect_BindMaterialGsPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat) {
    u32 vu_addr0 = ctrl->vu1.vu1_tex_addr | 0xC000U;
    EnbVec4f vec;
    EnbSceneResourceEntry *tex_entry;
    u64 tex0_val;
    u64 alpha_val;

    enb_hit_push_qword(cursor, 0x10000003ULL, ((u64)(0x6C030000U | vu_addr0)) << 32);
    EnbVmd_EmitFresnelParamsVector(&vec, mat);
    enb_hit_push_vec4f(cursor, &vec);
    EnbVmd_EmitSpecularColorVector(&vec, mat);
    enb_hit_push_vec4f(cursor, &vec);
    EnbVmd_EmitAlphaFadeVector(&vec, mat);
    enb_hit_push_vec4f(cursor, &vec);

    if (mat->tex_name_ptr == NULL) {
        return;
    }
    tex_entry = EnbSceneResourceDatabase_FindByStem(ctrl->render_opts_arg, *mat->tex_name_ptr, NULL);
    if (tex_entry == NULL) {
        return;
    }

    {
        u32 vu_addr1 = ctrl->vu1.vu1_tex_alt1_addr | 0xC000U;
        enb_hit_push_qword(cursor, 0x10000008ULL, ((u64)(0x6C080000U | vu_addr1)) << 32);
    }

    enb_hit_push_qword(cursor, 0x8007ULL | (0x10000008ULL << 32), 0xEULL);
    enb_hit_push_u64(cursor, 0ULL);
    enb_hit_push_u64(cursor, 0x3FULL);

    tex0_val = (tex_entry->tex0_reg & ~(0xE0ULL << 56)) | (0x20ULL << 56);
    enb_hit_push_u64(cursor, tex_entry->tex1_or_pal_reg);
    enb_hit_push_u64(cursor, 0x14ULL);
    enb_hit_push_u64(cursor, tex0_val);
    enb_hit_push_u64(cursor, 0x6ULL);

    if (mat->blend_data != NULL && mat->blend_data->active_flag == 1) {
        alpha_val = mat->gs_alpha_64;
    } else {
        u8 gs_byte = (u8)mat->gs_alpha_64;
        u32 low_bits = ((u32)gs_byte & 3U)
            | ((((u32)gs_byte >> 2) & 3U) << 2)
            | ((((u32)gs_byte >> 4) & 3U) << 6)
            | 0x20U;
        s32 fix_alpha = (s32)(128.0f * ((f32)mat->blend_alpha_byte / 100.0f));
        alpha_val = ((u64)(u32)fix_alpha << 32) | (u64)low_bits;
    }

    enb_hit_push_u64(cursor, alpha_val);
    enb_hit_push_u64(cursor, 0x42ULL);
    enb_hit_push_u64(cursor, (mat->fade_disable_flag != 0U) ? 0x5000FULL : 0x50000ULL);
    enb_hit_push_u64(cursor, 0x47ULL);
    enb_hit_push_u64(cursor, 0ULL);
    enb_hit_push_u64(cursor, 0x4AULL);
    enb_hit_push_u64(cursor, (mat->fade_disable_flag != 0U) ? 0x7CULL : 0x3CULL);
    enb_hit_push_u64(cursor, 0ULL);
}

/* 0x001BE4D0 */
s32 EnbVmdEffect_CalcPacketSize(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts, s32 max_bytes) {
    EnbVmdEffectPrefix fx;
    const void *obj_vt = kEnbSceneVmdEffectObj_Vtable;
    s32 size_bytes;

    (void)ctrl;
    (void)max_bytes;

    CRT__memset(&fx, 0, sizeof(fx));
    EnbVmdEffectPrefix_Init(&fx);
    size_bytes = EnbVmd_CalcPacketSizeForCtrl(&fx.vmd_ctrl, model_pos, render_opts);
    fx.vmd_ctrl.vtable = obj_vt;
    EnbSceneResourceEntry_Destroy(&fx.res_entry, -1);
    EnbVmdObject_Destroy(&fx.vmd_ctrl, 0);
    return size_bytes;
}
