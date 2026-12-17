#ifndef EVENT_DEBUG_ASSERT_PROMPT_H
#define EVENT_DEBUG_ASSERT_PROMPT_H

#include "common.h"

s32 EnbDebug_AssertPrompt(const char *file, s32 line, const char *fmt, ...);
char *EnbStr_Format1024(char *out_buf, const char *fmt, ...);

#endif /* EVENT_DEBUG_ASSERT_PROMPT_H */
