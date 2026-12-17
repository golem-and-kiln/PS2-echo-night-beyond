#ifndef RENDER_GIF_TAG_BUILDERS_H
#define RENDER_GIF_TAG_BUILDERS_H

#include "types/all_types.h"

void EnbGifStream_PushAdTag(EnbGifStreamCursor *cursor, u32 eop, s32 nloop);
void EnbGifStream_PushScissor1Packet(EnbGifStreamCursor *cursor, const u64 *scissor_reg);
u64 *EnbGsScissorReg_Pack(u64 *out, s32 scax0, s32 scax1, s32 scay0, s32 scay1);
void EnbGifStream_PushRegAd(EnbGifStreamCursor *cursor, s32 reg_addr, u64 reg_value);
void EnbGifStream_PushQuadword(EnbQuadStreamWriter *writer, const EnbQuadWordBlock *quad);
void EnbGifTag_Pack3RegPrim(EnbGifTag *out, u32 eop, s32 nloop, s32 prim, u32 reg0, u32 reg1, u32 reg2);
void EnbGifStream_PushRgbaqPacket(EnbGifStreamCursor *cursor, const u64 *rgbaq_reg);
u64 *EnbGsRgbaqReg_Pack(u64 *out, s32 red, s32 green, s32 blue, s32 alpha, s32 q_bits);
s32 EnbGs_PixelToSubpixel(s32 pixel_coord);

#endif /* RENDER_GIF_TAG_BUILDERS_H */
