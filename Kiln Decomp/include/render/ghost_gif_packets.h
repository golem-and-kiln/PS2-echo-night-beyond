#ifndef ENB_RENDER_GHOST_GIF_PACKETS_H
#define ENB_RENDER_GHOST_GIF_PACKETS_H

/* Scene lighting rig forwarders, GS/GIF pass packet emitters, and draw order dispatch. */

#include "common.h"
#include "types/all_types.h"

#define ENB_GS_REG_FOGCOL                 0x3DULL
#define ENB_VIF_DIRECT_BASE_4Q            0x50000004U
#define ENB_VIF_DIRECT_BASE_5Q            0x50000005U
#define ENB_DMA_TAG_CNT_4Q                0x10000004U
#define ENB_DMA_TAG_CNT_5Q                0x10000005U
#define ENB_GIFTAG_SHADOW_SPRITE_LO       0x3003400000008001ULL
#define ENB_GIFTAG_SHADOW_SPRITE_HI       0x0000000000000551ULL
#define ENB_GIFTAG_GS_RESET_LO            0x1000000500008004ULL
#define ENB_GIFTAG_GS_RESET_HI            0x000000000000000EULL
#define ENB_GS_PRIM_SPRITE_UV_ABE         0x0000000000031001ULL
#define ENB_SHADOW_FRAME_FBMSK_OPAQUE     0xFFFFFF0000000000ULL
#define ENB_SHADOW_RECT_FIXED_WIDTH       0x200
#define ENB_SHADOW_PRIM_ALPHA             0x80
#define ENB_GS_COORD_ORIGIN_OFFSET        0x800
#define ENB_GS_TEST_DEFAULT_RESET_LO      0x0000000000050000ULL

void EnbGhostScene_AddEnvPointLight(void *scene_raw, const void *light_desc, const f32 *val_a, const f32 *val_b, const s32 *flag_or_id, f32 radius, f32 half_height);
void EnbGhostScene_AddEnvLightSlotA(void *scene_raw, const void *vec_a, const void *arg_b, f32 scale_xz, f32 scale_y);
void EnbGhostScene_AddEnvLightSlotB(void *scene_raw, const void *vec_a, const void *arg_b, f32 scale);
void EnbGhostScene_AddEnvLightSlotC(void *scene_raw, const void *vec_a, const void *arg_b);
void EnbGhostScene_SubmitModelSubLight(void *scene_raw, const void *arg_a, const void *arg_b, const void *arg_c);
void EnbGhostGif_PushZbufClearMask(void *self_raw, EnbDrawViewport *viewport);
void EnbGifStream_PushZbuf1Local(EnbGifStreamCursor *cursor, const u64 *zbuf_reg);
u64 *EnbGsZbufReg_CopyWord(u64 *dest, const u64 *src);
void EnbScreenTexDesc_CopyZbufWord(u64 *dest, const EnbScreenTexDesc *tex_desc);
void EnbGhostGif_PushZbufSetMask(void *self_raw, EnbDrawViewport *viewport);
void EnbGhostGif_SubmitShadowFramePass(void *self_raw, EnbDrawViewport *viewport);
void EnbGifStream_PushTest1Local(EnbGifStreamCursor *cursor, const u64 *test_reg);
void EnbGifStream_PushFrame1Local(EnbGifStreamCursor *cursor, const u64 *frame_reg);
u64 *EnbGsFrameReg_CopyWord(u64 *dest, const u64 *src);
void EnbGhostGif_ResetGsPassAndFogCol(void *self_raw, EnbDrawViewport *viewport);
void EnbGifStream_PushFogColLocal(EnbGifStreamCursor *cursor, const u64 *fogcol_reg);
u64 *EnbGsFogColReg_CopyWord(u64 *dest, const u64 *src);
void EnbGhostModelSys_DispatchDrawOrders(void *model_sys_raw, EnbDrawViewport *viewport);

#endif /* ENB_RENDER_GHOST_GIF_PACKETS_H */
