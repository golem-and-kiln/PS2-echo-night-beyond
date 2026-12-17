#ifndef CORE_INI_LINE_PARSER_H
#define CORE_INI_LINE_PARSER_H

#include "common.h"
#include "types/all_types.h"

const void *EnbIniParser_GetTypeInfo(void);
char *EnbIniParser_ExtractSectionTag(void *parser_raw, char *line_buf);
s32 EnbIniParser_NextKeyValueLine(EnbIniTextParser *parser, char **out_key, char **out_val);
const char *EnbIniParser_FindKeyInSection(EnbIniTextParser *parser, const char *key);
const char *EnbIniParser_NextSectionHeader(void *parser_raw);
s32 EnbIniParser_FindSectionFormatted(EnbIniTextParser *parser, const char *fmt, ...);
s32 EnbIniParser_SelectSection(EnbIniTextParser *parser, const char *fmt, s32 index);
f32 EnbIniParser_GetF32(EnbIniTextParser *parser, const char *section, const char *key, f32 default_val);
u8 EnbIniParser_GetU8(EnbIniTextParser *parser, const char *section, const char *key);
s32 EnbIniParser_GetS32(EnbIniTextParser *parser, const char *section, const char *key);
const char *EnbIniParser_GetString(EnbIniTextParser *parser, const char *section, const char *key);
const char *EnbIniParser_GetEntryString(void *ini_parser, const char *section, const char *sub, const char *key);

#endif /* CORE_INI_LINE_PARSER_H */
