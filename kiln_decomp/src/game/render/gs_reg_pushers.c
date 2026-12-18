#include "common.h"
#include "types/all_types.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "render/gs_reg_pushers.h"

static void enb_gs_push_reg_ad_pair(
    EnbGifStreamCursor *cursor,
    const u64 *reg_val,
    u64 gs_reg_addr) {
    u64 *wp = cursor->write_ptr;

    wp[0] = *reg_val;
    wp[1] = gs_reg_addr;
    cursor->write_ptr = wp + 2;
}

/* 0x001B8710 */
void EnbGsReg_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_reg_ad_pair(cursor, reg_val, ENB_GS_REG_TEX0_1);
}

/* 0x001B8740 */
void EnbGsReg_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_reg_ad_pair(cursor, reg_val, ENB_GS_REG_TEX1_1);
}

/* 0x001B8770 */
void EnbGsReg_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_reg_ad_pair(cursor, reg_val, ENB_GS_REG_TEXFLUSH);
}

/* 0x001B87A0 */
void EnbGsReg_PushFrame1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_reg_ad_pair(cursor, reg_val, ENB_GS_REG_FRAME_1);
}
