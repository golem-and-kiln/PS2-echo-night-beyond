#include "render/shadow_map.h"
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

static void enb_shadow_dbg_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_366);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static s32 enb_shadow_setup_div64_ceil(s32 width) {
    s32 rem = width & 0x3F;
    s32 q;

    if (width < 0 && rem != 0) {
        rem -= 0x40;
    }
    q = (width >= 0) ? (width >> 6) : ((width + 0x3F) >> 6);
    return q + ((rem != 0) ? 1 : 0);
}

static s32 enb_shadow_setup_log2_ceil(s32 size) {
    s32 shift = 0;
    s32 pow2 = 1;

    while (pow2 < size) {
        pow2 <<= 1;
        shift += 1;
    }
    return shift;
}

static s32 enb_shadow_setup_read_s32(const u8 *buf) {
    s32 val = 0;

    CRT__memcpy(&val, buf, sizeof(val));
    return val;
}

static f32 enb_shadow_setup_read_f32(const u32 *tbl) {
    f32 val = 0.0f;

    CRT__memcpy(&val, tbl, sizeof(val));
    return val;
}

static const char *enb_shadow_ro_str(const u32 *tbl) {
    const void *raw = tbl;

    return raw;
}

static s32 *enb_shadow_ro_s32(const u32 *tbl) {
    EnbConstPtrConv conv;

    conv.ro = tbl;
    return conv.rw;
}

static f32 *enb_shadow_ro_f32(const u32 *tbl) {
    EnbConstPtrConv conv;

    conv.ro = tbl;
    return conv.rw;
}

static void enb_shadow_push_dma_cnt_ret_setup(EnbGifStreamCursor *cursor, u16 qwc) {
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    void *cursor_raw = cursor;
    EnbPacketCursor *pkt_cursor = cursor_raw;

    DmaPacket_WriteRetTag(&ret_tag, qwc);
    DmaPacket_WriteCntTag(&cnt_tag, (u32)qwc);
    GifPacket_PushQuad(pkt_cursor, &ret_tag, &cnt_tag);
}

static void enb_shadow_add_combo(EnbTweakerFolder *folder, const u32 *label_tbl, void *target_s32) {
    EnbDebugComboBox *item;

    enb_shadow_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox_3);
    if (item != NULL) {
        const EnbTweakerOption *opts = kEnbVmdOpt_OffOn;
        const void *vtable_raw = kEnbTweakerComboS32_Vtable;
        s32 *target_val = target_s32;
        s32 i;

        EnbTweakerIntItem_Init(item, enb_shadow_ro_str(label_tbl), &item->selected_index, 0, 1, 1, 1);
        item->vtable = vtable_raw;
        item->target_byte = target_s32;
        item->options = opts;
        item->selected_index = -1;
        if (item->max_option_index >= 0) {
            for (i = 0; i <= item->max_option_index; i++) {
                if (opts[i].value == *target_val) {
                    item->selected_index = i;
                    break;
                }
            }
        }
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_shadow_add_int(
    EnbTweakerFolder *folder,
    const u32 *label_tbl,
    void *target_s32,
    s32 min_val,
    s32 max_val,
    s32 step) {
    void *item;

    enb_shadow_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, enb_shadow_ro_str(label_tbl), target_s32, min_val, max_val, step, 1);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_shadow_add_float(
    EnbTweakerFolder *folder,
    const u32 *label_tbl,
    void *target_f32,
    f32 min_val,
    f32 max_val,
    f32 step) {
    void *item;

    enb_shadow_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, enb_shadow_ro_str(label_tbl), target_f32, 0, min_val, max_val, step);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x001DB250 */
void EnbShadowGs_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x06ULL;
    cursor->write_ptr += 2;
}

/* 0x001DB280 */
void EnbShadowGs_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x14ULL;
    cursor->write_ptr += 2;
}

/* 0x001DB2B0 */
void EnbShadowGs_PushTexa(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x3BULL;
    cursor->write_ptr += 2;
}

/* 0x001DB2E0 */
void EnbShadowGs_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x3FULL;
    cursor->write_ptr += 2;
}

/* 0x001DB310 */
void EnbShadowGs_PushClamp1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x08ULL;
    cursor->write_ptr += 2;
}

/* 0x001DB340 */
void EnbShadowGs_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x42ULL;
    cursor->write_ptr += 2;
}

/* 0x001DB370 */
void EnbShadowGs_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x47ULL;
    cursor->write_ptr += 2;
}

/* 0x001DB3A0 */
void EnbShadowGs_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x4EULL;
    cursor->write_ptr += 2;
}

/* 0x001DB3D0 */
void EnbShadowGs_PushFrame1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x4CULL;
    cursor->write_ptr += 2;
}

/* 0x001DB400 */
void EnbShadowMap_EndViewport(void *caster_raw, EnbDrawViewport *viewport) {
    const EnbScreenTexDesc *cur_desc;
    EnbScreenTexDesc popped_desc;
    EnbScreenTexDesc *active_desc;
    EnbVec4f proj_vec;
    void *viewport_raw = viewport;
    const void *origin_raw;
    EnbGifStreamCursor *cursor;
    s32 tex_w;
    s32 tex_h;
    s32 cur_fbp;
    u64 reg_copy;
    u64 frame_val;
    u64 zbuf_val;
    u64 tex0_val;
    s32 tw;
    s32 th;
    s32 bw;
    s32 tbp0;
    s32 alpha_base;
    s32 i;
    EnbRect4i full_uv;
    EnbPoint2i uv_start;
    EnbPoint2i uv_end;
    u8 grid_rgba[4];
    u32 rgba_bits;
    f32 blur_off;
    s32 out_w;
    s32 out_h;

    (void)caster_raw;
    if (enb_shadow_setup_read_s32(gEnbBss_Buffer_362) == 0) {
        return;
    }

    EnbShadowMap_GToAConvertPass(caster_raw, viewport);

    alpha_base = (s32)kEnbRoData_Table_537[0];
    for (i = 0; i < 256; i++) {
        s32 a = alpha_base - (i >> 1);
        u32 idx = (u32)i * 4U;

        if (a < 0) {
            a = 0;
        }
        gEnbBss_Buffer_363[idx + 0U] = 0U;
        gEnbBss_Buffer_363[idx + 1U] = 0U;
        gEnbBss_Buffer_363[idx + 2U] = 0U;
        gEnbBss_Buffer_363[idx + 3U] = (u8)a;
    }
    gEnbBss_Buffer_364 = 0U;
    FlushCache(0);

    cur_desc = viewport->tex_stack_top;
    cur_fbp = (s32)((cur_desc->tex0 >> 16) & 0x3FULL);
    tex_w = cur_desc->width;
    tex_h = cur_desc->height;

    EnbScreenTexDesc_PopCopy(&popped_desc, &viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);
    active_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    origin_raw = EnbScreenTexDesc_GetOriginPtr(active_desc);
    EnbVec4_CopyFromVec3(&proj_vec, origin_raw);
    EnbDrawViewport_UpdateProjVec(viewport, &proj_vec);

    if (enb_shadow_setup_read_s32(gEnbBss_Buffer_360) != 0) {
        EnbVramViewer_Render(gEnbGp_State_76, viewport_raw);
    }

    cursor = viewport->gif_cursor;
    active_desc = viewport->tex_stack_top;
    EnbGsTex_PushUploadPacket(cursor, 0x3800, 1, 0, 0, 0, 16, 16, gEnbBss_Buffer_363, 0x400);

    frame_val = (active_desc->tex0 & 0x1FFULL)
        | (((active_desc->tex0 >> 16) & 0x3FULL) << 16)
        | (((active_desc->tex0 >> 24) & 0x3FULL) << 24)
        | ((u64)0xFF000000ULL << 32);
    zbuf_val = (u64)(u32)(active_desc->width & 0x1FF)
        | ((u64)((u32)(active_desc->clut_or_misc >> 24) & 0xFU) << 24)
        | (1ULL << 32);

    tw = enb_shadow_setup_log2_ceil(tex_w);
    th = enb_shadow_setup_log2_ceil(tex_h);
    bw = enb_shadow_setup_div64_ceil((s32)kEnbRoData_Table_528[0]);
    tbp0 = (s32)((u32)(((s32)kEnbRoData_Table_527[0]) << 13) + 0xFFU) >> 8;

    tex0_val = (u64)(u32)tbp0
        | ((u64)(u32)bw << 14)
        | 0x1B00000ULL
        | ((u64)(u32)tw << 26)
        | ((u64)(u32)th << 30)
        | ((u64)0x2007000CULL << 32);

    enb_shadow_push_dma_cnt_ret_setup(cursor, 8U);
    EnbGifStream_PushAdTag(cursor, 1U, 7);

    EnbGsFrameReg_CopyWord(&reg_copy, &frame_val);
    EnbShadowGs_PushFrame1(cursor, &reg_copy);

    EnbGsZbufReg_Copy(&reg_copy, &zbuf_val);
    EnbShadowGs_PushZbuf1(cursor, &reg_copy);

    reg_copy = 0ULL;
    EnbGsTexFlushReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTexFlush(cursor, &reg_copy);

    reg_copy = 0x60ULL;
    EnbGsTex1Reg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTex1_1(cursor, &reg_copy);

    EnbGsTex0Reg_Copy(&reg_copy, &tex0_val);
    EnbShadowGs_PushTex0_1(cursor, &reg_copy);

    reg_copy = ((u64)kEnbRoData_Table_537[0] << 32) | 0x44ULL;
    EnbGsAlphaReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushAlpha1(cursor, &reg_copy);

    reg_copy = 0x30000ULL;
    EnbGsTestReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTest1(cursor, &reg_copy);

    full_uv.x0 = 0;
    full_uv.y0 = 0;
    full_uv.x1 = 0x200;
    full_uv.y1 = 0x1C0;
    rgba_bits = 0x40808080U;
    CRT__memcpy(grid_rgba, &rgba_bits, sizeof(grid_rgba));
    blur_off = enb_shadow_setup_read_f32(kEnbRoData_Table_538);
    out_w = (s32)kEnbRoData_Table_528[0];
    out_h = (s32)kEnbRoData_Table_529[0];

    uv_start.x = 0;
    uv_start.y = (s32)blur_off;
    uv_end.x = out_w;
    uv_end.y = (s32)((f32)out_h + blur_off);
    EnbScreenQuad_DrawTexturedGridPixels(viewport, &full_uv, &uv_start, &uv_end, grid_rgba, 0x7FFF, 1U, 0x20, 0x1C0);

    uv_start.x = (s32)blur_off;
    uv_start.y = 0;
    uv_end.x = (s32)((f32)out_w + blur_off);
    uv_end.y = out_h;
    EnbScreenQuad_DrawTexturedGridPixels(viewport, &full_uv, &uv_start, &uv_end, grid_rgba, 0x7FFF, 1U, 0x20, 0x1C0);

    uv_start.x = 1;
    uv_start.y = 1;
    uv_end.x = out_w - 1;
    uv_end.y = out_h - 1;
    EnbScreenQuad_DrawTexturedGridPixels(viewport, &full_uv, &uv_start, &uv_end, grid_rgba, 0x7FFF, 1U, 0x40, 0x1C0);

    cursor = viewport->gif_cursor;
    active_desc = viewport->tex_stack_top;
    {
        u32 z_bits = (u32)(active_desc->clut_or_misc >> 24) & 0xFU;
        zbuf_val = (u64)(u32)(active_desc->width & 0x1FF) | ((u64)z_bits << 24);
    }
    frame_val = (active_desc->tex0 & 0x1FFULL)
        | (((active_desc->tex0 >> 16) & 0x3FULL) << 16)
        | (((active_desc->tex0 >> 24) & 0x3FULL) << 24);
    (void)cur_fbp;

    enb_shadow_push_dma_cnt_ret_setup(cursor, 3U);
    EnbGifStream_PushAdTag(cursor, 1U, 2);
    EnbGsFrameReg_CopyWord(&reg_copy, &frame_val);
    EnbShadowGs_PushFrame1(cursor, &reg_copy);
    EnbGsZbufReg_Copy(&reg_copy, &zbuf_val);
    EnbShadowGs_PushZbuf1(cursor, &reg_copy);

    if (enb_shadow_setup_read_s32(gEnbBss_Buffer_358) != 0) {
        EnbVramViewer_Render(gEnbGp_State_76, viewport_raw);
    }
}

/* 0x001DBA70 */
void EnbShadowMap_BeginViewport(void *caster_raw, EnbDrawViewport *viewport) {
    EnbScreenTexDesc tex_desc;
    EnbRect4i scissor_rect;
    s32 width;
    s32 height;
    s32 tbp0;
    u64 z_misc;
    u32 clear_rgba_bits;
    EnbScreenTexDesc *pushed;
    EnbVec4f origin_copy;

    (void)caster_raw;
    if (enb_shadow_setup_read_s32(gEnbBss_Buffer_362) == 0) {
        return;
    }

    width = (s32)kEnbRoData_Table_528[0];
    height = (s32)kEnbRoData_Table_529[0];
    scissor_rect.x0 = 0;
    scissor_rect.y0 = 0;
    scissor_rect.x1 = width;
    scissor_rect.y1 = height;
    tbp0 = gEnbBss_Buffer_357;
    z_misc = (u64)(u32)gEnbBss_Buffer_356 | 0x3A000000ULL;

    EnbScreenTexDesc_Init(&tex_desc, (u32)tbp0, 0, width, height, z_misc);
    tex_desc.origin_pos.w = 1.0f;
    clear_rgba_bits = (1U << 31) | 0x0000FF00U;
    tex_desc.clear_rgba = clear_rgba_bits;

    viewport->tex_stack_top -= 1;
    pushed = viewport->tex_stack_top;
    *pushed = tex_desc;
    origin_copy = tex_desc.origin_pos;
    origin_copy.w = 1.0f;
    pushed->origin_pos = origin_copy;

    EnbDrawViewport_PushRenderTarget(&tex_desc, viewport, 1);
    EnbDrawViewport_SetScissorRect(viewport, &scissor_rect);
    EnbDrawViewport_UpdateProjection(viewport, (f32)width / 512.0f, (f32)height / 448.0f, 1.0f);
}

/* 0x001DBC00 */
void EnbShadowDebug_BuildMenu(void *unused_ctx, EnbTweakerFolder *folder) {
    EnbTweakerFolder *sub_folder;

    (void)unused_ctx;
    enb_shadow_add_combo(folder, kEnbRoData_Table_2160, gEnbBss_Buffer_362);
    enb_shadow_add_float(folder, kEnbRoData_Table_2161, enb_shadow_ro_f32(kEnbRoData_Table_531), -100.0f, 100.0f, 0.1f);
    enb_shadow_add_float(folder, kEnbRoData_Table_2162, enb_shadow_ro_f32(kEnbRoData_Table_532), -100.0f, 100.0f, 0.1f);
    enb_shadow_add_combo(folder, kEnbRoData_Table_2163, gEnbBss_Buffer_359);
    enb_shadow_add_combo(folder, kEnbRoData_Table_2164, gEnbBss_Buffer_358);
    enb_shadow_add_combo(folder, kEnbRoData_Table_2165, gEnbBss_Buffer_360);
    enb_shadow_add_combo(folder, kEnbRoData_Table_2166, enb_shadow_ro_s32(kEnbRoData_Table_530));

    sub_folder = EnbTweakerFolder_Create(folder, enb_shadow_ro_str(kEnbRoData_Table_2167));
    enb_shadow_add_float(sub_folder, kEnbRoData_Table_2168, enb_shadow_ro_f32(kEnbRoData_Table_533), -100.0f, 100.0f, 0.1f);
    enb_shadow_add_float(sub_folder, kEnbRoData_Table_2169, enb_shadow_ro_f32(kEnbRoData_Table_534), -100.0f, 100.0f, 0.1f);
    enb_shadow_add_float(sub_folder, kEnbRoData_Table_2170, enb_shadow_ro_f32(kEnbRoData_Table_535), 0.0f, 180.0f, 1.0f);
    enb_shadow_add_float(sub_folder, kEnbRoData_Table_2171, enb_shadow_ro_f32(kEnbRoData_Table_536), 0.0f, 100.0f, 0.1f);
    enb_shadow_add_float(sub_folder, kEnbRoData_Table_2172, gEnbBss_Buffer_361, 0.0f, 100.0f, 0.1f);
    enb_shadow_add_int(sub_folder, kEnbRoData_Table_2173, enb_shadow_ro_s32(kEnbRoData_Table_525), 0, 0x400, 1);
    enb_shadow_add_int(sub_folder, kEnbRoData_Table_2174, enb_shadow_ro_s32(kEnbRoData_Table_526), 0, 0x400, 1);
    enb_shadow_add_int(sub_folder, kEnbRoData_Table_2175, enb_shadow_ro_s32(kEnbRoData_Table_537), 0, 0xFF, 1);
    enb_shadow_add_float(sub_folder, kEnbRoData_Table_2176, enb_shadow_ro_f32(kEnbRoData_Table_538), 0.0f, 10.0f, 0.1f);
}
