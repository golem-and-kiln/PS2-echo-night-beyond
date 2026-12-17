#include "render/refl_vram_setup.h"

#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static s32 EnbReflVram_DivPages(s32 total_bytes) {
    return (total_bytes + 0x1FFF) / 8192;
}

static void EnbReflVram_InitSlotDesc(
    s32 *out_fbp,
    s32 *out_psm,
    s32 *out_zbp,
    s32 *out_zpsm,
    s32 *out_w,
    s32 *out_h,
    s32 *out_tw,
    s32 *out_th,
    s32 *out_tbw) {
    s32 depth_bytes;
    s32 main_fb_bytes;
    s32 refl_bytes;

    *out_w = 0x140;
    *out_h = 0xE0;
    *out_tw = 9;
    *out_th = 8;
    *out_tbw = 5;

    depth_bytes = (s32)EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
    main_fb_bytes = (s32)(EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U) * 2U);
    refl_bytes = (s32)EnbGs_CalcColorBufferSize((u32)*out_w, (u32)*out_h, 0U);

    *out_fbp = EnbReflVram_DivPages(depth_bytes + main_fb_bytes);
    *out_psm = 0;
    *out_zbp = EnbReflVram_DivPages(depth_bytes + main_fb_bytes + refl_bytes);
    *out_zpsm = 0x3A;
}

/* 0x001EF9C0 */
u64 *EnbGsTestReg_Pack(
    u64 *out,
    s32 ate,
    s32 atst,
    s32 aref,
    s32 afail,
    s32 date,
    s32 datm,
    s32 zte,
    s32 ztst) {
    u64 val = (u64)(ate & 0x1)
        | ((u64)(atst & 0x7) << 1)
        | ((u64)(aref & 0xFF) << 4)
        | ((u64)(afail & 0x3) << 12)
        | ((u64)(date & 0x1) << 14)
        | ((u64)(datm & 0x1) << 15)
        | ((u64)(zte & 0x1) << 16)
        | ((u64)(ztst & 0x3) << 17);

    *out = val;
    return out;
}

/* 0x001EFA40 */
u64 *EnbGsAlphaReg_Pack(u64 *out, s32 a, s32 b, s32 c, s32 d, s32 fix) {
    u64 val = (u64)(a & 0x3)
        | ((u64)(b & 0x3) << 2)
        | ((u64)(c & 0x3) << 4)
        | ((u64)(d & 0x3) << 6)
        | ((u64)(fix & 0xFF) << 32);

    *out = val;
    return out;
}

/* 0x001EFAA0 */
u64 *EnbGsClampReg_Pack(u64 *out, s32 wms, s32 wmt, s32 minu, s32 maxu, s32 minv, s32 maxv) {
    u64 val = (u64)(wms & 0x3)
        | ((u64)(wmt & 0x3) << 2)
        | ((u64)(minu & 0x3FF) << 4)
        | ((u64)(maxu & 0x3FF) << 14)
        | ((u64)(minv & 0x3FF) << 24)
        | ((u64)(maxv & 0x3FF) << 34);

    *out = val;
    return out;
}

/* 0x001EFB10 */
void EnbScreenTexDesc_PushCopy(EnbScreenTexDesc **top_ptr, const EnbScreenTexDesc *src) {
    EnbScreenTexDesc *dst = *top_ptr - 1;

    *top_ptr = dst;
    dst->tex0 = src->tex0;
    dst->clut_or_misc = src->clut_or_misc;
    dst->width = src->width;
    dst->height = src->height;
    dst->viewport_rect = src->viewport_rect;
    dst->scale_x = src->scale_x;
    dst->origin_pos.x = src->origin_pos.x;
    dst->origin_pos.y = src->origin_pos.y;
    dst->origin_pos.z = src->origin_pos.z;
    dst->origin_pos.w = 1.0f;
}

/* 0x001EFB90 */
void EnbReflVram_SetupAndClearPass(void *node_raw, EnbDrawViewport *viewport) {
    EnbScreenTexDesc tex_desc;
    u64 zbuf_misc;
    u64 *cursor_qwords;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;

    (void)node_raw;
    if (gEnbVmd_ReflAllPassFlag == 0) {
        return;
    }

    EnbReflVram_InitSlotDesc(
        &gEnbBss_Buffer_376,
        &gEnbBss_Buffer_377,
        &gEnbBss_Buffer_378,
        &gEnbBss_Buffer_379,
        &gEnbBss_Buffer_380,
        &gEnbBss_Buffer_381,
        &gEnbBss_Buffer_382,
        &gEnbBss_Buffer_383,
        &gEnbBss_Buffer_384);
    EnbReflVram_InitSlotDesc(
        &gEnbBss_Buffer_400,
        &gEnbBss_Buffer_401,
        &gEnbBss_Buffer_402,
        &gEnbBss_Buffer_403,
        &gEnbBss_Buffer_404,
        &gEnbBss_Buffer_405,
        &gEnbBss_Buffer_406,
        &gEnbBss_Buffer_407,
        &gEnbBss_Buffer_408);

    EnbVec4_InitWOne(&tex_desc.origin_pos);
    zbuf_misc = (u64)(u32)gEnbBss_Buffer_402 | ((u64)0x3AU << 24);
    EnbScreenTexDesc_Init(
        &tex_desc,
        (u32)gEnbBss_Buffer_400,
        0,
        gEnbBss_Buffer_404,
        gEnbBss_Buffer_405,
        zbuf_misc);
    EnbScreenTexDesc_PushCopy(&viewport->tex_stack_top, &tex_desc);
    EnbDrawViewport_PushRenderTarget(&tex_desc, viewport, 0);
    EnbDrawViewport_UpdateProjection(
        viewport,
        (f32)gEnbBss_Buffer_404 / 512.0f,
        (f32)gEnbBss_Buffer_405 / 448.0f,
        1.0f);

    /* Emit 6-qword DMA+VIF1 DIRECT sprite clear packet (TEST_1 = always ZTE, black RGBAQ=0). */
    cursor_qwords = viewport->gif_cursor->write_ptr;
    cursor_qwords[0] = 0x10000006ULL;
    cursor_qwords[1] = (u64)0x50000006U << 32;
    cursor_qwords += 2;

    cursor_qwords[0] = ((u64)0x1000U << 32) | 1ULL;
    cursor_qwords[1] = 0xEULL;
    cursor_qwords += 2;

    cursor_qwords[0] = 0x30000ULL;
    cursor_qwords[1] = 0x47ULL;
    cursor_qwords += 2;

    cursor_qwords[0] = ((u64)0x30034000U << 32) | (u64)((1U << 15) | 1U);
    cursor_qwords[1] = 0x551ULL;
    cursor_qwords += 2;

    cursor_qwords[0] = 0ULL;
    cursor_qwords[1] = 0ULL;
    cursor_qwords += 2;

    x0 = (-(gEnbBss_Buffer_404 / 2) + 0x800) << 4;
    y0 = (-(gEnbBss_Buffer_405 / 2) + 0x800) << 4;
    x1 = ((gEnbBss_Buffer_404 / 2) + 0x800) << 4;
    y1 = ((gEnbBss_Buffer_405 / 2) + 0x800) << 4;

    cursor_qwords[0] = (u64)(u32)x0 | ((u64)(u32)y0 << 32);
    cursor_qwords[1] = 0ULL;
    cursor_qwords += 2;

    cursor_qwords[0] = (u64)(u32)x1 | ((u64)(u32)y1 << 32);
    cursor_qwords[1] = 0ULL;
    cursor_qwords += 2;

    viewport->gif_cursor->write_ptr = cursor_qwords;
}
