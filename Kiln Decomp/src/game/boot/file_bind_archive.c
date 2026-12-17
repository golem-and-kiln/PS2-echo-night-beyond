#include <stdarg.h>
#include <string.h>
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "core/echo3_app_init.h"
#include "core/task_hooks_thunks.h"
#include "menu/tweaker_widgets.h"
#include "boot/file_manager.h"
#include "boot/file_bind_archive.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void EnbFileBind_RelocateField(EnbFileMetaFieldRef *field, void *base_node) {
    if (field->rel_offset != 0) {
        field->ptr = EnbPtr_AdvanceBytes(base_node, field->rel_offset);
    }
}

static void EnbFileBind_ReplaceSlashes(char *path) {
    while (*path != '\0') {
        if (*path == '/') {
            *path = '\\';
        }
        path++;
    }
}

static void EnbFileBind_AppendBounded256(char *dst, const char *suffix) {
    s32 cur_len = (s32)strlen(dst);
    s32 rem = 0xFF - cur_len;
    if (rem > 0) {
        CRT__strncpy(dst + cur_len, suffix, (u32)rem);
    }
    *EnbStr_OffsetPtr256(dst, 0xFF) = '\0';
}

static s32 EnbFileBind_BasenameOffset(const char *path) {
    const char *cur = path;
    for (;;) {
        const char *slash = strrchr(cur, '/');
        if (slash != NULL) {
            cur = slash + 1;
            continue;
        }
        const char *backslash = strrchr(cur, '\\');
        if (backslash != NULL) {
            cur = backslash + 1;
            continue;
        }
        break;
    }
    return (s32)(cur - path);
}

void EnbFileMetaTree_InitDummy(void *tree_raw) {
    EnbFileMetaTree *tree = tree_raw;
    tree->root = EnbPtr_AdvanceBytes(&kEnbFileMeta_DummyNode, 0);
}

s32 EnbFileMetaTree_CountByName(const void *tree_raw, const char *target_name) {
    const EnbFileMetaTree *tree = tree_raw;
    const EnbFileMetaNode *node = tree->root;
    s32 count = 0;
    while (node != NULL) {
        if (strcmp(node->name.str + 1, target_name) == 0) {
            count++;
        }
        node = node->next.ptr;
    }
    return count;
}

s32 EnbFileMetaTree_RelocateNodes(EnbFileMetaNode *node) {
    while (node != NULL) {
        EnbFileBind_RelocateField(&node->name, node);
        EnbFileBind_RelocateField(&node->sub_a, node);
        EnbFileBind_RelocateField(&node->sub_b, node);
        EnbFileBind_RelocateField(&node->sub_c, node);
        EnbFileBind_RelocateField(&node->next, node);
        node = node->next.ptr;
    }
    return 1;
}

void EnbFileMetaTree_BindAndRelocate(void *tree_raw, void *root_node_raw) {
    EnbFileMetaTree *tree = tree_raw;
    EnbFileMetaNode *root_node = root_node_raw;
    tree->root = EnbPtr_AdvanceBytes(&kEnbFileMeta_DummyNode, 0);
    if (root_node != NULL) {
        tree->root = root_node;
        EnbFileMetaTree_RelocateNodes(tree->root);
    }
}

const char *EnbFileIni_GetDataEntryStr(void *ini_parser, const char *section, s32 index) {
    char key_buf[8];
    CRT__strncpy(key_buf, kEnbStr_EmptyName8, 7U);
    *EnbStr_Advance8(key_buf, 7) = '\0';
    EnbFileIni_FormatKey8(key_buf, kEnbStr_DATA_d, index);
    return EnbIniParser_GetEntryString(ini_parser, NULL, section, key_buf);
}

char *EnbFileIni_FormatKey8(char *out_buf, const char *fmt, ...) {
    if (fmt != NULL) {
        va_list args;
        va_start(args, fmt);
        SCE__vsnprintf(out_buf, 8, fmt, args);
        va_end(args);
        *EnbStr_Advance8(out_buf, 7) = '\0';
    } else {
        *EnbStr_Advance8(out_buf, 0) = '\0';
    }
    return out_buf;
}

s32 EnbFileIni_GetDataNum(void *ini_parser_raw, const char *section) {
    EnbIniTextParser *ini_parser = ini_parser_raw;
    return EnbIniParser_GetS32(ini_parser, section, kEnbStr_DATANUM);
}

void EnbFileIni_LoadFromActiveFs(void *parser_raw, const char *path) {
    EnbIniTextParser *parser = parser_raw;
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    EnbByteQueueStorage_Reset(&parser->stream.byte_queue);
    fs->vtable->load_file(fs, &parser->tail_buf, path, 1);
}

void EnbIniTextParser_ResetCursor(void *parser_raw) {
    EnbIniTextParser *parser = parser_raw;
    parser->status_word = 0U;
}

void EnbIniTextParser_UnreadByte(EnbIniTextParser *parser, s8 ch) {
    if ((s32)parser->status_word > 0) {
        parser->status_word -= 1U;
        s8 *buf = parser->tail_buf.data;
        buf[parser->status_word] = ch;
    }
}

s32 EnbIniTextParser_ReadByte(EnbIniTextParser *parser) {
    u32 pos = parser->status_word;
    if (pos >= (u32)parser->tail_buf.size) {
        return -1;
    }
    const s8 *buf = parser->tail_buf.data;
    parser->status_word = pos + 1U;
    return (s32)buf[pos];
}

u32 EnbIniTextParser_GetCursor(const EnbIniTextParser *parser) {
    return parser->status_word;
}

void EnbIniTextParser_SetCursor(EnbIniTextParser *parser, u32 new_pos) {
    u32 zero = 0U;
    u32 max_len = (u32)parser->tail_buf.size;
    parser->status_word = *EnbMath_ClampU32Ptr(&zero, &new_pos, &max_len);
}

s32 EnbIniTextParser_ReadLine(EnbIniTextParser *parser, char *out_buf, s32 max_len) {
    if (max_len <= 0) {
        return 0;
    }

    s32 out_len = 0;
    while (out_len < max_len - 1) {
        s32 ch = EnbIniTextParser_ReadByte(parser);
        if (ch == '\r') {
            s32 next = EnbIniTextParser_ReadByte(parser);
            if (next != '\n') {
                EnbIniTextParser_UnreadByte(parser, (s8)ch);
            }
            break;
        }
        if (ch == '\n') {
            break;
        }
        if (ch == -1) {
            if (out_len == 0) {
                return 0;
            }
            break;
        }

        out_buf[out_len] = (char)ch;
        if (EnbChar_IsShiftJisLead((u8)ch) != 0) {
            if (out_len >= max_len - 2) {
                break;
            }
            out_len++;
            out_buf[out_len] = (char)EnbIniTextParser_ReadByte(parser);
        }
        out_len++;
    }

    out_buf[out_len] = '\0';
    return out_len + 1;
}

s32 EnbChar_IsShiftJisLead(u8 ch) {
    u32 b = (u32)ch & 0xFFU;
    if ((b >= 0x81U && b < 0xA0U) || (b >= 0xE0U && b < 0xEBU)) {
        return 1;
    }
    return 0;
}

s32 EnbIniParser_OpenFile(EnbIniTextParser *parser, const char *path, s32 flags) {
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    EnbByteQueueStorage_Reset(&parser->stream.byte_queue);
    return fs->vtable->load_file(fs, &parser->tail_buf, path, flags);
}

const char *EnbPath_StripExtension(const char *path) {
    return strrchr(path, '.');
}

void EnbPath_RemoveExtensionInPlace(char *path) {
    const char *dot = strrchr(path, '.');
    if (dot != NULL) {
        char stem[256];
        const char *src = path;
        s32 len = 0;
        while (src != dot) {
            stem[len] = *src++;
            len++;
            if (len >= 0xFF) {
                break;
            }
        }
        stem[len] = '\0';
        EnbTweakerProp_FormatLabel(path, stem);
    }
}

void EnbFilePath_ResolveDeviceAndCase(char *out_buf, s32 device_idx, const char *rel_path) {
    const char *prefix = EnbFile_AdvanceStr128(gEnbGp_State_49, device_idx);
    EnbTweakerProp_FormatLabel(out_buf, kEnbStr_s_s_2, prefix, rel_path);

    if (SCE__strncasecmp(out_buf, kEnbFileStr_CdromPrefix, 5) == 0) {
        EnbFileBind_ReplaceSlashes(out_buf);
        EnbFileBind_AppendBounded256(out_buf, kEnbFileStr_CdVersionSuffix);
        char *first_slash = strchr(out_buf, '\\');
        if (first_slash != NULL) {
            SCE__strupr(first_slash + 1);
        }
    }

    u32 mode = kEnbFile_DeviceModeMap[device_idx];
    const s8 *bnd_flag = EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0);
    if (mode == 1U || (mode == 2U && *bnd_flag != 0)) {
        EnbFileBind_ReplaceSlashes(out_buf);
    }
}

const char *EnbPath_GetFileName(const char *path) {
    return path + EnbFileBind_BasenameOffset(path);
}

void EnbPath_SetExtension(char *path, const char *new_ext) {
    EnbPath_RemoveExtensionInPlace(path);
    if (new_ext != NULL && new_ext[0] == '.') {
        EnbFileBind_AppendBounded256(path, new_ext);
    } else {
        EnbFileBind_AppendBounded256(path, kEnbFileStr_Dot);
        if (new_ext != NULL) {
            EnbFileBind_AppendBounded256(path, new_ext);
        } else {
            *EnbStr_OffsetPtr256(path, 0) = '\0';
        }
    }
}

void EnbPath_StripFileName(char *path) {
    path[EnbFileBind_BasenameOffset(path)] = '\0';
}

const char *EnbPathStatic_Format(char *scratch_buf, s32 flags, const char *fmt, ...) {
    char formatted_rel[256];
    *EnbStr_OffsetPtr256(scratch_buf, 0) = '\0';
    *EnbStr_OffsetPtr256(formatted_rel, 0) = '\0';

    if (fmt != NULL) {
        va_list args;
        va_start(args, fmt);
        SCE__vsnprintf(formatted_rel, 0x100, fmt, args);
        va_end(args);
        *EnbStr_OffsetPtr256(formatted_rel, 0xFF) = '\0';
    } else {
        *EnbStr_OffsetPtr256(formatted_rel, 0) = '\0';
    }

    EnbFilePath_ResolveDeviceAndCase(scratch_buf, flags, formatted_rel);
    return scratch_buf;
}
