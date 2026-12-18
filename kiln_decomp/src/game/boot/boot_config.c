/* Boot configuration, INI loader, and command-line argument parser. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "boot/boot_config.h"

static void enb_copy_str128_pad(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x7F);
        *EnbStr_Advance128(dst, 0x7F) = '\0';
    } else {
        *EnbStr_Advance128(dst, 0) = '\0';
    }
}

static void enb_copy_str64_pad(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x3F);
        *EnbStr_OffsetPtr(dst, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(dst, 0) = '\0';
    }
}

static void enb_copy_str32_pad(char *dst, const char *src) {
    char *nul;

    if (src != NULL) {
        CRT__strncpy(dst, src, 0x1F);
        nul = Crt_InternalHelper_091(dst, 0x1F);
    } else {
        nul = Crt_InternalHelper_091(dst, 0);
    }
    *nul = '\0';
}

static void enb_copy_str8_pad(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x7);
        *EnbStr_Advance8(dst, 0x7) = '\0';
    } else {
        *EnbStr_Advance8(dst, 0) = '\0';
    }
}

static const char *enb_read_trimmed_cursor_arg(const EnbAppArgCursor *cursor) {
    const char *val;

    if (cursor->index < cursor->argc) {
        val = cursor->argv[cursor->index];
        if (val != NULL && (*val == '/' || *val == '-')) {
            val++;
        }
    } else {
        val = kEnbStr_EmptyArg;
    }
    return val;
}

/* 0x00138400 */
void EnbBootConfig_Shutdown(EnbBootConfig *cfg) {
    void *raw = cfg;
    EnbBootConfigView *view = raw;
    char *img = EnbPtr_AdvanceBytes(view->img_path, 0);
    char *replay = EnbPtr_AdvanceBytes(view->replay_path, 0);
    char *binder = EnbPtr_AdvanceBytes(view->binder_path, 0);
    char *ads = EnbPtr_AdvanceBytesAlt(view->ads_enable_str, 0);

    *img = '\0';
    *replay = '\0';
    *binder = '\0';
    *ads = '\0';
}

/* 0x00138450 */
s32 EnbBootConfig_Init(EnbBootConfig *cfg) {
    void *raw = cfg;
    EnbBootConfigView *view = raw;
    s32 i;

    view->pad_id = 0;
    *EnbStr_Advance128(view->img_path, 0) = '\0';
    *EnbStr_Advance128(view->replay_path, 0) = '\0';

    for (i = 0; i < 13; i++) {
        char *dst = EnbBootConfig_GetDataPath(view->data_paths, i);
        enb_copy_str128_pad(dst, kEnbBoot_PathDefaults[i].default_path);
    }

    enb_copy_str32_pad(view->ads_enable_str, kEnbStr_ON);
    enb_copy_str128_pad(view->binder_path, kEnbStr_EN3_BND_1);
    enb_copy_str128_pad(view->user_name, kEnbStr_murak_c2g);
    enb_copy_str32_pad(view->version_str, kEnbStr_DEBUG);
    return 0;
}

/* 0x001385B0 */
void EnbBootConfig_LoadIni(EnbBootConfig *cfg, const char *ini_path) {
    void *raw = cfg;
    EnbBootConfigView *view = raw;
    EnbBootIniTextParser ini;
    s32 i;
    const char *binder_val;
    const char *ads_val;
    const char *ver_val;

    ini.head.parser.stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbTextStreamStorage_Reset(&ini.head.parser.stream.text_stream);
    ini.head.parser.stream.text_stream.vtable_word = (u32)(uptr)&kEnbBootIniParser_Vtable;

    EnbMemStreamBuf_Init(&ini.mem_stream, ini.head.raw.file_buf, 0x400);
    EnbByteQueueStorage_Reset(&ini.head.parser.stream.byte_queue);
    EnbMemStreamBuf_Reset(&ini.mem_stream);

    if (EnbMemStreamBuf_OpenFile(&ini.mem_stream, ini_path, 1) != 0) {
        EnbTextStreamStorage_Clear(&ini.head.parser.stream.text_stream);
    }

    EnbIniParser_SelectSection(&ini.head.parser, kEnbStr_PATH, 0);
    for (i = 0; i < 13; i++) {
        const char *path_val = EnbIniParser_GetString(
            &ini.head.parser,
            kEnbBoot_PathDefaults[i].default_path,
            kEnbBoot_PathDefaults[i].key);
        char *dst = EnbBootConfig_GetDataPath(view->data_paths, i);
        enb_copy_str128_pad(dst, path_val);
    }

    binder_val = EnbIniParser_GetString(&ini.head.parser, kEnbStr_EN3_BND_1, kEnbStr_BINDER);
    enb_copy_str128_pad(view->binder_path, binder_val);

    ads_val = EnbIniParser_GetString(&ini.head.parser, kEnbStr_ON, kEnbStr_ADS_ENABLE);
    enb_copy_str32_pad(view->ads_enable_str, ads_val);

    ver_val = EnbIniParser_GetString(&ini.head.parser, kEnbStr_DEBUG, kEnbStr_VERSION);
    enb_copy_str32_pad(view->version_str, ver_val);

    ini.head.parser.stream.text_stream.vtable_word = (u32)(uptr)&kEnbBootIniParser_Vtable;
    EnbByteQueueStorage_Reset(&ini.head.parser.stream.byte_queue);
    EnbMemStreamBuf_Reset(&ini.mem_stream);
    ini.mem_stream.vtable = &kEnbDebugToggleItem_Vtable;
    ini.mem_stream.vtable->slot_10(&ini.mem_stream);
    ini.head.parser.stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbByteQueueStorage_Reset(&ini.head.parser.stream.byte_queue);
}

/* 0x00138840 */
void *EnbBootIniParser_Destroy(void *self_raw, s16 delete_flag) {
    EnbBootIniTextParser *ini = self_raw;

    if (ini != NULL) {
        ini->head.parser.stream.text_stream.vtable_word = (u32)(uptr)&kEnbBootIniParser_Vtable;
        EnbByteQueueStorage_Reset(&ini->head.parser.stream.byte_queue);
        EnbMemStreamBuf_Reset(&ini->mem_stream);
        ini->mem_stream.vtable = &kEnbDebugToggleItem_Vtable;
        ini->mem_stream.vtable->slot_10(&ini->mem_stream);
        ini->head.parser.stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
        EnbByteQueueStorage_Reset(&ini->head.parser.stream.byte_queue);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(ini);
        }
    }
    return ini;
}

/* 0x001388F0 */
s32 EnbBootConfig_ParseArgs(EnbBootConfig *cfg, EnbAppArgBlock *arg_block) {
    void *cfg_raw = cfg;
    void *arg_raw = arg_block;
    EnbBootConfigView *cfg_view = cfg_raw;
    EnbAppArgBlockView *arg_view = arg_raw;
    const char *user_ptr;
    const char *cnf_ptr;

    SCE__sscanf(arg_view->pad_id_str, kEnbStr_FmtD, &cfg_view->pad_id);
    CRT__strcpy(cfg_view->img_path, arg_view->img_path);
    CRT__strcpy(cfg_view->replay_path, arg_view->replay_path);

    user_ptr = EnbPtr_AdvanceBytes(arg_view->user_name, 0);
    if (user_ptr[0] != '\0') {
        CRT__strcpy(cfg_view->user_name, arg_view->user_name);
    } else {
        CRT__strncpy(cfg_view->user_name, kEnbStr_murak_c2g, 0x7F);
        *EnbStr_Advance128(cfg_view->user_name, 0x7F) = '\0';
    }

    cnf_ptr = EnbPtr_AdvanceBytes(arg_view->cnf_path, 0);
    if (cnf_ptr[0] != '\0') {
        EnbBootConfig_LoadIni(cfg, arg_view->cnf_path);
    }
    return 0;
}

/* 0x001389C0 */
void *EnbAppArgBlock_Construct(void *arg_block_raw) {
    EnbAppArgBlockView *view = arg_block_raw;

    enb_copy_str64_pad(view->padrec_path, kEnbStr_EmptyBootStr);
    enb_copy_str128_pad(view->cnf_path, kEnbStr_EmptyBootStr);
    enb_copy_str128_pad(view->img_path, kEnbStr_EmptyBootStr);
    enb_copy_str128_pad(view->replay_path, kEnbStr_EmptyBootStr);
    enb_copy_str8_pad(view->pad_id_str, kEnbStr_EmptyBootStr);
    enb_copy_str128_pad(view->user_name, kEnbStr_EmptyBootStr);
    return view;
}

/* 0x00138AC0 */
s32 EnbAppArgBlock_OnUserArg(void *arg_block_raw, void *cursor_raw) {
    EnbAppArgBlockView *view = arg_block_raw;
    const EnbAppArgCursor *cursor = cursor_raw;

    enb_copy_str128_pad(view->user_name, enb_read_trimmed_cursor_arg(cursor));
    return 1;
}

/* 0x00138BA0 */
s32 EnbAppArgBlock_OnReplayArg(void *arg_block_raw, void *cursor_raw) {
    EnbAppArgBlockView *view = arg_block_raw;
    const EnbAppArgCursor *cursor = cursor_raw;

    enb_copy_str128_pad(view->replay_path, enb_read_trimmed_cursor_arg(cursor));
    return 1;
}

/* 0x00138C80 */
s32 EnbAppArgBlock_OnImgArg(void *arg_block_raw, void *cursor_raw) {
    EnbAppArgBlockView *view = arg_block_raw;
    const EnbAppArgCursor *cursor = cursor_raw;

    enb_copy_str128_pad(view->img_path, enb_read_trimmed_cursor_arg(cursor));
    return 1;
}

/* 0x00138D60 */
s32 EnbAppArgBlock_OnPadIdArg(void *arg_block_raw, void *cursor_raw) {
    EnbAppArgBlockView *view = arg_block_raw;
    const EnbAppArgCursor *cursor = cursor_raw;

    enb_copy_str8_pad(view->pad_id_str, enb_read_trimmed_cursor_arg(cursor));
    return 1;
}

/* 0x00138E40 */
s32 EnbAppArgBlock_OnCnfArg(void *arg_block_raw, void *cursor_raw) {
    EnbAppArgBlockView *view = arg_block_raw;
    const EnbAppArgCursor *cursor = cursor_raw;

    enb_copy_str128_pad(view->cnf_path, enb_read_trimmed_cursor_arg(cursor));
    return 1;
}

/* 0x00138F20 */
s32 EnbAppArgBlock_OnPadRecArg(void *arg_block_raw, void *cursor_raw) {
    EnbAppArgBlockView *view = arg_block_raw;
    const EnbAppArgCursor *cursor = cursor_raw;

    enb_copy_str64_pad(view->padrec_path, enb_read_trimmed_cursor_arg(cursor));
    return 1;
}

/* 0x00139000 */
s32 EnbAppArgBlock_ParseOption(void *arg_block_raw, void *cursor_raw) {
    EnbAppArgCursor *cursor = cursor_raw;
    const char *arg;
    u32 i;

    if (cursor->index >= cursor->argc) {
        return 0;
    }

    arg = cursor->argv[cursor->index];
    if (*arg != '/' && *arg != '-') {
        return 0;
    }

    for (i = 0; i < 6U; i++) {
        const char *opt_name = enb_read_trimmed_cursor_arg(cursor);
        if (strcmp(opt_name, gEnbAppArg_OptionTable[i].name) == 0) {
            cursor->index++;
            return gEnbAppArg_OptionTable[i].handler.fn(arg_block_raw, cursor);
        }
    }
    return 1;
}

/* 0x00139180 */
s32 EnbAppArgBlock_ParseCmdLine(void *arg_block_raw, s32 argc, char **argv) {
    EnbAppArgBlockView *view = arg_block_raw;
    EnbAppArgCursor cursor;

    EnbAppArgBlock_Construct(view);
    cursor.argc = argc;
    cursor.argv = argv;
    cursor.index = 1;

    while (cursor.index < cursor.argc) {
        const void *vt_raw = view->vtable;
        const EnbAppArgVtable *vtable = vt_raw;
        if (vtable->parse_option(view, &cursor) == 0) {
            return 0;
        }
        cursor.index++;
    }
    return 1;
}

/* 0x00139240 */
s32 EnbBootIniParser_Read(void *self_raw, void *dst_buf, s32 len) {
    EnbBootIniTextParser *ini = self_raw;
    return EnbMemStreamBuf_Read(&ini->mem_stream, dst_buf, len);
}

/* 0x00139250 */
s32 EnbBootIniParser_Seek(void *self_raw, s32 pos) {
    EnbBootIniTextParser *ini = self_raw;
    return EnbMemStreamBuf_Seek(&ini->mem_stream, pos);
}

/* 0x00139260 */
s32 EnbBootIniParser_Tell(const void *self_raw) {
    const EnbBootIniTextParser *ini = self_raw;
    return ini->mem_stream.pos_08;
}

/* 0x00139270 */
void *EnbBootConfig_GetDataPath(void *base, s32 index) {
    char *bytes = base;
    return bytes + (index << 7);
}
