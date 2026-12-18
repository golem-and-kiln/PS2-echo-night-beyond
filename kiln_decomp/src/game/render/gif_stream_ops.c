#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/gif_stream_ops.h"

static void enb_gif_push_ad_pair(EnbGifStreamCursor *cursor, const u64 *reg_val, u64 reg_addr) {
    u64 *dst_val = cursor->write_ptr;
    u64 *dst_reg;

    cursor->write_ptr = dst_val + 1;
    *dst_val = *reg_val;

    dst_reg = cursor->write_ptr;
    cursor->write_ptr = dst_reg + 1;
    *dst_reg = reg_addr;
}

void EnbGifStream_PushQuadPair32(EnbGifStreamCursor *cursor, s32 lo, s32 hi) {
    u64 *dst = cursor->write_ptr;
    u64 packed_lo = (u64)(s64)lo | ((u64)(u32)hi << 32);

    cursor->write_ptr = dst + 2;
    dst[0] = packed_lo;
    dst[1] = 0ULL;
}

void EnbGifStream_PushTest2(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gif_push_ad_pair(cursor, reg_val, ENB_GS_REG_ALPHA1);
}

void EnbGifStream_PushZbuf1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gif_push_ad_pair(cursor, reg_val, ENB_GS_REG_ZBUF1);
}

void EnbGifStream_PushFrame1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gif_push_ad_pair(cursor, reg_val, ENB_GS_REG_FRAME1);
}

void EnbGifStream_PushTexaReg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gif_push_ad_pair(cursor, reg_val, ENB_GS_REG_TEXA);
}

u64 *EnbWord64_Copy(u64 *dst, const u64 *src) {
    *dst = *src;
    return dst;
}
