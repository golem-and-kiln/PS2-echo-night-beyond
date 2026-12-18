#include "core/fixed_string.h"

#include <stdarg.h>

#include "game_protos.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_fixed_string_copy_cstr(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, ENB_FIXED_STRING_MAX_LEN);
        *EnbStr_AdvanceBytes(dst, ENB_FIXED_STRING_MAX_LEN) = '\0';
    } else {
        *EnbStr_AdvanceBytes(dst, 0) = '\0';
    }
}

/* 0x00147D70 */
void *EnbString_AssignCStr(void *dst, const char *src) {
    char *buf = dst;
    enb_fixed_string_copy_cstr(buf, kEnbStr_ReverbDefaultEmpty);
    enb_fixed_string_copy_cstr(buf, src);
    return buf;
}

/* 0x00147E10 */
const char *EnbString_CStr(const void *str_obj) {
    return str_obj;
}

/* 0x00147E20 */
void *EnbString_Format(void *dst, const char *fmt, ...) {
    char *buf = dst;
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(buf, ENB_FIXED_STRING_MAX_LEN + 1, fmt, args);
        *EnbStr_AdvanceBytes(buf, ENB_FIXED_STRING_MAX_LEN) = '\0';
    } else {
        *EnbStr_AdvanceBytes(buf, 0) = '\0';
    }
    va_end(args);
    return buf;
}

/* 0x00147ED0 */
void EnbString_InitEmpty(void *str_obj) {
    char *buf = str_obj;
    enb_fixed_string_copy_cstr(buf, kEnbStr_ReverbDefaultEmpty);
}
