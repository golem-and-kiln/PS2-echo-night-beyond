/* Scene lighting rig forwarders, GS/GIF pass packet emitters, and draw order dispatch. */

#include <string.h>

#include "render/ghost_gif_packets.h"
#include "globals.h"
#include "game_protos.h"
#include "hw/ee_regs.h"

static void enb_gif_push_ad_pair(EnbGifStreamCursor *cursor, u64 reg_addr, const u64 *reg_val) {
    u64 value = *reg_val;

    *cursor->write_ptr = value;
    cursor->write_ptr += 1;
    *cursor->write_ptr = reg_addr;
    cursor->write_ptr += 1;
}

static s32 enb_div2_round_zero(s32 val) {
    return val / 2;
}

void EnbGhostScene_AddEnvPointLight(void *scene_raw, const void *light_desc, const f32 *val_a, const f32 *val_b, const s32 *flag_or_id, f32 radius, f32 half_height) {
    EnbGhostModelSysView *model_sys = scene_raw;
    f32 local_a = *val_a;
    f32 local_b = *val_b;
    s32 local_flag = *flag_or_id;

    EnbGhostShadowGroup_AddCylinder(&model_sys->sub_42b0.sub_b, light_desc, &local_a, &local_b, &local_flag, radius, half_height);
}

void EnbGhostScene_AddEnvLightSlotA(void *scene_raw, const void *vec_a, const void *arg_b, f32 scale_xz, f32 scale_y) {
    EnbGhostModelSysView *model_sys = scene_raw;
    const s32 *arg_words = arg_b;
    s32 local_arg = *arg_words;

    EnbGhostLightList_AddDualScale(&model_sys->sub_42b0.sub_c, vec_a, &local_arg, scale_xz, scale_y);
}

void EnbGhostScene_AddEnvLightSlotB(void *scene_raw, const void *vec_a, const void *arg_b, f32 scale) {
    EnbGhostModelSysView *model_sys = scene_raw;
    const s32 *arg_words = arg_b;
    s32 local_arg = *arg_words;

    EnbGhostLightList_AddUniformScale(&model_sys->sub_42b0.sub_c, vec_a, &local_arg, scale);
}

void EnbGhostScene_AddEnvLightSlotC(void *scene_raw, const void *vec_a, const void *arg_b) {
    EnbGhostModelSysView *model_sys = scene_raw;
    const s32 *arg_words = arg_b;
    s32 local_arg = *arg_words;

    EnbGhostLightList_AddMatrixEntry(&model_sys->sub_42b0.sub_c, vec_a, &local_arg);
}

void EnbGhostScene_SubmitModelSubLight(void *scene_raw, const void *arg_a, const void *arg_b, const void *arg_c) {
    EnbGhostModelSysView *model_sys = scene_raw;
    const s32 *arg_words = arg_c;
    s32 local_c = *arg_words;

    EnbGhostRenderChannel_AddQuad(&model_sys->sub_42b0.sub_a, arg_a, arg_b, &local_c);
}

void EnbGhostGif_PushZbufClearMask(void *self_raw, EnbDrawViewport *viewport) {
    void *viewport_raw = viewport;
    void *cursor_raw;
    EnbGifStreamCursor *cursor;
    EnbScreenTexDesc *tex_desc;
    u32 vif_tag;
    u64 dma_cnt;
    u64 zbuf_reg;
    u64 masked_zbuf;

    (void)self_raw;
    cursor_raw = EnbRenderContext_GetGifCursor(viewport_raw);
    cursor = cursor_raw;
    DmaPacket_WriteRetTag(&vif_tag, 2U);
    DmaPacket_WriteCntTag(&dma_cnt, 2U);
    GifPacket_PushQuad(cursor_raw, &vif_tag, &dma_cnt);
    EnbGifStream_PushAdTag(cursor, 1U, 1);

    tex_desc = EnbDrawViewport_GetCurrentTexDesc(viewport);
    EnbScreenTexDesc_CopyZbufWord(&zbuf_reg, tex_desc);
    zbuf_reg &= ~1ULL;
    EnbGsZbufReg_CopyWord(&masked_zbuf, &zbuf_reg);
    EnbGifStream_PushZbuf1Local(cursor, &masked_zbuf);
}

void EnbGifStream_PushZbuf1Local(EnbGifStreamCursor *cursor, const u64 *zbuf_reg) {
    enb_gif_push_ad_pair(cursor, ENB_GS_REG_ZBUF_1, zbuf_reg);
}

u64 *EnbGsZbufReg_CopyWord(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

void EnbScreenTexDesc_CopyZbufWord(u64 *dest, const EnbScreenTexDesc *tex_desc) {
    *dest = tex_desc->clut_or_misc;
}

void EnbGhostGif_PushZbufSetMask(void *self_raw, EnbDrawViewport *viewport) {
    void *viewport_raw = viewport;
    void *cursor_raw;
    EnbGifStreamCursor *cursor;
    EnbScreenTexDesc *tex_desc;
    u32 vif_tag;
    u64 dma_cnt;
    u64 zbuf_reg;
    u64 masked_zbuf;

    (void)self_raw;
    cursor_raw = EnbRenderContext_GetGifCursor(viewport_raw);
    cursor = cursor_raw;
    DmaPacket_WriteRetTag(&vif_tag, 2U);
    DmaPacket_WriteCntTag(&dma_cnt, 2U);
    GifPacket_PushQuad(cursor_raw, &vif_tag, &dma_cnt);
    EnbGifStream_PushAdTag(cursor, 1U, 1);

    tex_desc = EnbDrawViewport_GetCurrentTexDesc(viewport);
    EnbScreenTexDesc_CopyZbufWord(&zbuf_reg, tex_desc);
    zbuf_reg |= 1ULL;
    EnbGsZbufReg_CopyWord(&masked_zbuf, &zbuf_reg);
    EnbGifStream_PushZbuf1Local(cursor, &masked_zbuf);
}

void EnbGhostGif_SubmitShadowFramePass(void *self_raw, EnbDrawViewport *viewport) {
    void *viewport_raw = viewport;
    EnbRenderContext *render_ctx = viewport_raw;
    EnbScreenTexDesc *tex_top = viewport->tex_stack_top;
    EnbGifStreamCursor *cursor;
    EnbDrawDispEnv *disp_env;
    u64 psm;
    u64 fbw;
    u64 fbp;
    u64 frame_word;
    u64 frame_copy;
    u64 test_word;
    u64 test_copy;
    u32 vif_tag;
    u64 dma_cnt;
    s32 half_w;
    s32 half_h;

    (void)self_raw;
    if ((tex_top->viewport_rect.x1 - tex_top->viewport_rect.x0) != ENB_SHADOW_RECT_FIXED_WIDTH) {
        return;
    }

    cursor = viewport->gif_cursor;
    disp_env = (viewport->active_field_idx != 0)
        ? &viewport->disp_env_pair->field_odd
        : &viewport->disp_env_pair->field_even;

    psm = (disp_env->frame_reg >> 24) & 0x3FULL;
    fbw = (disp_env->frame_reg >> 16) & 0x3FULL;
    fbp = disp_env->frame_reg & 0x1FFULL;
    frame_word = (psm << 24) | (fbw << 16) | fbp | ENB_SHADOW_FRAME_FBMSK_OPAQUE;

    DmaPacket_WriteRetTag(&vif_tag, 3U);
    DmaPacket_WriteCntTag(&dma_cnt, 3U);
    {
        void *cursor_raw = cursor;

        GifPacket_PushQuad(cursor_raw, &vif_tag, &dma_cnt);
    }
    EnbGifStream_PushAdTag(cursor, 1U, 2);

    EnbGsFrameReg_CopyWord(&frame_copy, &frame_word);
    EnbGifStream_PushFrame1Local(cursor, &frame_copy);

    test_word = 0x31001ULL;
    EnbGsTestReg_Copy(&test_copy, &test_word);
    EnbGifStream_PushTest1Local(cursor, &test_copy);

    cursor->write_ptr[0] = (u64)ENB_DMA_TAG_CNT_4Q;
    cursor->write_ptr[1] = (u64)ENB_VIF_DIRECT_BASE_4Q << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = ENB_GIFTAG_SHADOW_SPRITE_LO;
    cursor->write_ptr[1] = ENB_GIFTAG_SHADOW_SPRITE_HI;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0ULL;
    cursor->write_ptr[1] = (u64)ENB_SHADOW_PRIM_ALPHA << 32;
    cursor->write_ptr += 2;

    half_w = tex_top->width;
    half_h = tex_top->height;
    cursor->write_ptr[0] =
        ((u64)(u32)((enb_div2_round_zero(-half_w) + ENB_GS_COORD_ORIGIN_OFFSET) << 4)) |
        ((u64)(u32)((enb_div2_round_zero(-half_h) + ENB_GS_COORD_ORIGIN_OFFSET) << 4) << 32);
    cursor->write_ptr[1] = 0xFFFFFFFFULL;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] =
        ((u64)(u32)((enb_div2_round_zero(half_w) + ENB_GS_COORD_ORIGIN_OFFSET) << 4)) |
        ((u64)(u32)((enb_div2_round_zero(half_h) + ENB_GS_COORD_ORIGIN_OFFSET) << 4) << 32);
    cursor->write_ptr[1] = 0ULL;
    cursor->write_ptr += 2;

    (void)render_ctx;
    frame_word = (psm << 24) | (fbw << 16) | fbp;
    DmaPacket_WriteRetTag(&vif_tag, 2U);
    DmaPacket_WriteCntTag(&dma_cnt, 2U);
    {
        void *cursor_raw = cursor;

        GifPacket_PushQuad(cursor_raw, &vif_tag, &dma_cnt);
    }
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGsFrameReg_CopyWord(&frame_copy, &frame_word);
    EnbGifStream_PushFrame1Local(cursor, &frame_copy);
}

void EnbGifStream_PushTest1Local(EnbGifStreamCursor *cursor, const u64 *test_reg) {
    enb_gif_push_ad_pair(cursor, ENB_GS_REG_TEST_1, test_reg);
}

void EnbGifStream_PushFrame1Local(EnbGifStreamCursor *cursor, const u64 *frame_reg) {
    enb_gif_push_ad_pair(cursor, ENB_GS_REG_FRAME_1, frame_reg);
}

u64 *EnbGsFrameReg_CopyWord(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

void EnbGhostGif_ResetGsPassAndFogCol(void *self_raw, EnbDrawViewport *viewport) {
    void *viewport_raw = viewport;
    EnbRenderContext *render_ctx = viewport_raw;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    u64 fogcol_word;
    u64 fogcol_copy;
    u32 vif_tag;
    u64 dma_cnt;

    (void)self_raw;
    cursor->write_ptr[0] = (u64)ENB_DMA_TAG_CNT_5Q;
    cursor->write_ptr[1] = (u64)ENB_VIF_DIRECT_BASE_5Q << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = ENB_GIFTAG_GS_RESET_LO;
    cursor->write_ptr[1] = ENB_GIFTAG_GS_RESET_HI;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = ENB_GS_TEST_DEFAULT_RESET_LO;
    cursor->write_ptr[1] = ENB_GS_REG_TEST_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x44ULL;
    cursor->write_ptr[1] = ENB_GS_REG_ALPHA_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0ULL;
    cursor->write_ptr[1] = ENB_GS_REG_CLAMP_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0ULL;
    cursor->write_ptr[1] = ENB_GS_REG_FBA_1;
    cursor->write_ptr += 2;

    fogcol_word = ((u64)(u32)render_ctx->fog_origin_i[2] << 16) |
                  ((u64)(u32)render_ctx->fog_origin_i[1] << 8) |
                  (u64)(u32)render_ctx->fog_origin_i[0];

    DmaPacket_WriteRetTag(&vif_tag, 2U);
    DmaPacket_WriteCntTag(&dma_cnt, 2U);
    {
        void *cursor_raw = cursor;

        GifPacket_PushQuad(cursor_raw, &vif_tag, &dma_cnt);
    }
    EnbGifStream_PushAdTag(cursor, 1U, 1);

    EnbGsFogColReg_CopyWord(&fogcol_copy, &fogcol_word);
    EnbGifStream_PushFogColLocal(cursor, &fogcol_copy);
    gEnbVmd_LastUploadedTexGroup = 0;
}

void EnbGifStream_PushFogColLocal(EnbGifStreamCursor *cursor, const u64 *fogcol_reg) {
    enb_gif_push_ad_pair(cursor, ENB_GS_REG_FOGCOL, fogcol_reg);
}

u64 *EnbGsFogColReg_CopyWord(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

void EnbGhostModelSys_DispatchDrawOrders(void *model_sys_raw, EnbDrawViewport *viewport) {
    EnbGhostModelSysView *model_sys = model_sys_raw;
    void *sub_2a20_raw = &model_sys->sub_2a20;
    EnbGhostZOrderSubView *sub_2a20 = sub_2a20_raw;
    s32 i;

    EnbDrawViewport_ApplyCamera(viewport, &model_sys->cam);

    for (i = 0; i < 14; i++) {
        const EnbWorldDrawOrderTarget *target = &kEnbWorld_DrawOrderTargets[i];
        s32 bucket_val;

        if (target->primary_flag != NULL && gEnbWorld_DrawOrderEnabled[i] == 1U) {
            if (i == 7) {
                if (gEnbWorld_DrawOrderEnabled[7] == 1U) {
                    EnbDrawZOrderTable_EnqueueDirect(sub_2a20, 15, target->primary_flag, 0);
                }
            } else {
                EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, i, target->primary_flag, 0);
            }
        }

        if (target->secondary_flag != NULL) {
            bucket_val = (i == 7) ? sub_2a20->order_val_48 - 1 : model_sys->zorder_main.order_val_48 - 1;
            if (gEnbWorld_DrawOrderEnabled[i] == 1U) {
                if (i == 7) {
                    if (gEnbWorld_DrawOrderEnabled[7] == 1U) {
                        EnbDrawZOrderTable_EnqueueDirect(sub_2a20, 15, target->secondary_flag, bucket_val);
                    }
                } else {
                    EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, i, target->secondary_flag, bucket_val);
                }
            }
        }
    }

    memset(gEnbScene_MapEnvSystemPtr->hud_env_base + 4, 0, 2U);

    if (gEnbWorld_DrawOrderEnabled[4] == 1U) {
        EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, 4, &model_sys->cam_extra, 0);
    }
    if (gEnbWorld_DrawOrderEnabled[7] == 1U) {
        EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, 7, &model_sys->zorder_aux, 0);
    }

    model_sys->zorder_main.vtable->flush(&model_sys->zorder_main, viewport);
}
