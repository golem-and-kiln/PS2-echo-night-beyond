/* PS2 GIF tag encoders, GS register packers, and DMA/VIF/GIF single-register packet emitters. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gif_tag_builders.h"

static void EnbGifStream_PushSingleAdPacket(EnbGifStreamCursor *cursor, u64 reg_addr, const u64 *reg_val) {
    u64 reg_data;

    cursor->write_ptr[0] = ENB_DMA_CNT_QWC2;
    cursor->write_ptr[1] = (u64)ENB_VIF_DIRECT_QWC2 << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = ENB_GIF_TAG_AD_SINGLE_EOP;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;

    reg_data = *reg_val;
    cursor->write_ptr[0] = reg_data;
    cursor->write_ptr[1] = reg_addr;
    cursor->write_ptr += 2;
}

void EnbGifStream_PushAdTag(EnbGifStreamCursor *cursor, u32 eop, s32 nloop) {
    u64 tag_lo = (u64)(s64)nloop | ((u64)(eop & 0xFFU) << 15) | ENB_GIF_TAG_NREG1_LO;

    cursor->write_ptr[0] = tag_lo;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;
}

void EnbGifStream_PushScissor1Packet(EnbGifStreamCursor *cursor, const u64 *scissor_reg) {
    EnbGifStream_PushSingleAdPacket(cursor, ENB_GS_REG_SCISSOR_1, scissor_reg);
}

u64 *EnbGsScissorReg_Pack(u64 *out, s32 scax0, s32 scax1, s32 scay0, s32 scay1) {
    *out = (u64)(s64)scax0 |
           ((u64)(s64)scax1 << 16) |
           ((u64)(s64)scay0 << 32) |
           ((u64)(s64)scay1 << 48);
    return out;
}

void EnbGifStream_PushRegAd(EnbGifStreamCursor *cursor, s32 reg_addr, u64 reg_value) {
    cursor->write_ptr[0] = reg_value;
    cursor->write_ptr[1] = (u64)(s64)reg_addr;
    cursor->write_ptr += 2;
}

void EnbGifStream_PushQuadword(EnbQuadStreamWriter *writer, const EnbQuadWordBlock *quad) {
    *writer->write_cursor = *quad;
    writer->write_cursor += 1;
}

void EnbGifTag_Pack3RegPrim(EnbGifTag *out, u32 eop, s32 nloop, s32 prim, u32 reg0, u32 reg1, u32 reg2) {
    s32 regs_packed = (s32)(reg0 | (reg1 << 4) | (reg2 << 8));

    out->hi = (u64)(s64)regs_packed;
    out->lo = (u64)(s64)nloop |
              ((u64)(eop & 0xFFU) << 15) |
              ((u64)(s64)prim << 47) |
              ENB_GIF_TAG_NREG3_PRE_LO;
}

void EnbGifStream_PushRgbaqPacket(EnbGifStreamCursor *cursor, const u64 *rgbaq_reg) {
    EnbGifStream_PushSingleAdPacket(cursor, ENB_GS_REG_RGBAQ, rgbaq_reg);
}

u64 *EnbGsRgbaqReg_Pack(u64 *out, s32 red, s32 green, s32 blue, s32 alpha, s32 q_bits) {
    *out = (u64)(s64)red |
           ((u64)(s64)green << 8) |
           ((u64)(s64)blue << 16) |
           ((u64)(s64)alpha << 24) |
           ((u64)(s64)q_bits << 32);
    return out;
}

s32 EnbGs_PixelToSubpixel(s32 pixel_coord) {
    return (s32)((u32)pixel_coord << 4);
}
