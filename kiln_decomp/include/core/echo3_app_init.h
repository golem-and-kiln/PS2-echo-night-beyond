#ifndef CORE_ECHO3_APP_INIT_H
#define CORE_ECHO3_APP_INIT_H

#include "common.h"
#include "types/all_types.h"

void *EnbPadSpriteCtrl_Destroy(void *self_raw, s16 delete_flag);
void *EnbEcho3App_Construct(void *self_raw);
char *EnbTaskList_FormatName16(char *dst, const char *fmt, ...);
void *EnbApp_BaseDestroy(void *self_raw, s16 delete_flag);
void *EnbStayMemBuf_Init(void *self_raw);
void *EnbStayDataSet_BindEnvRoot(void *env_sub);
void *EnbApp_SetMiBaseVtable(void *self_raw);
void *EnbBootCfg_ClearLogLines13(void *self_raw);
char *EnbBootCfg_InitStr8(char *buf);
char *EnbBootCfg_InitStr128(char *buf);
char *EnbApp_InitStr64(char *buf);
void *EnbStayDataNode_SetVtable(void *self_raw);
const void *EnbEcho3App_GetTypeInfo(void);
char *EnbStr_AdvanceBytes(char *base, s32 offset);
char *EnbStr_Advance8(char *base, s32 offset);
char *EnbStr_Advance128(char *base, s32 offset);
char *EnbStr_OffsetPtr(char *buf, s32 offset);
char *EnbStr_AdvancePtr(char *str, s32 offset);
s32 EnbPtrArray_Push(EnbTaskPtrArray *arr, void *item);

#endif /* CORE_ECHO3_APP_INIT_H */
