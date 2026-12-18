/* INI text-stream section scanner, key/value parser, and typed field accessors. */

#include <stdarg.h>
#include <string.h>

#include "core/ini_line_parser.h"
#include "globals.h"
#include "game_protos.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static s32 enb_ini_is_sjis_lead(u8 ch) {
    return ((ch >= 0x81U && ch < 0xA0U) || (ch >= 0xE0U && ch < 0xEBU)) ? 1 : 0;
}

static s32 enb_ini_is_space_tab(char ch) {
    return (ch == ' ' || ch == '\t') ? 1 : 0;
}

static void enb_ini_strip_comment(char *line_buf) {
    s32 i;
    if (line_buf == NULL) {
        return;
    }
    for (i = 0; line_buf[i] != '\0'; i++) {
        if (line_buf[i] == '#' || (line_buf[i] == '/' && line_buf[i + 1] == '/')) {
            line_buf[i] = '\0';
            break;
        }
    }
}

static s32 enb_ini_read_next_clean_line(EnbIniParserView *view) {
    s32 n;
    view->line_num_08 += 1;
    view->saved_pos_04 = (view->vtable != NULL && view->vtable->tell_pos != NULL)
        ? view->vtable->tell_pos(view)
        : 0;
    n = (view->vtable != NULL && view->vtable->read_bytes != NULL)
        ? view->vtable->read_bytes(view, view->line_buf, (s32)sizeof(view->line_buf))
        : 0;
    if (n == 0) {
        return 0;
    }
    if (view->line_buf[0] != '\0') {
        enb_ini_strip_comment(view->line_buf);
    }
    return 1;
}

static void enb_ini_format_section(char *dst, s32 cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    SCE__vsnprintf(dst, cap, fmt, ap);
    va_end(ap);
}

static s32 enb_ini_find_section_vlist(EnbIniTextParser *parser, const char *fmt, va_list ap) {
    void *raw = parser;
    EnbIniParserView *view = raw;
    char target_buf[0x100];
    size_t target_len;
    const char *sec_name;

    if (fmt == NULL) {
        return 0;
    }
    SCE__vsnprintf(target_buf, (s32)sizeof(target_buf), fmt, ap);
    target_buf[sizeof(target_buf) - 1U] = '\0';
    target_len = strlen(target_buf);

    sec_name = EnbIniParser_NextSectionHeader(parser);
    while (sec_name != NULL) {
        if (strncmp(sec_name, target_buf, target_len) == 0 && view->section_name[target_len] == '\0') {
            return 1;
        }
        sec_name = EnbIniParser_NextSectionHeader(parser);
    }
    return 0;
}

static s32 enb_ini_find_section_str(EnbIniTextParser *parser, const char *name) {
    void *raw = parser;
    EnbIniParserView *view = raw;
    size_t name_len;
    const char *sec_name;

    if (name == NULL) {
        return 0;
    }
    name_len = strlen(name);
    sec_name = EnbIniParser_NextSectionHeader(parser);
    while (sec_name != NULL) {
        if (strncmp(sec_name, name, name_len) == 0 && view->section_name[name_len] == '\0') {
            return 1;
        }
        sec_name = EnbIniParser_NextSectionHeader(parser);
    }
    return 0;
}

static s32 enb_ini_parse_s32_key(EnbIniTextParser *parser, s32 default_val, const char *key) {
    const char *val_str = EnbIniParser_GetString(parser, NULL, key);
    s32 parsed = 0;

    if (val_str != NULL && SCE__sscanf(val_str, kEnbIni_FmtInt, &parsed) > 0) {
        return parsed;
    }
    return default_val;
}

/* 0x00186770 */
const void *EnbIniParser_GetTypeInfo(void) {
    return kEnbIniParser_TypeInfo;
}

/* 0x00186780 */
char *EnbIniParser_ExtractSectionTag(void *parser_raw, char *line_buf) {
    s32 len;
    s32 i;
    s32 open_idx = -1;
    s32 close_idx = -1;
    char *scan;
    (void)parser_raw;

    if (line_buf == NULL) {
        return NULL;
    }

    scan = line_buf;
    while (enb_ini_is_space_tab(*scan) != 0) {
        scan++;
    }
    if (scan != line_buf) {
        CRT__strcpy(line_buf, scan);
    }

    len = (s32)strlen(line_buf);
    for (i = len - 1; i > 0 && enb_ini_is_space_tab(line_buf[i]) != 0; i--) {
        line_buf[i] = '\0';
    }

    i = 0;
    while (line_buf[i] != '\0') {
        if (line_buf[i] == '[') {
            open_idx = i;
            break;
        }
        if (enb_ini_is_sjis_lead((u8)line_buf[i]) != 0 && line_buf[i + 1] != '\0') {
            i += 2;
        } else {
            i += 1;
        }
    }

    i = 0;
    while (line_buf[i] != '\0') {
        if (line_buf[i] == ']') {
            close_idx = i;
            break;
        }
        if (enb_ini_is_sjis_lead((u8)line_buf[i]) != 0 && line_buf[i + 1] != '\0') {
            i += 2;
        } else {
            i += 1;
        }
    }

    if (open_idx >= 0 && close_idx > 0 && open_idx < close_idx) {
        line_buf[close_idx] = '\0';
        return &line_buf[open_idx + 1];
    }
    return NULL;
}

/* 0x001869D0 */
s32 EnbIniParser_NextKeyValueLine(EnbIniTextParser *parser, char **out_key, char **out_val) {
    void *raw = parser;
    EnbIniParserView *view = raw;

    while (enb_ini_read_next_clean_line(view) != 0) {
        s32 eq_idx = -1;
        s32 i = 0;
        char *eq_after;
        char *trim_end;

        if (EnbIniParser_ExtractSectionTag(view, view->line_buf) != NULL) {
            if (view->vtable != NULL && view->vtable->seek_pos != NULL) {
                view->vtable->seek_pos(view, view->saved_pos_04);
            }
            return 0;
        }

        while (view->line_buf[i] != '\0') {
            if (view->line_buf[i] == '=') {
                eq_idx = i;
                break;
            }
            if (enb_ini_is_sjis_lead((u8)view->line_buf[i]) != 0 && view->line_buf[i + 1] != '\0') {
                i += 2;
            } else {
                i += 1;
            }
        }
        if (eq_idx < 0) {
            continue;
        }

        *out_key = view->line_buf;
        view->line_buf[eq_idx] = '\0';
        trim_end = &view->line_buf[eq_idx - 1];
        while (trim_end > view->line_buf && enb_ini_is_space_tab(*trim_end) != 0) {
            *trim_end = '\0';
            trim_end--;
        }

        eq_after = &view->line_buf[eq_idx + 1];
        while (enb_ini_is_space_tab(*eq_after) != 0) {
            eq_after++;
        }
        if (eq_after != &view->line_buf[eq_idx + 1]) {
            CRT__strcpy(&view->line_buf[eq_idx + 1], eq_after);
        }
        *out_val = &view->line_buf[eq_idx + 1];
        return 1;
    }

    return 0;
}

/* 0x00186C80 */
const char *EnbIniParser_FindKeyInSection(EnbIniTextParser *parser, const char *key) {
    void *raw = parser;
    EnbIniParserView *view = raw;
    size_t key_len;
    char *found_key = NULL;
    char *found_val = NULL;

    if (view->has_section_10c == 0U || key == NULL) {
        return NULL;
    }

    if (view->vtable != NULL && view->vtable->seek_pos != NULL) {
        view->vtable->seek_pos(view, view->sec_stream_pos_114);
    }
    view->saved_pos_04 = view->sec_stream_pos_114;
    view->line_num_08 = view->sec_line_num_110;

    if (enb_ini_read_next_clean_line(view) == 0) {
        return NULL;
    }

    key_len = strlen(key);
    while (EnbIniParser_NextKeyValueLine(parser, &found_key, &found_val) != 0) {
        if (strncmp(found_key, key, key_len) == 0 && found_key[key_len] == '\0') {
            return found_val;
        }
    }
    return NULL;
}

/* 0x00186E10 */
const char *EnbIniParser_NextSectionHeader(void *parser_raw) {
    void *raw = parser_raw;
    EnbIniParserView *view = raw;

    while (enb_ini_read_next_clean_line(view) != 0) {
        const char *tag = EnbIniParser_ExtractSectionTag(view, view->line_buf);
        if (tag != NULL) {
            view->has_section_10c = 1U;
            view->sec_line_num_110 = view->line_num_08;
            view->sec_stream_pos_114 = view->saved_pos_04;
            CRT__strncpy(view->section_name, tag, sizeof(view->section_name));
            view->section_name[sizeof(view->section_name) - 1U] = '\0';
            return view->section_name;
        }
    }
    return NULL;
}

/* 0x00186F30 */
s32 EnbIniParser_FindSectionFormatted(EnbIniTextParser *parser, const char *fmt, ...) {
    va_list ap;
    s32 matched;

    va_start(ap, fmt);
    matched = enb_ini_find_section_vlist(parser, fmt, ap);
    va_end(ap);
    return matched;
}

/* 0x00187000 */
s32 EnbIniParser_SelectSection(EnbIniTextParser *parser, const char *fmt, s32 index) {
    void *raw = parser;
    EnbIniParserView *view = raw;
    char target_buf[0x100];
    size_t target_len;
    const char *sec_name;

    if (fmt == NULL) {
        return 0;
    }
    enb_ini_format_section(target_buf, (s32)sizeof(target_buf), fmt, index);
    target_buf[sizeof(target_buf) - 1U] = '\0';
    target_len = strlen(target_buf);

    if (view->has_section_10c != 0U) {
        if (view->vtable != NULL && view->vtable->seek_pos != NULL) {
            view->vtable->seek_pos(view, view->sec_stream_pos_114);
        }
        view->saved_pos_04 = view->sec_stream_pos_114;
        view->line_num_08 = view->sec_line_num_110;
    }

    sec_name = EnbIniParser_NextSectionHeader(parser);
    while (sec_name != NULL) {
        if (strncmp(sec_name, target_buf, target_len) == 0 && view->section_name[target_len] == '\0') {
            return 1;
        }
        sec_name = EnbIniParser_NextSectionHeader(parser);
    }

    if (view->vtable != NULL && view->vtable->seek_pos != NULL) {
        view->vtable->seek_pos(view, 0);
    }
    view->saved_pos_04 = 0;
    view->line_num_08 = 0;
    view->has_section_10c = 0U;

    return enb_ini_find_section_str(parser, target_buf);
}

/* 0x00187100 */
f32 EnbIniParser_GetF32(EnbIniTextParser *parser, const char *section, const char *key, f32 default_val) {
    const char *lookup_key = (section != NULL) ? section : key;
    const char *val_str = EnbIniParser_GetString(parser, NULL, lookup_key);
    f32 parsed = 0.0f;

    if (val_str != NULL && SCE__sscanf(val_str, kEnbIni_FmtFloat, &parsed) > 0) {
        return parsed;
    }
    return default_val;
}

/* 0x00187160 */
u8 EnbIniParser_GetU8(EnbIniTextParser *parser, const char *section, const char *key) {
    union {
        const char *str;
        sptr val;
    } def_arg;
    def_arg.str = section;
    return (u8)enb_ini_parse_s32_key(parser, (s32)def_arg.val, key);
}

/* 0x001871C0 */
s32 EnbIniParser_GetS32(EnbIniTextParser *parser, const char *section, const char *key) {
    void *raw = parser;
    EnbIniParserView *view = raw;

    if (section != NULL && EnbIniParser_SelectSection(parser, section, 0) != 0) {
        return enb_ini_parse_s32_key(parser, 0, key);
    }
    if (section == NULL && view->has_section_10c != 0U) {
        return enb_ini_parse_s32_key(parser, 0, key);
    }
    return 0;
}

/* 0x00187220 */
const char *EnbIniParser_GetString(EnbIniTextParser *parser, const char *section, const char *key) {
    const char *found = EnbIniParser_FindKeyInSection(parser, key);
    return (found != NULL) ? found : section;
}

/* 0x00187250 */
const char *EnbIniParser_GetEntryString(void *ini_parser, const char *section, const char *sub, const char *key) {
    EnbIniTextParser *parser = ini_parser;

    if (EnbIniParser_SelectSection(parser, sub, 0) != 0) {
        return EnbIniParser_GetString(parser, section, key);
    }
    return section;
}
