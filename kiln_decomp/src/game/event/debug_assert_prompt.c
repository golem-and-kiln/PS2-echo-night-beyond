#include "event/debug_assert_prompt.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"
#include <stdarg.h>

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

s32 EnbDebug_AssertPrompt(const char *file, s32 line, const char *fmt, ...) {
    char header_buf[0x400];
    char msg_buf[0x400];
    va_list args;
    const void *fmt_raw = kEnbRoData_Table_2022;
    const char *header_fmt = fmt_raw;
    void *app_raw = &gEnbScene_TaskVm;
    const char *empty_str = kEnbOverlayButton_EmptyStr;
    u32 btn_mask;

    if (empty_str != NULL) {
        CRT__strncpy(header_buf, empty_str, 0x3FF);
        *EnbStr_Advance1024(header_buf, 0x3FF) = '\0';
        CRT__strncpy(msg_buf, empty_str, 0x3FF);
        *EnbStr_Advance1024(msg_buf, 0x3FF) = '\0';
    } else {
        *EnbStr_Advance1024(header_buf, 0) = '\0';
        *EnbStr_Advance1024(msg_buf, 0) = '\0';
    }

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(msg_buf, 0x400, fmt, args);
        *EnbStr_Advance1024(msg_buf, 0x3FF) = '\0';
    } else {
        *EnbStr_Advance1024(msg_buf, 0) = '\0';
    }
    va_end(args);

    EnbStr_Format1024(header_buf, header_fmt, file, line, msg_buf);
    btn_mask = EnbEcho3App_PollDebugBreak(app_raw, header_buf, 0x6000U);
    return ((btn_mask & 0x2000U) != 0U) ? 1 : 0;
}

char *EnbStr_Format1024(char *out_buf, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(out_buf, 0x400, fmt, args);
        *EnbStr_Advance1024(out_buf, 0x3FF) = '\0';
    } else {
        *EnbStr_Advance1024(out_buf, 0) = '\0';
    }
    va_end(args);
    return out_buf;
}
