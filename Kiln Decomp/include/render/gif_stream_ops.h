#ifndef ENB_RENDER_GIF_STREAM_OPS_H
#define ENB_RENDER_GIF_STREAM_OPS_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GS_REG_TEXA   0x3BULL
#define ENB_GS_REG_ALPHA1 0x42ULL
#define ENB_GS_REG_FRAME1 0x4CULL
#define ENB_GS_REG_ZBUF1  0x4EULL

void EnbGifStream_PushQuadPair32(EnbGifStreamCursor *cursor, s32 lo, s32 hi);
void EnbGifStream_PushTest2(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGifStream_PushZbuf1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGifStream_PushFrame1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGifStream_PushTexaReg(EnbGifStreamCursor *cursor, const u64 *reg_val);
u64 *EnbWord64_Copy(u64 *dst, const u64 *src);

#endif /* ENB_RENDER_GIF_STREAM_OPS_H */
