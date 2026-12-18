/* Collision hit-model BSP traversal and GS triangle/wireframe packet builder. */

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
#include "field/hit_model_draw.h"

static void enb_hit_vu0_pers_to_gs(const EnbMat44 *mat, const EnbVec4f *pos, EnbVec4i *out_xyz) {
    EnbVec4f xf;
    f32 inv_w;

    EnbVu0_TransformVec4(mat, &xf, pos);
    inv_w = 1.0f / xf.w;
    out_xyz->x = (s32)((xf.x * inv_w) * 16.0f);
    out_xyz->y = (s32)((xf.y * inv_w) * 16.0f);
    out_xyz->z = (s32)((xf.z * inv_w) * 16.0f);
    out_xyz->w = (s32)((xf.w * inv_w) * 16.0f);
}

static s32 enb_hit_is_xyz_clipped(const EnbVec4i *xyz) {
    u32 xy_hi;

    if (xyz->z < 0 || xyz->z >= 0x01000000) {
        return 1;
    }
    xy_hi = ((u32)xyz->x | (u32)xyz->y) & 0xFFFF0000U;
    return (xy_hi != 0U) ? 1 : 0;
}

static void enb_hit_push_u32_quad(EnbGifStreamCursor *cursor, u32 w0, u32 w1, u32 w2, u32 w3) {
    u64 lo = (u64)w0 | (((u64)w1) << 32);
    u64 hi = (u64)w2 | (((u64)w3) << 32);

    cursor->write_ptr[0] = lo;
    cursor->write_ptr[1] = hi;
    cursor->write_ptr += 2;
}

void EnbHitBspRef_SetRight(void *out_node_raw, const void *node_ref_raw) {
    EnbHitBspNode **out_node = out_node_raw;
    EnbHitBspNode *const *node_ref = node_ref_raw;
    *out_node = (*node_ref)->right;
}

s32 EnbHitBspRef_HasRight(const void *node_ref_raw) {
    EnbHitBspNode *const *node_ref = node_ref_raw;
    return ((*node_ref)->right != NULL) ? 1 : 0;
}

s32 EnbHitBspRef_HasExtra(const void *node_ref_raw) {
    EnbHitBspNode *const *node_ref = node_ref_raw;
    return ((*node_ref)->extra != NULL) ? 1 : 0;
}

s32 EnbHitBspRef_IsNull(const void *node_ref_raw) {
    EnbHitBspNode *const *node_ref = node_ref_raw;
    return (*node_ref == NULL) ? 1 : 0;
}

void EnbHitBspRef_SetExtra(void *out_node_raw, const void *node_ref_raw) {
    EnbHitBspNode **out_node = out_node_raw;
    EnbHitBspNode *const *node_ref = node_ref_raw;
    *out_node = (*node_ref)->extra;
}

void EnbHitModel_DrawVisibleMeshes(void *draw_ctx_raw, const void *hit_model_raw, const void *vis_matrices_raw) {
    EnbHitDrawCtx *draw_ctx = draw_ctx_raw;
    const EnbHitModelHeader *hit_model = hit_model_raw;
    const EnbMat44 *vis_matrices = vis_matrices_raw;
    s32 mesh_count;

    if (vis_matrices == NULL) {
        return;
    }

    draw_ctx->model = hit_model;
    draw_ctx->vis_matrices = vis_matrices;
    mesh_count = hit_model->mesh_count;

    for (draw_ctx->mesh_idx = 0; draw_ctx->mesh_idx < mesh_count; draw_ctx->mesh_idx++) {
        const EnbMat44 *vis_mat = &vis_matrices[draw_ctx->mesh_idx];
        u8 vis_flag = 0U;
        EnbHitBspNode *root_copy;

        if (vis_mat->m[0][0] == 1.0f && vis_mat->m[1][1] == 1.0f && vis_mat->m[2][2] == 1.0f) {
            vis_flag = 1U;
        }
        draw_ctx->mesh_vis = vis_flag;
        root_copy = hit_model->meshes[draw_ctx->mesh_idx].bsp_root;
        EnbCollision_TraverseOctree(draw_ctx, &root_copy);
    }
}

void EnbHitBsp_DrawNode(EnbHitDrawCtx *draw_ctx, EnbDrawViewport *viewport, const EnbHitMesh *mesh, EnbHitBspNode *const *node_ref) {
    EnbHitBspNode *node = *node_ref;
    EnbGifStreamCursor *cursor;
    void *pkt_cursor;
    const EnbHitTriangle *tri_begin;
    const EnbHitTriangle *tri_end;
    s32 tri_count;
    u32 qwc;
    u32 vif_word;
    u64 dma_word;
    u64 test1_val;
    u64 alpha1_val;
    u64 reg_tmp;
    u64 prim_tag_lo;
    u32 i;

    if (node == NULL) {
        return;
    }

    if (node->extra != NULL) {
        EnbHitBspNode *extra_ref = node->extra;
        EnbHitBsp_DrawNode(draw_ctx, viewport, mesh, &extra_ref);
    }
    if (node->right != NULL) {
        EnbHitBspNode *right_ref = node->right;
        EnbHitBsp_DrawNode(draw_ctx, viewport, mesh, &right_ref);
    }

    cursor = viewport->gif_cursor;
    pkt_cursor = cursor;
    tri_begin = node->triangles;
    tri_count = (s32)node->tri_count;
    tri_end = tri_begin + tri_count;

    test1_val = 0x70000ULL;
    DmaPacket_WriteRetTag(&vif_word, 2U);
    DmaPacket_WriteCntTag(&dma_word, 2U);
    GifPacket_PushQuad(pkt_cursor, &vif_word, &dma_word);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGifStream_PushTest1(cursor, EnbGsTestReg_Copy(&reg_tmp, &test1_val));

    alpha1_val = ((u64)0x40ULL << 32) | 0x64ULL;
    DmaPacket_WriteRetTag(&vif_word, 2U);
    DmaPacket_WriteCntTag(&dma_word, 2U);
    GifPacket_PushQuad(pkt_cursor, &vif_word, &dma_word);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGifStream_PushAlpha1(cursor, EnbGsAlphaReg_Copy(&reg_tmp, &alpha1_val));

    qwc = (u32)(tri_count * 4);
    cursor->write_ptr[0] = (u64)(0x10000000U | (qwc + 1U));
    cursor->write_ptr[1] = (u64)(0x50000000U | ((qwc + 1U) & 0xFFFFU)) << 32;
    cursor->write_ptr += 2;

    if (gEnbHit_DrawWireframeMode != 0) {
        prim_tag_lo = (u64)(u32)tri_count | (((u64)0x4025C000U << 32) | 0x8000ULL);
    } else {
        prim_tag_lo = (u64)(u32)tri_count | (((u64)0x4005C000U << 32) | 0x8000ULL);
    }
    cursor->write_ptr[0] = prim_tag_lo;
    cursor->write_ptr[1] = 0x5551ULL;
    cursor->write_ptr += 2;

    if (tri_begin < tri_end) {
        const EnbHitTriangle *tri = tri_begin;
        while (tri < tri_end) {
            const EnbVec4f *src_norm = &mesh->verts[0];
            u32 raw_color = mesh->colors[tri->mat_idx];
            u8 rgba_bytes[4];
            s32 adc_accum = 0;
            s32 k;

            (void)src_norm;
            rgba_bytes[0] = (u8)(raw_color & 0xFFU);
            rgba_bytes[1] = (u8)((raw_color >> 8) & 0xFFU);
            rgba_bytes[2] = (u8)((raw_color >> 16) & 0xFFU);
            rgba_bytes[3] = (u8)((raw_color >> 24) & 0xFFU);

            if (gEnbHit_EnableLighting != 0) {
                f32 base_rgba[4];
                EnbVec4f nrm;
                EnbVec4f xf_nrm;
                EnbVec4f lit;
                EnbVec4i out_rgba;
                const EnbVec3f *mesh_nrm = &mesh->planes[tri->normal_idx].normal_vec;

                base_rgba[0] = (f32)rgba_bytes[0];
                base_rgba[1] = (f32)rgba_bytes[1];
                base_rgba[2] = (f32)rgba_bytes[2];
                base_rgba[3] = 200.0f;

                nrm.x = mesh_nrm->x;
                nrm.y = mesh_nrm->y;
                nrm.z = mesh_nrm->z;
                nrm.w = 1.0f;
                EnbVu0_TransformVec4(&viewport->work_mat_1a0, &xf_nrm, EnbVec4f_IdentityMutPtr(&nrm));
                EnbVec4f_ClampScalarRange(&xf_nrm, 0.0f, 1.0f);
                EnbVu0_TransformVec4(EnbDrawViewport_GetLightColorBase(viewport->light_dirs), &lit, &xf_nrm);

                *EnbVec4f_IndexF32Mut(base_rgba, 0) *= *EnbVec4f_IndexF32(&lit.x, 0);
                *EnbVec4f_IndexF32Mut(base_rgba, 1) *= *EnbVec4f_IndexF32(&lit.x, 1);
                *EnbVec4f_IndexF32Mut(base_rgba, 2) *= *EnbVec4f_IndexF32(&lit.x, 2);
                *EnbVec4f_IndexF32Mut(base_rgba, 3) *= *EnbVec4f_IndexF32(&lit.x, 3);
                EnbVec4f_ClampScalarRange(base_rgba, 0.0f, 255.0f);

                EnbVec4i_Set(&out_rgba, (s32)base_rgba[0], (s32)base_rgba[1], (s32)base_rgba[2], (s32)base_rgba[3]);
                enb_hit_push_u32_quad(cursor, (u32)out_rgba.x, (u32)out_rgba.y, (u32)out_rgba.z, 0xF0U);
            } else {
                enb_hit_push_u32_quad(cursor, (u32)rgba_bytes[0], (u32)rgba_bytes[1], (u32)rgba_bytes[2], 0xF0U);
            }

            for (k = 0; k < 3; k++) {
                const EnbVec4f *vsrc = &mesh->verts[tri->verts[k].vertex_idx];
                EnbVec4f vpos;
                EnbVec4i xyz;

                vpos.x = vsrc->x;
                vpos.y = vsrc->y;
                vpos.z = vsrc->z;
                vpos.w = 1.0f;
                enb_hit_vu0_pers_to_gs(&viewport->work_mat_160, &vpos, &xyz);
                adc_accum = (adc_accum << 1) | enb_hit_is_xyz_clipped(&xyz);
                enb_hit_push_u32_quad(cursor, (u32)xyz.x, (u32)xyz.y, (u32)(xyz.z - 100), (adc_accum != 0) ? 0x8000U : 0U);
            }
            tri++;
        }
    }

    test1_val = 0x50000ULL;
    DmaPacket_WriteRetTag(&vif_word, 2U);
    DmaPacket_WriteCntTag(&dma_word, 2U);
    GifPacket_PushQuad(pkt_cursor, &vif_word, &dma_word);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGifStream_PushTest1(cursor, EnbGsTestReg_Copy(&reg_tmp, &test1_val));

    cursor->write_ptr[0] = (u64)(0x10000000U | (qwc + 3U));
    cursor->write_ptr[1] = (u64)(0x50000000U | ((qwc + 3U) & 0xFFFFU)) << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x1000000000000001ULL;
    cursor->write_ptr[1] = 0x1ULL;
    cursor->write_ptr += 2;

    enb_hit_push_u32_quad(cursor, 0x80U, 0x80U, 0x80U, 0x80U);

    cursor->write_ptr[0] = (u64)qwc | (((u64)0x40014000U << 32) | 0x8000ULL);
    cursor->write_ptr[1] = 0x5555ULL;
    cursor->write_ptr += 2;

    if (tri_begin < tri_end) {
        const EnbHitTriangle *tri = tri_begin;
        while (tri < tri_end) {
            s32 edge_adc = 1;
            for (i = 0U; i < 4U; i++) {
                s32 corner_idx = kEnbHit_AxisVertexOrder[i];
                const EnbVec4f *vsrc = &mesh->verts[tri->verts[corner_idx].vertex_idx];
                EnbVec4f vpos;
                EnbVec4i xyz;

                vpos.x = vsrc->x;
                vpos.y = vsrc->y;
                vpos.z = vsrc->z;
                vpos.w = 1.0f;
                enb_hit_vu0_pers_to_gs(&viewport->work_mat_160, &vpos, &xyz);
                edge_adc = ((edge_adc << 1) | enb_hit_is_xyz_clipped(&xyz)) & 0x3;
                enb_hit_push_u32_quad(cursor, (u32)xyz.x, (u32)xyz.y, (u32)xyz.z, (edge_adc != 0) ? 0x8000U : 0U);
            }
            tri++;
        }
    }
}

void EnbVec4i_Set(EnbVec4i *vec, s32 x, s32 y, s32 z, s32 w) {
    vec->x = x;
    vec->y = y;
    vec->z = z;
    vec->w = w;
}

f32 *EnbVec4f_IndexF32Mut(f32 *vec, s32 idx) {
    return &vec[idx];
}

const f32 *EnbVec4f_IndexF32(const f32 *vec, s32 idx) {
    return &vec[idx];
}

EnbVec4f *EnbDrawViewport_GetLightColorBase(EnbVec4f *light_dirs) {
    return light_dirs + 3;
}

EnbVec4f *EnbVec4f_ClampScalarRange(void *vec_raw, f32 min_val, f32 max_val) {
    EnbVec4f *vec = vec_raw;
    vec->x = *EnbMath_ClampF32Ptr(&min_val, &vec->x, &max_val);
    vec->y = *EnbMath_ClampF32Ptr(&min_val, &vec->y, &max_val);
    vec->z = *EnbMath_ClampF32Ptr(&min_val, &vec->z, &max_val);
    vec->w = *EnbMath_ClampF32Ptr(&min_val, &vec->w, &max_val);
    return vec;
}

EnbVec4f *EnbVu0_TransformVec4(const void *mat_raw, EnbVec4f *out, const EnbVec4f *in) {
    const EnbMat44 *mat = mat_raw;
    out->x = (mat->m[0][0] * in->x) + (mat->m[1][0] * in->y) + (mat->m[2][0] * in->z) + (mat->m[3][0] * in->w);
    out->y = (mat->m[0][1] * in->x) + (mat->m[1][1] * in->y) + (mat->m[2][1] * in->z) + (mat->m[3][1] * in->w);
    out->z = (mat->m[0][2] * in->x) + (mat->m[1][2] * in->y) + (mat->m[2][2] * in->z) + (mat->m[3][2] * in->w);
    out->w = (mat->m[0][3] * in->x) + (mat->m[1][3] * in->y) + (mat->m[2][3] * in->z) + (mat->m[3][3] * in->w);
    return out;
}

const EnbVec4f *EnbVec4f_IdentityPtr(const EnbVec4f *vec) {
    return vec;
}

EnbVec4f *EnbVec4f_IdentityMutPtr(EnbVec4f *vec) {
    return vec;
}

void EnbHitGif_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *alpha1_val) {
    cursor->write_ptr[0] = *alpha1_val;
    cursor->write_ptr[1] = 0x42ULL;
    cursor->write_ptr += 2;
}

void EnbHitGif_PushTest1(EnbGifStreamCursor *cursor, const u64 *test1_val) {
    cursor->write_ptr[0] = *test1_val;
    cursor->write_ptr[1] = 0x47ULL;
    cursor->write_ptr += 2;
}

void EnbHitDrawCtx_RenderModel(EnbHitDrawCtx *draw_ctx, EnbDrawViewport *viewport, EnbHitModelHeader *const *hit_ref, const EnbMat44 *mesh_matrices) {
    EnbHitModelHeader *hit = *hit_ref;
    s32 i;

    if (hit->magic != 0x10000605U || hit->mesh_count <= 0) {
        return;
    }

    for (i = 0; i < hit->mesh_count; i++) {
        EnbMat44 combined_mat;
        EnbMat44 rot_mat;
        EnbMat44 light_mat;
        EnbMat44 light_dir_copy;
        EnbHitBspNode *root_copy;

        EnbVu0_CopyMat44(&viewport->work_mat_120, &mesh_matrices[i]);
        EnbVu0_MulMatrices(&combined_mat, &viewport->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(viewport));
        EnbVu0_CopyMat44(&viewport->work_mat_160, &combined_mat);
        EnbVu0_LoadWorkMatrix(&viewport->work_mat_160);
        EnbVu0_IdentityMatPtr(&viewport->work_mat_160);

        EnbVu0_ApplyTransformToMat(&rot_mat, &mesh_matrices[i]);
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&rot_mat, 0));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&rot_mat, 1));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&rot_mat, 2));
        EnbVec4_Set(EnbVu0_GetMatRow(&rot_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);

        const void *light_dirs_raw = &viewport->light_dirs[0];
        EnbVu0_CopyMat3x3Rows(&light_dir_copy, light_dirs_raw);
        EnbVu0_MulMatrices(&light_mat, &rot_mat, &light_dir_copy);
        EnbVu0_CopyMat44(&viewport->work_mat_1a0, &light_mat);

        root_copy = hit->meshes[i].bsp_root;
        EnbHitBsp_DrawNode(draw_ctx, viewport, &hit->meshes[i], &root_copy);
    }
}
