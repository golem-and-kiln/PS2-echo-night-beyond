#include <math.h>
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/gif_stream_ops.h"
#include "render/screen_flare_fx.h"

static void enb_flare_begin_direct_ad(EnbGifStreamCursor *cursor, u16 ad_count) {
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

static void enb_flare_mul_mat_vec4(EnbVec4f *out, const EnbMat44 *mat, const EnbVec4f *in) {
    out->x = (mat->m[0][0] * in->x) + (mat->m[1][0] * in->y) + (mat->m[2][0] * in->z) + (mat->m[3][0] * in->w);
    out->y = (mat->m[0][1] * in->x) + (mat->m[1][1] * in->y) + (mat->m[2][1] * in->z) + (mat->m[3][1] * in->w);
    out->z = (mat->m[0][2] * in->x) + (mat->m[1][2] * in->y) + (mat->m[2][2] * in->z) + (mat->m[3][2] * in->w);
    out->w = (mat->m[0][3] * in->x) + (mat->m[1][3] * in->y) + (mat->m[2][3] * in->z) + (mat->m[3][3] * in->w);
}

EnbGhostFlareState *EnbGhostFlare_Construct(EnbGhostFlareState *flare) {
    flare->vtable = gEnbData_Table_263;
    flare->elapsed = 0.0f;
    flare->duration = 0.0f;
    flare->cur_rgba = 0U;
    flare->target_rgba = 0U;
    flare->extra_val = 0.0f;
    flare->ease_mode = 0U;
    flare->tail_word = 0U;
    return flare;
}

void EnbGhostFlare_Render(void *unused_self, EnbDrawViewport *viewport) {
    EnbRenderTarget *target;
    s32 pass_idx;
    const void *pass_raw;
    const EnbRenderPassFlareView *pass_regs;
    EnbVec4f src_vec;
    EnbVec4f view_pos;
    EnbVec4f screen_pos;
    f32 inv_w;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 dx;
    f32 dy;
    f32 dist;
    f32 step_scale;
    f32 step_x;
    f32 step_y;
    EnbScreenTexDesc *cur_tex;
    EnbGifStreamCursor *gif;
    u64 test_reg = 0x30000ULL;
    u64 alpha_reg = 0x48ULL;
    u64 zbuf_reg;
    u64 tmp_reg = 0ULL;
    s32 i;

    (void)unused_self;
    if (gEnbBss_Buffer_49 == 0U) {
        return;
    }

    target = viewport->render_target;
    pass_idx = (target->force_primary_only != 0U) ? 0 : ((target->primary_active != 0U) ? 1 : 0);
    pass_raw = &target->passes[pass_idx];
    pass_regs = pass_raw;

    src_vec.x = pass_regs->view_origin.x;
    src_vec.y = pass_regs->view_origin.y;
    src_vec.z = pass_regs->view_origin.z;
    src_vec.w = 1.0f;
    enb_flare_mul_mat_vec4(&view_pos, &viewport->camera.view_mat, &src_vec);
    if (view_pos.z <= 0.0f) {
        return;
    }

    src_vec.x = pass_regs->flare_pos.x;
    src_vec.y = pass_regs->flare_pos.y;
    src_vec.z = pass_regs->flare_pos.z;
    src_vec.w = 1.0f;
    enb_flare_mul_mat_vec4(&screen_pos, &viewport->view_proj_mat, &src_vec);
    inv_w = 1.0f / screen_pos.w;
    sx = (screen_pos.x * inv_w) - (f32)viewport->gs_offset_x;
    sy = (screen_pos.y * inv_w) - (f32)viewport->gs_offset_y;
    sz = screen_pos.z * inv_w;

    if (sx < 0.0f || sx > ENB_FLARE_SCREEN_W || sy < 0.0f || sy > ENB_FLARE_SCREEN_H ||
        sz < 0.0f || sz > ENB_FLARE_Z_MAX) {
        return;
    }

    dx = ENB_FLARE_CENTER_X - sx;
    dy = ENB_FLARE_CENTER_Y - sy;
    dist = sqrtf((dx * dx) + (dy * dy));
    step_scale = (2.0f * dist) / 5.0f;
    step_x = dx / dist;
    step_y = dy / dist;

    cur_tex = viewport->tex_stack_top;
    gif = viewport->gif_cursor;
    zbuf_reg = ((u64)(cur_tex->clut_or_misc & 0x1FFULL)) |
               (((cur_tex->clut_or_misc >> 24) & 0xFULL) << 24) | (1ULL << 32);

    enb_flare_begin_direct_ad(gif, 3U);
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));

    for (i = 0; i < ENB_FLARE_SPRITE_COUNT; i++) {
        EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, ENB_FLARE_SLOT_BASE + i);
        const void *tex_raw = &rec->slot_bytes[0x08];
        const EnbScreenSlotTexInfo *slot_tex = tex_raw;
        const u8 *tex_bytes = &rec->slot_bytes[0x08];
        u32 tw = ((u32)tex_bytes[0x1A] >> 4) & 0xFU;
        u32 th = ((u32)tex_bytes[0x1B] >> 4) & 0xFU;
        f32 full_w = (f32)(1 << tw);
        f32 full_h = (f32)(1 << th);
        f32 advance = step_scale * (f32)(i + 1);
        s32 x0 = (s32)((sx + (step_x * advance)) - (full_w * 0.5f));
        s32 y0 = (s32)((sy + (step_y * advance)) - (full_h * 0.5f));
        s32 x1 = x0 + (s32)full_w;
        s32 y1 = y0 + (s32)full_h;
        u64 flush_reg = 0ULL;
        EnbGifTag prim_tag;
        EnbRgbaByteColor col;
        void *gif_raw;
        EnbQuadStreamWriter *qwriter;
        EnbQuadWriterCursor *twriter;
        void *tag_raw = &prim_tag;
        const EnbQuadWordBlock *tag_quad = tag_raw;

        EnbGsTex_UploadImageAndClut(viewport->gif_cursor, tex_raw, 1U);
        gif = viewport->gif_cursor;
        gif_raw = gif;
        qwriter = gif_raw;
        twriter = gif_raw;

        enb_flare_begin_direct_ad(gif, 3U);
        EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
        EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &slot_tex->tex1_reg));
        EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &slot_tex->tex0_reg));

        enb_flare_begin_direct_ad(gif, 5U);
        EnbGifTag_Pack5RegPrim(&prim_tag, 1U, 1, 0x156, 0x01U, 0x03U, 0x05U, 0x03U, 0x05U);
        EnbGifStream_PushQuadword(qwriter, tag_quad);

        col.red = 0x80U;
        col.green = 0x80U;
        col.blue = 0x80U;
        col.alpha = 0x80U;
        EnbQuadStreamWriter_PushRgba(qwriter, &col);
        EnbGifStream_PushQuadPair32(gif, EnbGs_PixelToSubpixel(0), EnbGs_PixelToSubpixel(0));
        EnbQuadWriter_PushTriple(twriter, (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_x + x0),
                                 (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_y + y0), 0U);
        EnbGifStream_PushQuadPair32(gif, EnbGs_PixelToSubpixel((s32)full_w + 1), EnbGs_PixelToSubpixel((s32)full_h + 1));
        EnbQuadWriter_PushTriple(twriter, (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_x + x1),
                                 (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_y + y1), 0U);
        step_scale *= kEnbRoData_Table_278;
    }

    gif = viewport->gif_cursor;
    cur_tex = viewport->tex_stack_top;
    zbuf_reg = ((u64)(cur_tex->clut_or_misc & 0x1FFULL)) | (((cur_tex->clut_or_misc >> 24) & 0xFULL) << 24);
    test_reg = 0x50000ULL;
    enb_flare_begin_direct_ad(gif, 2U);
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));
}
