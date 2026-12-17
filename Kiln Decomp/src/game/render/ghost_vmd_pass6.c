#include "common.h"
#include "types/all_types.h"
#include "hw/ee_regs.h"
#include "globals.h"
#include "game_protos.h"
#include "render/ghost_vmd_pass6.h"

static u8 enb_pass6_read_ro_u8(const u32 *ro_word) {
    const void *raw = ro_word;
    const u8 *bytes = raw;
    return bytes[0];
}

static s32 enb_pass6_read_mut_s32(u32 *word_ptr) {
    void *raw = word_ptr;
    s32 *sptr_val = raw;
    return *sptr_val;
}

static void enb_pass6_write_mut_s32(u32 *word_ptr, s32 val) {
    void *raw = word_ptr;
    s32 *sptr_val = raw;
    *sptr_val = val;
}

static u32 enb_pass6_ceil_log2(s32 val) {
    s32 pow2 = 1;
    u32 exp_bits = 0U;

    if (val >= 2) {
        do {
            pow2 <<= 1;
            exp_bits++;
        } while (pow2 < val);
    }
    return exp_bits;
}

static u64 enb_pass6_pack_tex0(
    const EnbScreenTexDesc *tex_desc,
    u32 tbp_base_word,
    u32 log2_w,
    u32 log2_h) {
    u32 tbp = tbp_base_word & 0x1FFU;
    u32 tbp_shifted = ((s32)(tbp << 11) >= 0)
        ? (u32)((s32)(tbp << 11) >> 6)
        : (u32)(((s32)(tbp << 11) + 0x3F) >> 6);
    u64 psm = (tex_desc->tex0 >> 16) & 0x3FULL;

    return (u64)tbp_shifted | (psm << 14) | ((u64)log2_w << 26) | ((u64)log2_h << 30);
}

static s32 enb_pass6_align_vram_blocks(s32 byte_offset) {
    return (byte_offset >= -0x1FFF)
        ? ((byte_offset + 0x1FFF) >> 13)
        : ((byte_offset + 0x3FFE) >> 13);
}

static void enb_pass6_begin_vif_gif_ad(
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

static void enb_pass6_push_ad_pair(
    EnbGifStreamCursor *cursor,
    u64 value,
    u64 reg_addr) {
    cursor->write_ptr[0] = value;
    cursor->write_ptr[1] = reg_addr;
    cursor->write_ptr += 2;
}

static s32 enb_pass6_div2_signed(s32 x) {
    return (x >= 0) ? (x >> 1) : ((x + 1) >> 1);
}

static void enb_pass6_halve_rect(EnbRect4i *dst, const EnbRect4i *src) {
    s32 x0 = enb_pass6_div2_signed(src->x0);
    s32 y0 = enb_pass6_div2_signed(src->y0);
    s32 x1 = x0 + enb_pass6_div2_signed(src->x1 - src->x0);
    s32 y1 = y0 + enb_pass6_div2_signed(src->y1 - src->y0);

    dst->x0 = x0;
    dst->y0 = y0;
    dst->x1 = x1;
    dst->y1 = y1;
}

static void enb_pass6_project_rect_to_target(
    EnbRect4i *dst,
    const EnbRect4i *src,
    const EnbRect4i *vp_rect,
    f32 target_w,
    f32 target_h,
    f32 origin_x,
    f32 origin_y) {
    f32 vp_w = (f32)(vp_rect->x1 - vp_rect->x0);
    f32 vp_h = (f32)(vp_rect->y1 - vp_rect->y0);
    f32 half_vp_w = vp_w / 2.0f;
    f32 half_vp_h = vp_h / 2.0f;
    f32 rel_x0 = (f32)(src->x0 - vp_rect->x0) - half_vp_w;
    f32 rel_x1 = (f32)(src->x1 - vp_rect->x0) - half_vp_w;
    f32 rel_y0 = (f32)(src->y0 - vp_rect->y0) - half_vp_h;
    f32 rel_y1 = (f32)(src->y1 - vp_rect->y0) - half_vp_h;
    f32 fx0 = origin_x + (target_w * rel_x0) / vp_w;
    f32 fx1 = origin_x + (target_w * rel_x1) / vp_w;
    f32 fy0 = origin_y + (target_h * rel_y0) / vp_h;
    f32 fy1 = origin_y + (target_h * rel_y1) / vp_h;
    s32 ix0 = (s32)fx0;
    s32 iy0 = (s32)fy0;

    dst->x0 = ix0;
    dst->y0 = iy0;
    dst->x1 = ix0 + (s32)(fx1 - fx0);
    dst->y1 = iy0 + (s32)(fy1 - fy0);
}

/* 0x001B87D0 */
void EnbVmdMesh_SubmitPass5Overlay(
    void *node_raw,
    void *viewport_raw,
    const EnbRect4i *tex_rect,
    const EnbRect4i *disp_rect,
    const EnbRect4i *uv_rect,
    const EnbRect4i *alt_rect,
    const EnbVec4f *clip_vec,
    const EnbVec2f *pos_a,
    f32 scale_factor,
    const EnbVec2f *pos_b) {
    EnbGhostVmdNodePassView *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    EnbRect4i base_rect = { 0, 0, 320, 224 };
    EnbGhostQuadBlitCmd cmd;
    s32 base_bytes;
    s32 zbp_total;
    s32 zbp_aligned;
    s32 zbp_blocks;
    s32 fbp_blocks;
    const EnbScreenTexDesc *tex_desc;
    u32 log2_w;
    u32 log2_h;
    f32 blend_val = 0.0f;
    s32 mask_steps = 0;

    base_bytes = (s32)(EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU)
        + (EnbGs_CalcColorBufferSize(512U, 448U, 0U) << 1));
    zbp_total = base_bytes + (s32)EnbGs_CalcColorBufferSize(320U, 224U, 0U);
    zbp_aligned = enb_pass6_align_vram_blocks(zbp_total) << 13;
    zbp_blocks = enb_pass6_align_vram_blocks(zbp_aligned);
    fbp_blocks = enb_pass6_align_vram_blocks(base_bytes);

    cmd.tex_w_or_page = fbp_blocks;
    cmd.tex_h_or_psm = 5;
    cmd.mode_08 = 0;

    tex_desc = viewport->tex_stack_top;
    log2_w = enb_pass6_ceil_log2(tex_desc->width);
    log2_h = enb_pass6_ceil_log2(tex_desc->height);
    cmd.tex0_10 = enb_pass6_pack_tex0(
        tex_desc,
        (u32)(tex_desc->tex0 & 0x1FFULL),
        log2_w,
        log2_h);
    cmd.reg_60_18 = 0x60ULL;
    cmd.test_reg_20 = 0x31003ULL;
    cmd.alpha_reg_28 = 0ULL;
    cmd.z_40 = 0;
    cmd.mono_flag = 0U;

    if (enb_pass6_read_ro_u8(kEnbRoData_Table_405) != 0U) {
        cmd.v0_pos_44.x = tex_rect->x0;
        cmd.v0_pos_44.y = tex_rect->y0;
        cmd.v1_pos_4c.x = tex_rect->x1;
        cmd.v1_pos_4c.y = tex_rect->y1;
        cmd.uv0_54.x = (disp_rect->x0 != 0) ? (disp_rect->x0 - 16) : 0;
        cmd.uv0_54.y = (disp_rect->y0 != 0) ? (disp_rect->y0 - 16) : 0;
        cmd.uv1_5c.x = disp_rect->x1 + 16;
        cmd.uv1_5c.y = disp_rect->y1 + 16;
    } else {
        cmd.v0_pos_44.x = alt_rect->x0;
        cmd.v0_pos_44.y = alt_rect->y0;
        cmd.v1_pos_4c.x = alt_rect->x1;
        cmd.v1_pos_4c.y = alt_rect->y1;
        cmd.uv0_54.x = base_rect.x0;
        cmd.uv0_54.y = base_rect.y0;
        cmd.uv1_5c.x = base_rect.x1;
        cmd.uv1_5c.y = base_rect.y1;
    }
    cmd.clip0_64.x = base_rect.x0;
    cmd.clip0_64.y = base_rect.y0;
    cmd.clip1_6c.x = base_rect.x1;
    cmd.clip1_6c.y = base_rect.y1;

    enb_pass6_begin_vif_gif_ad(viewport->gif_cursor, 2U, 1);
    enb_pass6_push_ad_pair(
        viewport->gif_cursor,
        (u64)(u32)zbp_blocks | (0x3AULL << 24) | (1ULL << 32),
        ENB_GS_REG_ZBUF_1);

    if (enb_pass6_read_ro_u8(kEnbRoData_Table_404) == 0U) {
        return;
    }

    {
        f32 dx = pos_b->x - pos_a->x;
        f32 dy = pos_b->y - pos_a->y;
        const void *env_sub_raw = gEnbScene_DefaultEnvRootPtr->env_view;
        const EnbGhostEnvView *env_sub = env_sub_raw;
        const void *filter_cfg_raw = env_sub->filter_cfg_94;
        const EnbGhostFilterOverlayView *filter_cfg = filter_cfg_raw;
        f32 hi_clamped;
        f32 clamped_w;
        f32 t;

        (void)EnbMath_MaxF32Ptr(&dy, &dx);
        hi_clamped = *EnbMath_MinF32Ptr(&clip_vec->w, &filter_cfg->depth_max_88);
        clamped_w = *EnbMath_MaxF32Ptr(&hi_clamped, &filter_cfg->depth_min_84);
        t = (clamped_w - filter_cfg->depth_min_84)
            / (filter_cfg->depth_max_88 - filter_cfg->depth_min_84);
        blend_val = filter_cfg->alpha_lo_40
            + t * (filter_cfg->alpha_hi_3c - filter_cfg->alpha_lo_40);

        if (clamped_w >= node->depth_thresh[0]) {
            mask_steps = 2;
        } else if (clamped_w >= node->depth_thresh[1]) {
            mask_steps = 4;
        } else if (clamped_w >= node->depth_thresh[2]) {
            mask_steps = 8;
        } else if (clamped_w >= node->depth_thresh[3]) {
            mask_steps = 16;
        } else if (clamped_w >= node->depth_thresh[4]) {
            mask_steps = 32;
        } else {
            mask_steps = 64;
        }

        if ((alt_rect->x1 - alt_rect->x0) == 512 && mask_steps >= 3) {
            mask_steps = 32;
        }
        if (scale_factor > 2.0f) {
            const void *ro_max_raw = kEnbRoData_Table_439;
            const f32 *ro_max_f = ro_max_raw;
            f32 min_scale = *EnbMath_MinF32Ptr(&scale_factor, ro_max_f);
            blend_val *= 1.0f + (1.2f * (min_scale - 2.0f)) / 9.0f;
        }
    }

    if (enb_pass6_read_ro_u8(kEnbRoData_Table_423) == 0U) {
        u32 blit_out[2];
        s32 sub_bytes = (s32)(EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU)
            + (EnbGs_CalcColorBufferSize(512U, 448U, 0U) << 1)
            + EnbGs_CalcColorBufferSize(256U, 224U, 0U)
            + EnbGs_CalcDepthBufferSize(256U, 256U, 0x3AU));

        cmd.rgba_3c = ENB_GS_NEUTRAL_RGB;
        cmd.tex_w_or_page = enb_pass6_align_vram_blocks(sub_bytes);
        EnbScreenQuad_DrawStripOverlay(&blit_out[0], viewport_raw, &cmd);
    }

    node->overlay_bc.base_origin.x = base_rect.x0;
    node->overlay_bc.base_origin.y = base_rect.y0;
    node->overlay_bc.tex_origin.x = tex_rect->x0;
    node->overlay_bc.tex_origin.y = tex_rect->y0;
    node->overlay_bc.disp_rect = *disp_rect;
    node->overlay_bc.uv_rect = *uv_rect;
    node->overlay_bc.blend_weight = blend_val;
    node->overlay_bc.vtable->on_setup(&node->overlay_bc, viewport_raw);

    if (enb_pass6_read_ro_u8(kEnbRoData_Table_421) == 0U) {
        (void)mask_steps;
        EnbGhostTintOverlay_SetupTargets(
            &node->overlay_bc,
            viewport_raw,
            0,
            disp_rect);
    } else {
        void *accum_raw = &gEnbGhost_OverlayOriginX;
        EnbDebugRect_Accumulate(accum_raw, disp_rect);
    }

    enb_pass6_write_mut_s32(
        kEnbRoData_Table_419,
        enb_pass6_read_mut_s32(kEnbRoData_Table_419) + 1);
}

/* 0x001B8F30 */
void EnbVmdMesh_SubmitPass6(
    void *node_raw,
    void *viewport_raw,
    const void *vec_f,
    const void *rect,
    const void *vec_e,
    void *unused,
    void *flag_out) {
    EnbGhostVmdNodePassView *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    const EnbRect4i *disp_src = vec_f;
    const EnbRect4i *alt_src = rect;
    const EnbRect4i *tex_src = vec_e;
    const u32 *color_word_ptr = flag_out;
    u8 use_pass2 = (unused != NULL) ? 1U : 0U;
    EnbRect4i base_rect = { 0, 0, 320, 224 };
    EnbGhostQuadBlitCmd cmd;
    s32 base_bytes;
    s32 fbp_blocks;
    s32 zbp_total;
    s32 zbp_aligned;
    s32 zbp_blocks;
    const EnbScreenTexDesc *tex_desc;
    u32 log2_w;
    u32 log2_h;

    base_bytes = (s32)(EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU)
        + (EnbGs_CalcColorBufferSize(512U, 448U, 0U) << 1));
    fbp_blocks = enb_pass6_align_vram_blocks(base_bytes);
    zbp_total = base_bytes + (s32)EnbGs_CalcColorBufferSize(320U, 224U, 0U);
    zbp_aligned = enb_pass6_align_vram_blocks(zbp_total) << 13;
    zbp_blocks = enb_pass6_align_vram_blocks(zbp_aligned);

    enb_pass6_begin_vif_gif_ad(viewport->gif_cursor, 2U, 1);
    enb_pass6_push_ad_pair(
        viewport->gif_cursor,
        (u64)(u32)zbp_blocks | (0x3AULL << 24) | (1ULL << 32),
        ENB_GS_REG_ZBUF_1);

    cmd.tex_w_or_page = fbp_blocks;
    cmd.tex_h_or_psm = 5;
    cmd.mode_08 = 0;

    tex_desc = viewport->tex_stack_top;
    log2_w = enb_pass6_ceil_log2(tex_desc->width);
    log2_h = enb_pass6_ceil_log2(tex_desc->height);
    cmd.tex0_10 = enb_pass6_pack_tex0(
        tex_desc,
        (u32)(tex_desc->tex0 & 0x1FFULL),
        log2_w,
        log2_h);
    cmd.reg_60_18 = 0x60ULL;
    cmd.test_reg_20 = 0x31003ULL;
    cmd.alpha_reg_28 = 0ULL;
    cmd.z_40 = 0;
    cmd.mono_flag = 0U;

    if (enb_pass6_read_ro_u8(kEnbRoData_Table_405) != 0U) {
        cmd.v0_pos_44.x = tex_src->x0;
        cmd.v0_pos_44.y = tex_src->y0;
        cmd.v1_pos_4c.x = tex_src->x1;
        cmd.v1_pos_4c.y = tex_src->y1;
        cmd.uv0_54.x = (disp_src->x0 != 0) ? (disp_src->x0 - 16) : 0;
        cmd.uv0_54.y = (disp_src->y0 != 0) ? (disp_src->y0 - 16) : 0;
        cmd.uv1_5c.x = disp_src->x1 + 16;
        cmd.uv1_5c.y = disp_src->y1 + 16;
        cmd.clip0_64.x = base_rect.x0;
        cmd.clip0_64.y = base_rect.y0;
        cmd.clip1_6c.x = base_rect.x1;
        cmd.clip1_6c.y = base_rect.y1;
        node->tex_rect_350 = *tex_src;
    } else {
        cmd.v0_pos_44.x = alt_src->x0;
        cmd.v0_pos_44.y = alt_src->y0;
        cmd.v1_pos_4c.x = alt_src->x1;
        cmd.v1_pos_4c.y = alt_src->y1;
        cmd.uv0_54.x = base_rect.x0;
        cmd.uv0_54.y = base_rect.y0;
        cmd.uv1_5c.x = base_rect.x1;
        cmd.uv1_5c.y = base_rect.y1;
        cmd.clip0_64.x = base_rect.x0;
        cmd.clip0_64.y = base_rect.y0;
        cmd.clip1_6c.x = base_rect.x1;
        cmd.clip1_6c.y = base_rect.y1;
        node->tex_rect_350 = *alt_src;
    }

    if (enb_pass6_read_ro_u8(kEnbRoData_Table_400) != 0U) {
        u32 blit_out[2];
        cmd.rgba_3c = *color_word_ptr;
        EnbScreenQuad_DrawStripOverlay(&blit_out[0], viewport_raw, &cmd);
    } else if (enb_pass6_read_ro_u8(kEnbRoData_Table_407) != 0U) {
        EnbGifStreamCursor *cursor = viewport->gif_cursor;
        const void *cur_vp_raw;
        const EnbRect4i *cur_vp;
        s32 vp_x0;
        s32 vp_x1;
        s32 vp_y0;
        s32 vp_y1;
        s32 x0;
        s32 x1;
        s32 y0;
        s32 y1;
        u32 gx0;
        u32 gx1;
        u32 gy0;
        u32 gy1;
        u64 rgbaq_reg;
        const u64 *rgbaq_ptr;
        s32 col_span;
        s32 num_cols;
        u32 qwc_strips;
        u32 ret_tag;
        u64 cnt_tag;
        EnbGifTag gif_tag;
        void *cursor_raw = cursor;
        void *gif_tag_raw = &gif_tag;
        u8 rgba_bytes[4];
        u32 color_word_val = 0x00800000U;
        EnbScreenTexDesc *cur_tex;
        const void *cur_tex_vp_raw;
        EnbRect4i saved_tex_rect;
        void *saved_tex_rect_raw = &saved_tex_rect;
        u64 scissor_reg;
        const u64 *scissor_ptr;

        enb_pass6_begin_vif_gif_ad(cursor, 5U, 4);
        enb_pass6_push_ad_pair(cursor, (u64)(u32)fbp_blocks | 0x50000ULL, ENB_GS_REG_FRAME_1);
        enb_pass6_push_ad_pair(
            cursor,
            (u64)(u32)zbp_blocks | (0x3AULL << 24) | (1ULL << 32),
            ENB_GS_REG_ZBUF_1);
        enb_pass6_push_ad_pair(cursor, 0x32002ULL, ENB_GS_REG_TEST_1);
        enb_pass6_push_ad_pair(cursor, 0ULL, ENB_GS_REG_ALPHA_1);

        EnbDrawViewport_SetScissorRect(viewport_raw, &base_rect);

        cur_vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
        cur_vp = cur_vp_raw;
        vp_x0 = EnbRect4i_GetX0(alt_src);
        vp_x1 = EnbRect4i_GetX0(cur_vp);
        x0 = *EnbMath_MaxS32Ptr(&vp_x1, &vp_x0);

        vp_x0 = EnbRect4i_GetX1(alt_src);
        vp_x1 = EnbRect4i_GetX1(cur_vp);
        x1 = *EnbMath_MinS32Ptr(&vp_x1, &vp_x0);

        vp_y0 = EnbRect4i_GetY0(cur_vp);
        y0 = EnbRect4i_GetY0(alt_src);
        (void)vp_y0;

        vp_y1 = EnbRect4i_GetY1(cur_vp);
        y1 = EnbRect4i_GetY1(alt_src);
        (void)vp_y1;

        gx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(alt_src));
        gx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(alt_src));
        gy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(alt_src));
        gy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(alt_src));

        rgba_bytes[0] = (u8)(color_word_val & 0xFFU);
        rgba_bytes[1] = (u8)((color_word_val >> 8) & 0xFFU);
        rgba_bytes[2] = (u8)((color_word_val >> 16) & 0xFFU);
        rgba_bytes[3] = (u8)((color_word_val >> 24) & 0xFFU);
        rgbaq_ptr = EnbGsRgbaqReg_Pack(&rgbaq_reg, rgba_bytes[0], rgba_bytes[1], rgba_bytes[2], rgba_bytes[3], 0);
        EnbGifStream_PushRgbaqPacket(cursor, rgbaq_ptr);

        col_span = ((x1 + 63) & ~63) - (x0 & ~63);
        num_cols = (col_span >= 0) ? (col_span >> 6) : ((col_span + 63) >> 6);
        qwc_strips = (u32)(num_cols * 3 + 1);
        DmaPacket_WriteRetTag(&ret_tag, (u16)qwc_strips);
        DmaPacket_WriteCntTag(&cnt_tag, qwc_strips);
        GifPacket_PushQuad(cursor_raw, &ret_tag, &cnt_tag);
        EnbGifTag_Pack3RegPrim(&gif_tag, 1U, num_cols, 6, 14U, 5U, 5U);
        EnbGifStream_PushQuadword(cursor_raw, gif_tag_raw);

        {
            s32 col_x = x0;
            u64 y_lo_bits = ((u64)(u32)y0) << 32;
            u64 y_hi_bits = ((u64)(u32)(y1 - 1)) << 48;

            while (col_x < x1) {
                s32 col_end_x = ((col_x + 64) & ~63) - 1;
                u64 scx = (u64)(u32)col_x | (((u64)(u32)col_end_x) << 16) | y_lo_bits | y_hi_bits;

                EnbGifStream_PushRegAd(cursor, (s32)ENB_GS_REG_SCISSOR_1, scx);
                EnbQuadWriter_PushTriple(cursor_raw, gx0, gy0, 0U);
                EnbQuadWriter_PushTriple(cursor_raw, gx1, gy1, 0U);
                col_x = col_end_x + 1;
            }
        }

        cur_tex = EnbDrawViewport_GetCurrentTexDesc(viewport_raw);
        cur_tex_vp_raw = EnbScreenTexDesc_GetViewportRect(cur_tex);
        EnbQuadWordBlock_Copy(saved_tex_rect_raw, cur_tex_vp_raw);
        scissor_ptr = EnbGsScissorReg_Pack(
            &scissor_reg,
            EnbRect4i_GetX0(&saved_tex_rect),
            EnbRect4i_GetX1(&saved_tex_rect) - 1,
            EnbRect4i_GetY0(&saved_tex_rect),
            EnbRect4i_GetY1(&saved_tex_rect) - 1);
        EnbGifStream_PushScissor1Packet(cursor, scissor_ptr);
    }

    node->disp_rect_360 = *disp_src;

    if (use_pass2 != 0U && enb_pass6_read_ro_u8(kEnbRoData_Table_408) != 0U) {
        u32 blit_out[2];
        u32 tex_clut_lo = (u32)(tex_desc->clut_or_misc & 0x1FFULL);
        u64 psm = (tex_desc->tex0 >> 16) & 0x3FULL;

        enb_pass6_begin_vif_gif_ad(viewport->gif_cursor, 2U, 1);
        enb_pass6_push_ad_pair(
            viewport->gif_cursor,
            (u64)(u32)zbp_blocks | (0x3AULL << 24) | (1ULL << 32),
            ENB_GS_REG_ZBUF_1);

        cmd.tex_w_or_page = zbp_blocks;
        cmd.tex_h_or_psm = 5;
        cmd.mode_08 = 0x3A;
        cmd.tex0_10 = (u64)tex_clut_lo | (psm << 14) | ((u64)log2_w << 26)
            | ((u64)log2_h << 30) | (0x0CULL << 32);
        cmd.reg_60_18 = 0ULL;
        cmd.test_reg_20 = 0x31002ULL;
        cmd.alpha_reg_28 = 0ULL;
        cmd.z_40 = 0;
        cmd.mono_flag = 0U;
        EnbScreenQuad_DrawStripOverlay(&blit_out[0], viewport_raw, &cmd);
    }
}

/* 0x001B99F0 */
void EnbVmdBounds_ProjectRect(
    void *node_raw,
    void *vec_f,
    void *vec_g,
    const void *vec_e,
    const void *vec_d,
    const void *rect) {
    EnbRect4i default_rect = { 0, 0, 320, 224 };
    EnbRect4i *out_f = vec_f;
    EnbRect4i *out_g = vec_g;
    const EnbRect4i *in_e = vec_e;
    const EnbRect4i *in_d = vec_d;
    const EnbRect4i *vp_rect = rect;

    (void)node_raw;

    if (enb_pass6_read_ro_u8(kEnbRoData_Table_405) == 0U) {
        *out_f = default_rect;
        *out_g = default_rect;
        return;
    }

    if ((f32)(vp_rect->x1 - vp_rect->x0) == 512.0f) {
        enb_pass6_halve_rect(out_g, in_e);
        enb_pass6_halve_rect(out_f, in_d);
        return;
    }

    enb_pass6_project_rect_to_target(out_f, in_d, vp_rect, 320.0f, 224.0f, 160.0f, 112.0f);
    enb_pass6_project_rect_to_target(out_g, in_e, vp_rect, 320.0f, 224.0f, 160.0f, 112.0f);
}
