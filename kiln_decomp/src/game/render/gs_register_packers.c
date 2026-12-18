/* PS2 GS register bitfield packers (FRAME_1, TEX0_1, TEX1_1) and GIF A+D stream writers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gs_register_packers.h"

static void EnbGifStream_EmitRegAdPair(EnbGifStreamCursor *cursor, u64 reg_addr, const u64 *reg_val) {
    u64 value = *reg_val;

    *cursor->write_ptr = value;
    cursor->write_ptr += 1;
    *cursor->write_ptr = reg_addr;
    cursor->write_ptr += 1;
}

void EnbGifStream_PushFba1(EnbGifStreamCursor *cursor, const u64 *fba_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_FBA_1, fba_reg);
}

void EnbGifStream_PushSceneZbuf1(EnbGifStreamCursor *cursor, const u64 *zbuf_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_ZBUF_1, zbuf_reg);
}

void *EnbGsIdentityPtr_PassThrough(void *ptr) {
    return ptr;
}

void EnbGifStream_PushSceneClamp1(EnbGifStreamCursor *cursor, const u64 *clamp_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_CLAMP_1, clamp_reg);
}

void EnbGifStream_PushSceneAlpha1(EnbGifStreamCursor *cursor, const u64 *alpha_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_ALPHA_1, alpha_reg);
}

void EnbGifStream_PushSceneTest1(EnbGifStreamCursor *cursor, const u64 *test_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_TEST_1, test_reg);
}

void EnbGifStream_PushSceneTex0_1(EnbGifStreamCursor *cursor, const u64 *tex0_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_TEX0_1, tex0_reg);
}

void EnbGifStream_PushSceneTex1_1(EnbGifStreamCursor *cursor, const u64 *tex1_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_TEX1_1, tex1_reg);
}

void EnbGifStream_PushSceneTexFlush(EnbGifStreamCursor *cursor, const u64 *texflush_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_TEXFLUSH, texflush_reg);
}

void EnbGifStream_PushFrame1(EnbGifStreamCursor *cursor, const u64 *frame_reg) {
    EnbGifStream_EmitRegAdPair(cursor, ENB_GS_REG_FRAME_1, frame_reg);
}

u64 *EnbGsFrameReg_Pack(u64 *out, s32 fbp, s32 fbw, s32 psm, s32 fbmsk) {
    *out = (u64)(s64)fbp |
           ((u64)(s64)fbw << 16) |
           ((u64)(s64)psm << 24) |
           ((u64)(s64)fbmsk << 32);
    return out;
}

u64 *EnbGsTex1Reg_Pack(
    u64 *out,
    s32 lcm,
    s32 mxl,
    s32 mmag,
    s32 mmin,
    s32 mtba,
    s32 l_param,
    s32 k_param) {
    *out = (u64)(s64)lcm |
           ((u64)(s64)mxl << 2) |
           ((u64)(s64)mmag << 5) |
           ((u64)(s64)mmin << 6) |
           ((u64)(s64)mtba << 9) |
           ((u64)(s64)l_param << 19) |
           ((u64)(s64)k_param << 32);
    return out;
}

u64 *EnbGsTex0Reg_Pack(
    u64 *out,
    s32 tbp0,
    s32 tbw,
    s32 psm,
    s32 tw,
    s32 th,
    s32 tcc,
    s32 tfx,
    s32 cbp,
    s32 cpsm,
    s32 csm,
    s32 csa,
    s32 cld) {
    *out = (u64)(s64)tbp0 |
           ((u64)(s64)tbw << 14) |
           ((u64)(s64)psm << 20) |
           ((u64)(s64)tw << 26) |
           ((u64)(s64)th << 30) |
           ((u64)(s64)tcc << 34) |
           ((u64)(s64)tfx << 35) |
           ((u64)(s64)cbp << 37) |
           ((u64)(s64)cpsm << 51) |
           ((u64)(s64)csm << 55) |
           ((u64)(s64)csa << 56) |
           ((u64)(s64)cld << 61);
    return out;
}
