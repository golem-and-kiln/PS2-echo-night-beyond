#ifndef BOOT_BOOT_CONFIG_H
#define BOOT_BOOT_CONFIG_H

#include "common.h"
#include "types/all_types.h"

void EnbBootConfig_Shutdown(EnbBootConfig *cfg);
s32 EnbBootConfig_Init(EnbBootConfig *cfg);
void EnbBootConfig_LoadIni(EnbBootConfig *cfg, const char *ini_path);
void *EnbBootIniParser_Destroy(void *self_raw, s16 delete_flag);
s32 EnbBootConfig_ParseArgs(EnbBootConfig *cfg, EnbAppArgBlock *arg_block);
void *EnbAppArgBlock_Construct(void *arg_block_raw);
s32 EnbAppArgBlock_OnUserArg(void *arg_block_raw, void *cursor_raw);
s32 EnbAppArgBlock_OnReplayArg(void *arg_block_raw, void *cursor_raw);
s32 EnbAppArgBlock_OnImgArg(void *arg_block_raw, void *cursor_raw);
s32 EnbAppArgBlock_OnPadIdArg(void *arg_block_raw, void *cursor_raw);
s32 EnbAppArgBlock_OnCnfArg(void *arg_block_raw, void *cursor_raw);
s32 EnbAppArgBlock_OnPadRecArg(void *arg_block_raw, void *cursor_raw);
s32 EnbAppArgBlock_ParseOption(void *arg_block_raw, void *cursor_raw);
s32 EnbAppArgBlock_ParseCmdLine(void *arg_block_raw, s32 argc, char **argv);
s32 EnbBootIniParser_Read(void *self_raw, void *dst_buf, s32 len);
s32 EnbBootIniParser_Seek(void *self_raw, s32 pos);
s32 EnbBootIniParser_Tell(const void *self_raw);
void *EnbBootConfig_GetDataPath(void *base, s32 index);

#endif /* BOOT_BOOT_CONFIG_H */
