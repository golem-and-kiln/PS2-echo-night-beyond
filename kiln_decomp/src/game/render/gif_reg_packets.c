/* PS2 GS register copy helpers and GIF A+D register stream writers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gif_reg_packets.h"

static void EnbGifStream_PushRegPair(EnbGifStreamCursor *cursor, u64 reg_addr, const u64 *reg_val) {
    u64 value = *reg_val;

    *cursor->write_ptr = value;
    cursor->write_ptr += 1;
    *cursor->write_ptr = reg_addr;
    cursor->write_ptr += 1;
}

static u64 *EnbGsReg_CopyQword(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

void EnbGifStream_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *alpha_reg) {
    EnbGifStream_PushRegPair(cursor, ENB_GS_REG_ALPHA_1, alpha_reg);
}

u64 *EnbGsAlphaReg_Copy(u64 *dest, const u64 *src) {
    return EnbGsReg_CopyQword(dest, src);
}

void EnbGifStream_PushClamp1(EnbGifStreamCursor *cursor, const u64 *clamp_reg) {
    EnbGifStream_PushRegPair(cursor, ENB_GS_REG_CLAMP_1, clamp_reg);
}

u64 *EnbGsClampReg_Copy(u64 *dest, const u64 *src) {
    return EnbGsReg_CopyQword(dest, src);
}

void EnbGifStream_PushTest1(EnbGifStreamCursor *cursor, const u64 *test_reg) {
    EnbGifStream_PushRegPair(cursor, ENB_GS_REG_TEST_1, test_reg);
}

u64 *EnbGsTestReg_Copy(u64 *dest, const u64 *src) {
    return EnbGsReg_CopyQword(dest, src);
}

void EnbGifStream_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *tex0_reg) {
    EnbGifStream_PushRegPair(cursor, ENB_GS_REG_TEX0_1, tex0_reg);
}

u64 *EnbGsTex0Reg_Copy(u64 *dest, const u64 *src) {
    return EnbGsReg_CopyQword(dest, src);
}

void EnbGifStream_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *tex1_reg) {
    EnbGifStream_PushRegPair(cursor, ENB_GS_REG_TEX1_1, tex1_reg);
}

u64 *EnbGsTex1Reg_Copy(u64 *dest, const u64 *src) {
    return EnbGsReg_CopyQword(dest, src);
}

void EnbGifStream_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *texflush_reg) {
    EnbGifStream_PushRegPair(cursor, ENB_GS_REG_TEXFLUSH, texflush_reg);
}

u64 *EnbGsTexFlushReg_Copy(u64 *dest, const u64 *src) {
    return EnbGsReg_CopyQword(dest, src);
}

void EnbGifStream_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *zbuf_reg) {
    EnbGifStream_PushRegPair(cursor, ENB_GS_REG_ZBUF_1, zbuf_reg);
}

u64 *EnbGsZbufReg_Copy(u64 *dest, const u64 *src) {
    return EnbGsReg_CopyQword(dest, src);
}
