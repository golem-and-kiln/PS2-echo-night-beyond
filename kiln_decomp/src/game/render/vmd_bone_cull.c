#include "common.h"
#include "types/all_types.h"
#include "hw/ee_regs.h"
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
#include "render/ghost_vmd_pass6.h"
#include "render/vmd_bone_cull.h"

static u8 enb_cull_read_ro_u8(const u32 *ro_word) {
    const void *raw = ro_word;
    const u8 *bytes = raw;
    return bytes[0];
}

static s32 enb_cull_read_ro_s32(const u32 *ro_word) {
    const void *raw = ro_word;
    const s32 *sval = raw;
    return *sval;
}

static s32 enb_cull_read_mut_s32(u32 *word_ptr) {
    void *raw = word_ptr;
    s32 *sval = raw;
    return *sval;
}

static void enb_cull_write_mut_s32(u32 *word_ptr, s32 val) {
    void *raw = word_ptr;
    s32 *sval = raw;
    *sval = val;
}

static s32 enb_cull_align_vram_blocks(s32 byte_offset) {
    return (byte_offset >= -0x1FFF)
        ? ((byte_offset + 0x1FFF) >> 13)
        : ((byte_offset + 0x3FFE) >> 13);
}

static void enb_cull_begin_vif_gif_ad(
    EnbGifStreamCursor *cursor,
    u32 qwc,
    s32 nloop) {
    u64 dma_cnt = 0x10000000ULL | (u64)qwc;
    u64 vif_direct = ((u64)(0x50000000U | qwc)) << 32;
    u64 gif_tag_lo = 0x1000000000008000ULL | (u64)(u32)nloop;

    cursor->write_ptr[0] = dma_cnt;
    cursor->write_ptr[1] = vif_direct;
    cursor->write_ptr += 2;
    cursor->write_ptr[0] = gif_tag_lo;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;
}

static void enb_cull_push_ad_pair(
    EnbGifStreamCursor *cursor,
    u64 value,
    u64 reg_addr) {
    cursor->write_ptr[0] = value;
    cursor->write_ptr[1] = reg_addr;
    cursor->write_ptr += 2;
}

static void enb_cull_mul_mat44_vec4(
    EnbVec4f *out_vec,
    const EnbMat44 *mat,
    f32 px,
    f32 py,
    f32 pz) {
    out_vec->x = mat->m[0][0] * px + mat->m[1][0] * py + mat->m[2][0] * pz + mat->m[3][0];
    out_vec->y = mat->m[0][1] * px + mat->m[1][1] * py + mat->m[2][1] * pz + mat->m[3][1];
    out_vec->z = mat->m[0][2] * px + mat->m[1][2] * py + mat->m[2][2] * pz + mat->m[3][2];
    out_vec->w = mat->m[0][3] * px + mat->m[1][3] * py + mat->m[2][3] * pz + mat->m[3][3];
}

static void enb_cull_build_mvp_mat(
    EnbMat44 *out_mat,
    const EnbMat44 *view_mat,
    const EnbMat44 *cam_mat,
    const EnbMat44 *bone_mat) {
    EnbMat44 cam_bone;

    EnbVu0_MulMatrices(&cam_bone, cam_mat, bone_mat);
    EnbVu0_MulMatrices(out_mat, view_mat, &cam_bone);
}

static void enb_vmd_apply_world_light_matrix(
    EnbDrawViewportView *viewport,
    const EnbMat44 *world_mat) {
    EnbMat44 inv_mul;
    EnbMat44 xf_mat;
    EnbMat44 light_basis;
    EnbMat44 combined;
    s32 row_idx;

    EnbVu0_CopyMat44(&viewport->work_mat_120, world_mat);
    EnbVu0_MulMatrices(&inv_mul, &viewport->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(viewport));
    EnbVu0_CopyMat44(&viewport->work_mat_160, &inv_mul);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&viewport->work_mat_160));
    EnbVu0_ApplyTransformToMat(&xf_mat, world_mat);
    for (row_idx = 0; row_idx < 3; row_idx++) {
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, row_idx));
    }
    EnbVec4_Set(EnbVu0_GetMatRow(&xf_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);
    {
        const void *dirs_raw = &viewport->light_dirs[0];
        const EnbMat44 *dirs_mat = dirs_raw;
        EnbVu0_CopyMat3x3Rows(&light_basis, dirs_mat);
    }
    EnbVu0_MulMatrices(&combined, &xf_mat, &light_basis);
    EnbVu0_CopyMat44(&viewport->work_mat_1a0, &combined);
}

static const EnbGhostFilterCullCfgView *enb_vmd_select_filter_cfg(u8 alt_flag) {
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *env_view = env_raw;
    const void *cfg_raw = (alt_flag == 0U)
        ? env_view->filter_cfg_94
        : env_view->alt_filter_cfg_144;

    return cfg_raw;
}

static s32 enb_vmd_snap_even_floor(f32 val) {
    return ((s32)val) & ~1;
}

/* 0x001B9D90 */
s32 EnbVmdBounds_CullFrustum(
    void *node_raw,
    void *viewport_raw,
    void *sub14_raw,
    void *vec_e,
    void *vec_d,
    void *vec_c,
    void *vec_b,
    void *vec_a) {
    EnbGhostVmdNodeCullView *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    EnbGhostBoneOwnerView *bone_owner = sub14_raw;
    EnbRect4i *out_rect = vec_e;
    EnbRect4i *out_rect_copy = vec_d;
    EnbVec4f *out_center = vec_c;
    EnbVec4f *out_min = vec_b;
    EnbVec4f *out_max = vec_a;
    EnbMat44 *bone_mats = bone_owner->bone_mats;
    const void *vmd_raw = node->model_ptr_330->vmd_data_b8;
    const EnbGhostVmdHeaderView *vmd_hdr = vmd_raw;
    const EnbVmdPrimBox *root_box = vmd_hdr->root_box;
    EnbMat44 view_mat_copy;
    EnbRect4i vp_rect;
    EnbVec4f min_acc = { 1000000.0f, 1000000.0f, 1000000.0f, 1000000.0f };
    EnbVec4f max_acc = { -1000000.0f, -1000000.0f, -1000000.0f, -10000000.0f };
    s32 mesh_idx;
    s32 mesh_count;

    vp_rect = viewport->tex_stack_top->viewport_rect;
    {
        void *vm_dst = &view_mat_copy;
        const void *vm_src = &viewport->view_mat;
        sceVu0CopyMatrix(vm_dst, vm_src);
    }

    mesh_count = (s32)vmd_hdr->mesh_count;
    for (mesh_idx = 0; mesh_idx < mesh_count; mesh_idx++) {
        const EnbVmdPrimBox *box = vmd_hdr->meshes[mesh_idx].bounds_box;
        EnbMat44 full_mat;
        f32 inv_scale;
        s32 nx;
        s32 ny;
        s32 nz;
        s32 xi;
        s32 yi;
        s32 zi;

        if (box == NULL) {
            continue;
        }

        enb_cull_build_mvp_mat(
            &full_mat,
            &view_mat_copy,
            &viewport->camera.cam_mat,
            &bone_mats[mesh_idx]);
        inv_scale = 1.0f / vmd_hdr->prim_scale;

        nx = (box->min_xyz[0] != box->max_xyz[0]) ? 2 : 1;
        ny = (box->min_xyz[1] != box->max_xyz[1]) ? 2 : 1;
        nz = (box->min_xyz[2] != box->max_xyz[2]) ? 2 : 1;
        if (nx == 1 && ny == 1 && nz == 1) {
            continue;
        }

        for (xi = 0; xi < nx; xi++) {
            s16 sx = (xi == 0) ? box->min_xyz[0] : box->max_xyz[0];
            f32 px = inv_scale * (f32)sx;
            for (yi = 0; yi < ny; yi++) {
                s16 sy = (yi == 0) ? box->min_xyz[1] : box->max_xyz[1];
                f32 py = inv_scale * (f32)sy;
                for (zi = 0; zi < nz; zi++) {
                    s16 sz = (zi == 0) ? box->min_xyz[2] : box->max_xyz[2];
                    f32 pz = inv_scale * (f32)sz;
                    EnbVec4f proj;
                    f32 inv_w;
                    f32 sx_p;
                    f32 sy_p;

                    enb_cull_mul_mat44_vec4(&proj, &full_mat, px, py, pz);
                    inv_w = 1.0f / proj.w;
                    if (proj.w < 0.0f) {
                        inv_w = -inv_w;
                    }
                    sx_p = proj.x * inv_w;
                    sy_p = proj.y * inv_w;
                    if (sx_p < min_acc.x) {
                        min_acc.x = sx_p;
                    }
                    if (sy_p < min_acc.y) {
                        min_acc.y = sy_p;
                    }
                    if (sx_p > max_acc.x) {
                        max_acc.x = sx_p;
                    }
                    if (sy_p > max_acc.y) {
                        max_acc.y = sy_p;
                    }
                    if (proj.w > max_acc.w) {
                        max_acc.w = proj.w;
                    }
                }
            }
        }
    }

    *out_min = min_acc;
    *out_max = max_acc;

    {
        EnbMat44 root_mat;
        f32 inv_root_scale = 1.0f / vmd_hdr->prim_scale;
        f32 rx = inv_root_scale * (f32)root_box->origin_xyz[0];
        f32 ry = inv_root_scale * (f32)root_box->origin_xyz[1];
        f32 rz = inv_root_scale * (f32)root_box->origin_xyz[2];

        enb_cull_build_mvp_mat(
            &root_mat,
            &view_mat_copy,
            &viewport->camera.cam_mat,
            &bone_mats[0]);
        enb_cull_mul_mat44_vec4(out_center, &root_mat, rx, ry, rz);
        node->tex_z_370 = (s32)(out_center->z / out_center->w);
        out_center->x = (min_acc.x + max_acc.x) / 2.0f;
        out_center->y = (min_acc.y + max_acc.y) / 2.0f;
    }

    if (max_acc.w < 1.0f) {
        return 0;
    }

    {
        f32 half_vp_h = (f32)(vp_rect.y1 - vp_rect.y0) / 2.0f;
        f32 half_vp_w = (f32)(vp_rect.x1 - vp_rect.x0) / 2.0f;
        s32 box_w = (s32)(max_acc.x - min_acc.x);
        s32 box_h = (s32)(max_acc.y - min_acc.y);
        s32 x0 = (s32)(((min_acc.x - 2048.0f) + half_vp_w) + (f32)vp_rect.x0);
        s32 y0 = (s32)(((min_acc.y - 2048.0f) + half_vp_h) + (f32)vp_rect.y0);
        s32 x1 = x0 + box_w;
        s32 y1 = y0 + box_h;

        out_rect->x0 = x0;
        out_rect->y0 = y0;
        out_rect->x1 = x1;
        out_rect->y1 = y1;
        *out_rect_copy = *out_rect;

        if (x1 < vp_rect.x0 || y1 < vp_rect.y0 || vp_rect.x1 < x0 || vp_rect.y1 < y0) {
            return 0;
        }

        {
            s32 cl_x0 = (x0 < vp_rect.x0) ? vp_rect.x0 : x0;
            s32 cl_x1 = (vp_rect.x1 < x1) ? vp_rect.x1 : x1;
            s32 cl_y0 = (y0 < vp_rect.y0) ? vp_rect.y0 : y0;
            s32 cl_y1 = (vp_rect.y1 < y1) ? vp_rect.y1 : y1;
            s32 snap_x0 = enb_vmd_snap_even_floor((f32)cl_x0);
            s32 snap_y0 = enb_vmd_snap_even_floor((f32)cl_y0);
            s32 snap_x1 = enb_vmd_snap_even_floor(1.0f + (f32)cl_x1);
            s32 snap_y1 = enb_vmd_snap_even_floor(1.0f + (f32)cl_y1);

            out_rect->x0 = snap_x0;
            out_rect->y0 = snap_y0;
            out_rect->x1 = snap_x0 + (snap_x1 - snap_x0);
            out_rect->y1 = snap_y0 + (snap_y1 - snap_y0);
        }
    }

    return 1;
}

/* 0x001BA700 */
void EnbVmdBone_RenderTree(void *bone_obj, void *viewport_raw) {
    EnbGhostVmdNodeCullView *node = bone_obj;
    EnbDrawViewportView *viewport = viewport_raw;
    EnbRect4i cull_rect;
    EnbRect4i cull_rect_copy;
    EnbRect4i proj_rect_f;
    EnbRect4i proj_rect_g;
    EnbRect4i vp_rect;
    EnbVec4f center_vec;
    EnbVec4f min_vec;
    EnbVec4f max_vec;
    f32 view_scale;
    f32 lod_scale;
    s32 base_bytes;
    s32 fbp_blocks;
    s32 zbp_total;
    s32 zbp_aligned;
    s32 zbp_blocks;
    EnbRect4i scissor_rect;
    const EnbGhostFilterCullCfgView *filter_cfg;
    u32 pass_color_word = ENB_GS_NEUTRAL_RGB;
    EnbVec4f saved_fog_origin;
    f32 saved_fog_x;
    f32 saved_fog_y;
    f32 saved_fog_z;

    if (EnbVmd_IsValidModelMagic(node->model_ptr_330->vmd_data_b8) == 0U) {
        return;
    }

    vp_rect = viewport->tex_stack_top->viewport_rect;
    view_scale = viewport->camera.view_scale;
    if (EnbVmdBounds_CullFrustum(
            node,
            viewport_raw,
            &node->bone_owner_14,
            &cull_rect,
            &cull_rect_copy,
            &center_vec,
            &min_vec,
            &max_vec) == 0) {
        return;
    }

    lod_scale = EnbVmdMesh_ComputeLodScale(node, node->scale_464, center_vec.w / view_scale);
    if (lod_scale <= 0.0f) {
        return;
    }

    CRT__memset(gEnbScene_MapEnvSystemPtr->hud_env_base + 4, 0, 2U);
    EnbVmdBounds_ProjectRect(node, &proj_rect_f, &proj_rect_g, &cull_rect, &cull_rect_copy, &vp_rect);

    {
        EnbScreenTexDesc *prev_top = viewport->tex_stack_top;
        EnbScreenTexDesc *new_top = prev_top - 1;

        viewport->tex_stack_top = new_top;
        new_top->tex0 = prev_top->tex0;
        new_top->clut_or_misc = prev_top->clut_or_misc;
        new_top->width = prev_top->width;
        new_top->height = prev_top->height;
        new_top->viewport_rect = prev_top->viewport_rect;
        new_top->scale_x = prev_top->scale_x;
        new_top->origin_pos.x = prev_top->origin_pos.x;
        new_top->origin_pos.y = prev_top->origin_pos.y;
        new_top->origin_pos.z = prev_top->origin_pos.z;
        new_top->origin_pos.w = 1.0f;
        EnbDrawViewport_PushRenderTarget(new_top, viewport_raw, 0);
    }

    base_bytes = (s32)(EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU)
        + (EnbGs_CalcColorBufferSize(512U, 448U, 0U) << 1));
    fbp_blocks = enb_cull_align_vram_blocks(base_bytes);
    zbp_total = base_bytes + (s32)EnbGs_CalcColorBufferSize(320U, 224U, 0U);
    zbp_aligned = enb_cull_align_vram_blocks(zbp_total) << 13;
    zbp_blocks = enb_cull_align_vram_blocks(zbp_aligned);

    scissor_rect.x0 = 0;
    scissor_rect.y0 = 0;
    scissor_rect.x1 = 320;
    scissor_rect.y1 = 224;
    EnbDrawViewport_SetScissorRect(viewport_raw, &scissor_rect);

    {
        s32 pass2_flag = 1;
        filter_cfg = enb_vmd_select_filter_cfg(node->alt_env_flag_c8);
        EnbVmdMesh_SubmitPass6(
            node,
            viewport_raw,
            &proj_rect_f,
            &vp_rect,
            &cull_rect,
            &pass2_flag,
            &pass_color_word);
    }

    saved_fog_x = viewport->tex_stack_top->origin_pos.x;
    saved_fog_y = viewport->tex_stack_top->origin_pos.y;
    saved_fog_z = viewport->tex_stack_top->origin_pos.z;
    EnbDrawViewport_UpdateProjection(viewport_raw, 0.625f, 0.5f, 1.0f);

    enb_cull_begin_vif_gif_ad(viewport->gif_cursor, 5U, 4);
    enb_cull_push_ad_pair(
        viewport->gif_cursor,
        (u64)(u32)fbp_blocks | 0x50000ULL | (0xFFFFFFFFULL << 32),
        ENB_GS_REG_FRAME_1);
    enb_cull_push_ad_pair(
        viewport->gif_cursor,
        (u64)(u32)zbp_blocks | (0x3AULL << 24),
        ENB_GS_REG_ZBUF_1);
    enb_cull_push_ad_pair(viewport->gif_cursor, 0x32001ULL, ENB_GS_REG_TEST_1);
    enb_cull_push_ad_pair(viewport->gif_cursor, 0ULL, ENB_GS_REG_ALPHA_1);

    if (enb_cull_read_ro_u8(kEnbRoData_Table_401) != 0U) {
        const EnbGhostRenderNode *rnode = bone_obj;
        EnbVmdHit_SubmitBoundsPass(
            node->model_ptr_330->sub_mesh_a,
            viewport_raw,
            rnode->sub_slot_b_28,
            rnode->sub_slot_a_24,
            filter_cfg,
            1,
            0,
            node->lod_alpha_44,
            lod_scale);
    }

    enb_cull_begin_vif_gif_ad(viewport->gif_cursor, 2U, 1);
    enb_cull_push_ad_pair(
        viewport->gif_cursor,
        (u64)(u32)fbp_blocks | 0x50000ULL,
        ENB_GS_REG_FRAME_1);

    if (enb_cull_read_ro_u8(kEnbRoData_Table_402) != 0U) {
        s32 loop_max = enb_cull_read_ro_s32(kEnbRoData_Table_417);
        s32 i;

        for (i = 0; i < loop_max; i++) {
            void *mesh_ptr = (enb_cull_read_ro_u8(kEnbRoData_Table_411) != 0U)
                ? node->model_ptr_330->sub_mesh_b
                : node->model_ptr_330->sub_mesh_a;
            const EnbGhostRenderNode *rnode = bone_obj;

            EnbVmdHit_SubmitBoundsPass(
                mesh_ptr,
                viewport_raw,
                rnode->sub_slot_b_28,
                rnode->sub_slot_a_24,
                filter_cfg,
                1,
                0,
                node->lod_alpha_44,
                lod_scale * node->sub_scale_38);
        }
    }

    {
        EnbVec2f pos_a;
        EnbVec2f pos_b;

        pos_a.x = min_vec.x;
        pos_a.y = min_vec.y;
        pos_b.x = max_vec.x;
        pos_b.y = max_vec.y;
        EnbVmdMesh_SubmitPass5Overlay(
            node,
            viewport_raw,
            &cull_rect,
            &proj_rect_f,
            &proj_rect_g,
            &vp_rect,
            &center_vec,
            &pos_a,
            view_scale,
            &pos_b);
    }

    {
        EnbGifStreamCursor *cursor = viewport->gif_cursor;
        EnbDrawDispEnv *disp = (viewport->active_field_idx == 0)
            ? &viewport->disp_env_pair->field_even
            : &viewport->disp_env_pair->field_odd;
        u64 zbuf_reg_val = (disp->zbuf_reg & 0x1FFULL) | ((disp->zbuf_reg >> 24) & 0xFULL ? (((disp->zbuf_reg >> 24) & 0xFULL) << 24) : 0ULL);
        u64 frame_reg_val = (disp->frame_reg & 0x1FFULL) | 0x80000ULL | (0xFFFFFFFFULL << 32);

        (void)zbuf_reg_val;
        /* Restore FRAME_1, ZBUF_1, CLAMP_1, TEXA, TEST_1 from active display env */
        enb_cull_begin_vif_gif_ad(cursor, 6U, 5);
        enb_cull_push_ad_pair(cursor, frame_reg_val, ENB_GS_REG_FRAME_1);
        enb_cull_push_ad_pair(
            cursor,
            (u64)(u32)zbp_blocks | (0x3AULL << 24) | (1ULL << 32),
            ENB_GS_REG_ZBUF_1);
        enb_cull_push_ad_pair(cursor, 0ULL, ENB_GS_REG_CLAMP_1);
        enb_cull_push_ad_pair(cursor, 0x70000ULL, ENB_GS_REG_TEXA);
        enb_cull_push_ad_pair(cursor, 0x32001ULL, ENB_GS_REG_TEST_1);
    }

    {
        EnbScreenTexDesc saved_target;

        EnbScreenTexDesc_PopCopy(&saved_target, &viewport->tex_stack_top);
        EnbDrawViewport_PushRenderTargetSwapped(
            viewport_raw,
            EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top),
            0);
        {
            const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(
                EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top));
            EnbVec4_CopyFromVec3(&saved_fog_origin, origin_raw);
        }
        EnbDrawViewport_UpdateProjVec(viewport_raw, &saved_fog_origin);
        EnbDrawViewport_UpdateProjection(viewport_raw, saved_fog_x, saved_fog_y, saved_fog_z);
        EnbDrawViewport_SetScissorRect(viewport_raw, &vp_rect);
    }

    if (enb_cull_read_ro_u8(kEnbRoData_Table_422) != 0U) {
        u8 *zorder_bytes = gEnbBss_Buffer_185;
        void *zorder_raw = zorder_bytes + 0x10;
        EnbDrawZOrderTable_EnqueueDirect(zorder_raw, 0, &node->sub_pass_374[0], 0);
        return;
    }

    EnbGhostVmdEffect_Render(node, viewport_raw, lod_scale);

    if (enb_cull_read_ro_u8(kEnbRoData_Table_410) != 0U) {
        const EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
        u32 tex_fbp = (u32)(cur_tex->tex0 & 0x1FFULL);
        u64 tex_psm = (cur_tex->tex0 >> 16) & 0x3FULL;
        u32 clut_zbp = (u32)(cur_tex->clut_or_misc & 0x1FFULL);
        u64 clut_psm = (cur_tex->clut_or_misc >> 24) & 0x3FULL;
        u64 base_frame_val = (u64)tex_fbp | (tex_psm << 16) | (clut_psm << 24);
        u64 frame_val = base_frame_val | (0xFFFFFFFFULL << 32);
        const EnbGhostRenderNode *rnode = bone_obj;
        EnbGifStreamCursor *cursor = viewport->gif_cursor;

        enb_cull_begin_vif_gif_ad(cursor, 5U, 4);
        enb_cull_push_ad_pair(cursor, frame_val, ENB_GS_REG_FRAME_1);
        enb_cull_push_ad_pair(cursor, (u64)clut_zbp | (0x3AULL << 24), ENB_GS_REG_ZBUF_1);
        enb_cull_push_ad_pair(cursor, 0x52001ULL, ENB_GS_REG_TEST_1);
        enb_cull_push_ad_pair(cursor, 0ULL, ENB_GS_REG_ALPHA_1);

        EnbVmdHit_SubmitBoundsPass(
            node->model_ptr_330->sub_mesh_a,
            viewport_raw,
            rnode->sub_slot_b_28,
            rnode->sub_slot_a_24,
            filter_cfg,
            1,
            0,
            node->lod_alpha_44,
            1.0f);

        enb_cull_begin_vif_gif_ad(cursor, 4U, 3);
        enb_cull_push_ad_pair(cursor, base_frame_val, ENB_GS_REG_FRAME_1);
        enb_cull_push_ad_pair(cursor, (u64)clut_zbp | (0x3AULL << 24), ENB_GS_REG_ZBUF_1);
        enb_cull_push_ad_pair(cursor, 0x52000ULL, ENB_GS_REG_TEST_1);
    }
}

/* 0x001BB1A0 */
void EnbGhostVmdNode_DrawModel(void *node_raw, void *viewport_raw) {
    EnbGhostVmdNodeCullView *node = node_raw;
    const EnbGhostRenderNode *rnode = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    u32 prof_token = 0U;
    const void *vmd_raw;
    const EnbGhostVmdHeaderView *vmd_hdr;

    EnbProfileScope_Enter(&prof_token, 0x0BU);
    if (node->world_mat_468 == NULL) {
        EnbProfileScope_Exit(&prof_token, -1);
        return;
    }

    enb_vmd_apply_world_light_matrix(viewport, node->world_mat_468);
    if (node->fog_state_46c != NULL) {
        viewport->fog_state_ptr = node->fog_state_46c;
    }
    if (node->state_flag_450 != 0U) {
        viewport->state_flags_1f0 = node->state_flag_450;
    }

    vmd_raw = node->model_ptr_330->vmd_data_b8;
    vmd_hdr = vmd_raw;
    if (*vmd_hdr->type_tag_ptr != 5U) {
        void *unit_raw = node->model_ptr_330;
        EnbVmdCtrlObject *vmd_slot = EnbSceneModelUnit_GetVmdSlot(unit_raw, 4);

        if (vmd_slot != NULL) {
            void *vp_void = viewport_raw;
            EnbGhostRenderOptsArg opts_arg;
            opts_arg.count = (sptr)rnode->sub_slot_a_24;
            vmd_slot->vtable->render(
                vmd_slot,
                vp_void,
                node->bone_owner_14.bone_mats,
                opts_arg.ptr);
        }
        EnbProfileScope_Exit(&prof_token, -1);
        return;
    }

    {
        u32 ret_tag;
        u64 cnt_tag;
        u32 fog_r = 0U;
        u32 fog_g = 0U;
        u32 fog_b = 0U;
        u64 fog_src;
        u64 fog_word = 0ULL;
        void *cursor_raw = viewport->gif_cursor;

        CRT__memcpy(&fog_r, &viewport->fog_state_390.raw_bytes[0x10], 4U);
        CRT__memcpy(&fog_g, &viewport->fog_state_390.raw_bytes[0x14], 4U);
        CRT__memcpy(&fog_b, &viewport->fog_state_390.raw_bytes[0x18], 4U);
        fog_src = (u64)fog_r | ((u64)fog_g << 8) | ((u64)fog_b << 16);

        DmaPacket_WriteRetTag(&ret_tag, 2U);
        DmaPacket_WriteCntTag(&cnt_tag, 2U);
        GifPacket_PushQuad(cursor_raw, &ret_tag, &cnt_tag);
        EnbGifStream_PushAdTag(viewport->gif_cursor, 1U, 1);
        EnbGifAd_WriteFogCol(viewport->gif_cursor, EnbGsFogColReg_CopyWord(&fog_word, &fog_src));
    }

    {
        const EnbGhostFilterCullCfgView *filter_cfg = enb_vmd_select_filter_cfg(node->alt_env_flag_c8);

        if (node->blend_mode_30 == 0) {
            EnbVmdHit_SubmitBoundsPass(
                node->model_ptr_330->sub_mesh_a,
                viewport_raw,
                rnode->sub_slot_b_28,
                rnode->sub_slot_a_24,
                filter_cfg,
                1,
                1,
                1.0f,
                1.0f);
        } else {
            EnbDrawLightRig rig;
            EnbMat44 saved_colors;
            EnbVec4f scaled_light;

            {
                const void *dirs_raw = &viewport->light_dirs[0];
                const void *colors_raw = &viewport->light_colors[0];
                const void *rig_colors_raw = &rig.colors;
                void *rig_raw = &rig;
                void *rig_colors_mut = &rig.colors;
                void *saved_colors_mut = &saved_colors;

                (void)rig_colors_raw;
                EnbVu0_CopyMat3x3Rows(rig_raw, dirs_raw);
                sceVu0CopyMatrix(saved_colors_mut, colors_raw);
                sceVu0CopyMatrix(rig_colors_mut, colors_raw);
            }

            scaled_light.x = filter_cfg->light_rgb_a0[0];
            scaled_light.y = filter_cfg->light_rgb_a0[1];
            scaled_light.z = filter_cfg->light_rgb_a0[2];
            scaled_light.w = 0.5f;

            if (enb_cull_read_ro_u8(kEnbRoData_Table_425) == 0U && (u8)node->blend_mode_30 == 2U) {
                const EnbGhostFilterCullCfgView *base_cfg = enb_vmd_select_filter_cfg(0U);
                scaled_light.x += base_cfg->mode2_bias_70;
                scaled_light.y += base_cfg->mode2_bias_70;
                scaled_light.z += base_cfg->mode2_bias_70;
            }

            rig.colors.m[3][0] = scaled_light.x * node->lod_alpha_44;
            rig.colors.m[3][1] = scaled_light.y * node->lod_alpha_44;
            rig.colors.m[3][2] = scaled_light.z * node->lod_alpha_44;
            rig.colors.m[3][3] = scaled_light.w;

            EnbDrawViewport_SetLightRig(viewport_raw, &rig);
            EnbVmdBone_RenderTree(node, viewport_raw);
            EnbVu0_CopyMat44(&rig.colors, &saved_colors);
            EnbDrawViewport_SetLightRig(viewport_raw, &rig);
        }
    }

    if (enb_cull_read_ro_u8(kEnbRoData_Table_428) == 1U) {
        s32 gate_idx = enb_cull_read_ro_s32(kEnbRoData_Table_430);
        s32 cur_cnt = enb_cull_read_ro_s32(kEnbRoData_Table_420);

        if (gate_idx == -1 || gate_idx == cur_cnt) {
            EnbVramViewer *viewer = gEnbGp_State_76;
            void *vp_void = viewport_raw;
            EnbVramViewer_Render(viewer, vp_void);
        }
    }

    enb_cull_write_mut_s32(
        kEnbRoData_Table_420,
        enb_cull_read_mut_s32(kEnbRoData_Table_420) + 1);
    EnbProfileScope_Exit(&prof_token, -1);
}

/* 0x001BB690 */
void EnbGhostVmdNode_SubmitSlot6(void *node_raw, void *viewport_raw) {
    EnbGhostVmdNodeCullView *node = node_raw;
    const EnbGhostRenderNode *rnode = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    void *unit_raw = node->model_ptr_330;
    EnbVmdCtrlObject *vmd_slot = EnbSceneModelUnit_GetVmdSlot(unit_raw, 6);

    if (vmd_slot == NULL) {
        return;
    }

    enb_vmd_apply_world_light_matrix(viewport, node->world_mat_468);
    viewport->state_flags_1f0 = node->state_flag_450;
    {
        void *vp_void = viewport_raw;
        EnbGhostRenderOptsArg opts_arg;
        opts_arg.count = (sptr)rnode->sub_slot_a_24;
        vmd_slot->vtable->render(
            vmd_slot,
            vp_void,
            node->bone_owner_14.bone_mats,
            opts_arg.ptr);
    }
}

/* 0x001BB930 */
f32 EnbVmdMesh_ComputeLodScale(void *node_raw, f32 scale, f32 factor) {
    const EnbGhostVmdNodeCullView *node = node_raw;
    const EnbGhostFilterCullCfgView *filter_cfg;
    f32 lo;
    f32 hi;
    f32 denom;
    f32 k_val;
    f32 t;
    f32 result;

    if (enb_cull_read_ro_u8(kEnbRoData_Table_426) != 1U
        && enb_cull_read_ro_u8(kEnbRoData_Table_433) != 1U) {
        return 1.0f * scale;
    }

    filter_cfg = enb_vmd_select_filter_cfg(0U);
    if (enb_cull_read_ro_u8(kEnbRoData_Table_434) != 0U) {
        lo = node->lod_range_410.z;
        hi = node->lod_range_410.w;
        k_val = filter_cfg->lod_k_alt_bc;
    } else {
        lo = node->lod_range_410.x;
        hi = node->lod_range_410.y;
        k_val = filter_cfg->lod_k_main_b8;
    }

    denom = hi - lo;
    if (denom == 0.0f) {
        denom = 1e-5f;
    }

    t = 1.0f - (factor - lo) / denom;
    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > 1.0f) {
        t = 1.0f;
    }

    result = k_val * (t * t);
    if (result > 1.0f) {
        result = 1.0f;
    }
    return result * scale;
}

/* 0x001BB930 */
void EnbVmdMesh_SetLodScale(f32 scale, f32 factor) {
    /* NOTE: game_protos.h / ghost_render_pass.c declare 2-arg void;
       real 0x001BB930 logic is in EnbVmdMesh_ComputeLodScale(node, scale, factor). */
    (void)scale;
    (void)factor;
}
