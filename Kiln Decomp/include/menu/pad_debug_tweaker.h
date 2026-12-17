#ifndef MENU_PAD_DEBUG_TWEAKER_H
#define MENU_PAD_DEBUG_TWEAKER_H

#include "common.h"
#include "types/all_types.h"

#define ENB_PAD_BUTTON_TABLE_COUNT 16
#define ENB_PAD_STICK_NEUTRAL      0x80U
#define ENB_PAD_LOG_LINE_BUF_SIZE  256
#define ENB_PAD_REPLAY_BUF_SIZE    0x1000
#define ENB_PAD_REPLAY_FRAME_INF   0x7FFFFFFF

/* 0x0015B910 */
void EnbPadDebugLog_WriteFmt(void *log_raw, const char *fmt, ...);
/* 0x0015BA50 */
void EnbPadDebugLog_FlushStream(void *log_raw);
/* 0x0015BA70 */
void EnbPadDebugLog_Update(void *log_raw, const void *pad_state_raw);
/* 0x0015BC50 */
s32 EnbPadDebugLog_OpenStream(void *log_raw, const char *path);
/* 0x0015BCC0 */
void *EnbPadToggleItem_Construct(void *item_raw);
/* 0x0015BD10 */
void EnbPadIniReplay_Reset(void *replay_raw);
/* 0x0015BD40 */
u8 EnbPadIniReplay_Poll(void *replay_raw);
/* 0x0015BF60 */
u8 EnbPadIniReplay_OpenFile(void *replay_raw, const char *path);
/* 0x0015C090 */
void *EnbPadIniReplay_Construct(void *replay_raw);

#endif /* MENU_PAD_DEBUG_TWEAKER_H */
