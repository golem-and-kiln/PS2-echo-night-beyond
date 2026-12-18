#include <math.h>
#include <string.h>

#include "render/vmd_poly_split.h"
#include "globals.h"
#include "game_protos.h"

static f32 enb_vmd_poly_clamp01(f32 x) {
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

static void enb_vmd_poly_mul_mat4_vec4(EnbVec4f *out, const EnbMat44 *m, const EnbVec4f *v) {
    out->x = m->m[0][0] * v->x + m->m[1][0] * v->y + m->m[2][0] * v->z + m->m[3][0] * v->w;
    out->y = m->m[0][1] * v->x + m->m[1][1] * v->y + m->m[2][1] * v->z + m->m[3][1] * v->w;
    out->z = m->m[0][2] * v->x + m->m[1][2] * v->y + m->m[2][2] * v->z + m->m[3][2] * v->w;
    out->w = m->m[0][3] * v->x + m->m[1][3] * v->y + m->m[2][3] * v->z + m->m[3][3] * v->w;
}

static void enb_vmd_poly_emit_mesh_variant(
    EnbVmdPolySplitCtrl *ctrl,
    EnbRenderContext *render_ctx,
    const void *model_pos,
    const EnbVmdMesh *mesh,
    const EnbVmdSplitMeshBatch *batch,
    const EnbMat44 *bone_mats,
    s32 *active_bone_cache,
    const void *mat_or_span,
    EnbVmdSplitVariant variant
) {
    const EnbVmdPolyMeshBoneView *mesh_view = (const void *)mesh;
    EnbVmdVu0WorkRegs *vu0 = EnbVmdScissorRig_GetVu0Regs();
    EnbVmdCtrlSpecFieldsView *spec_fields = (void *)ctrl;
    const s16 *pos_cur;
    const s8 *nrm_cur;
    const s16 *uv_cur;
    EnbVmdScissorVert ring[3];
    EnbVec4f delta;
    s32 vert_count;
    s32 i;

    (void)model_pos;
    if (batch == NULL || batch->valid_flag == 0) {
        return;
    }

    {
        s32 bone_id = (s32)mesh_view->bone_id_30;
        if (*active_bone_cache != bone_id) {
            *active_bone_cache = bone_id;
            EnbVmdScissorRig_ConcatClipMatrix(&ctrl->base, &render_ctx->proj_matrix, &bone_mats[bone_id]);
        }
    }

    if (variant == ENB_VMD_SPLIT_BASE) {
        const EnbVmdDrawMaterial *draw_mat = mat_or_span;
        EnbVmd_EmitSpecularColorVector(&spec_fields->spec_160, draw_mat);
    } else {
        const EnbVmdDrawMaterial *draw_mat = (const void *)mat_or_span;
        EnbVmd_EmitFresnelParamsVector(&spec_fields->fresnel_180, draw_mat);
        EnbVmd_EmitSpecularColorVector(&spec_fields->spec_160, draw_mat);
        EnbVmd_EmitAlphaFadeVector(&spec_fields->alpha_170, draw_mat);
        if (variant == ENB_VMD_SPLIT_LIT) {
            EnbVmd_EmitTintColorVector(&spec_fields->tint_150, draw_mat);
        }
    }

    vert_count = (s32)batch->vert_count;
    pos_cur = batch->pos_stream;
    nrm_cur = batch->normal_stream;
    uv_cur = batch->uv_stream;
    memset(ring, 0, sizeof(ring));
    memset(&delta, 0, sizeof(delta));

    for (i = 0; i < vert_count; i++) {
        EnbVmdScissorVert *v = &ring[i % 3];
        s32 culled;

        vu0->vf[25].x = (f32)pos_cur[0] * vu0->vf[30].x;
        vu0->vf[25].y = (f32)pos_cur[1] * vu0->vf[30].y;
        vu0->vf[25].z = (f32)pos_cur[2] * vu0->vf[30].z;
        vu0->vf[25].w = 1.0f;

        if (nrm_cur != NULL) {
            vu0->vf[26].x = (f32)nrm_cur[0] * vu0->vf[31].x;
            vu0->vf[26].y = (f32)nrm_cur[1] * vu0->vf[31].y;
            vu0->vf[26].z = (f32)nrm_cur[2] * vu0->vf[31].z;
            vu0->vf[26].w = 0.0f;
            nrm_cur += 3;
        }

        if (uv_cur != NULL) {
            v->stq.x = (f32)uv_cur[0] * (1.0f / 4096.0f);
            v->stq.y = (f32)uv_cur[1] * (1.0f / 4096.0f);
            uv_cur += 2;
        }

        pos_cur += 4;
        culled = EnbVmdScissorRig_TransformAndClassifyVert(&ctrl->base, v);

        if (variant != ENB_VMD_SPLIT_BASE) {
            if (variant == ENB_VMD_SPLIT_SPEC && mat_or_span != NULL) {
                EnbVec3f axis_vec;
                axis_vec.x = v->pos_local.x;
                axis_vec.y = v->pos_local.y;
                axis_vec.z = v->pos_local.z;
                (void)EnbSpanCtrl_ClampedAxisDot(mat_or_span, &axis_vec);
            }
            EnbVmdScissorRig_EvalFogAlpha(&ctrl->base, render_ctx, v, 1U);
        }

        if (culled == 0 && gEnbVmd_DrawSplitBatches != 0 && ctrl->base.clip_mask_all != 0) {
            if (i >= 2) {
                EnbVmdScissorVert *v0 = &ring[(i - 2) % 3];
                EnbVmdScissorVert *v1 = &ring[(i - 1) % 3];
                EnbVmdScissorVert *v2 = &ring[i % 3];
                if ((i & 1) == 0) {
                    EnbVmdScissorRig_ClipTriNearZ(&ctrl->base, render_ctx, v0, v1, v2, &delta);
                } else {
                    EnbVmdScissorRig_ClipTriNearZ(&ctrl->base, render_ctx, v1, v0, v2, &delta);
                }
            }
        }
    }

    EnbVmdScissorRig_EndScissor(&ctrl->base, render_ctx->gif_cursor);
}

/* 0x0023BCD0 */
void *EnbVmdPolySplitBase_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw == NULL) {
        return NULL;
    }
    *(const void **)self_raw = gEnbData_Table_529;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

/* 0x0023BD30 */
void EnbVmdPolySplitBase_EmitMesh(void *ctrl_raw, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch_raw, const EnbMat44 *bone_mats, s32 *active_bone_cache, const void *mat_arg) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    const EnbVmdSplitMeshBatch *batch = batch_raw;
    enb_vmd_poly_emit_mesh_variant(ctrl, render_ctx, model_pos, mesh, batch, bone_mats, active_bone_cache, mat_arg, ENB_VMD_SPLIT_BASE);
}

/* 0x0023C160 */
void EnbVmdPolySplitLit_EmitMesh(void *ctrl_raw, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch_raw, const EnbMat44 *bone_mats, s32 *active_bone_cache, const EnbSpanController *span_ctrl) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    const EnbVmdSplitMeshBatch *batch = batch_raw;
    enb_vmd_poly_emit_mesh_variant(ctrl, render_ctx, model_pos, mesh, batch, bone_mats, active_bone_cache, span_ctrl, ENB_VMD_SPLIT_LIT);
}

/* 0x0023CC00 */
void EnbVmdPolySplitSpec_EmitMesh(void *ctrl_raw, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch_raw, const EnbMat44 *bone_mats, s32 *active_bone_cache, const EnbSpanController *span_ctrl) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    const EnbVmdSplitMeshBatch *batch = batch_raw;
    enb_vmd_poly_emit_mesh_variant(ctrl, render_ctx, model_pos, mesh, batch, bone_mats, active_bone_cache, span_ctrl, ENB_VMD_SPLIT_SPEC);
}

/* 0x0023D8E0 */
void EnbVmdPolySplitEnv_EmitMesh(void *ctrl_raw, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch_raw, const EnbMat44 *bone_mats, s32 *active_bone_cache, const EnbSpanController *span_ctrl) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    const EnbVmdSplitMeshBatch *batch = batch_raw;
    enb_vmd_poly_emit_mesh_variant(ctrl, render_ctx, model_pos, mesh, batch, bone_mats, active_bone_cache, span_ctrl, ENB_VMD_SPLIT_ENV);
}

/* 0x0023E500 */
void EnbVmdPolySplit_EmitDualPassTri(void *ctrl_raw, EnbRenderContext *render_ctx, void *v0_raw, void *v1_raw, void *v2_raw) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    EnbVmdScissorVert *v0 = v0_raw;
    EnbVmdScissorVert *v1 = v1_raw;
    EnbVmdScissorVert *v2 = v2_raw;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    EnbVmdVu0WorkRegs *vu0 = EnbVmdScissorRig_GetVu0Regs();
    EnbVec4f scr = vu0->vf[29];
    const void *min_f_raw = kEnbRoData_Table_1117;
    const void *max_f_raw = kEnbRoData_Table_1118;
    const f32 *min_f = min_f_raw;
    const f32 *max_f = max_f_raw;
    EnbVmdScissorVert *verts[3];
    s32 i;

    (void)ctrl;
    verts[0] = v0;
    verts[1] = v1;
    verts[2] = v2;

    if (gEnbBss_Buffer_703 == 0) {
        const f32 neutral_val = 128.0f;
        gEnbBss_Buffer_703 = 1;
        memcpy(kEnbRoData_Table_2591, &neutral_val, sizeof(neutral_val));
        memcpy(kEnbRoData_Table_2592, &neutral_val, sizeof(neutral_val));
        memcpy(kEnbRoData_Table_2593, &neutral_val, sizeof(neutral_val));
        memcpy(kEnbRoData_Table_2594, &neutral_val, sizeof(neutral_val));
    }

    for (i = 2; i >= 0; i--) {
        EnbVmdScissorVert *v = verts[i];
        const f32 *clamped = EnbMath_ClampF32Ptr(min_f, &v->fog_alpha, max_f);
        u32 fog_u = (u32)(*clamped);
        EnbVec4f *out_q = (EnbVec4f *)cursor->write_ptr;
        f32 q = v->ndc.w;

        v->fog_fixed_1c = (s32)(fog_u << 4);

        out_q[0].x = v->stq.x * q;
        out_q[0].y = v->stq.y * q;
        out_q[0].z = v->stq.z * q;
        out_q[0].w = v->stq.w;
        {
            s32 *rgba = (s32 *)&out_q[1];
            rgba[0] = (s32)v->color.x;
            rgba[1] = (s32)v->color.y;
            rgba[2] = (s32)v->color.z;
            rgba[3] = v->fog_fixed_1c;
        }
        {
            s32 *xyz = (s32 *)&out_q[2];
            xyz[0] = (s32)((scr.x + v->ndc.x * scr.z) * 16.0f);
            xyz[1] = (s32)((scr.y + v->ndc.y * scr.w) * 16.0f);
            xyz[2] = (s32)(v->ndc.z * q * 16.0f);
            xyz[3] = *(const s32 *)&v->ndc.w;
        }
        cursor->write_ptr += 6;
    }

    for (i = 2; i >= 0; i--) {
        EnbVmdScissorVert *v = verts[i];
        EnbVec4f *out_q = (EnbVec4f *)cursor->write_ptr;
        f32 q = v->ndc.w;
        f32 n_rgb[3];

        memcpy(&n_rgb[0], kEnbRoData_Table_2591, sizeof(f32));
        memcpy(&n_rgb[1], kEnbRoData_Table_2592, sizeof(f32));
        memcpy(&n_rgb[2], kEnbRoData_Table_2593, sizeof(f32));

        out_q[0].x = v->stq.x * q;
        out_q[0].y = v->stq.y * q;
        out_q[0].z = v->stq.z * q;
        out_q[0].w = v->stq.w;
        {
            s32 *rgba = (s32 *)&out_q[1];
            rgba[0] = (s32)n_rgb[0];
            rgba[1] = (s32)n_rgb[1];
            rgba[2] = (s32)n_rgb[2];
            rgba[3] = (s32)v->color.w;
        }
        {
            s32 *xyz = (s32 *)&out_q[2];
            xyz[0] = (s32)((scr.x + v->ndc.x * scr.z) * 16.0f);
            xyz[1] = (s32)((scr.y + v->ndc.y * scr.w) * 16.0f);
            xyz[2] = (s32)(v->ndc.z * q * 16.0f);
            xyz[3] = *(const s32 *)&v->ndc.w;
        }
        cursor->write_ptr += 6;
    }
}

static void enb_vmd_poly_emit_frame_pass(EnbGifStreamCursor *cursor, u64 frame_word) {
    EnbPacketCursor *pkt = (void *)cursor;
    u32 vif_word = 0U;
    u64 dma_word = 0ULL;
    u64 reg_tmp = 0ULL;
    const u64 *reg_ptr;

    DmaPacket_WriteRetTag(&vif_word, 2U);
    DmaPacket_WriteCntTag(&dma_word, 2U);
    GifPacket_PushQuad(pkt, &vif_word, &dma_word);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    reg_ptr = EnbGsFrameReg_CopyWord(&reg_tmp, &frame_word);
    EnbVmdPolySplit_PushGsRegPair(cursor, reg_ptr);
}

/* 0x0023EA00 */
void EnbVmdPolySplit_SetupRenderTargetRegs(void *ctrl_raw, EnbRenderContext *render_ctx, EnbGifStreamCursor *cursor) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    if (gEnbVmd_CpuPolySplit0 != 0) {
        const EnbScreenTexDesc *tex_desc = render_ctx->clamp_ptr;
        u32 fb_base = (u32)(tex_desc->tex0 & 0x3FFFULL);
        u32 fb_w = (u32)((tex_desc->tex0 >> 16) & 0x3FU);
        u64 frame_word = ((u64)fb_w << 24) | (u64)fb_base;

        enb_vmd_poly_emit_frame_pass(cursor, frame_word);
        enb_vmd_poly_emit_frame_pass(cursor, frame_word);
        enb_vmd_poly_emit_frame_pass(cursor, frame_word);
    }

    EnbVmdScissorRig_BeginScissor(&ctrl->base, 0, cursor);
}

/* 0x0023EE60 */
void EnbVmdPolySplit_PushGsRegPair(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x4CULL;
    cursor->write_ptr += 2;
}

/* 0x0023EE90 */
void EnbVmdPolySplit_TransformNormalCamSpace(void *ctrl_raw, const EnbRenderContext *render_ctx, void *vert_raw) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    EnbVmdScissorVert *vert = vert_raw;
    const EnbVmdRenderTargetMatrixView *target = (const void *)render_ctx->render_target;
    const EnbVmdPolySplitLightBuf *light_buf = (const void *)target;
    s32 slot = 0;

    (void)ctrl;
    if (target->force_primary_only_7b2 == 0U && target->alt_slot_7b1 != 0U) {
        slot = 1;
    }

    {
        EnbVec4f nrm = vert->normal;
        enb_vmd_poly_mul_mat4_vec4(&vert->tangent_or_uv, &light_buf->bone_mats[slot], &nrm);
    }
}

/* 0x0023EF40 */
void EnbVmdPolySplit_EvalRimSpecular(void *ctrl_raw, const EnbRenderContext *render_ctx, void *vert_raw) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    EnbVmdScissorVert *vert = vert_raw;
    const EnbVmdRenderTargetMatrixView *target = (const void *)render_ctx->render_target;
    const EnbVmdPolySplitSpecSrcView *spec_src = (const void *)target;
    const EnbSpanController *span_ctrl = (const void *)target;
    f32 dx = spec_src->light_pos_4f0.x - ctrl->view_light_pos_200.x;
    f32 dy = spec_src->light_pos_4f0.y - ctrl->view_light_pos_200.y;
    f32 dz = spec_src->light_pos_4f0.z - ctrl->view_light_pos_200.z;
    f32 dist = sqrtf(dx * dx + dy * dy + dz * dz);
    f32 sec_b = EnbSpanCtrl_GetSpanSecondaryB(span_ctrl);
    f32 sec_a = EnbSpanCtrl_GetSpanSecondaryA(span_ctrl);
    f32 sec_ratio = EnbSpanCtrl_GetSecondRatioStartToRange(span_ctrl);
    f32 active_s = EnbSpanCtrl_GetActiveScalar(span_ctrl);
    f32 scale;
    f32 fade;

    (void)sec_b;
    (void)sec_ratio;
    scale = enb_vmd_poly_clamp01(dist * active_s);
    fade = enb_vmd_poly_clamp01(1.0f - (ctrl->view_light_dir_210.x * vert->pos_local.x +
                                        ctrl->view_light_dir_210.y * vert->pos_local.y +
                                        ctrl->view_light_dir_210.z * vert->pos_local.z));
    fade *= sec_a * scale;
    if (vert->normal.w < 0.0f) {
        vert->normal.w = 0.0f;
    } else {
        vert->normal.w *= fade;
    }

    vert->lightmap_u = 1.0f;
    if ((s16)(ctrl->base.clip_mat_1b0.m[0][0]) >= 0) {
        vert->lightmap_u *= ctrl->spec_scale_220;
    }
}

/* 0x0023F360 */
void EnbVmdPolySplit_EvalLightmapUv(void *ctrl_raw, const EnbRenderContext *render_ctx, void *vert_raw) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    EnbVmdScissorVert *vert = vert_raw;
    const EnbVmdCtrlSpecFieldsView *spec_fields = (const void *)ctrl;
    s16 slot_flag;

    (void)render_ctx;
    memcpy(&slot_flag, &spec_fields->alpha_170.y, sizeof(slot_flag));
    vert->lightmap_u = vert->stq.w;
    if (slot_flag >= 0) {
        vert->lightmap_u *= spec_fields->spec_160.w;
    }
}

/* 0x0023F390 */
void EnbVmdPolySplit_SetupLightVectors(void *ctrl_raw, const EnbRenderContext *render_ctx, const void *light_data_raw) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    const EnbVmdRenderTargetMatrixView *target = (const void *)render_ctx->render_target;
    const EnbVmdPolySplitSpecSrcView *spec_src = (const void *)target;
    EnbVec4f pos_local;
    EnbVec4f dir_local;

    (void)light_data_raw;
    pos_local.x = spec_src->light_pos_4f0.x;
    pos_local.y = spec_src->light_pos_4f0.y;
    pos_local.z = spec_src->light_pos_4f0.z;
    pos_local.w = 1.0f;
    enb_vmd_poly_mul_mat4_vec4(&ctrl->view_light_pos_200, &render_ctx->proj_matrix, &pos_local);

    dir_local.x = spec_src->light_dir_5c0.x;
    dir_local.y = spec_src->light_dir_5c0.y;
    dir_local.z = spec_src->light_dir_5c0.z;
    dir_local.w = 0.0f;
    enb_vmd_poly_mul_mat4_vec4(&ctrl->view_light_dir_210, &render_ctx->proj_matrix, &dir_local);
}

/* 0x0023F4D0 */
void EnbVmdPolySplit_ConfigurePassState(void *ctrl_raw, const EnbVmdDrawMaterial *mat) {
    EnbVmdPolySplitCtrl *ctrl = ctrl_raw;
    if (ctrl->base.clip_normal_flag == 0U) {
        return;
    }

    ctrl->gs_prim_template_224 = 0x7BU;
    if (mat->fade_disable_flag != 0U) {
        ctrl->gs_prim_template_224 |= 0x40U;
    }
    if (mat->blend_data != NULL && mat->blend_data->env_mat_10 == NULL) {
        ctrl->gs_prim_template_224 &= (u32)(~0x20U);
    }
}
