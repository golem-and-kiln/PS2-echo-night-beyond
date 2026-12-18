#ifndef BOOT_FILE_BIND_ARCHIVE_H
#define BOOT_FILE_BIND_ARCHIVE_H

#include "types/all_types.h"

void EnbFileMetaTree_InitDummy(void *tree_raw);
s32 EnbFileMetaTree_CountByName(const void *tree_raw, const char *target_name);
s32 EnbFileMetaTree_RelocateNodes(EnbFileMetaNode *node);
void EnbFileMetaTree_BindAndRelocate(void *tree_raw, void *root_node_raw);
const char *EnbFileIni_GetDataEntryStr(void *ini_parser, const char *section, s32 index);
char *EnbFileIni_FormatKey8(char *out_buf, const char *fmt, ...);
s32 EnbFileIni_GetDataNum(void *ini_parser_raw, const char *section);
void EnbFileIni_LoadFromActiveFs(void *parser_raw, const char *path);
void EnbIniTextParser_ResetCursor(void *parser_raw);
void EnbIniTextParser_UnreadByte(EnbIniTextParser *parser, s8 ch);
s32 EnbIniTextParser_ReadByte(EnbIniTextParser *parser);
u32 EnbIniTextParser_GetCursor(const EnbIniTextParser *parser);
void EnbIniTextParser_SetCursor(EnbIniTextParser *parser, u32 new_pos);
s32 EnbIniTextParser_ReadLine(EnbIniTextParser *parser, char *out_buf, s32 max_len);
s32 EnbChar_IsShiftJisLead(u8 ch);
s32 EnbIniParser_OpenFile(EnbIniTextParser *parser, const char *path, s32 flags);
const char *EnbPath_StripExtension(const char *path);
void EnbPath_RemoveExtensionInPlace(char *path);
void EnbFilePath_ResolveDeviceAndCase(char *out_buf, s32 device_idx, const char *rel_path);
const char *EnbPath_GetFileName(const char *path);
void EnbPath_SetExtension(char *path, const char *new_ext);
void EnbPath_StripFileName(char *path);
const char *EnbPathStatic_Format(char *scratch_buf, s32 flags, const char *fmt, ...);

#endif /* BOOT_FILE_BIND_ARCHIVE_H */
