#ifndef RENDER_GIF_REG_PACKETS_H
#define RENDER_GIF_REG_PACKETS_H

#include "types/all_types.h"

void EnbGifStream_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *alpha_reg);
u64 *EnbGsAlphaReg_Copy(u64 *dest, const u64 *src);
void EnbGifStream_PushClamp1(EnbGifStreamCursor *cursor, const u64 *clamp_reg);
u64 *EnbGsClampReg_Copy(u64 *dest, const u64 *src);
void EnbGifStream_PushTest1(EnbGifStreamCursor *cursor, const u64 *test_reg);
u64 *EnbGsTestReg_Copy(u64 *dest, const u64 *src);
void EnbGifStream_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *tex0_reg);
u64 *EnbGsTex0Reg_Copy(u64 *dest, const u64 *src);
void EnbGifStream_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *tex1_reg);
u64 *EnbGsTex1Reg_Copy(u64 *dest, const u64 *src);
void EnbGifStream_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *texflush_reg);
u64 *EnbGsTexFlushReg_Copy(u64 *dest, const u64 *src);
void EnbGifStream_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *zbuf_reg);
u64 *EnbGsZbufReg_Copy(u64 *dest, const u64 *src);

#endif /* RENDER_GIF_REG_PACKETS_H */
