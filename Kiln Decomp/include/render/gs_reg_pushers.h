#ifndef ENB_RENDER_GS_REG_PUSHERS_H
#define ENB_RENDER_GS_REG_PUSHERS_H

#include "common.h"
#include "types/all_types.h"

void EnbGsReg_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGsReg_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGsReg_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGsReg_PushFrame1(EnbGifStreamCursor *cursor, const u64 *reg_val);

#endif /* ENB_RENDER_GS_REG_PUSHERS_H */
