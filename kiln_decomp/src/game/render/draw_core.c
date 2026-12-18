/* Core PS2 renderer initialization, Z-order buckets, packet buffers, and viewport setup. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "render/draw_core.h"
#include "render/screen_quad.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void EnbDrawCore_EnsureArenaInit(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbDraw_ArenaCleanupGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static s32 EnbDrawCore_InitPacketBufferStorage(EnbDrawPacketBuffer *pkt_buf, s32 byte_size) {
    void *alloc_ptr = EnbOwnedMemBuf_ReallocFormatted(&pkt_buf->mem_buf, byte_size, kEnbDraw_TagPacketBuf);
    if (alloc_ptr == NULL) {
        pkt_buf->base_ptr = NULL;
        pkt_buf->write_ptr = NULL;
        pkt_buf->end_ptr = NULL;
        return 0;
    }

    {
        u8 *base_bytes = pkt_buf->mem_buf.data;
        u32 aligned_size = (pkt_buf->mem_buf.size >> 4) << 4;
        void *base_raw = base_bytes;
        void *end_raw = base_bytes + aligned_size;

        pkt_buf->base_ptr = base_raw;
        pkt_buf->write_ptr = base_raw;
        pkt_buf->end_ptr = end_raw;
    }
    return 1;
}

static void EnbDrawCore_ClearSlot12(EnbDrawMemSlot12 *slot, s32 is_array_slot) {
    if (slot == NULL) {
        return;
    }
    if (slot->owned != 0U) {
        if (is_array_slot != 0) {
            CRT____destroy_new_array(slot->data, EnbDrawChainNode_Destroy);
        } else {
            EnbMemoryArena_Delete(slot->data);
        }
        slot->owned = 0U;
    }
    slot->data = NULL;
    slot->capacity = 0U;
}

void EnbDrawCore_EnqueueOrderNode(void *draw_core_raw, u8 bucket_id, void *payload) {
    EnbDrawCore *draw_core = draw_core_raw;
    s32 node_index = draw_core->zorder.node_count;

    if (node_index < draw_core->zorder.node_capacity) {
        EnbDrawOrderNode *node = &draw_core->zorder.nodes[node_index];
        u32 bucket_idx = (u32)bucket_id;

        draw_core->zorder.node_count = node_index + 1;
        node->payload = payload;
        node->next = draw_core->zorder.bucket_heads[bucket_idx];
        draw_core->zorder.bucket_heads[bucket_idx] = node;
        node->priority = bucket_idx;
        draw_core->zorder.bucket_counts[bucket_idx] += 1;
    } else if (gEnbDraw_WarnZOrderOverflow != 0U) {
        s32 choice = EnbDebug_AssertPrompt(kEnbStr_EN3_Draw_cpp, 0xDE, kEnbDraw_ZOrderOverflowMsg);
        gEnbDraw_WarnZOrderOverflow = ((choice & 0xFF) == 1) ? 1U : 0U;
    }
}

void EnbDrawCore_ResetFrame(void *draw_core_raw) {
    EnbDrawCore *draw_core = draw_core_raw;
    s32 i;

    gEnbVmd_ClippedShadowCount = 0;
    gEnbVmd_SplitPrimEmitCount = 0;
    draw_core->frame_sync_state = 0U;

    for (i = 0; i < draw_core->zorder.node_capacity; i++) {
        draw_core->zorder.nodes[i].payload = NULL;
        draw_core->zorder.nodes[i].next = NULL;
        draw_core->zorder.nodes[i].reserved_0c = 0U;
    }

    CRT__memset(draw_core->zorder.bucket_heads, 0, draw_core->zorder.bucket_head_capacity << 2);
    CRT__memset(draw_core->zorder.bucket_extra, 0, draw_core->zorder.bucket_extra_capacity << 2);
    CRT__memset(draw_core->zorder.bucket_counts, 0, draw_core->zorder.bucket_count_capacity << 2);
    draw_core->zorder.node_count = 0;

    EnbDrawCore_UpdateTimers(gEnbPrint_SystemPtr);
    EnbParticleMgr_SwapBuffers(draw_core->particle_mgr);
    EnbGsTexCache_ResetFrame(gEnbGs_TexCachePtr);

    if (gEnbDraw_VideoFieldMode == 1U) {
        draw_core->aspect_ratio = EnbBits_U32ToF32(0x3F197AE7U);
    } else {
        draw_core->aspect_ratio = EnbBits_U32ToF32(0x3F4CCCCDU);
    }
    draw_core->tint_active_flag = 0U;
}

s32 EnbDrawCore_SyncAndShutdown(void *draw_core_raw) {
    EnbDrawCore *draw_core = draw_core_raw;
    const EnbMiObjVtable *const *particle_obj;

    SCE__sceGsSyncPath(0, 0);
    EnbGs_InitDisplayDefaults();
    SCE__sceGsSyncPath(0, 0);
    sceGsSyncV(0);
    sceGsSyncV(0);

    particle_obj = draw_core->particle_mgr;
    if (particle_obj != NULL) {
        (*particle_obj)->destroy(draw_core->particle_mgr, 1);
    }
    return 1;
}

void *EnbDrawCore_Destroy(EnbDrawCore *draw_core, s16 delete_flag) {
    if (draw_core != NULL) {
        const void *mem_buf_vt = kEnbSceneLinkCursor_Vtable;

        draw_core->vtable = kEnbDrawCore_Vtable;
        EnbDrawCoreBase_Destroy(draw_core);

        draw_core->dtor_buf_340.vtable = mem_buf_vt;
        EnbOwnedMemBuf_Clear(&draw_core->dtor_buf_340);

        draw_core->main_packet_bufs[1].mem_buf.vtable = mem_buf_vt;
        EnbOwnedMemBuf_Clear(&draw_core->main_packet_bufs[1].mem_buf);

        CRT____destroy_arr(&draw_core->chain_head, EnbPrintLineItem_Destroy, 0x20, 2);
        draw_core->vtable = &kEnbMiBase_Vtable;

        if (delete_flag > 0) {
            EnbDrawCore_EnsureArenaInit();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, draw_core);
        }
    }
    return draw_core;
}

s32 EnbDrawCore_Init(void *draw_core_raw) {
    EnbDrawCore *draw_core = draw_core_raw;
    u32 scope_main = 0U;
    u32 scope_particles = 0U;
    u32 scope_vmd = 0U;
    void *raw_ptr;
    s32 i;

    EnbMemTracker_TagPtr(&scope_main, kEnbDraw_TagSystem);

    if (draw_core->pal_video_flag == 0U) {
        EnbDrawCore_SetupPalDispEnv(draw_core);
    } else {
        EnbDrawCore_SetupDispEnv(draw_core, 0);
    }

    EnbDrawZOrderTable_InitBuckets(&draw_core->zorder, 6, 1, 0.0f, 1.0f);

    for (i = 0; i < 2; i++) {
        EnbDrawCore_InitPacketBufferStorage(&draw_core->main_packet_bufs[i], 0x14B000);
    }

    EnbDrawCore_InitPacketBufferStorage(&draw_core->dma_packet_bufs[0], 0xC00);
    EnbDrawCore_ResetCommandStream(draw_core, &draw_core->dma_packet_bufs[0], 0);

    EnbDrawCore_InitPacketBufferStorage(&draw_core->dma_packet_bufs[1], 0xC00);
    EnbDrawCore_ResetCommandStream(draw_core, &draw_core->dma_packet_bufs[1], 1);

    EnbDrawCore_InitPacketBufferStorage(&draw_core->dma_packet_bufs[2], 0xC00);
    EnbDrawCore_ResetCommandStream(draw_core, &draw_core->dma_packet_bufs[2], -1);

    EnbMemTracker_TagPtr(&scope_particles, kEnbDraw_TagParticle);
    EnbDrawCore_EnsureArenaInit();
    raw_ptr = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x438, kEnbDraw_TagParticleMgr);
    if (raw_ptr != NULL) {
        raw_ptr = EnbParticleMgr_Construct(raw_ptr);
    }
    draw_core->particle_mgr = raw_ptr;
    EnbParticleMgr_Init(draw_core->particle_mgr);
    EnbMemTracker_DetachScope(&scope_particles, -1);

    EnbDrawCore_EnsureArenaInit();
    raw_ptr = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x501C, kEnbDraw_TagTexCache);
    if (raw_ptr != NULL) {
        EnbGsTexCache_Construct(raw_ptr);
    }
    EnbGsTexCache_Init(gEnbGs_TexCachePtr);

    draw_core->aspect_ratio = EnbBits_U32ToF32(0x3F4CCCCDU);
    draw_core->max_order_buckets = 0x1E;
    draw_core->quad_pass.tint_word_0c = (0x80U << 24) | 0x010101U;
    draw_core->quad_pass.tint_word_10 = (0x80U << 24) | 0x010101U;
    draw_core->quad_pass.blend_alpha = 0;
    draw_core->quad_pass.tint_word_08 = 0U;

    EnbMemTracker_TagPtr(&scope_vmd, kEnbDraw_TagVmdMgr);
    EnbDrawCore_EnsureArenaInit();
    raw_ptr = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x40A0, kEnbDraw_TagVmdMgr);
    if (raw_ptr != NULL) {
        raw_ptr = EnbVmdMgr_Construct(raw_ptr);
    }
    draw_core->vmd_mgr = raw_ptr;
    EnbVmdMgr_Init(draw_core->vmd_mgr);

    EnbMemTracker_DetachScope(&scope_vmd, -1);
    EnbMemTracker_DetachScope(&scope_main, -1);
    draw_core->frame_sync_state = 0U;
    return 1;
}

void *EnbDrawCore_Construct(void *draw_core_raw) {
    EnbDrawCore *draw_core = draw_core_raw;
    void *self_raw = draw_core;
    u32 timer_count;

    draw_core->vtable = &kEnbMiBase_Vtable;
    gEnbScene_MapEnvSystemPtr = self_raw;

    draw_core->chain_head.link_vtable_a = kEnbDrawCore_LinkVtableA;
    draw_core->chain_head.link_vtable_b = kEnbDrawCore_LinkVtableB;
    draw_core->chain_head.tail_cursor = &draw_core->chain_head.reserved_18;
    draw_core->chain_head.node_count = 0U;
    draw_core->chain_head.max_nodes = 4U;

    draw_core->chain_head.link_vtable_b = kEnbDrawCore_SubVtableB;
    draw_core->chain_head.is_linked = 0U;
    draw_core->vtable = kEnbDrawCore_BaseVtableA;
    draw_core->chain_head.link_vtable_a = kEnbDrawCore_BaseVtableB;

    EnbDrawZOrderTable_Construct(&draw_core->zorder);

    CRT____construct_array(draw_core->main_packet_bufs, EnbPrintLineItem_Construct,
                           EnbPrintLineItem_Destroy, 0x20, 2);
    draw_core->quad_pass.vtable = kEnbScreenQuadPass_Vtable;
    draw_core->quad_pass.blend_alpha = 0;
    draw_core->quad_pass.tint_word_08 = 0U;
    draw_core->quad_pass.tint_word_0c = 0U;
    draw_core->quad_pass.tint_word_10 = 0U;

    timer_count = EE_T0_COUNT;
    draw_core->start_timer_ticks = timer_count + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
    draw_core->alpha_pass.vtable = kEnbScreenAlphaPass_Vtable;
    draw_core->alpha_pass.alpha_value = 0x80;
    draw_core->tint_pass.vtable = kEnbScreenTintPass_Vtable;

    CRT____construct_array(draw_core->dma_packet_bufs, EnbPrintLineItem_Construct,
                           EnbPrintLineItem_Destroy, 0x20, 3);

    draw_core->flags_358 = 0U;
    draw_core->state_340 = 0U;
    draw_core->particle_mgr = NULL;
    draw_core->is_active = 1U;
    draw_core->pal_video_flag = 1U;
    draw_core->tint_pass.tint_param = EnbBits_U32ToF32(1U << 31);
    draw_core->is_paused = 0U;
    return draw_core;
}

void *EnbScreenAlphaPass_Destroy(EnbScreenAlphaPass *pass, s16 delete_flag) {
    if (pass != NULL) {
        pass->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(pass);
        }
    }
    return pass;
}

void *EnbScreenQuadPass_Destroy(EnbScreenQuadPass *pass, s16 delete_flag) {
    if (pass != NULL) {
        pass->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(pass);
        }
    }
    return pass;
}

void *EnbDrawViewportBase_Destroy(void *base_obj_raw, s16 delete_flag) {
    EnbDrawViewportBase *base_obj = base_obj_raw;
    if (base_obj != NULL) {
        base_obj->vtable = kEnbRenderBufferSet_Vtable;
        EnbDrawCore_ClearSlot12(&base_obj->slots[0], 1);
        EnbDrawCore_ClearSlot12(&base_obj->slots[1], 0);
        EnbDrawCore_ClearSlot12(&base_obj->slots[2], 0);
        EnbDrawCore_ClearSlot12(&base_obj->slots[3], 0);

        EnbDrawCore_ClearSlot12(&base_obj->slots[4], 0);
        EnbDrawCore_ClearSlot12(&base_obj->slots[3], 0);
        EnbDrawCore_ClearSlot12(&base_obj->slots[2], 0);
        EnbDrawCore_ClearSlot12(&base_obj->slots[1], 0);
        EnbDrawCore_ClearSlot12(&base_obj->slots[0], 1);

        base_obj->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(base_obj);
        }
    }
    return base_obj;
}

void EnbScreenTintPass_Apply(EnbScreenTintPass *pass, EnbDrawViewport *viewport) {
    void *sys_raw = gEnbScene_MapEnvSystemPtr;
    EnbDrawCore *draw_core = sys_raw;

    (void)pass;
    if (gEnbDraw_VideoFieldMode == 2U || draw_core->tint_active_flag != 0U) {
        u32 sret_dummy = 0U;
        EnbScreenQuad_SubmitFullTint(&sret_dummy, viewport);
    }
}

void EnbScreenAlphaPass_Apply(EnbScreenAlphaPass *pass, EnbDrawViewport *viewport) {
    u32 sret_dummy = 0U;

    pass->alpha_value = (s32)(128.0f * (gEnbDraw_FadeAlphaParam - 0.5f)) + 0x80;
    EnbScreenQuad_SubmitAlphaOverlay(&sret_dummy, viewport, viewport->tex_stack_top, pass->alpha_value);
}

void EnbDrawViewport_SetScissorRect(EnbDrawViewport *viewport, const EnbRect4i *rect) {
    EnbScreenTexDesc *tex_desc = viewport->tex_stack_top;
    EnbGifStreamCursor *cursor;
    s32 x0 = rect->x0;
    s32 y0 = rect->y0;
    s32 x1 = rect->x1;
    s32 y1 = rect->y1;
    s32 half_w = (x1 - x0) / 2;
    s32 half_h = (y1 - y0) / 2;
    s32 offset_x = (0x800 - half_w) - x0;
    s32 offset_y = (0x800 - half_h) - y0;
    u64 xyoffset_val;
    u64 scissor_val;

    tex_desc->viewport_rect.x0 = x0;
    tex_desc->viewport_rect.y0 = y0;
    tex_desc->viewport_rect.x1 = x1;
    tex_desc->viewport_rect.y1 = y1;

    cursor = viewport->gif_cursor;
    cursor->write_ptr[0] = 0x10000003ULL;
    cursor->write_ptr[1] = 0x50000003ULL << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = ((u64)0x10000003ULL << 32) | 0x8002ULL;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;

    viewport->gs_offset_x = offset_x;
    viewport->gs_offset_y = offset_y;

    xyoffset_val = ((u64)(u32)(offset_x << 4)) | (((u64)(u32)(offset_y << 4)) << 32);
    scissor_val = ((u64)(u32)x0) | (((u64)(u32)(x1 - 1)) << 16) |
                  (((u64)(u32)y0) << 32) | (((u64)(u32)(y1 - 1)) << 48);

    cursor->write_ptr[0] = xyoffset_val;
    cursor->write_ptr[1] = 0x18ULL;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = scissor_val;
    cursor->write_ptr[1] = ENB_GS_REG_SCISSOR_1;
    cursor->write_ptr += 2;

    if (gEnbPrint_SystemPtr != NULL) {
        EnbDebugViewport_SetScissorFloat((f32)x0, (f32)y0, (f32)(x1 - x0), (f32)(y1 - y0));
    }
}

EnbDrawViewport *EnbDrawViewport_Init(EnbDrawViewport *viewport, EnbGifStreamCursor *gif_cursor,
                                      EnbDrawDispEnvPair *disp_env, s32 active_field,
                                      s32 pass_mode, const u32 *clear_rgba_ptr) {
    s32 i;
    EnbScreenTexDesc target_desc;
    const EnbDrawDispEnv *env;
    u64 frame_val;
    u64 zbuf_val;
    u64 scissor_val;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 width;
    s32 height;
    u32 tbp0;
    s32 psm;

    EnbDrawCamera_Construct(&viewport->camera);
    for (i = 0; i < 3; i++) {
        viewport->light_dirs[i].w = 1.0f;
    }

    viewport->gif_cursor = gif_cursor;
    viewport->disp_env_pair = disp_env;
    viewport->active_field_idx = active_field;

    if (gEnbDraw_TargetPoolInitialized == 0) {
        EnbDrawTargetPool_Construct(gEnbDraw_TargetPoolStorage);
        Crt_InternalHelper_103(gEnbDraw_TargetPoolStorage, EnbDrawTargetPool_Cleanup,
                               &gEnbDraw_TargetPoolCleanupGuard);
        gEnbDraw_TargetPoolInitialized = 1U;
    }

    {
        void *pool_raw = gEnbDraw_TargetPoolStorage;
        viewport->render_target = pool_raw;
    }
    viewport->fog_state_ptr = gEnbDraw_FogStateStorage;
    viewport->state_flags_1f0 = 0U;

    for (i = 0; i < 4; i++) {
        viewport->tex_stack[i].origin_pos.w = 1.0f;
    }
    viewport->tex_stack_top = &viewport->tex_stack[4];
    viewport->frame_counter_480 = 0U;
    viewport->is_initialized = 1U;

    gif_cursor->write_ptr[0] = 0x10000002ULL;
    gif_cursor->write_ptr[1] = 0x50000002ULL << 32;
    gif_cursor->write_ptr += 2;

    gif_cursor->write_ptr[0] = ((u64)0x10000002ULL << 32) | 0x8001ULL;
    gif_cursor->write_ptr[1] = ENB_GIF_REG_AD;
    gif_cursor->write_ptr += 2;

    gif_cursor->write_ptr[0] = 0x50000ULL;
    gif_cursor->write_ptr[1] = ENB_GS_REG_TEST_1;
    gif_cursor->write_ptr += 2;

    if (pass_mode == -1) {
        return viewport;
    }

    env = (active_field == 0) ? &disp_env->field_even : &disp_env->field_odd;
    frame_val = env->frame_reg;
    zbuf_val = env->zbuf_reg;
    scissor_val = env->scissor_reg;

    x0 = (s32)(scissor_val & 0x7FFULL);
    x1 = (s32)((scissor_val >> 16) & 0x7FFULL) + 1;
    y0 = (s32)((scissor_val >> 32) & 0x7FFULL);
    y1 = (s32)((scissor_val >> 48) & 0x7FFULL) + 1;
    width = x1 - x0;
    height = y1 - y0;
    tbp0 = (u32)(frame_val & 0x1FFULL);
    psm = (s32)((frame_val >> 24) & 0x3FULL);

    EnbScreenTexDesc_Init(&target_desc, tbp0, psm, width, height, zbuf_val);
    target_desc.clear_rgba = *clear_rgba_ptr;
    target_desc.viewport_rect.x0 = 0;
    target_desc.viewport_rect.y0 = 0;
    target_desc.viewport_rect.x1 = width;
    target_desc.viewport_rect.y1 = height;
    target_desc.origin_pos.w = 1.0f;

    viewport->tex_stack_top -= 1;
    *viewport->tex_stack_top = target_desc;

    EnbDrawViewport_PushRenderTarget(&target_desc, viewport, pass_mode);
    return viewport;
}

s32 EnbDrawPacketBuffer_Alloc(EnbDrawPacketBuffer *pkt_buf, s32 unused_mode, s32 qwc_count) {
    (void)unused_mode;
    return EnbDrawCore_InitPacketBufferStorage(pkt_buf, qwc_count << 4);
}

void EnbScreenImage_MarkInvalid(EnbScreenImage *screen_img) {
    screen_img->is_ready = 0;
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
