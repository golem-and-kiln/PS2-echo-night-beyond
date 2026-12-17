#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/gif_stream_ops.h"
#include "render/ghost_color_lerp.h"
#include "render/ghost_cam_tint.h"
#include "render/screen_blur_pass_a.h"
#include "render/screen_blur_pass_b.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

static void enb_tint_begin_direct_ad(EnbGifStreamCursor *cursor, u16 ad_count) {
    u64 lo_qword = 0ULL;
    u64 cnt_tag = 0ULL;
    const void *cnt_raw = &cnt_tag;
    void *lo_raw = &lo_qword;
    void *cursor_raw = cursor;
    const u32 *hi_u32 = cnt_raw;
    u32 *lo_u32 = lo_raw;
    EnbPacketCursor *pkt = cursor_raw;

    DmaPacket_WriteRetTag(lo_u32, ad_count);
    DmaPacket_WriteCntTag(&cnt_tag, ad_count);
    GifPacket_PushQuad(pkt, hi_u32, &lo_qword);
    EnbGifStream_PushAdTag(cursor, 1U, (s32)ad_count);
}

static void enb_tint_render_solid_strips(EnbColorLerpState *state, EnbDrawViewport *viewport, u32 rgba) {
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    EnbScreenTexDesc *tex_desc = viewport->tex_stack_top;
    const void *cur_vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport);
    const EnbRect4i *cur_vp = cur_vp_raw;
    const EnbRect4i *tex_vp = &tex_desc->viewport_rect;
    s32 cur_x0 = EnbRect4i_GetX0(cur_vp);
    s32 tex_x0 = EnbRect4i_GetX0(tex_vp);
    s32 cur_x1 = EnbRect4i_GetX1(cur_vp);
    s32 tex_x1 = EnbRect4i_GetX1(tex_vp);
    s32 x0 = *EnbMath_MaxS32Ptr(&cur_x0, &tex_x0);
    s32 x1 = *EnbMath_MinS32Ptr(&cur_x1, &tex_x1);
    s32 y0 = EnbRect4i_GetY0(cur_vp);
    s32 y1 = EnbRect4i_GetY1(cur_vp);
    s32 x0_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(tex_vp));
    s32 y0_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(tex_vp));
    s32 x1_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(tex_vp));
    s32 y1_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(tex_vp));
    u64 test_reg = 0x30000ULL;
    u64 alpha_reg = 0x44ULL;
    u64 zbuf_reg = (1ULL << 32) | ((u64)(tex_desc->clut_or_misc & 0x1FFULL)) |
                   (((tex_desc->clut_or_misc >> 24) & 0xFULL) << 24);
    u64 rgbaq_reg = 0ULL;
    u64 tmp_reg = 0ULL;
    s32 n_strips;
    s32 prim_bits;
    EnbGifTag tag;
    EnbQuadWordBlock quad_tag;
    EnbRect4i scissor_copy;
    u64 scissor_reg = 0ULL;
    void *gif_raw = gif;
    EnbQuadStreamWriter *qwriter = gif_raw;
    EnbQuadWriterCursor *twriter = gif_raw;
    void *tag_raw = &tag;
    const EnbQuadWordBlock *quad_tag_ptr = tag_raw;

    enb_tint_begin_direct_ad(gif, 3U);
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));

    EnbGifStream_PushRgbaqPacket(gif, EnbGsRgbaqReg_Pack(&rgbaq_reg,
        (s32)(rgba & 0xFFU), (s32)((rgba >> 8) & 0xFFU),
        (s32)((rgba >> 16) & 0xFFU), (s32)((rgba >> 24) & 0xFFU), 0));

    n_strips = (((x1 + 0x3F) & ~0x3F) - (x0 & ~0x3F)) >> 6;
    enb_tint_begin_direct_ad(gif, (u16)(n_strips * 3 + 1));
    prim_bits = (((rgba >> 24) & 0xFFU) < ENB_GHOST_TINT_RGBA_MASK_ALPHA) ? 0x46 : 0x06;
    EnbGifTag_Pack3RegPrim(&tag, 1U, n_strips, prim_bits, 0x0EU, 0x05U, 0x05U);
    EnbGifStream_PushQuadword(qwriter, quad_tag_ptr);

    while (x0 < x1) {
        s32 x_end = ((x0 + ENB_GHOST_TINT_STRIP_WIDTH) & ~0x3F) - 1;
        u64 scax = ((u64)(u32)x0) | ((u64)(u32)x_end << 16) |
                   ((u64)(u32)y0 << 32) | ((u64)(u32)(y1 - 1) << 48);

        EnbGifStream_PushRegAd(gif, 0x40, scax);
        EnbQuadWriter_PushTriple(twriter, (u32)x0_sub, (u32)y0_sub, ENB_GHOST_TINT_Z_SUBPIXEL_MAX);
        EnbQuadWriter_PushTriple(twriter, (u32)x1_sub, (u32)y1_sub, ENB_GHOST_TINT_Z_SUBPIXEL_MAX);
        x0 = x_end + 1;
    }

    (void)state;
    {
        const void *vp_rect_raw = EnbScreenTexDesc_GetViewportRect(EnbDrawViewport_GetCurrentTexDesc(viewport));
        const EnbQuadWordBlock *vp_quad_raw = vp_rect_raw;
        void *sc_raw = &scissor_copy;
        EnbQuadWordBlock *sc_quad = sc_raw;

        EnbQuadWordBlock_Copy(sc_quad, vp_quad_raw);
    }
    EnbGifStream_PushScissor1Packet(gif, EnbGsScissorReg_Pack(&scissor_reg,
        EnbRect4i_GetX0(&scissor_copy), EnbRect4i_GetX1(&scissor_copy) - 1,
        EnbRect4i_GetY0(&scissor_copy), EnbRect4i_GetY1(&scissor_copy) - 1));
    (void)quad_tag;
}

static void enb_tint_render_textured_overlay(EnbColorLerpState *state, EnbDrawViewport *viewport, u32 rgba) {
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 2);
    const void *tex_desc_raw = &rec->slot_bytes[0x08];
    const EnbScreenSlotTexInfo *slot_tex = tex_desc_raw;
    const u8 *tex_bytes = &rec->slot_bytes[0x08];
    u32 tex_w_shift = ((u32)tex_bytes[0x1A] >> 4) & 0xFU;
    u32 tex_h_shift = ((u32)tex_bytes[0x1B] >> 4) & 0xFU;
    s32 u_max = EnbGs_PixelToSubpixel(1 << tex_w_shift);
    s32 v_max = EnbGs_PixelToSubpixel(1 << tex_h_shift);
    u64 test_reg = 0x30000ULL;
    u64 alpha_reg = 0x48ULL;
    u64 tex0_reg;
    u64 tex1_reg;
    u64 flush_reg = 0ULL;
    u64 tmp_reg = 0ULL;
    EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    u64 zbuf_reg = ((u64)(cur_tex->clut_or_misc & 0x1FFULL)) |
                   (((cur_tex->clut_or_misc >> 24) & 0xFULL) << 24) | (1ULL << 32);
    f32 t = (state->elapsed < state->duration) ? (state->elapsed / state->duration) : 1.0f;
    f32 half_delta;
    s32 x0;
    s32 y0;
    s32 span;
    s32 x0_sub;
    s32 y0_sub;
    s32 x1_sub;
    s32 y1_sub;
    s32 prim_bits;
    EnbGifTag prim_tag;
    EnbRgbaByteColor col;
    u32 rgba_packed;
    void *gif_raw = gif;
    EnbQuadStreamWriter *qwriter = gif_raw;
    EnbQuadWriterCursor *twriter = gif_raw;
    void *tag_raw = &prim_tag;
    const EnbQuadWordBlock *quad_tag_ptr = tag_raw;

    if (state->elapsed < state->duration && state->ease_mode == 1U) {
        t = t * t;
    }

    EnbGsTex_UploadImageAndClut(gif, tex_desc_raw, 0U);
    tex0_reg = (slot_tex->tex0_reg & ~(0x7ULL << 35)) | (1ULL << 37);
    tex1_reg = slot_tex->tex1_reg;

    enb_tint_begin_direct_ad(gif, 7U);
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
    EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &tex1_reg));
    EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &tex0_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));

    half_delta = t * (ENB_GHOST_TINT_TEX_CENTER_X * state->extra_val);
    x0 = (s32)(ENB_GHOST_TINT_TEX_CENTER_X - half_delta);
    y0 = (s32)(ENB_GHOST_TINT_TEX_CENTER_Y - half_delta);
    span = (s32)(t * (ENB_GHOST_TINT_TEX_FULL_SPAN * state->extra_val));

    enb_tint_begin_direct_ad(gif, 6U);
    prim_bits = (((rgba >> 24) & 0xFFU) < ENB_GHOST_TINT_RGBA_MASK_ALPHA) ? 0x156 : 0x116;
    EnbGifTag_Pack5RegPrim(&prim_tag, 1U, 1, prim_bits, 0x01U, 0x03U, 0x05U, 0x03U, 0x05U);
    EnbGifStream_PushQuadword(qwriter, quad_tag_ptr);

    col.red = (u8)(rgba & 0xFFU);
    col.green = (u8)((rgba >> 8) & 0xFFU);
    col.blue = (u8)((rgba >> 16) & 0xFFU);
    col.alpha = (u8)((rgba >> 24) & 0xFFU);
    (void)EnbWordValue_Assign(&rgba_packed, &rgba);
    EnbQuadStreamWriter_PushRgba(qwriter, &col);

    EnbGifStream_PushQuadPair32(gif, EnbGs_PixelToSubpixel(0), EnbGs_PixelToSubpixel(0));
    x0_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_x + x0);
    y0_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_y + y0);
    EnbQuadWriter_PushTriple(twriter, (u32)x0_sub, (u32)y0_sub, ENB_GHOST_TINT_Z_MAX);

    EnbGifStream_PushQuadPair32(gif, u_max, v_max);
    x1_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_x + x0 + span);
    y1_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_y + y0 + span);
    EnbQuadWriter_PushTriple(twriter, (u32)x1_sub, (u32)y1_sub, ENB_GHOST_TINT_Z_MAX);
}

void EnbGhostTintOverlay_Render(EnbColorLerpState *state, EnbDrawViewport *viewport) {
    u32 rgba = 0U;
    EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    u64 zbuf_restore = ((u64)(cur_tex->clut_or_misc & 0x1FFULL)) |
                       (((cur_tex->clut_or_misc >> 24) & 0xFULL) << 24);
    u64 tmp_reg = 0ULL;

    EnbColorLerp_Update(&rgba, state);
    if (state->ease_mode == 0U) {
        enb_tint_render_solid_strips(state, viewport, rgba);
    } else {
        enb_tint_render_textured_overlay(state, viewport, rgba);
    }

    enb_tint_begin_direct_ad(gif, 2U);
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_restore));
}

void EnbGhostTintOverlay_SetupTargets(void *state_raw, void *viewport_raw, s32 unused_arg, const EnbRect4i *rect) {
    EnbGhostTintOverlayState *state = state_raw;
    EnbDrawViewport *viewport = viewport_raw;
    s32 depth_sz = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    s32 color_512 = (s32)EnbGs_CalcColorBufferSize(512U, 448U, 0U);
    s32 full_off = depth_sz + (color_512 * 2);
    s32 fbp_full = (full_off + 0x1FFF) >> 13;
    s32 color_half = (s32)EnbGs_CalcColorBufferSize(320U, 224U, 0U);
    s32 fbp_half = ((full_off + color_half) + 0x1FFF) >> 13;
    s32 depth_512 = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    s32 color_512_b = (s32)EnbGs_CalcColorBufferSize(512U, 448U, 0U);
    s32 color_256 = (s32)EnbGs_CalcColorBufferSize(256U, 224U, 0U);
    s32 depth_256 = (s32)EnbGs_CalcDepthBufferSize(256U, 256U, 0x3AU);
    s32 vram_total = depth_512 + (color_512_b * 2) + color_256 + depth_256;
    s32 zbp_small = (vram_total + 0x1FFF) >> 13;
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbCoreEnvTintView *env_tint = env_raw;
    const EnbEnvTintTargetParams *tint_params =
        (state->env_mode == 0U) ? env_tint->tint_params_0 : env_tint->tint_params_1;
    EnbScreenTexDesc tex_a;
    EnbScreenTexDesc tex_b;
    EnbScreenTexDesc tex_c;
    EnbRect4i rect_a;
    EnbRect4i rect_b;
    EnbRect4i rect_c;
    EnbRect4i unused_out;

    (void)unused_arg;
    (void)fbp_full;
    tex_a.origin_pos.x = 0.0f;
    tex_a.origin_pos.y = 0.0f;
    tex_a.origin_pos.z = 0.0f;
    tex_a.origin_pos.w = 1.0f;
    tex_a.viewport_rect.x0 = 0;
    tex_a.viewport_rect.y0 = 0;
    tex_a.viewport_rect.x1 = 320;
    tex_a.viewport_rect.y1 = 224;
    tex_a.clear_rgba = 0U;
    tex_a.tex0 = ((u64)(((fbp_half + 0xFF) >> 8) << 8)) | ((u64)320U << 32);
    tex_a.clut_or_misc = (9ULL << 32) | 8ULL;
    (void)tex_a.clut_or_misc;
    tex_b.origin_pos.x = 0.0f;
    tex_b.origin_pos.y = 0.0f;
    tex_b.origin_pos.z = 0.0f;
    tex_b.origin_pos.w = 1.0f;
    EnbScreenTexDesc_Init(&tex_b, (u32)(zbp_small << 5), 0x3A, 320, 224, (1ULL << 32));
    tex_c = tex_b;
    rect_a = *rect;
    rect_b = *rect;
    rect_c = *rect;
    tex_c.viewport_rect = rect_a;
    tex_c.width = (s32)(rect_b.x1 - rect_b.x0);
    (void)rect_c;
    EnbScreenBlur_SubmitStripPass(&unused_out, viewport, &tex_c, tint_params->flag_val,
                                  rect, tint_params->alpha_val, tint_params->blend_mode,
                                  tint_params->offset_x, tint_params->offset_y, tint_params->offset_x);
}

void EnbGhostCamObj_Stub02(void *self_raw) {
    (void)self_raw;
}

void EnbGhostCamShake_Step(EnbGhostTintOverlayState *state) {
    const void *lut_raw = gEnbGhostCam_WaveLut;
    const f32 *wave_lut = lut_raw;
    s32 r0 = (s32)SCE__rand();
    s32 idx;
    f32 wave;
    f32 val;
    s32 r1;

    state->phase_accum += (f32)(r0 % (state->rand_range + 1));
    idx = (s32)state->rand_seed_idx & 0xFFF;
    if (idx >= 0x801) {
        idx -= 0x800;
        wave = -1.0f;
    } else {
        wave = 1.0f;
    }
    if (idx >= 0x401) {
        idx = 0x800 - idx;
    }
    val = 0.5f + (wave * wave_lut[idx]);
    if (val > 1.0f) {
        val = 1.0f;
    }
    state->cur_wave_a = val;
    r1 = (s32)SCE__rand();
    state->rand_seed_idx += (r1 % (state->rand_range + 1));
    state->cur_wave_b = state->cur_wave_a;
}

void EnbGhostTintOverlay_SyncEnv(EnbGhostTintOverlayState *state) {
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbCoreEnvTintView *env_tint = env_raw;
    const void *src_raw = env_tint->tint_params_0;
    const s32 *src_words = src_raw;
    s32 i;

    for (i = 0; i < 48; i++) {
        state->env_copy[i] = src_words[i];
    }
}

void EnbGhostTintOverlay_Init(EnbGhostTintOverlayState *state) {
    EnbGhostTintOverlay_SyncEnv(state);
    state->step_count = 0;
    state->cur_wave_b = 0.0f;
    state->blend_alpha = 0;
    state->tail_5c = 0;
    state->blur_f0 = 0.0f;
    state->blur_f1 = 1.0f;
    state->rand_range = 15;
    state->rand_seed_idx = 0;
}

void *EnbGhostPacketSub_Destroy(void *sub_raw, s16 delete_flag) {
    EnbGhostTintOverlayState *state = sub_raw;

    if (state != NULL) {
        state->vtable_mi = gEnbData_Table_259;
        state->vtable_draw = kEnbDrawBase_Vtable;
        state->vtable_mi = &kEnbMiBase_Vtable;

        if (delete_flag > 0) {
            if (!gEnbMemoryArena_Initialized) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, state);
        }
    }
    return state;
}

void *EnbGhostPacketSub_Construct(void *state_raw) {
    EnbGhostTintOverlayState *state = state_raw;
    state->vtable_mi = &kEnbMiBase_Vtable;
    state->vtable_draw = kEnbDrawBase_Vtable;
    state->vtable_mi = gEnbData_Table_259;
    state->vtable_draw = gEnbData_Table_260;
    state->enabled_flag = 0;
    return state;
}

void EnbGhostCamBlur_RenderSimple(EnbGhostBlurState *blur, EnbDrawViewport *viewport) {
    s32 depth_sz = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    s32 color_sz = (s32)EnbGs_CalcColorBufferSize(512U, 448U, 0U);
    s32 fbp = ((depth_sz + (color_sz * 2)) + 0x1FFF) >> 13;
    EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    s32 clamped_fbp = (((depth_sz + (color_sz * 2)) + 0xFF) >> 8) << 8;
    EnbRect4i rect_a;
    EnbRect4i rect_b;
    EnbRect4i rect_c;
    EnbRect4i tex_rect;
    EnbScreenTexDesc target_desc;

    (void)fbp;
    (void)clamped_fbp;
    (void)rect_b;
    (void)rect_c;
    rect_a.x0 = 0;
    rect_a.y0 = 0;
    rect_a.x1 = 320;
    rect_a.y1 = 224;
    rect_b = rect_a;
    rect_c = cur_tex->viewport_rect;
    tex_rect = rect_a;
    (void)tex_rect;
    target_desc.width = 320;
    target_desc.height = 224;
    target_desc.viewport_rect = rect_a;
    target_desc.tex0 = ((u64)(u32)clamped_fbp);
    target_desc.clut_or_misc = (9ULL << 32) | 8ULL;

    if (blur->cur_b != 0) {
        EnbScreenBlur_SubmitQuadPass(&target_desc, viewport, &target_desc, (u8)blur->cur_a,
                                     blur->cur_b, blur->blur_enable_a, blur->blur_enable_b);
    }
}
