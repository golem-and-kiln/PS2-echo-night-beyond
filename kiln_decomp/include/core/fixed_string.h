#ifndef CORE_FIXED_STRING_H
#define CORE_FIXED_STRING_H

#include "common.h"

#define ENB_FIXED_STRING_MAX_LEN 15

void *EnbString_AssignCStr(void *dst, const char *src);
const char *EnbString_CStr(const void *str_obj);
void *EnbString_Format(void *dst, const char *fmt, ...);
void EnbString_InitEmpty(void *str_obj);

#endif /* CORE_FIXED_STRING_H */
