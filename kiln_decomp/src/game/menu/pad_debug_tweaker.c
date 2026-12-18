/* Controller input debug logger and INI replay driver for debug tweaker menus. */

#include <stdarg.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "menu/pad_debug_tweaker.h"

/* 0x0015B910 */
void EnbPadDebugLog_WriteFmt(void *log_raw, const char *fmt, ...) {
    EnbPadDebugLogView *log = log_raw;
    const EnbPadDebugStreamVtable *stream_vt = log->stream.vtable;
    char line_buf[ENB_PAD_LOG_LINE_BUF_SIZE];
    va_list args;
    s32 cur_len;
    s32 rem;

    CRT__strncpy(line_buf, kEnbStr_EmptyTweakerFmt, ENB_PAD_LOG_LINE_BUF_SIZE - 1);
    *EnbStr_OffsetPtr256(line_buf, ENB_PAD_LOG_LINE_BUF_SIZE - 1) = '\0';

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(line_buf, ENB_PAD_LOG_LINE_BUF_SIZE, fmt, args);
        *EnbStr_OffsetPtr256(line_buf, ENB_PAD_LOG_LINE_BUF_SIZE - 1) = '\0';
    } else {
        *EnbStr_OffsetPtr256(line_buf, 0) = '\0';
    }
    va_end(args);

    cur_len = (s32)strlen(line_buf);
    rem = (ENB_PAD_LOG_LINE_BUF_SIZE - 1) - cur_len;
    if (rem > 0) {
        CRT__strncpy(line_buf + cur_len, kEnbStr_Newline, rem);
    }
    *EnbStr_OffsetPtr256(line_buf, ENB_PAD_LOG_LINE_BUF_SIZE - 1) = '\0';

    stream_vt->write_line(&log->stream, line_buf, (s32)strlen(line_buf));
}

/* 0x0015BA50 */
void EnbPadDebugLog_FlushStream(void *log_raw) {
    EnbPadDebugLogView *log = log_raw;
    const EnbPadDebugStreamVtable *stream_vt = log->stream.vtable;

    stream_vt->flush_close(&log->stream);
}

/* 0x0015BA70 */
void EnbPadDebugLog_Update(void *log_raw, const void *pad_state_raw) {
    EnbPadDebugLogView *log = log_raw;
    const EnbPadInputSnapshot *pad = pad_state_raw;
    u32 changed_buttons;
    s32 i;
    s32 same;

    same = (log->prev_state.buttons == pad->buttons) &&
           (log->prev_state.left_x == pad->left_x) &&
           (log->prev_state.left_y == pad->left_y) &&
           (log->prev_state.right_x == pad->right_x) &&
           (log->prev_state.right_y == pad->right_y);

    if (!same) {
        EnbPadDebugLog_WriteFmt(log, kEnbStr_d, log->frame_count);

        changed_buttons = log->prev_state.buttons ^ pad->buttons;
        for (i = 0; i < ENB_PAD_BUTTON_TABLE_COUNT; i++) {
            u32 mask = kEnbPad_ButtonNames[i].mask;
            if ((mask & changed_buttons) != 0U) {
                s32 pressed = ((pad->buttons & mask) != 0U) ? 1 : 0;
                EnbPadDebugLog_WriteFmt(log, kEnbStr_s_d, kEnbPad_ButtonNames[i].label, pressed);
            }
        }

        if (pad->left_x != log->prev_state.left_x) {
            EnbPadDebugLog_WriteFmt(log, kEnbStr_L3h_d, (s32)pad->left_x);
        }
        if (pad->left_y != log->prev_state.left_y) {
            EnbPadDebugLog_WriteFmt(log, kEnbStr_L3v_d, (s32)pad->left_y);
        }
        if (pad->right_x != log->prev_state.right_x) {
            EnbPadDebugLog_WriteFmt(log, kEnbStr_R3h_d, (s32)pad->right_x);
        }
        if (pad->right_y != log->prev_state.right_y) {
            EnbPadDebugLog_WriteFmt(log, kEnbStr_R3v_d, (s32)pad->right_y);
        }

        log->prev_state = *pad;
    }

    log->frame_count += 1;
}

/* 0x0015BC50 */
s32 EnbPadDebugLog_OpenStream(void *log_raw, const char *path) {
    EnbPadDebugLogView *log = log_raw;
    const EnbPadDebugStreamVtable *stream_vt = log->stream.vtable;

    if (stream_vt->open(&log->stream, path, 0x202) == 0) {
        return 0;
    }

    log->active_flag = 1U;
    log->frame_count = 0;
    log->prev_state.buttons = 0U;
    log->prev_state.left_x = ENB_PAD_STICK_NEUTRAL;
    log->prev_state.left_y = ENB_PAD_STICK_NEUTRAL;
    log->prev_state.right_x = ENB_PAD_STICK_NEUTRAL;
    log->prev_state.right_y = ENB_PAD_STICK_NEUTRAL;
    return 1;
}

/* 0x0015BCC0 */
void *EnbPadToggleItem_Construct(void *item_raw) {
    EnbPadToggleItemView *item = item_raw;

    item->vtable = kEnbPadToggleItem_Vtable;
    item->stream_vtable = &kEnbDebugToggleItem_Vtable;
    item->toggle_id = -1;
    item->enabled = 0U;
    item->state.buttons = 0U;
    item->state.left_x = ENB_PAD_STICK_NEUTRAL;
    item->state.left_y = ENB_PAD_STICK_NEUTRAL;
    item->state.right_x = ENB_PAD_STICK_NEUTRAL;
    item->state.right_y = ENB_PAD_STICK_NEUTRAL;

    return item;
}

/* 0x0015BD10 */
void EnbPadIniReplay_Reset(void *replay_raw) {
    EnbPadIniReplayView *replay = replay_raw;

    replay->active_flag = 0U;
    replay->frame_count = 0;
    replay->target_frame = ENB_PAD_REPLAY_FRAME_INF;
    replay->state.buttons = 0U;
    replay->state.left_x = ENB_PAD_STICK_NEUTRAL;
    replay->state.left_y = ENB_PAD_STICK_NEUTRAL;
    replay->state.right_x = ENB_PAD_STICK_NEUTRAL;
    replay->state.right_y = ENB_PAD_STICK_NEUTRAL;
}

static u8 enb_pad_ini_read_axis(void *ini_raw, const char *key, u8 fallback) {
    EnbIniTextParser *ini = ini_raw;
    const char *val = EnbIniParser_GetString(ini, NULL, key);
    s32 parsed = 0;

    if (val == NULL) {
        return fallback;
    }
    SCE__sscanf(val, kEnbStr_FmtD, &parsed);
    return (u8)parsed;
}

/* 0x0015BD40 */
u8 EnbPadIniReplay_Poll(void *replay_raw) {
    EnbPadIniReplayView *replay = replay_raw;

    while (replay->frame_count >= replay->target_frame && replay->active_flag != 0U) {
        s32 i;
        EnbName32 header_name;
        const char *footer_str;
        char *first_ch;

        for (i = 0; i < ENB_PAD_BUTTON_TABLE_COUNT; i++) {
            void *ini_raw = &replay->ini_vtable;
            EnbIniTextParser *ini_ptr = ini_raw;
            const char *btn_val = EnbIniParser_GetString(
                ini_ptr,
                NULL,
                kEnbPad_ButtonNames[i].label
            );
            if (btn_val != NULL) {
                u32 mask = kEnbPad_ButtonNames[i].mask;
                if (btn_val[0] == '1') {
                    replay->state.buttons |= mask;
                } else {
                    replay->state.buttons &= ~mask;
                }
            }
        }

        replay->state.left_x = enb_pad_ini_read_axis(&replay->ini_vtable, kEnbStr_L3h, replay->state.left_x);
        replay->state.left_y = enb_pad_ini_read_axis(&replay->ini_vtable, kEnbStr_L3v, replay->state.left_y);
        replay->state.right_x = enb_pad_ini_read_axis(&replay->ini_vtable, kEnbStr_R3h, replay->state.right_x);
        replay->state.right_y = enb_pad_ini_read_axis(&replay->ini_vtable, kEnbStr_R3v, replay->state.right_y);

        footer_str = EnbIniParser_NextSectionHeader(&replay->ini_vtable);
        EnbName32_FormatArg(&header_name, footer_str);
        first_ch = EnbPtr_AdvanceBytesAlt(&header_name, 0);
        if (*first_ch == '\0') {
            replay->target_frame = ENB_PAD_REPLAY_FRAME_INF;
            replay->active_flag = 0U;
        } else if (SCE__sscanf(header_name.text, kEnbStr_FmtD, &replay->target_frame) != 1) {
            replay->active_flag = 0U;
        }
    }

    replay->frame_count += 1;
    return replay->active_flag;
}

/* 0x0015BF60 */
u8 EnbPadIniReplay_OpenFile(void *replay_raw, const char *path) {
    EnbPadIniReplayView *replay = replay_raw;
    EnbName32 header_name;
    const char *footer_str;
    char *first_ch;

    replay->active_flag = 0U;
    replay->frame_count = 0;
    replay->target_frame = ENB_PAD_REPLAY_FRAME_INF;
    replay->state.buttons = 0U;
    replay->state.left_x = ENB_PAD_STICK_NEUTRAL;
    replay->state.left_y = ENB_PAD_STICK_NEUTRAL;
    replay->state.right_x = ENB_PAD_STICK_NEUTRAL;
    replay->state.right_y = ENB_PAD_STICK_NEUTRAL;

    {
        void *ini_raw = &replay->ini_vtable;
        EnbByteQueueStorage *bq = ini_raw;
        EnbByteQueueStorage_Reset(bq);
    }
    EnbMemStreamBuf_Reset(&replay->mem_stream);

    if (EnbMemStreamBuf_OpenFile(&replay->mem_stream, path, 1) == 0) {
        return 0U;
    }

    EnbTextStreamStorage_Clear(&replay->ini_vtable);
    footer_str = EnbIniParser_NextSectionHeader(&replay->ini_vtable);
    EnbName32_FormatArg(&header_name, footer_str);
    first_ch = EnbPtr_AdvanceBytesAlt(&header_name, 0);
    if (*first_ch == '\0') {
        replay->target_frame = ENB_PAD_REPLAY_FRAME_INF;
    } else if (SCE__sscanf(header_name.text, kEnbStr_FmtD, &replay->target_frame) == 1) {
        replay->active_flag = 1U;
    }

    return replay->active_flag;
}

/* 0x0015C090 */
void *EnbPadIniReplay_Construct(void *replay_raw) {
    EnbPadIniReplayView *replay = replay_raw;

    replay->vtable = kEnbPadIniReplay_Vtable;
    replay->ini_vtable = kEnbIniParser_StreamVtable;
    {
        void *ini_raw = &replay->ini_vtable;
        EnbTextStreamStorage *ts = ini_raw;
        EnbTextStreamStorage_Reset(ts);
    }
    replay->ini_vtable = kEnbPadIniStream_Vtable;
    EnbMemStreamBuf_Init(&replay->mem_stream, replay->file_buf, ENB_PAD_REPLAY_BUF_SIZE);

    replay->active_flag = 0U;
    replay->frame_count = 0;
    replay->target_frame = ENB_PAD_REPLAY_FRAME_INF;
    replay->state.buttons = 0U;
    replay->state.left_x = ENB_PAD_STICK_NEUTRAL;
    replay->state.left_y = ENB_PAD_STICK_NEUTRAL;
    replay->state.right_x = ENB_PAD_STICK_NEUTRAL;
    replay->state.right_y = ENB_PAD_STICK_NEUTRAL;

    return replay;
}
