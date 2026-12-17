#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#include "render/ghost_render_pass.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"

static u8 enb_ghost_read_ro_u8(const u32 *ro_word) {
    const void *raw = ro_word;
    const u8 *bytes = raw;
    return bytes[0];
}

static void enb_ghost_write_gs_ad(EnbGifStreamCursor *cursor, u64 reg_val, u64 reg_addr) {
    cursor->write_ptr[0] = reg_val;
    cursor->write_ptr[1] = reg_addr;
    cursor->write_ptr += 2;
}

static u64 enb_ghost_pack_zbuf1(const EnbScreenTexDesc *tex_desc) {
    u64 zbp = tex_desc->clut_or_misc & 0x1FFULL;
    u64 psm = (tex_desc->clut_or_misc >> 24) & 0xFULL;
    return zbp | (psm << 24) | (1ULL << 32);
}

static void enb_ghost_push_dma_gif_hdr(EnbGifStreamCursor *cursor, u32 qwc, s32 nloop) {
    u32 ret_tag[4] = { 0U, 0U, 0U, 0U };
    u64 cnt_tag[2] = { 0ULL, 0ULL };
    void *pkt_cursor = cursor;

    DmaPacket_WriteRetTag(&ret_tag[0], (u16)qwc);
    DmaPacket_WriteCntTag(&cnt_tag[0], qwc);
    GifPacket_PushQuad(pkt_cursor, &ret_tag[0], &cnt_tag[0]);
    EnbGifStream_PushAdTag(cursor, 1U, nloop);
}

static void enb_ghost_write_zbuf_restore(EnbGifStreamCursor *cursor, const EnbScreenTexDesc *tex_desc) {
    u64 z_src = enb_ghost_pack_zbuf1(tex_desc);
    u64 z_reg = 0ULL;

    enb_ghost_push_dma_gif_hdr(cursor, 2U, 1);
    EnbGifAd_WriteZbuf1(cursor, EnbGsZbufReg_Copy(&z_reg, &z_src));
}

static void enb_ghost_setup_light_view_matrix(EnbDrawViewportView *viewport, const EnbMat44 *src_mat, f32 row3_w) {
    EnbMat44 inv_mul;
    EnbMat44 xf_mat;
    EnbMat44 cam_basis;
    EnbMat44 combined;
    s32 row_idx;

    EnbVu0_CopyMat44(&viewport->work_mat_120, src_mat);
    EnbVu0_MulMatrices(&inv_mul, &viewport->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(viewport));
    EnbVu0_CopyMat44(&viewport->work_mat_160, &inv_mul);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&viewport->work_mat_160));
    EnbVu0_ApplyTransformToMat(&xf_mat, src_mat);
    for (row_idx = 0; row_idx < 3; row_idx++) {
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, row_idx));
    }
    EnbVec4_Set(EnbVu0_GetMatRow(&xf_mat, 3), 0.0f, 0.0f, 0.0f, row3_w);
    EnbVu0_CopyMat3x3Rows(&cam_basis, &viewport->camera.view_mat);
    EnbVu0_MulMatrices(&combined, &xf_mat, &cam_basis);
    EnbVu0_CopyMat44(&viewport->work_mat_1a0, &combined);
}

static void enb_ghost_init_light_rig(EnbDrawLightRig *rig, const EnbDrawViewportView *viewport) {
    EnbMat44 src_colors;
    s32 i;

    for (i = 0; i < 3; i++) {
        rig->dirs[i].x = viewport->light_dirs[i].x;
        rig->dirs[i].y = viewport->light_dirs[i].y;
        rig->dirs[i].z = viewport->light_dirs[i].z;
        rig->dirs[i].w = 1.0f;
    }
    src_colors.m[0][0] = viewport->light_colors[0].x;
    src_colors.m[0][1] = viewport->light_colors[0].y;
    src_colors.m[0][2] = viewport->light_colors[0].z;
    src_colors.m[0][3] = viewport->light_colors[0].w;
    src_colors.m[1][0] = viewport->light_colors[1].x;
    src_colors.m[1][1] = viewport->light_colors[1].y;
    src_colors.m[1][2] = viewport->light_colors[1].z;
    src_colors.m[1][3] = viewport->light_colors[1].w;
    src_colors.m[2][0] = viewport->light_colors[2].x;
    src_colors.m[2][1] = viewport->light_colors[2].y;
    src_colors.m[2][2] = viewport->light_colors[2].z;
    src_colors.m[2][3] = viewport->light_colors[2].w;
    src_colors.m[3][0] = viewport->ambient_color.x;
    src_colors.m[3][1] = viewport->ambient_color.y;
    src_colors.m[3][2] = viewport->ambient_color.z;
    src_colors.m[3][3] = viewport->ambient_color.w;
    sceVu0CopyMatrix(rig->colors.m, src_colors.m);
}

static u32 enb_ghost_float_to_byte(f32 val) {
    if (val >= 2147483648.0f) {
        return ((u32)(s32)(val - 2147483648.0f) | 0x80000000U) & 0xFFU;
    }
    return ((u32)(s32)val) & 0xFFU;
}

static void enb_ghost_emit_vram_clear_setup(EnbGifStreamCursor *cursor, s32 fbp_blocks, s32 zbp_blocks) {
    u64 *p = cursor->write_ptr;

    p[0] = 0x10000005ULL;
    p[1] = 0x5000000500000000ULL;
    p[2] = (0x10000005ULL << 32) | 0x8004ULL;
    p[3] = 0x0EULL;
    p[4] = ((u64)(u32)fbp_blocks) | 0x50000ULL;
    p[5] = 0x4CULL;
    p[6] = ((u64)(s64)zbp_blocks) | 0x3A000000ULL;
    p[7] = 0x4EULL;
    p[8] = 0x32001ULL;
    p[9] = 0x47ULL;
    p[10] = 0ULL;
    p[11] = 0x42ULL;
    cursor->write_ptr = p + 12;
}

static void enb_ghost_emit_pass2_gs_state(EnbDrawViewportView *viewport) {
    const EnbDrawDispEnv *disp = (viewport->active_field_idx != 0)
        ? &viewport->disp_env_pair->field_odd
        : &viewport->disp_env_pair->field_even;
    u64 frame_fbp = disp->frame_reg & 0x1FFULL;
    u64 zbuf_val = (disp->zbuf_reg & 0x1FFULL) | (((disp->zbuf_reg >> 24) & 0xFULL) << 24);
    u64 *p = viewport->gif_cursor->write_ptr;

    p[0] = 0x10000006ULL;
    p[1] = 0x5000000600000000ULL;
    p[2] = (0x10000006ULL << 32) | 0x8005ULL;
    p[3] = 0x0EULL;
    p[4] = frame_fbp | 0x80000ULL;
    p[5] = 0x4CULL;
    p[6] = zbuf_val;
    p[7] = 0x4EULL;
    p[8] = 0ULL;
    p[9] = 0x08ULL;
    p[10] = 0x44ULL;
    p[11] = 0x42ULL;
    p[12] = 0x70000ULL;
    p[13] = 0x47ULL;
    viewport->gif_cursor->write_ptr = p + 14;
}

void EnbGhostRenderPass_RenderEffect(void *node_raw, void *viewport_raw) {
    EnbGhostRenderNode *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    void *vp_raw = viewport;
    void *sub14_raw = &node->sub14_head;
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *ghost_env = env_raw;
    const EnbGhostEnvMetrics134 *metrics = ghost_env->metrics_134;
    const EnbGhostEnvFilterCfg *filter_cfg = (node->alt_env_flag_c8 != 0U)
        ? ghost_env->alt_filter_cfg_144
        : ghost_env->filter_cfg_94;
    EnbVec4f vec_a;
    EnbVec4f vec_b;
    EnbVec4f vec_c;
    EnbVec4f vec_d;
    EnbVec4f vec_e;
    EnbVec4f vec_f;
    EnbVec4f vec_g;
    EnbRect4i rect;
    EnbRect4i scissor_rect;
    EnbScreenTexDesc saved_target;
    EnbVec3f saved_fog;
    EnbDrawLightRig rig;
    EnbMat44 backup_mat;
    EnbMat44 shifted_mat;
    s32 flag_out = 0;
    s32 base_vram_bytes;
    s32 fbp_blocks;
    s32 zbp_blocks;
    s32 sub_loop_max;
    s32 total_strips;
    s32 i;
    f32 blend_val;
    f32 pass_scale;
    f32 alpha_scale;
    u32 tex_tbp0;

    if (EnbVmd_IsValidModelMagic(node->model_ptr_330->vmd_data_b8) == 0U) {
        return;
    }

    enb_ghost_setup_light_view_matrix(viewport, node->world_mat_468, 1.0f);
    viewport->fog_state_ptr = node->fog_state_46c;
    rect = viewport->tex_stack_top->viewport_rect;

    if (EnbVmdBounds_CullFrustum(node, viewport, sub14_raw, &vec_e, &vec_d, &vec_c, &vec_b, &vec_a) == 0) {
        return;
    }

    EnbVmdBounds_ProjectRect(node, &vec_f, &vec_g, &vec_e, &vec_d, &rect);
    EnbScreenTexDesc_PopCopy(&saved_target, &viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTarget(viewport->tex_stack_top, vp_raw, 0);

    base_vram_bytes = (s32)(EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU)
        + (EnbGs_CalcColorBufferSize(512U, 448U, 0U) << 1));
    fbp_blocks = (base_vram_bytes + 0x1FFF) >> 13;
    zbp_blocks = (((base_vram_bytes + (s32)EnbGs_CalcColorBufferSize(320U, 224U, 0U)) + 0x1FFF) >> 13);

    scissor_rect.x0 = 0;
    scissor_rect.y0 = 0;
    scissor_rect.x1 = 320;
    scissor_rect.y1 = 224;
    EnbDrawViewport_SetScissorRect(vp_raw, &scissor_rect);
    EnbVmdMesh_SubmitPass6(node, viewport, &vec_f, &rect, &vec_e, NULL, &flag_out);

    saved_fog.x = viewport->tex_stack_top->origin_pos.x;
    saved_fog.y = viewport->tex_stack_top->origin_pos.y;
    saved_fog.z = viewport->tex_stack_top->origin_pos.z;
    EnbDrawViewport_UpdateProjection(vp_raw, 0.625f, 0.5f, 1.0f);

    enb_ghost_emit_vram_clear_setup(viewport->gif_cursor, fbp_blocks, zbp_blocks);
    EnbVmdMesh_SetLodScale(node->scale_464, vec_c.w / viewport->camera.aspect_scale);

    pass_scale = metrics->pass_scale_5c;
    blend_val = metrics->pass_blend_68;
    enb_ghost_init_light_rig(&rig, viewport);
    rig.colors.m[3][0] = filter_cfg->tint_b_60 * pass_scale;
    rig.colors.m[3][1] = filter_cfg->light_y_64 * pass_scale;
    rig.colors.m[3][2] = filter_cfg->light_z_68 * pass_scale;
    rig.colors.m[3][3] = 0.5f;
    EnbDrawViewport_SetLightRig(vp_raw, &rig);

    EnbVu0_CopyMat44(&backup_mat, &viewport->work_mat_120);
    EnbVu0_CopyMat44(&shifted_mat, &viewport->work_mat_120);
    shifted_mat.m[3][1] -= 0.5f;
    shifted_mat.m[3][3] = 1.0f;
    EnbVu0_CopyMat44(&viewport->work_mat_120, &shifted_mat);
    enb_ghost_setup_light_view_matrix(viewport, &shifted_mat, 1.0f);

    if (enb_ghost_read_ro_u8(kEnbRoData_Table_402) != 0U) {
        sub_loop_max = (s32)kEnbRoData_Table_417[0];
        for (i = 0; i < sub_loop_max; i++) {
            u8 *mesh_ptr = (enb_ghost_read_ro_u8(kEnbRoData_Table_411) != 0U)
                ? node->model_ptr_330->sub_mesh_b
                : node->model_ptr_330->sub_mesh_a;
            EnbVmdHit_SubmitBoundsPass(mesh_ptr, viewport, node->sub_slot_b_28, node->sub_slot_a_24, filter_cfg, 1, 0, pass_scale, blend_val);
        }
    }

    enb_ghost_setup_light_view_matrix(viewport, &backup_mat, 1.0f);
    enb_ghost_emit_pass2_gs_state(viewport);

    EnbDrawViewport_PushRenderTargetSwapped(vp_raw, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);
    {
        EnbVec4f restored_fog;
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top));
        EnbVec4_CopyFromVec3(&restored_fog, origin_raw);
        EnbDrawViewport_UpdateProjVec(vp_raw, &restored_fog);
    }
    EnbDrawViewport_UpdateProjection(vp_raw, saved_fog.x, saved_fog.y, saved_fog.z);
    EnbDrawViewport_SetScissorRect(vp_raw, &rect);

    if (enb_ghost_read_ro_u8(kEnbRoData_Table_422) == 0U) {
        EnbGifStreamCursor *cursor = viewport->gif_cursor;
        u64 z_src = enb_ghost_pack_zbuf1(viewport->tex_stack_top);
        u64 z_reg = 0ULL;
        u64 alpha_src = 0x48ULL;
        u64 alpha_reg = 0ULL;
        u64 test_src = 0x3000DULL;
        u64 test_reg = 0ULL;
        EnbRect4i orig_tex = node->tex_rect_350;

        enb_ghost_push_dma_gif_hdr(cursor, 4U, 3);
        EnbGifAd_WriteZbuf1(cursor, EnbGsZbufReg_Copy(&z_reg, &z_src));
        EnbGifAd_WriteAlpha1(cursor, EnbGsAlphaReg_Copy(&alpha_reg, &alpha_src));
        EnbGifAd_WriteTest1(cursor, EnbGsTestReg_Copy(&test_reg, &test_src));

        total_strips = node->span_count_b_3e4 + (node->span_count_a_3e0 << 1);
        alpha_scale = blend_val * (node->sub_scale_38 / (f32)total_strips);
        if (total_strips > 0) {
            tex_tbp0 = ((u32)base_vram_bytes + 0xFFU) >> 8;
            for (i = 0; i < total_strips; i++) {
                EnbGhostQuadBlitCmd cmd;
                u32 blit_out[4];
                u32 alpha_byte;
                f32 inset;

                if (i < node->span_count_b_3e4) {
                    inset = node->span_base_3d4;
                } else {
                    s32 diff = i - node->span_count_b_3e4;
                    s32 step_mul = (diff / 2) + 1;
                    f32 dir = ((f32)((i & 1) << 1)) - 1.0f;
                    inset = node->span_base_3d4 + (node->span_step_3ec * (dir * (f32)step_mul));
                }

                node->tex_rect_350.x0 = orig_tex.x0;
                node->tex_rect_350.y0 = (s32)((f32)orig_tex.y0 - inset);
                node->tex_rect_350.x1 = orig_tex.x1;
                node->tex_rect_350.y1 = (s32)((f32)orig_tex.y1 - inset);

                cmd.tex_w_or_page = (s32)(viewport->tex_stack_top->tex0 & 0x1FFULL);
                cmd.tex_h_or_psm = (s32)((viewport->tex_stack_top->tex0 >> 16) & 0x3FULL);
                cmd.mode_08 = 0;
                cmd.pad_0c = 0;
                cmd.tex0_10 = (0xAULL << 32) | 0x24014000ULL | (u64)tex_tbp0;
                cmd.reg_60_18 = 0x60ULL;
                cmd.test_reg_20 = 0x3000DULL;
                cmd.alpha_reg_28 = 0x48ULL;
                cmd.reserved_30 = 0ULL;
                cmd.mono_flag = 0U;
                cmd.pad_39[0] = 0U;
                cmd.pad_39[1] = 0U;
                cmd.pad_39[2] = 0U;
                cmd.z_40 = node->tex_z_370;
                cmd.v0_pos_44.x = node->disp_rect_360.x0;
                cmd.v0_pos_44.y = node->disp_rect_360.y0;
                cmd.v1_pos_4c.x = node->disp_rect_360.x1;
                cmd.v1_pos_4c.y = node->disp_rect_360.y1;
                cmd.uv0_54.x = node->tex_rect_350.x0;
                cmd.uv0_54.y = node->tex_rect_350.y0;
                cmd.uv1_5c.x = node->tex_rect_350.x1;
                cmd.uv1_5c.y = node->tex_rect_350.y1;
                cmd.clip0_64.x = 0;
                cmd.clip0_64.y = 0;
                cmd.clip1_6c.x = 320;
                cmd.clip1_6c.y = 224;
                alpha_byte = enb_ghost_float_to_byte(128.0f * node->span_alpha_scale_3e8 * alpha_scale);
                cmd.rgba_3c = ENB_GS_RGBA_NEUTRAL(alpha_byte);
                EnbScreenQuad_DrawStripOverlay(&blit_out[0], viewport, &cmd);
            }
        }
        enb_ghost_write_zbuf_restore(cursor, viewport->tex_stack_top);
    } else {
        void *zorder_raw = &gEnbBss_Buffer_185;
        if (gEnbBss_Buffer_185 != NULL) {
            u8 *zorder_bytes = gEnbBss_Buffer_185;
            zorder_raw = zorder_bytes + 0x10;
            EnbDrawZOrderTable_EnqueueDirect(zorder_raw, 0, &node->sub_pass_374[0], 0);
        }
    }
}

void EnbGifAd_WriteTest1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_ghost_write_gs_ad(cursor, *reg_val, 0x47ULL);
}

void EnbGifAd_WriteAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_ghost_write_gs_ad(cursor, *reg_val, 0x42ULL);
}

void EnbGifAd_WriteZbuf1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_ghost_write_gs_ad(cursor, *reg_val, 0x4EULL);
}

void EnbGhostRenderPass_FlushSceneEffect(void *node_raw, void *viewport_raw) {
    EnbGhostRenderNode *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    void *vp_raw = viewport;
    u32 fog_r = 0U;
    u32 fog_g = 0U;
    u32 fog_b = 0U;
    u64 fog_src;
    u64 fog_reg = 0ULL;
    EnbDrawLightRig rig;
    EnbVec4f saved_ambient;
    void *vram_viewer_raw;

    CRT__memcpy(&fog_r, &viewport->fog_state_390.raw_bytes[0x10], 4U);
    CRT__memcpy(&fog_g, &viewport->fog_state_390.raw_bytes[0x14], 4U);
    CRT__memcpy(&fog_b, &viewport->fog_state_390.raw_bytes[0x18], 4U);
    fog_src = ((u64)fog_r) | (((u64)fog_g) << 8) | (((u64)fog_b) << 16);

    enb_ghost_push_dma_gif_hdr(viewport->gif_cursor, 2U, 1);
    EnbGifAd_WriteFogCol(viewport->gif_cursor, EnbGsFogColReg_CopyWord(&fog_reg, &fog_src));

    enb_ghost_init_light_rig(&rig, viewport);
    saved_ambient.x = rig.colors.m[3][0];
    saved_ambient.y = rig.colors.m[3][1];
    saved_ambient.z = rig.colors.m[3][2];
    saved_ambient.w = rig.colors.m[3][3];
    EnbDrawViewport_SetLightRig(vp_raw, &rig);

    EnbGhostRenderPass_RenderEffect(node, viewport);

    rig.colors.m[3][0] = saved_ambient.x;
    rig.colors.m[3][1] = saved_ambient.y;
    rig.colors.m[3][2] = saved_ambient.z;
    rig.colors.m[3][3] = saved_ambient.w;
    EnbDrawViewport_SetLightRig(vp_raw, &rig);

    if (enb_ghost_read_ro_u8(kEnbRoData_Table_429) == 1U) {
        s32 gate = (s32)kEnbRoData_Table_430[0];
        if (gate == -1 || gate == (s32)kEnbRoData_Table_431[0]) {
            vram_viewer_raw = gEnbGp_State_76;
            EnbVramViewer_Render(vram_viewer_raw, vp_raw);
        }
    }
    kEnbRoData_Table_431[0] += 1U;
}

void EnbGifAd_WriteFogCol(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_ghost_write_gs_ad(cursor, *reg_val, 0x3DULL);
}

void EnbGhostRender_TransformBones(void *bone_obj_raw, void *viewport_raw) {
    EnbGhostBoneArray *bone_obj = bone_obj_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    const void *sub_raw = viewport->tail_4e60_ptr;
    const EnbGhostViewportSub480 *sub480 = sub_raw;
    EnbMat44 backup_mats[34];
    EnbMat44 base_mat;
    s32 i;

    if (sub480 == NULL) {
        return;
    }

    base_mat = *sub480->base_mat_30;
    CRT__memcpy(&backup_mats[0], bone_obj->mats, 0x880U);
    for (i = 0; i < bone_obj->bone_count; i++) {
        sceVu0MulMatrix(bone_obj->mats[i].m, base_mat.m, bone_obj->mats[i].m);
    }
    EnbVmdBone_RenderTree(bone_obj, viewport);
    CRT__memcpy(bone_obj->mats, &backup_mats[0], (u32)(bone_obj->bone_count << 6));
}

void EnbGhostRenderPass_ProfileFlush(void *adapter_raw, void *viewport_raw) {
    EnbGhostPassAdapter *adapter = adapter_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    u32 scope_id = 0U;

    EnbProfileScope_Enter(&scope_id, 0xBU);
    EnbGhostRenderPass_FlushSceneEffect(adapter->owner_04, viewport);
    EnbProfileScope_Exit(&scope_id, -1);
}

#if defined(__clang__)
#pragma clang diagnostic pop
#endif
