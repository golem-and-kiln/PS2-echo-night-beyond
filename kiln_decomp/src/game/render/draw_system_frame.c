/* DrawSystem debug menu attachment, GS display environment, command streams, and end-of-frame sync. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "render/draw_system_frame.h"

static void enb_draw_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbDraw_ArenaCleanupGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_draw_attach_combo_item(EnbTweakerFolder *folder, const char *alloc_tag, const char *fmt,
                                       const void *vtable_ptr, u8 *target_byte,
                                       const EnbTweakerOption *options, s32 wrap_flag) {
    EnbDebugComboBox *combo;

    enb_draw_ensure_arena();
    combo = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, alloc_tag);
    if (combo != NULL) {
        s32 idx = 0;

        EnbTweakerIntItem_Init(combo, fmt, &combo->selected_index, 0, 1, 1, wrap_flag);
        combo->vtable = vtable_ptr;
        combo->target_byte = target_byte;
        combo->options = options;

        if (combo->max_option_index < 0) {
            idx = -1;
        } else {
            u8 cur_val = *combo->target_byte;
            while ((u8)combo->options[idx].value != cur_val) {
                idx++;
                if (idx > combo->max_option_index) {
                    idx = -1;
                    break;
                }
            }
        }
        combo->selected_index = idx;
    }
    folder->vtable->add_item(folder, combo, 1);
}

static void enb_draw_attach_float_item(EnbTweakerFolder *folder, const char *fmt, f32 *target_val) {
    void *item;

    enb_draw_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, fmt, target_val, 0, -9.9f, 9.9f, 0.1f);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_draw_init_gs_dbuff(EnbGsDBuffReg *dbuff) {
    s32 buf_qwc;
    s32 zbp_page;
    s32 fbp_page2;

    SCE__sceGsResetGraph(0, 1, 2, 0);
    sceGsSetDefDBuff(dbuff, 0, 0x200, 0x1C0, 3, 0x3A, 1);
    buf_qwc = (s32)EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U);
    zbp_page = (buf_qwc + 0x1FFF) / 0x2000;
    fbp_page2 = ((buf_qwc * 2) + 0x1FFF) / 0x2000;

    dbuff->draw0.frame_reg = (dbuff->draw0.frame_reg & ~0x1FFULL) | (u64)((u32)zbp_page & 0x1FFU);
    dbuff->draw1.frame_reg = dbuff->draw1.frame_reg & ~0x1FFULL;
    dbuff->draw0.zbuf_reg = (dbuff->draw0.zbuf_reg & ~0x1FFULL) | (u64)((u32)fbp_page2 & 0x1FFU);
    dbuff->draw1.zbuf_reg = (dbuff->draw1.zbuf_reg & ~0x1FFULL) | (u64)((u32)fbp_page2 & 0x1FFU);
    dbuff->disp[0].dispfb = dbuff->disp[0].dispfb & ~0x1FFULL;
    dbuff->disp[1].dispfb = (dbuff->disp[1].dispfb & ~0x1FFULL) | (u64)((u32)zbp_page & 0x1FFU);

    dbuff->draw0.clear_rgba[0] = 0U;
    dbuff->draw0.clear_rgba[1] = 0U;
    dbuff->draw0.clear_rgba[2] = 0U;
    dbuff->draw1.clear_rgba[0] = 0U;
    dbuff->draw1.clear_rgba[1] = 0U;
    dbuff->draw1.clear_rgba[2] = 0U;
}

static void enb_draw_emit_deflicker_stream(EnbGifStreamCursor *cursor, s32 tbp0, u64 tex1_val) {
    u64 cnt_tag = 0ULL;
    u32 ret_tag = 0U;
    u64 tmp_reg = 0ULL;
    u64 alpha_val = ((u64)0x80U << 32) | 0x44ULL;
    u64 clamp_val = ((u64)0x6FCU << 32) | 0x7FC00AULL;
    u64 test_val = 0x30000ULL;
    u64 tex0_val = ((u64)2U << 32) | 0x64020000ULL | (u64)(u32)tbp0;
    u64 texflush_val = 0ULL;
    void *pkt_cursor_raw = cursor;

    DmaPacket_WriteRetTag(&ret_tag, 7U);
    DmaPacket_WriteCntTag(&cnt_tag, 7U);
    GifPacket_PushQuad(pkt_cursor_raw, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(cursor, 1U, 6);
    EnbGifStream_PushTexFlush(cursor, EnbGsTexFlushReg_Copy(&tmp_reg, &texflush_val));
    EnbGifStream_PushTex1_1(cursor, EnbGsTex1Reg_Copy(&tmp_reg, &tex1_val));
    EnbGifStream_PushTex0_1(cursor, EnbGsTex0Reg_Copy(&tmp_reg, &tex0_val));
    EnbGifStream_PushTest1(cursor, EnbGsTestReg_Copy(&tmp_reg, &test_val));
    EnbGifStream_PushClamp1(cursor, EnbGsClampReg_Copy(&tmp_reg, &clamp_val));
    EnbGifStream_PushAlpha1(cursor, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_val));
}

static void enb_draw_enqueue_endframe_node(EnbDrawCoreView *core_view, u8 bucket_id, void *payload, u32 priority) {
    s32 idx = core_view->zorder_node_count;

    if (idx < core_view->zorder_capacity) {
        EnbDrawOrderNode *node = &core_view->zorder_nodes[idx];
        u32 bucket_idx = (u32)bucket_id;

        core_view->zorder_node_count = idx + 1;
        node->payload = payload;
        node->next = core_view->zorder_bucket_heads[bucket_idx];
        core_view->zorder_bucket_heads[bucket_idx] = node;
        node->priority = priority;
        core_view->zorder_bucket_counts[bucket_idx] += 1;
    } else if (gEnbDraw_WarnZOrderOverflow != 0U) {
        s32 choice = EnbDebug_AssertPrompt(kEnbStr_EN3_Draw_cpp, 0xDE, kEnbDraw_ZOrderOverflowMsg);
        gEnbDraw_WarnZOrderOverflow = ((choice & 0xFF) == 1) ? 1U : 0U;
    }
}

static void enb_draw_dispatch_chain_ptmf(EnbDrawCoreView *core_view, const EnbPtmf *ptmf_src) {
    EnbPtmf ptmf = *ptmf_src;
    s32 i;

    core_view->chain_locked = 1U;
    for (i = 0; i < core_view->chain_count; i++) {
        CRT____ptmf_scall(core_view->chain_items[i], &ptmf);
    }
    core_view->chain_locked = 0U;
}

static void enb_draw_kick_dma_tadr(u32 tadr_val) {
    while ((EE_D1_CHCR & 0x100U) != 0U) {
    }
    EE_D1_QWC = 0U;
    EE_D1_MADR = 0U;
    EE_D1_TADR = tadr_val;
    EE_D1_CHCR = 0x145U;
}

/* 0x0013E570 */
void EnbDrawViewport_ApplyScratchTexPass(void *unused_obj, EnbDrawViewport *viewport) {
    EnbScreenTexDesc popped_desc;
    EnbVec4f fog_vec;
    const void *origin_raw;

    (void)unused_obj;
    EnbScreenTexDesc_PopCopy(&popped_desc, &viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);
    origin_raw = EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top));
    EnbVec4_CopyFromVec3(&fog_vec, origin_raw);
    EnbDrawViewport_UpdateProjVec(viewport, &fog_vec);
}

/* 0x0013E5E0 */
void EnbDrawViewport_UpdateProjVec(EnbDrawViewport *viewport, const EnbVec4f *fog_vec) {
    EnbDrawViewport_UpdateProjection(viewport, fog_vec->x, fog_vec->y, fog_vec->z);
}

/* 0x0013E620 */
EnbVec4f *EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDesc *tex_desc) {
    return &tex_desc->origin_pos;
}

/* 0x0013E630 */
EnbScreenTexDesc *EnbScreenTexDescPtr_Deref(EnbScreenTexDesc **top_ptr) {
    return *top_ptr;
}

/* 0x0013E640 */
void EnbScreenTexDesc_PopCopy(EnbScreenTexDesc *dst, EnbScreenTexDesc **top_ptr) {
    EnbScreenTexDesc *src = *top_ptr;

    *top_ptr = src + 1;
    dst->tex0 = src->tex0;
    dst->clut_or_misc = src->clut_or_misc;
    dst->width = src->width;
    dst->height = src->height;
    dst->viewport_rect = src->viewport_rect;
    dst->clear_rgba = src->clear_rgba;
    dst->origin_pos.x = src->origin_pos.x;
    dst->origin_pos.y = src->origin_pos.y;
    dst->origin_pos.z = src->origin_pos.z;
    dst->origin_pos.w = 1.0f;
}

/* 0x0013EB30 */
void *EnbScreenTintPass_Destroy(void *self_raw, s16 delete_flag) {
    EnbScreenTintPass *pass = self_raw;

    if (pass != NULL) {
        pass->vtable = kEnbScreenTintPass_Vtable;
        pass->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(pass);
        }
    }
    return pass;
}

/* 0x0013EB90 */
s32 EnbDrawSystem_AttachDebugPanel(EnbDrawSystem *draw_sys, EnbDebugPanel *panel) {
    void *raw_sys = draw_sys;
    EnbDrawCoreView *core_view = raw_sys;
    EnbTweakerFolder *folder = EnbTweakerFolder_Create(panel, kEnbDraw_SwitchFolderLabel);

    enb_draw_attach_combo_item(folder, kEnbStr_ComboBox_2, kEnbDraw_SwitchModeFmt,
                               kEnbDrawComboBox_Vtable, &core_view->copy_mode_flag,
                               kEnbDraw_SwitchModeOptions, 0);
    enb_draw_attach_combo_item(folder, kEnbStr_ComboBox, kEnbDraw_ForceDeflickerFmt,
                               &kEnbDebugComboBox_Vtable, &core_view->force_deflicker,
                               kEnbDebug_OnOffOptions, 1);
    enb_draw_attach_combo_item(folder, kEnbStr_ComboBox, kEnbDraw_DeflickerDebugFmt,
                               &kEnbDebugComboBox_Vtable, &gEnbDraw_DeflickerDebug,
                               kEnbDebug_OnOffOptions, 1);
    enb_draw_attach_float_item(folder, kEnbDraw_DeflickerUpFmt, &gEnbDraw_DeflickerOffsetUp);
    enb_draw_attach_float_item(folder, kEnbDraw_DeflickerDownFmt, &gEnbDraw_DeflickerOffsetDown);
    return 0;
}

/* 0x0013F0A0 */
f32 EnbDrawCore_SetClearColorOrFog(void *draw_core, const u32 *rgba_ptr) {
    EnbDrawCoreView *core_view = draw_core;
    const void *src_raw = rgba_ptr;
    const f32 *src_f32 = src_raw;
    f32 val = *src_f32;

    core_view->tint_pass.tint_param = val;
    return val;
}

/* 0x0013F0B0 */
void EnbDrawCore_ResetCommandStream(EnbDrawCore *draw_core, EnbDrawPacketBuffer *pkt_buf, s32 stream_idx) {
    void *raw_core = draw_core;
    EnbDrawCoreView *core_view = raw_core;
    void *pkt_raw = pkt_buf;
    void *dbuff_raw = &core_view->dbuff;
    s32 buf_qwc = (s32)EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U);
    u32 clear_rgba = ((u32)0x80U << 24) | 0x400000U;
    EnbDrawViewport viewport;
    EnbScreenTexDesc tex_desc;
    EnbRect4i dst_rect;
    EnbPoint2i uv_start;
    EnbPoint2i uv_end;
    u8 rgba_bytes[4];
    s32 zbp_page;
    u64 clut_or_misc;
    s32 tex_tbp0;

    EnbDrawViewport_Init(&viewport, pkt_raw, dbuff_raw, -1, 0, &clear_rgba);
    EnbRect4i_Construct(&tex_desc.viewport_rect);
    EnbScreenColor_Construct(&tex_desc.clear_rgba);
    EnbVec4_InitWOne(&tex_desc.origin_pos);

    zbp_page = ((buf_qwc * 2) + 0x1FFF) / 0x2000;
    clut_or_misc = (u64)(u32)zbp_page | ((u64)1U << 32) | 0x3A000000ULL;
    EnbScreenTexDesc_Init(&tex_desc, 0U, 0, 0x200, 0x1C0, clut_or_misc);

    viewport.tex_stack_top -= 1;
    *viewport.tex_stack_top = tex_desc;
    viewport.tex_stack_top->origin_pos.w = 1.0f;
    EnbDrawViewport_PushRenderTarget(&tex_desc, &viewport, 0);

    dst_rect.x0 = 0;
    dst_rect.y0 = 0;
    dst_rect.x1 = 0x2000;
    dst_rect.y1 = 0x1C00;
    tex_tbp0 = (buf_qwc + 0xFF) / 0x100;

    if (stream_idx >= 0) {
        enb_draw_emit_deflicker_stream(viewport.gif_cursor, tex_tbp0, 0x60ULL);

        rgba_bytes[0] = 0x80U;
        rgba_bytes[1] = 0x80U;
        rgba_bytes[2] = 0x80U;
        rgba_bytes[3] = 0x80U;
        uv_start.x = 0x2010;
        uv_start.y = (s32)(16.0f * (449.0f + gEnbDraw_DeflickerOffsetUp));
        uv_end.x = 0;
        uv_end.y = (s32)(16.0f * gEnbDraw_DeflickerOffsetUp);
        EnbScreenQuad_DrawTexturedGrid(&viewport, &dst_rect, &uv_start, &uv_end,
                                       rgba_bytes, 0, 0U, 0x40, 0x1C0);

        rgba_bytes[3] = 0x40U;
        uv_start.x = 0x2010;
        uv_start.y = (s32)(16.0f * (449.0f + gEnbDraw_DeflickerOffsetDown));
        uv_end.x = 0;
        uv_end.y = (s32)(16.0f * gEnbDraw_DeflickerOffsetDown);
        EnbScreenQuad_DrawTexturedGrid(&viewport, &dst_rect, &uv_start, &uv_end,
                                       rgba_bytes, 0, 1U, 0x40, 0x1C0);
    } else {
        enb_draw_emit_deflicker_stream(viewport.gif_cursor, tex_tbp0, 0ULL);

        rgba_bytes[0] = 0x80U;
        rgba_bytes[1] = 0x80U;
        rgba_bytes[2] = 0x80U;
        rgba_bytes[3] = 0x80U;
        uv_start.x = 0x2010;
        uv_start.y = 0x1C10;
        uv_end.x = 0;
        uv_end.y = 0;
        EnbScreenQuad_DrawTexturedGrid(&viewport, &dst_rect, &uv_start, &uv_end,
                                       rgba_bytes, 0, 0U, 0x40, 0x1C0);
    }

    {
        EnbGifStreamCursor *cursor = viewport.gif_cursor;
        cursor->write_ptr[0] = 0x70000000ULL;
        cursor->write_ptr[1] = 0ULL;
        cursor->write_ptr += 2;
    }
}

/* 0x0013F8A0 */
void *EnbScreenColor_Construct(void *color_raw) {
    return color_raw;
}

/* 0x0013F8B0 */
EnbRect4i *EnbRect4i_Construct(EnbRect4i *rect) {
    return rect;
}

/* 0x0013F8C0 */
s32 EnbDrawCore_SetupDispEnv(EnbDrawCore *draw_core, s32 mode) {
    void *raw_core = draw_core;
    EnbDrawCoreView *core_view = raw_core;

    enb_draw_init_gs_dbuff(&core_view->dbuff);
    SCE__sceGsSetDefDispEnv(&core_view->dbuff.disp[0], 0, 0x200, 0x1C0, 0, 0);
    SCE__sceGsSetDefDispEnv(&core_view->dbuff.disp[1], 0, 0x200, 0x1C0, 0, 0);
    FlushCache(0);

    if ((mode & 0xFF) == 0) {
        sceGsSyncV(0);
        sceGsSwapDBuff(&core_view->dbuff, 1);
        sceGsSyncV(0);
        sceGsSwapDBuff(&core_view->dbuff, 0);
    }
    return 0;
}

/* 0x0013FA70 */
void EnbDrawCore_SetupPalDispEnv(EnbDrawCore *draw_core) {
    void *raw_core = draw_core;
    EnbDrawCoreView *core_view = raw_core;

    enb_draw_init_gs_dbuff(&core_view->dbuff);
}

/* 0x0013FBA0 */
f32 EnbDrawSystem_EndFrame(EnbDrawSystem *draw_sys) {
    void *raw_sys = draw_sys;
    EnbDrawCoreView *core_view = raw_sys;
    void *raw_core = core_view;
    void *pkt_raw = &core_view->main_packet_bufs[core_view->active_buf_idx];
    void *dbuff_raw = &core_view->dbuff;
    u32 clear_rgba_bits;
    s32 pass_mode;
    s32 copy_flag;
    EnbDrawViewport viewport;
    f32 cand_alpha;
    const f32 *clamped_alpha;
    u32 prof_scope = 0U;
    s32 sync_field;
    u32 now_ticks;

    {
        const void *tint_raw = &core_view->tint_pass.tint_param;
        const u32 *tint_bits = tint_raw;
        clear_rgba_bits = *tint_bits;
    }

    pass_mode = (core_view->copy_mode_flag != 0U) ? 0 : (s32)core_view->active_buf_idx;
    copy_flag = (core_view->copy_mode_flag == 1U) ? 1 : 0;

    EnbDrawViewport_Init(&viewport, pkt_raw, dbuff_raw, pass_mode, copy_flag, &clear_rgba_bits);
    EnbDrawViewport_SetScissorRect(&viewport, &kEnbScreen_EmptyRect);

    cand_alpha = core_view->fade_alpha + gEnbDraw_FadeDeltaTime;
    clamped_alpha = EnbMath_ClampF32Ptr(&kEnbDraw_ClampMinZeroF32, &cand_alpha, &core_view->max_fade_alpha);
    core_view->fade_alpha = *clamped_alpha;

    enb_draw_enqueue_endframe_node(core_view, 0U, &core_view->quad_vtable, 4U);
    enb_draw_enqueue_endframe_node(core_view, 0U, &core_view->alpha_pass, 4U);
    enb_draw_enqueue_endframe_node(core_view, 1U, &core_view->tint_pass, 2U);

    core_view->zorder_vtable->flush(&core_view->zorder_vtable, &viewport);

    EnbProfileScope_Enter(&prof_scope, 7U);
    EnbPrintSystem_DrawOverlay(gEnbPrint_SystemPtr, &viewport);
    EnbProfileScope_Exit(&prof_scope, -1);

    EnbGsTexCache_EndFrame(gEnbGs_TexCachePtr);

    {
        EnbGifStreamCursor *cursor = viewport.gif_cursor;
        cursor->write_ptr[0] = 0x70000000ULL;
        cursor->write_ptr[1] = 0ULL;
        cursor->write_ptr += 2;
    }

    enb_draw_dispatch_chain_ptmf(core_view, &kEnbDraw_EndFrameSlot08Ptmf);
    SCE__sceGsSyncPath(0, 0);

    if (core_view->capture_img != NULL) {
        EnbScreenImage_Capture(core_view->capture_img, &viewport);
    }

    GS_PRIV_CSR &= ~2ULL;
    enb_draw_dispatch_chain_ptmf(core_view, &kEnbDraw_EndFrameSlot0CPtmf);

    do {
        sync_field = (s32)sceGsSyncV(0);
        now_ticks = EE_T0_COUNT + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
    } while ((s32)(now_ticks - core_view->start_timer_ticks) < 0x493E0);

    gEnbDraw_LastSyncVField = sync_field;
    enb_draw_dispatch_chain_ptmf(core_view, &kEnbDraw_EndFrameSlot10Ptmf);

    if (core_view->copy_mode_flag == 0U) {
        if (core_view->prev_copy_mode_flag == 1U) {
            EnbDrawCore_SetupPalDispEnv(raw_core);
        }
        FlushCache(0);
        sceGsSwapDBuff(&core_view->dbuff, core_view->active_field_idx);
    } else {
        if ((core_view->force_deflicker | viewport.is_initialized) != 0U) {
            uptr buf_addr = (uptr)core_view->dma_packet_bufs[core_view->active_buf_idx].base_ptr;
            enb_draw_kick_dma_tadr((u32)buf_addr);
        } else {
            uptr buf_addr = (uptr)core_view->dma_packet_bufs[2].base_ptr;
            enb_draw_kick_dma_tadr((u32)buf_addr);
        }
        SCE__sceGsSyncPath(0, 0);
        if (core_view->prev_copy_mode_flag == 0U) {
            EnbDrawCore_SetupDispEnv(raw_core, 0);
        }
        sceGsSwapDBuff(&core_view->dbuff, 0);
    }

    core_view->prev_copy_mode_flag = core_view->copy_mode_flag;
    core_view->active_field_idx += 1U;
    core_view->start_timer_ticks = EE_T0_COUNT + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
    FlushCache(0);

    enb_draw_kick_dma_tadr(viewport.gif_cursor->base_address);
    GS_PRIV_CSR |= 2ULL;

    core_view->active_buf_idx ^= 1U;
    core_view->main_packet_bufs[core_view->active_buf_idx].write_ptr =
        core_view->main_packet_bufs[core_view->active_buf_idx].base_ptr;
    return 0.0f;
}
