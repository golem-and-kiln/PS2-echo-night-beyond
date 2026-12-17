#include "render/screen_filter_fx.h"

#include <string.h>

#include "render/screen_filter_passes.h"
#include "globals.h"
#include "game_protos.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

static u32 enb_filter_next_prng15(u32 *seed_state) {
    *seed_state = *seed_state * ENB_FILTER_FX_PRNG_MUL + ENB_FILTER_FX_PRNG_ADD;
    return (((s32)*seed_state) >> 16) & 0x7FFFU;
}

static s32 enb_filter_rand_range(u32 *seed_state, s32 min_val, s32 max_val) {
    s32 span = (max_val - min_val) + 1;
    u32 r = enb_filter_next_prng15(seed_state);

    return min_val + (s32)(r % (u32)span);
}

static s32 enb_filter_rand_count(u32 *seed_state, s32 range_val) {
    u32 r = enb_filter_next_prng15(seed_state);

    return (s32)(r % (u32)range_val);
}

static u32 enb_filter_update_flag_bit(u32 flags, u8 mode_byte, u32 bit_mask) {
    if (mode_byte == 2U) {
        flags &= ~bit_mask;
    }
    if (mode_byte == 1U) {
        flags |= bit_mask;
    }
    return flags;
}

static void enb_filter_emit_zbuf_state(EnbGifStreamCursor *cursor, EnbDrawViewport *viewport, u64 zmsk_bit) {
    const EnbDrawDispEnvPair *disp_pair = viewport->disp_env_pair;
    const EnbDrawDispEnv *disp_env =
        (viewport->active_field_idx == 0) ? &disp_pair->field_even : &disp_pair->field_odd;
    u64 zbuf_reg = (disp_env->zbuf_reg & 0x0F0001FFULL) | zmsk_bit;
    u64 *q = cursor->write_ptr;
    void *q_raw = q;
    u32 *words = q_raw;

    words[2] = 0U;
    words[3] = ENB_GS_DMA_CNT_VIF_HI(3U);
    q[0] = ENB_GS_DMA_CNT_QWC(3U);
    q += 2;
    q[0] = ENB_GS_GIF_TAG_LO_RAW(0x10000003U, 0x8002U);
    q[1] = ENB_GS_REG_AD;
    q += 2;
    q[0] = zbuf_reg;
    q[1] = 0x4EULL;
    q += 2;
    q[0] = ENB_GS_ALPHA_BLEND_ADD;
    q[1] = ENB_GS_REG_ALPHA_1;
    cursor->write_ptr = q + 2;
}

static const EnbFilterEnvView *enb_filter_get_env_view(void) {
    void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;

    return env_raw;
}

static const EnbScreenFilterConfig *enb_filter_get_cfg_source(const EnbScreenFilterState *filter) {
    if (filter->noise_param_ptr != NULL) {
        const void *param_raw = filter->noise_param_ptr;
        return param_raw;
    }
    return enb_filter_get_env_view()->filter_cfg_e4;
}

static void enb_filter_emit_scanline_strip_quad(
    EnbGifStreamCursor *cursor,
    f32 u_x,
    s32 v_y,
    s32 z_val,
    s32 x_sub,
    s32 y_sub) {
    u64 *q = cursor->write_ptr;
    void *q_raw = q;
    f32 *fv = q_raw;
    s32 *sv = q_raw;

    fv[0] = u_x;
    sv[1] = v_y;
    sv[2] = z_val;
    sv[3] = 0;
    sv[4] = x_sub;
    sv[5] = y_sub;
    sv[6] = ENB_GS_QUAD_Z_FILTER;
    sv[7] = 0;
    cursor->write_ptr = q + 4;
}

static u8 enb_noise_float_to_alpha(f32 alpha_scale) {
    f32 scaled = 128.0f * alpha_scale;

    if (scaled >= ENB_FILTER_FX_NOISE_ALPHA_CAP) {
        s32 signed_val = (s32)(scaled - ENB_FILTER_FX_NOISE_ALPHA_CAP);
        return (u8)(((u32)signed_val | ENB_FILTER_FX_NOISE_ALPHA_SIGN) & 0xFFU);
    }
    return (u8)((s32)scaled & 0xFF);
}

static void enb_noise_emit_quad_pass(
    EnbDrawViewport *viewport,
    EnbGifStreamCursor *cursor,
    const EnbRect4i *rect,
    u8 alpha_byte,
    s32 u0,
    s32 v0,
    s32 u1,
    s32 v1) {
    void *vp_raw = viewport;
    EnbGifStreamCursor *quad_gif = EnbRenderContext_GetGifCursor(vp_raw);
    void *quad_raw = quad_gif;
    EnbQuadWriterCursor *quad_cursor = quad_raw;
    EnbQuadStreamWriter *stream_writer = quad_raw;
    EnbGifTag tag;
    u32 dma_hi;
    u64 dma_lo;
    u32 rgba_word;
    EnbRgbaByteColor rgba_color;
    u32 color_out;
    s32 sx0;
    s32 sx1;
    s32 sy0;
    s32 sy1;

    (void)cursor;
    rgba_word = ((u32)alpha_byte << 24) | ENB_FILTER_FX_DEFAULT_BGR;
    if (alpha_byte < ENB_FILTER_ALPHA_SIGN_BIT) {
        EnbGifTag_Pack5RegPrim(&tag, 1U, 1, 0x116, 1U, 3U, 5U, 3U, 5U);
    } else {
        EnbGifTag_Pack5RegPrim(&tag, 1U, 1, 0x156, 1U, 3U, 5U, 3U, 5U);
    }
    dma_hi = 0U;
    dma_lo = 0ULL;
    (void)dma_hi;
    (void)dma_lo;
    {
        void *tag_raw = &tag;
        EnbGifStream_PushQuadword(stream_writer, tag_raw);
    }
    color_out = *EnbWordValue_Assign(&rgba_word, &rgba_word);
    rgba_color.red = (u8)(color_out & 0xFFU);
    rgba_color.green = (u8)((color_out >> 8) & 0xFFU);
    rgba_color.blue = (u8)((color_out >> 16) & 0xFFU);
    rgba_color.alpha = (u8)((color_out >> 24) & 0xFFU);
    EnbQuadStreamWriter_PushRgba(stream_writer, &rgba_color);

    EnbGifStream_PushQuadPair32(quad_gif, EnbGs_PixelToSubpixel(u0), EnbGs_PixelToSubpixel(v0));
    sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(rect));
    sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(rect));
    EnbQuadWriter_PushTriple(quad_cursor, (u32)sx0, (u32)sy0, ENB_GS_QUAD_Z_FILTER);

    EnbGifStream_PushQuadPair32(quad_gif, EnbGs_PixelToSubpixel(u1), EnbGs_PixelToSubpixel(v1));
    sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(rect));
    sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(rect));
    EnbQuadWriter_PushTriple(quad_cursor, (u32)sx1, (u32)sy1, ENB_GS_QUAD_Z_FILTER);
}

void EnbScreenFilter_DrawScanlineNoisePass(
    EnbScreenFilterState *filter,
    EnbDrawViewport *viewport,
    const EnbRect4i *rect,
    u8 mono_flag,
    u64 color_reg) {
    u32 depth_size = EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    u32 color_size = EnbGs_CalcColorBufferSize(512U, 448U, 0U);
    s32 sum_bytes = (s32)(depth_size + color_size * 2U) + 0x1FFF;
    s32 tbp_base = (sum_bytes >= 0) ? (sum_bytes >> 13) : ((sum_bytes + 0x1FFF) >> 13);
    s32 fbm_mode = (mono_flag != 0U) ? 10 : 0;
    const EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    u64 misc_bits = ((u64)(cur_tex->clut_or_misc >> 24) & 0xFULL) << 24;
    u64 tex_misc = (1ULL << 32) | ((u64)(cur_tex->tex0 & 0x1FFULL)) | misc_bits;
    EnbScreenTexDesc off_desc;
    EnbScreenTexDesc saved_target;
    EnbScreenTexDesc *pushed_slot;
    EnbGifStreamCursor *cursor;
    u32 cur_width;
    s32 log_w = 0;
    s32 log_h = 0;
    s32 pow2_w;
    u64 tex0_val;
    u64 tex1_val;
    u64 test_val;
    u64 rgbaq_val;
    u64 clamp_val;
    u64 reg_scratch;
    s32 tw;
    const EnbScreenFilterConfig *cfg;
    s32 active_count;
    f32 scan_scale;
    f32 step_u[5];
    f32 inv_mask_a = 0.0f;
    f32 inv_mask_b = 0.0f;
    f32 dx_scale;
    s32 cur_rect_w;
    s32 row;
    u64 *q;

    EnbScreenTexDesc_Init(&off_desc, (u32)tbp_base, fbm_mode, ENB_FILTER_FX_SCAN_W, ENB_FILTER_FX_SCAN_ROWS, tex_misc);
    viewport->tex_stack_top -= 1;
    pushed_slot = viewport->tex_stack_top;
    *pushed_slot = off_desc;
    pushed_slot->scale_x = 1.0f;
    EnbDrawViewport_PushRenderTarget(pushed_slot, viewport, 1);
    EnbDrawViewport_UpdateProjection(viewport, 0.625f, 0.5f, 1.0f);

    cur_tex = viewport->tex_stack_top;
    cur_width = (u32)cur_tex->width;
    pow2_w = 1;
    while (pow2_w < (s32)cur_width) {
        pow2_w <<= 1;
        log_w += 1;
    }
    pow2_w = 1;
    while (pow2_w < cur_tex->height) {
        pow2_w <<= 1;
        log_h += 1;
    }

    tex0_val = ((u64)(cur_tex->tex0 & 0xFFFULL) << 4) | 0x0AULL |
               ((u64)((cur_tex->clut_or_misc >> 24) & 0xFFULL) << 24) |
               ((u64)((u32)log_w) << 26) |
               ((u64)((u32)log_h) << 30);
    {
        s32 fbh_raw = ((s32)(cur_tex->tex0 & 0x3FFFULL)) << 11;
        s32 fbh_shifted = (fbh_raw >= 0) ? (fbh_raw >> 6) : ((fbh_raw + 0x3F) >> 6);
        tex0_val = ((u64)(u32)fbh_shifted) |
                   ((u64)(u32)((cur_tex->tex0 >> 16) & 0x3FFULL) << 14) |
                   ((u64)(u32)log_w << 26) |
                   ((u64)(u32)log_h << 30);
    }
    (void)tex0_val;

    cursor = viewport->gif_cursor;
    clamp_val = ((u64)(u32)rect->x0 << 4) | 0x0AULL |
                ((u64)(u32)(rect->x1 - 1) << 14) |
                ((u64)(u32)rect->y0 << 24) |
                ((u64)(u32)(rect->y1 - 1) << 34);
    rgbaq_val = (0x3F800000ULL << 32) | 0x80808080ULL;
    test_val = 0x30000ULL;
    tex0_val = 0x0AULL |
               ((u64)(u32)rect->x0 << 4) |
               ((u64)(u32)(rect->x1 - 1) << 14) |
               ((u64)(u32)rect->y0 << 24) |
               ((u64)(u32)(rect->y1 - 1) << 34);
    {
        s32 cbp_raw = (s32)((cur_tex->tex0 >> 16) & 0x3FFULL);
        s32 fbp_s = ((s32)(cur_tex->tex0 & 0x1FFULL)) << 11;
        s32 fbp_sh = (fbp_s >= 0) ? (fbp_s >> 6) : ((fbp_s + 0x3F) >> 6);
        tex0_val = (u64)(u32)fbp_sh |
                   ((u64)(u32)cbp_raw << 14) |
                   ((u64)(u32)log_w << 26) |
                   ((u64)(u32)log_h << 30);
    }
    tex1_val = 0x60ULL;

    DmaPacket_WriteRetTag(NULL, 7U);
    DmaPacket_WriteCntTag(NULL, 7U);
    GifPacket_PushQuad(NULL, NULL, NULL);
    EnbGifStream_PushAdTag(cursor, 1U, 6);
    EnbScreenFilter_PushTexFlush(cursor, EnbGsTexFlushReg_Copy(&reg_scratch, &reg_scratch));
    EnbScreenFilter_PushTex1_1(cursor, EnbGsTex1Reg_Copy(&reg_scratch, &tex1_val));
    EnbScreenFilter_PushTex0_1(cursor, EnbGsTex0Reg_Copy(&reg_scratch, &tex0_val));
    EnbScreenFilter_PushTest1(cursor, EnbGsTestReg_Copy(&reg_scratch, &test_val));
    EnbScreenFilter_PushRgbaqReg(cursor, EnbGsRgbaqReg_Copy(&reg_scratch, &rgbaq_val));
    EnbScreenFilter_PushClamp1(cursor, EnbGsClampReg_Copy(&reg_scratch, &clamp_val));

    if (mono_flag == 2U) {
        q = cursor->write_ptr;
        {
            void *q_raw = q;
            u32 *words = q_raw;
            words[2] = 0U;
            words[3] = ENB_GS_DMA_CNT_VIF_HI(3U);
        }
        q[0] = ENB_GS_DMA_CNT_QWC(3U);
        q += 2;
        q[0] = ENB_GS_GIF_TAG_LO_RAW(0x10000003U, 0x8002U);
        q[1] = ENB_GS_REG_AD;
        q += 2;
        q[0] = 1ULL;
        q[1] = 0x45ULL;
        q += 2;
        q[0] = color_reg;
        q[1] = 0x44ULL;
        cursor->write_ptr = q + 2;
    } else {
        q = cursor->write_ptr;
        {
            void *q_raw = q;
            u32 *words = q_raw;
            words[2] = 0U;
            words[3] = ENB_GS_DMA_CNT_VIF_HI(2U);
        }
        q[0] = ENB_GS_DMA_CNT_QWC(2U);
        q += 2;
        q[0] = ENB_GS_GIF_TAG_LO_RAW(0x10000002U, 0x8001U);
        q[1] = ENB_GS_REG_AD;
        q += 2;
        q[0] = 0ULL;
        q[1] = 0x45ULL;
        cursor->write_ptr = q + 2;
    }

    q = cursor->write_ptr;
    {
        void *q_raw = q;
        u32 *words = q_raw;
        words[2] = 0U;
        words[3] = ENB_GS_DMA_CNT_VIF_HI(0x381U);
    }
    q[0] = ENB_GS_DMA_CNT_QWC(0x381U);
    cursor->write_ptr = q + 2;

    cfg = enb_filter_get_cfg_source(filter);
    {
        s32 denom = 100;
        const EnbFilterEnvView *env = enb_filter_get_env_view();
        scan_scale = env->filter_cfg_e4->scan_scale;
        step_u[0] = ((f32)filter->scan_layers[0].intensity / (f32)denom) * scan_scale;
        step_u[1] = ((f32)filter->scan_layers[1].intensity / (f32)denom) * scan_scale;
        step_u[2] = ((f32)filter->scan_layers[2].intensity / (f32)denom) * scan_scale;
        step_u[3] = ((f32)filter->scan_layers[3].intensity / (f32)denom) * scan_scale;
        step_u[4] = ((f32)filter->scan_layers[4].intensity / (f32)denom) * scan_scale;
    }

    {
        q = cursor->write_ptr;
        q[0] = ENB_FILTER_FX_SCAN_PRIM_TAG_LO;
        q[1] = ENB_FILTER_FX_SCAN_PRIM_TAG_HI;
        cursor->write_ptr = q + 2;
    }

    cur_rect_w = cur_tex->viewport_rect.x1 - cur_tex->viewport_rect.x0;
    dx_scale = (f32)cur_rect_w / 224.0f;
    if (cur_tex->viewport_rect.x0 < 320) {
        s32 mask_a = 1 << log_h;
        s32 mask_b = 1 << log_w;
        inv_mask_a = 0.5f / (f32)mask_a;
        inv_mask_b = 0.5f / (f32)mask_b;
    }

    active_count = cfg->scan_layer_count;
    tw = 1 << log_w;
    for (row = 0; row < ENB_FILTER_FX_SCAN_ROWS; row++) {
        f32 shift_u = 0.0f;
        s32 i;
        s32 sx0;
        s32 sx1;
        s32 sy0;
        s32 sy1;
        f32 u_left;
        f32 u_right;
        f32 v_coord;

        for (i = 0; i < active_count; i++) {
            const EnbScreenScanLayer *sl = &filter->scan_layers[i];
            if (sl->phase != 0U && row >= sl->y_start && row < sl->y_start + sl->height) {
                s32 rel = row - sl->y_start;
                s32 idx = (s32)(((f32)(rel << 6)) / (f32)sl->height);
                u32 mask_idx = (u32)sl->rand_mode & (u32)cur_rect_w;
                f32 val = filter->falloff_a[mask_idx * 65U + (u32)idx] * step_u[i];
                shift_u = ((sl->rand_mode & 1) != 0) ? -val : val;
                break;
            }
        }

        sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + cur_tex->viewport_rect.x0);
        sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + cur_tex->viewport_rect.x1);
        sy0 = (s32)(((f32)(row + 0) * dx_scale + (f32)cur_tex->viewport_rect.y0) * 16.0f);
        sy1 = (s32)(((f32)(row + 1) * dx_scale + (f32)cur_tex->viewport_rect.y0) * 16.0f);

        u_left = ((f32)cur_tex->viewport_rect.x0 / (f32)tw) + shift_u + inv_mask_a;
        u_right = ((f32)cur_tex->viewport_rect.x1 / (f32)tw) + shift_u + inv_mask_a;
        v_coord = (((f32)row * 1.0f) + (f32)cur_tex->viewport_rect.y0) / (f32)(1 << log_h) + inv_mask_b;
        (void)v_coord;

        enb_filter_emit_scanline_strip_quad(cursor, u_left, 0, 1, sx0, sy0);
        enb_filter_emit_scanline_strip_quad(cursor, u_right, 0, 1, sx1, sy1);
    }

    EnbScreenTexDesc_PopCopy(&saved_target, &viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);
    {
        EnbVec4f proj_vec;
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top));
        EnbVec4_CopyFromVec3(&proj_vec, origin_raw);
        EnbDrawViewport_UpdateProjVec(viewport, &proj_vec);
    }
}

void EnbScreenFilter_Render(EnbScreenFilterState *filter, EnbDrawViewport *viewport) {
    u32 flags = (u32)filter->active_flags;
    EnbScreenTexDesc *cur_top;
    EnbScreenTexDesc *pushed;
    EnbRect4i saved_rect;
    EnbScreenTexDesc pop_desc;
    u8 pass_a[0x1C];
    u8 pass_b[0x1C];

    flags = enb_filter_update_flag_bit(flags, gEnbBss_Buffer_60, ENB_FILTER_FX_FLAG_SCAN_NOISE);
    flags = enb_filter_update_flag_bit(flags, gEnbBss_Buffer_56, ENB_FILTER_FX_FLAG_OVERLAY_01);
    flags = enb_filter_update_flag_bit(flags, gEnbBss_Buffer_57, ENB_FILTER_FX_FLAG_BLUR_LAYERS);
    flags = enb_filter_update_flag_bit(flags, gEnbBss_Buffer_58, ENB_FILTER_FX_FLAG_TEX_LAYERS);
    flags = enb_filter_update_flag_bit(flags, gEnbBss_Buffer_59, ENB_FILTER_FX_FLAG_CLEAR_PASS);

    cur_top = viewport->tex_stack_top;
    saved_rect = cur_top->viewport_rect;
    viewport->tex_stack_top -= 1;
    pushed = viewport->tex_stack_top;
    *pushed = *cur_top;
    pushed->scale_x = 1.0f;

    EnbDrawViewport_PushRenderTarget(pushed, viewport, 0);
    EnbDrawViewport_SetScissorRect(viewport, &saved_rect);

    enb_filter_emit_zbuf_state(viewport->gif_cursor, viewport, 1ULL << 32);

    if ((flags & ENB_FILTER_FX_FLAG_SCAN_NOISE) != 0U) {
        EnbScreenFilter_DrawScanlineNoisePass(
            filter,
            viewport,
            &filter->draw_rect,
            filter->config.mono_flag,
            filter->clear_color_reg);
    }
    if ((flags & ENB_FILTER_FX_FLAG_OVERLAY_01) != 0U) {
        EnbFilter_RenderOverlayPass01(
            pass_a,
            viewport,
            &saved_rect,
            &filter->draw_rect,
            filter->config.mono_flag,
            filter->clear_color_reg);
    }
    if ((flags & ENB_FILTER_FX_FLAG_BLUR_LAYERS) != 0U) {
        EnbScreenFilter_DrawBlurLayers(filter, &filter->draw_rect, viewport);
    }
    if ((flags & ENB_FILTER_FX_FLAG_TEX_LAYERS) != 0U) {
        EnbScreenFilter_DrawTexLayers(filter, viewport, &filter->draw_rect);
    }
    if ((flags & ENB_FILTER_FX_FLAG_CLEAR_PASS) != 0U) {
        EnbScreenFilter_DrawClearPass(filter, &filter->draw_rect, viewport);
    }
    if ((flags & ENB_FILTER_FX_FLAG_OVERLAY_40) != 0U) {
        EnbDraw_BlitScreenTex(
            pass_b,
            viewport,
            &saved_rect,
            &filter->draw_rect,
            filter->env_params_a[0]);
    }

    enb_filter_emit_zbuf_state(viewport->gif_cursor, viewport, 0ULL);

    EnbScreenTexDesc_PopCopy(&pop_desc, &viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);
    {
        EnbVec4f proj_vec;
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top));
        EnbVec4_CopyFromVec3(&proj_vec, origin_raw);
        EnbDrawViewport_UpdateProjVec(viewport, &proj_vec);
    }
}

s32 EnbScreenFilter_HasActiveLayer(const EnbScreenFilterState *filter) {
    s32 active = 0;
    s32 i;

    for (i = 0; i < filter->config.clear_layer_count; i++) {
        if (filter->clear_layers[i].phase != 0U) {
            active += 1;
        }
    }
    if (active > 0) {
        return 1;
    }

    for (i = 0; i < filter->config.tex_layer_count; i++) {
        if (filter->tex_layers[i].phase != 0U) {
            active += 1;
        }
    }
    if (active > 0) {
        return 1;
    }

    for (i = 0; i < filter->config.scan_layer_count; i++) {
        if (filter->scan_layers[i].phase != 0U) {
            active += 1;
        }
    }
    return (active > 0) ? 1 : 0;
}

void EnbScreenFilter_Step(void *filter_raw, f32 dt_sec) {
    EnbScreenFilterState *filter = filter_raw;
    EnbSceneSlotRecord *slot_rec;
    void *seed_raw;
    u32 *prng_seed;
    const EnbScreenFilterConfig *cfg;
    s32 i;
    u64 packed_nibbles = 0ULL;
    s32 alpha_delta_half;
    s32 r5;
    s32 count;
    f32 step_life;
    f32 step_rate;
    f32 uv_scale_x = 0.0f;
    f32 uv_scale_y = 0.0f;

    if (filter->noise_param_ptr == NULL) {
        if (gEnbFilter_NoNoiseWarnOnce != 0U) {
            s32 ok = EnbDebug_AssertPrompt(
                kEnbStr_EN3_Filter_cpp,
                ENB_FILTER_FX_LINE_ASSERT,
                kEnbStr_FilterNoMonitorNoiseParam);
            gEnbFilter_NoNoiseWarnOnce = ((ok & 0xFF) == 1) ? 1U : 0U;
        }
        return;
    }

    EnbScreenFilter_SyncEnvParams(filter);
    cfg = enb_filter_get_cfg_source(filter);

    for (i = 0; i < 16; i++) {
        u32 nib = (u32)(SCE__rand() & 7);
        packed_nibbles |= ((u64)nib << (i * 4));
    }
    filter->clear_color_reg = packed_nibbles;

    alpha_delta_half = (cfg->clear_alpha_max - cfg->clear_alpha_min) / 2;
    r5 = SCE__rand() & 0x1F;
    if (r5 >= 16 && r5 < 21) {
        filter->clear_alpha += alpha_delta_half / 8;
    } else if (r5 >= 21 && r5 < 26) {
        filter->clear_alpha -= alpha_delta_half / 8;
    } else if (r5 >= 26 && r5 < 28) {
        filter->clear_alpha += alpha_delta_half / 4;
    } else if (r5 >= 28 && r5 < 30) {
        filter->clear_alpha -= alpha_delta_half / 4;
    } else if (r5 == 30) {
        filter->clear_alpha += alpha_delta_half / 2;
    } else if (r5 == 31) {
        filter->clear_alpha -= alpha_delta_half / 2;
    }
    filter->clear_alpha = *EnbMath_ClampS32Ptr(&cfg->clear_alpha_min, &filter->clear_alpha, &cfg->clear_alpha_max);

    slot_rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 1);
    seed_raw = slot_rec->slot_bytes + 8;
    prng_seed = seed_raw;

    step_life = dt_sec * 30720.0f;
    step_rate = 60.0f * dt_sec;

    count = cfg->clear_layer_count;
    if (count >= 25) {
        count = 24;
    }
    for (i = 0; i < count; i++) {
        EnbScreenClearLayer *layer = &filter->clear_layers[i];

        if (layer->phase == 0U) {
            if (cfg->clear_spawn_chance > 0 && (SCE__rand() % cfg->clear_spawn_chance) == 1) {
                s32 hold_span;
                s32 max_alpha;

                layer->alpha_fixed = 0;
                layer->max_alpha_fixed = enb_filter_rand_range(prng_seed, cfg->clear_span_min, cfg->clear_span_max) << 15;
                layer->span_px = enb_filter_rand_range(prng_seed, cfg->clear_y_min, cfg->clear_max_alpha);
                layer->offset_x_fixed = enb_filter_rand_range(prng_seed, cfg->clear_vel_x_min, cfg->clear_vel_x_max) << 15;
                layer->life_fixed = enb_filter_rand_range(prng_seed, cfg->clear_life_min, cfg->clear_life_max) << 15;
                layer->vel_x_fixed = enb_filter_rand_range(prng_seed, cfg->clear_x_min, cfg->clear_x_max) << 15;
                layer->phase = 1U;
                hold_span = layer->life_fixed >> 15;
                max_alpha = layer->max_alpha_fixed;
                layer->alpha_vel_fixed = max_alpha / hold_span;
            }
        } else {
            layer->life_fixed = (s32)((f32)layer->life_fixed - step_life);
            layer->offset_x_fixed = (s32)((f32)layer->offset_x_fixed + (f32)layer->vel_x_fixed * step_rate);
            layer->alpha_fixed = (s32)((f32)layer->alpha_fixed + (f32)layer->alpha_vel_fixed * step_rate);
            if (layer->alpha_vel_fixed < 0 && layer->alpha_fixed < 0) {
                layer->alpha_fixed = 0;
            } else if (layer->alpha_vel_fixed > 0 && layer->alpha_fixed > layer->max_alpha_fixed) {
                layer->alpha_fixed = layer->max_alpha_fixed;
            }

            if (layer->life_fixed < 0) {
                if (layer->phase == 1U) {
                    s32 hold_life = enb_filter_rand_range(prng_seed, cfg->clear_life_min, cfg->clear_life_max);
                    layer->life_fixed = hold_life << 15;
                    layer->alpha_vel_fixed = 0;
                } else if (layer->phase == 2U) {
                    layer->life_fixed = cfg->clear_hold_life << 15;
                    layer->alpha_vel_fixed = (-layer->alpha_fixed) / (layer->life_fixed >> 15);
                } else {
                    layer->alpha_fixed = 0;
                    layer->life_fixed = 0;
                }
                layer->phase = (u8)((layer->phase + 1U) & 3U);
            }
        }

        if (layer->phase != 0U) {
            s32 wrapped = layer->offset_x_fixed + (s32)ENB_FILTER_FX_SCAN_FIXED_WRAP;
            if (wrapped >= 0) {
                layer->offset_x_fixed = wrapped - (cfg->clear_vel_x_min << 15);
            }
        }
    }

    {
        s32 tex_max = filter->config.tex_layer_count;
        if (tex_max >= 33) {
            tex_max = 32;
        }
        {
            const u8 *slot_b = slot_rec->slot_bytes;
            s32 w_bits = ((s32)(slot_b[0x23] >> 2) & 0x0FU);
            u64 raw_tex0;
            s32 h_bits;
            s32 tw_range;
            s32 th_range;

            memcpy(&raw_tex0, slot_b + 0x20, sizeof(raw_tex0));
            h_bits = (s32)((raw_tex0 >> 2) & 0x0FULL);
            tw_range = 1 << w_bits;
            th_range = 1 << h_bits;

            for (i = 0; i < tex_max; i++) {
                EnbScreenTexLayer *tl = &filter->tex_layers[i];

                if (tl->phase == 0U) {
                    s32 chance = (i == 0) ? cfg->tex_spawn_chance_a : cfg->tex_spawn_chance_b;
                    if ((i == 0 || filter->tex_layers[1].phase != 0U) &&
                        chance > 0 &&
                        (SCE__rand() % chance) == 0) {
                        tl->alpha_fixed = 0;
                        tl->max_alpha_fixed = enb_filter_rand_range(prng_seed, cfg->tex_life_min, cfg->tex_life_max) << 15;
                        tl->span_px = enb_filter_rand_range(prng_seed, cfg->tex_span_min, cfg->tex_span_max);
                        tl->offset_x_fixed = enb_filter_rand_range(prng_seed, cfg->tex_vel_x_min, cfg->tex_vel_x_max) << 15;
                        tl->life_fixed = cfg->tex_span_min << 15;
                        tl->vel_x_fixed = enb_filter_rand_range(prng_seed, cfg->tex_alpha_vel_min, cfg->tex_alpha_vel_max) << 15;
                        tl->phase = 1U;
                        tl->alpha_vel_fixed = tl->max_alpha_fixed / (tl->life_fixed >> 15);
                    }
                    continue;
                }

                tl->life_fixed = (s32)((f32)tl->life_fixed - step_life);
                tl->offset_x_fixed = (s32)((f32)tl->offset_x_fixed + (f32)tl->vel_x_fixed * step_rate);
                tl->alpha_fixed = (s32)((f32)tl->alpha_fixed + (f32)tl->alpha_vel_fixed * step_rate);
                if (tl->alpha_vel_fixed < 0 && tl->alpha_fixed < 0) {
                    tl->alpha_fixed = 0;
                } else if (tl->alpha_vel_fixed > 0 && tl->alpha_fixed > tl->max_alpha_fixed) {
                    tl->alpha_fixed = tl->max_alpha_fixed;
                }

                uv_scale_y = (f32)(SCE__rand() % th_range) / (f32)th_range;
                uv_scale_x = (f32)(SCE__rand() % tw_range) / (f32)tw_range;
                tl->uv_u = uv_scale_x;
                tl->uv_v = uv_scale_y;

                if (tl->life_fixed < 0) {
                    if (tl->phase == 1U) {
                        tl->life_fixed = enb_filter_rand_range(prng_seed, cfg->tex_hold_life_min, cfg->tex_hold_life_max) << 15;
                    } else if (tl->phase == 2U) {
                        tl->life_fixed = cfg->tex_span_max << 15;
                        tl->alpha_vel_fixed = (-tl->alpha_fixed) / (tl->life_fixed >> 15);
                    }
                    tl->phase = (u8)((tl->phase + 1U) & 3U);
                }

                if (tl->phase != 0U) {
                    s32 wrapped = tl->offset_x_fixed + (s32)ENB_FILTER_FX_SCAN_FIXED_WRAP;
                    if (wrapped >= 0) {
                        tl->offset_x_fixed = wrapped - (cfg->tex_vel_x_min << 15);
                    }
                }
            }
        }
    }

    {
        s32 scan_max = cfg->scan_layer_count;
        if (scan_max >= 6) {
            scan_max = 5;
        }
        for (i = 0; i < scan_max; i++) {
            EnbScreenScanLayer *sl = &filter->scan_layers[i];

            if (sl->phase == 0U) {
                sl->timer += SCE__rand() & 3;
                if (filter->tex_layers[1].phase == 1U) {
                    s32 j;
                    s32 h = cfg->scan_height_max;

                    sl->timer = 0;
                    sl->target_intensity = SCE__rand() % 100;
                    sl->phase = 1U;
                    sl->intensity = 0;
                    for (j = 0; j < i; j++) {
                        s32 other_y = filter->scan_layers[j].y_start;
                        if (other_y > sl->y_start && other_y < sl->y_start + h) {
                            h = other_y - sl->y_start;
                        }
                    }
                    sl->height = h;
                }
            } else if (sl->phase == 1U) {
                sl->intensity += SCE__rand() % 10;
                if (sl->intensity > sl->target_intensity) {
                    sl->target_intensity = sl->intensity;
                    sl->phase = 2U;
                    sl->timer = 0;
                }
                if (filter->tex_layers[1].phase != 1U && filter->tex_layers[1].phase != 2U) {
                    sl->phase = 3U;
                    sl->timer = 0;
                }
            } else if (sl->phase == 2U) {
                sl->intensity += (SCE__rand() % 20) - 10;
                sl->timer += 1;
                if (filter->tex_layers[1].phase != 1U && filter->tex_layers[1].phase != 2U) {
                    sl->phase = 3U;
                    sl->timer = 0;
                }
            } else if (sl->phase == 3U) {
                sl->intensity -= SCE__rand() % (cfg->scan_decay_max + 1);
                if (sl->intensity <= 0) {
                    sl->intensity = 0;
                    sl->phase = 0U;
                }
            }
        }
    }
}

void EnbScreenFilter_SyncEnvParams(void *filter_raw) {
    EnbScreenFilterState *filter = filter_raw;
    const EnbFilterEnvView *env = enb_filter_get_env_view();
    const s32 *env_a = env->sub_metrics_44;
    const EnbScreenFilterConfig *src_cfg = enb_filter_get_cfg_source(filter);

    filter->env_params_a[0] = env_a[0];
    filter->env_params_a[1] = env_a[1];
    filter->env_params_a[2] = env_a[2];
    filter->env_params_a[3] = env_a[3];
    filter->config = *src_cfg;
}

void EnbScreenFilter_Init(void *filter_raw, void *noise_param) {
    EnbScreenFilterState *filter = filter_raw;
    const EnbScreenFilterConfig *cfg;
    s32 i;

    CRT__memset(filter->clear_layers, 0, sizeof(filter->clear_layers));
    CRT__memset(filter->tex_layers, 0, sizeof(filter->tex_layers));
    filter->noise_param_ptr = noise_param;
    EnbScreenFilter_SyncEnvParams(filter);
    cfg = enb_filter_get_cfg_source(filter);

    for (i = 0; i < 32; i++) {
        f32 t = (f32)i / 32.0f;
        filter->falloff_a[i] = 2.0f * t * t;
    }
    for (i = 0; i <= 24; i++) {
        f32 t = (f32)(32 - i) / 32.0f;
        filter->falloff_b[i] = 2.0f * t * t;
    }

    CRT__memset(filter->scan_profile, 0, 0x104U);
    for (i = 0; i < 10; i++) {
        f32 t = (f32)i / 10.0f;
        f32 val = -t * t;
        filter->scan_profile[i] = val;
        filter->scan_profile[19 - i] = val;
    }
    for (i = 0; i < 20; i++) {
        f32 t = (f32)i / 20.0f;
        f32 val = 2.0f * t * t;
        filter->scan_profile[20 + i] = val;
        filter->scan_profile[59 - i] = val;
    }

    filter->reserved_2c = 0.1f;
    filter->config.tex_layer_count = 0x37;

    for (i = 0; i < 5; i++) {
        EnbScreenScanLayer *sl = &filter->scan_layers[i];
        s32 y_cand;
        s32 j;
        s32 h;

        sl->phase = 0U;
        sl->timer = 0;
        y_cand = SCE__rand() % 0xE0;
        for (;;) {
            u8 overlap = 0U;
            for (j = 0; j < i; j++) {
                s32 other_y = filter->scan_layers[j].y_start;
                if (other_y < y_cand && y_cand < other_y + filter->scan_layers[j].height) {
                    overlap = 1U;
                }
            }
            if (overlap == 0U) {
                break;
            }
            y_cand += 0x1E;
        }
        h = cfg->scan_height_max;
        for (j = 0; j < i; j++) {
            s32 other_y = filter->scan_layers[j].y_start;
            if (y_cand < other_y && other_y < y_cand + h) {
                h = other_y - y_cand;
            }
        }
        sl->y_start = y_cand;
        sl->height = h;
        sl->rand_mode = SCE__rand() & 3;
    }
}

void *EnbScreenFilter_Construct(void *filter_raw) {
    EnbScreenFilterState *filter = filter_raw;
    filter->vtable_mi = kEnbScreenFilter_MiVtable;
    filter->vtable_draw = kEnbScreenFilter_DrawVtable;
    filter->fade_mode = 0U;
    filter->active_flags = 0;
    filter->clear_alpha = 0;
    filter->noise_param_ptr = NULL;
    return filter;
}

void EnbScreenNoiseLayer_SetFadeMode2(void *layer_raw, f32 fade_val) {
    EnbScreenNoiseLayer *layer = layer_raw;
    layer->mode = 2U;
    layer->step_counter = 0;
    layer->fade_val = fade_val;
}

void EnbScreenNoiseLayer_SetFadeMode1(void *layer_raw, f32 fade_val) {
    EnbScreenNoiseLayer *layer = layer_raw;
    layer->mode = 1U;
    layer->step_counter = 0;
    layer->fade_val = fade_val;
}

void EnbScreenNoiseLayer_Draw(void *layer_raw, void *viewport_raw, const void *rect_raw) {
    EnbScreenNoiseLayer *layer = layer_raw;
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    EnbScreenTexDesc *cur_tex;
    EnbRect4i saved_scissor;
    EnbSceneSlotRecord *slot_rec;
    void *slot_raw;
    const u8 *slot_bytes;
    u32 *seed_ptr;
    u32 seed_local;
    s32 w_bits;
    s32 h_bits;
    s32 max_u;
    s32 max_v;
    u64 raw_tex0;
    u64 tex0_val;
    u64 tex1_val;
    s32 span_x;
    s32 span_y;
    s32 u0;
    s32 v0;
    s32 u1;
    s32 v1;
    u8 alpha_byte;
    EnbGifStreamCursor *cursor;
    u64 clamp_reg;
    u64 flush_reg;
    u64 test_reg;
    u64 alpha_reg;
    s32 skip_steps;
    s32 i;

    if (layer->mode == 0U) {
        return;
    }

    cur_tex = viewport->tex_stack_top;
    saved_scissor = cur_tex->viewport_rect;
    EnbDrawViewport_SetScissorRect(viewport, rect);

    layer->tex_obj->tex_rect = *rect;
    layer->tex_obj->vtable->slot_1C(layer->tex_obj, viewport);
    EnbDrawViewport_SetScissorRect(viewport, &saved_scissor);

    slot_rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 1);
    slot_raw = slot_rec->slot_bytes + 8;
    slot_bytes = slot_rec->slot_bytes;
    seed_ptr = slot_raw;
    (void)seed_ptr;

    w_bits = (s32)((slot_bytes[0x23] >> 2) & 0x0FU);
    memcpy(&raw_tex0, slot_bytes + 0x20, sizeof(raw_tex0));
    h_bits = (s32)((raw_tex0 >> 2) & 0x0FULL);
    max_u = 1 << w_bits;
    max_v = 1 << h_bits;

    seed_local = layer->prng_seed;
    u0 = (s32)((f32)enb_filter_next_prng15(&seed_local) * ENB_FILTER_FX_PRNG_SCALE * (f32)(max_u + 1));
    v0 = (s32)((f32)enb_filter_next_prng15(&seed_local) * ENB_FILTER_FX_PRNG_SCALE * (f32)(max_v + 1));
    layer->prng_seed = seed_local;

    span_x = rect->x1 - rect->x0;
    span_y = rect->y1 - rect->y0;
    u1 = u0 + span_x;
    v1 = v0 + span_y;

    cursor = viewport->gif_cursor;
    EnbGsTex_UploadImageAndClut(cursor, slot_raw, 1U);

    memcpy(&tex0_val, slot_bytes + 0x20, sizeof(tex0_val));
    memcpy(&tex1_val, slot_bytes + 0x28, sizeof(tex1_val));
    flush_reg = 0ULL;
    clamp_reg = 0ULL;
    test_reg = ENB_FILTER_FX_TEX0_EXTRA_TAG;
    alpha_reg = 0x30000ULL;

    DmaPacket_WriteRetTag(NULL, 7U);
    DmaPacket_WriteCntTag(NULL, 7U);
    GifPacket_PushQuad(NULL, NULL, NULL);
    EnbGifStream_PushAdTag(cursor, 1U, 6);
    EnbScreenFilter_PushClamp1(cursor, EnbGsClampReg_Copy(&clamp_reg, &clamp_reg));
    EnbScreenFilter_PushTexFlush(cursor, EnbGsTexFlushReg_Copy(&flush_reg, &flush_reg));
    EnbScreenFilter_PushTex1_1(cursor, EnbGsTex1Reg_Copy(&tex1_val, &tex1_val));
    EnbScreenFilter_PushTex0_1(cursor, EnbGsTex0Reg_Copy(&tex0_val, &tex0_val));
    EnbScreenFilter_PushTest1(cursor, EnbGsTestReg_Copy(&test_reg, &test_reg));
    EnbGifStream_PushTest2(cursor, EnbGsAlphaReg_Copy(&alpha_reg, &alpha_reg));

    alpha_byte = enb_noise_float_to_alpha(layer->alpha_scale);
    enb_noise_emit_quad_pass(viewport, cursor, rect, alpha_byte, u0, v0, u1, v1);

    seed_local = layer->prng_seed;
    u0 = (s32)((f32)enb_filter_next_prng15(&seed_local) * ENB_FILTER_FX_PRNG_SCALE * (f32)(max_u + 1));
    v0 = (s32)((f32)enb_filter_next_prng15(&seed_local) * ENB_FILTER_FX_PRNG_SCALE * (f32)(max_v + 1));
    layer->prng_seed = seed_local;
    u1 = u0 + span_x;
    v1 = v0 + span_y;

    alpha_byte = enb_noise_float_to_alpha(layer->alpha_scale);
    enb_noise_emit_quad_pass(viewport, cursor, rect, alpha_byte, u0, v0, u1, v1);

    skip_steps = (s32)(ENB_FILTER_FX_PRNG_SCALE * (f32)(enb_filter_next_prng15(&layer->prng_seed) << 2));
    for (i = 0; i < skip_steps; i++) {
        (void)enb_filter_next_prng15(&layer->prng_seed);
    }
    (void)enb_filter_rand_count;
}
