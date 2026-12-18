#ifndef RENDER_DRAW_CORE_H
#define RENDER_DRAW_CORE_H

#include "common.h"
#include "types/all_types.h"

void EnbDrawCore_EnqueueOrderNode(void *draw_core_raw, u8 bucket_id, void *payload);
void EnbDrawCore_ResetFrame(void *draw_core_raw);
s32 EnbDrawCore_SyncAndShutdown(void *draw_core_raw);
void *EnbDrawCore_Destroy(EnbDrawCore *draw_core, s16 delete_flag);
s32 EnbDrawCore_Init(void *draw_core_raw);
void *EnbDrawCore_Construct(void *draw_core_raw);
void *EnbScreenAlphaPass_Destroy(EnbScreenAlphaPass *pass, s16 delete_flag);
void *EnbScreenQuadPass_Destroy(EnbScreenQuadPass *pass, s16 delete_flag);
void *EnbDrawViewportBase_Destroy(void *base_obj_raw, s16 delete_flag);
void EnbScreenTintPass_Apply(EnbScreenTintPass *pass, EnbDrawViewport *viewport);
void EnbScreenAlphaPass_Apply(EnbScreenAlphaPass *pass, EnbDrawViewport *viewport);
void EnbDrawViewport_SetScissorRect(EnbDrawViewport *viewport, const EnbRect4i *rect);
EnbDrawViewport *EnbDrawViewport_Init(EnbDrawViewport *viewport, EnbGifStreamCursor *gif_cursor,
                                      EnbDrawDispEnvPair *disp_env, s32 active_field,
                                      s32 pass_mode, const u32 *clear_rgba_ptr);
s32 EnbDrawPacketBuffer_Alloc(EnbDrawPacketBuffer *pkt_buf, s32 unused_mode, s32 qwc_count);
void EnbScreenImage_MarkInvalid(EnbScreenImage *screen_img);

#endif /* RENDER_DRAW_CORE_H */
