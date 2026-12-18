#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#include "render/ghost_render_node.h"
#include "render/ghost_render_pass.h"
#include "game_protos.h"
#include "globals.h"

static u8 enb_ghost_node_read_ro_u8(const u32 *ro_word) {
    const void *raw = ro_word;
    const u8 *bytes = raw;
    return bytes[0];
}

static void enb_ghost_node_write_zbuf_restore(EnbGifStreamCursor *cursor, const EnbScreenTexDesc *tex_desc) {
    u32 ret_tag[4] = { 0U, 0U, 0U, 0U };
    u64 cnt_tag[2] = { 0ULL, 0ULL };
    u64 z_src = (tex_desc->clut_or_misc & 0x1FFULL)
        | (((tex_desc->clut_or_misc >> 24) & 0xFULL) << 24)
        | (1ULL << 32);
    u64 z_reg = 0ULL;
    void *pkt_cursor = cursor;

    DmaPacket_WriteRetTag(&ret_tag[0], 2U);
    DmaPacket_WriteCntTag(&cnt_tag[0], 2U);
    GifPacket_PushQuad(pkt_cursor, &ret_tag[0], &cnt_tag[0]);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGifAd_WriteZbuf1(cursor, EnbGsZbufReg_Copy(&z_reg, &z_src));
}

static void enb_ghost_node_emit_gs_clear_tail(EnbDrawViewportView *viewport) {
    const EnbDrawDispEnv *disp = (viewport->active_field_idx != 0)
        ? &viewport->disp_env_pair->field_odd
        : &viewport->disp_env_pair->field_even;
    u64 frame_fbp = disp->frame_reg & 0x1FFULL;
    u64 zbuf_val = viewport->tex_stack_top->clut_or_misc | (1ULL << 32);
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

void EnbGhostRenderNode_DrawOverlay(void *node_raw, void *viewport_raw) {
    EnbGhostRenderNode *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    void *sub10 = &node->sub_vtable;

    if (enb_ghost_node_read_ro_u8(kEnbRoData_Table_421) == 1U) {
        EnbRect4i rect;
        rect.x0 = 0;
        rect.y0 = 0;
        rect.x1 = 320;
        rect.y1 = 224;
        if (enb_ghost_node_read_ro_u8(kEnbRoData_Table_424) != 0U) {
            rect.x0 = gEnbGhost_OverlayOriginX;
            rect.y0 = gEnbBss_Buffer_181;
            rect.x1 = gEnbGhost_OverlayEndX;
            rect.y1 = gEnbBss_Buffer_183;
        }
        if ((rect.x1 - rect.x0) != 0 && (rect.y1 - rect.y0) != 0) {
            EnbGhostPacketSub pkt_sub;
            EnbGhostPacketSub_Construct(&pkt_sub);
            EnbGhostTintOverlay_SetupTargets(&pkt_sub, viewport, 0, &rect);
            EnbGhostPacketSub_Destroy(&pkt_sub, -1);
        }
    }

    if (enb_ghost_node_read_ro_u8(kEnbRoData_Table_422) == 1U) {
        node->sub_vtable->on_draw_overlay(sub10, viewport);
    }
}

void EnbGhostRenderNode_ResetBuckets(void *render_node) {
    EnbGhostRenderNode *node = render_node;
    EnbDrawZOrderTable_ResetBuckets(&node->sub_vtable);
    gEnbBss_Buffer_185 = node;
}

void EnbGhostRenderNode_Detach(void *render_node) {
    EnbGhostRenderNode *node = render_node;
    EnbGhostTrailNode_Cleanup(&node->sub_vtable);
}

void EnbGhostRenderNode_Attach(void *render_node) {
    EnbGhostRenderNode *node = render_node;
    EnbDrawZOrderTable_InitBuckets(&node->sub_vtable, 1, 1000, -100.0f, 100.0f);
}

void EnbGhostRenderNode_ClearVramBuffers(void *node_raw, void *viewport_raw) {
    EnbGhostRenderNode *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    u32 base_bytes;
    u32 total_bytes;
    s32 fbp_blocks;
    u32 tex_page;
    u32 tex_psm;
    u64 tex0;
    EnbGhostQuadBlitCmd cmd;
    u32 blit_out[4];

    (void)node;
    kEnbRoData_Table_419[0] = 0U;
    gEnbBss_Buffer_184 = 1U;
    kEnbRoData_Table_420[0] = 0U;
    kEnbRoData_Table_431[0] = 0U;
    gEnbGhost_OverlayOriginX = 0;
    gEnbBss_Buffer_181 = 0;
    gEnbGhost_OverlayEndX = 0;
    gEnbBss_Buffer_183 = 0;

    if (enb_ghost_node_read_ro_u8(kEnbRoData_Table_423) == 0U) {
        return;
    }

    base_bytes = EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU)
        + (EnbGs_CalcColorBufferSize(512U, 448U, 0U) << 1)
        + EnbGs_CalcColorBufferSize(256U, 224U, 0U);
    total_bytes = base_bytes + EnbGs_CalcDepthBufferSize(256U, 256U, 0x3AU);

    enb_ghost_node_write_zbuf_restore(viewport->gif_cursor, viewport->tex_stack_top);

    fbp_blocks = ((s32)total_bytes + 0x1FFF) >> 13;
    tex0 = viewport->tex_stack_top->tex0;
    tex_page = (u32)(tex0 & 0x1FFULL);
    tex_psm = (u32)((tex0 >> 16) & 0x3FULL);

    cmd.tex_w_or_page = fbp_blocks;
    cmd.tex_h_or_psm = 5;
    cmd.mode_08 = 0;
    cmd.pad_0c = 0;
    cmd.tex0_10 = (2ULL << 32) | 0x68000000ULL | (((u64)tex_psm) << 14) | ((u64)tex_page << 5);
    cmd.reg_60_18 = 0x60ULL;
    cmd.test_reg_20 = 0x31003ULL;
    cmd.alpha_reg_28 = 0ULL;
    cmd.reserved_30 = 0ULL;
    cmd.mono_flag = 0U;
    cmd.pad_39[0] = 0U;
    cmd.pad_39[1] = 0U;
    cmd.pad_39[2] = 0U;
    cmd.rgba_3c = ENB_GS_NEUTRAL_RGB;
    cmd.z_40 = 0;
    cmd.v0_pos_44.x = viewport->tex_stack_top->viewport_rect.x0;
    cmd.v0_pos_44.y = viewport->tex_stack_top->viewport_rect.y0;
    cmd.v1_pos_4c.x = viewport->tex_stack_top->viewport_rect.x1;
    cmd.v1_pos_4c.y = viewport->tex_stack_top->viewport_rect.y1;
    cmd.uv0_54.x = 0;
    cmd.uv0_54.y = 0;
    cmd.uv1_5c.x = 320;
    cmd.uv1_5c.y = 224;
    cmd.clip0_64.x = 0;
    cmd.clip0_64.y = 0;
    cmd.clip1_6c.x = 320;
    cmd.clip1_6c.y = 224;
    EnbScreenQuad_DrawStripOverlay(&blit_out[0], viewport, &cmd);

    enb_ghost_node_emit_gs_clear_tail(viewport);
}

void EnbGhostRenderPass_SubmitReset(void *pass_obj, void *model_sys, void *renderer) {
    EnbGhostModelSysView *sys = model_sys;
    EnbDrawRendererObj *rend = renderer;
    u8 cam_mode = rend->vtable->is_cam_mode(rend);
    void *flag_raw = kEnbRoData_Table_434;
    u8 *flag_byte = flag_raw;

    *flag_byte = (u8)((cam_mode == 0U) ? 1U : 0U);
    if (gEnbGp_State_308 == 1U) {
        EnbDrawZOrderTable_EnqueueDirect(&sys->sub_2a20, 15, pass_obj, sys->sub_2a20.order_val_48 - 1);
    }
}

#if defined(__clang__)
#pragma clang diagnostic pop
#endif
