#ifndef CORE_ECHO3_APP_H
#define CORE_ECHO3_APP_H

#include "common.h"
#include "types/all_types.h"

#define ENB_FADE_DARK_RGBA ((0x80U << 24) | 0x010101U)

void EnbEcho3App_RequestDebugBreak(EnbEcho3App *app);
void EnbEcho3App_NoopStep(EnbEcho3App *app);
void EnbEcho3App_InitDebugMenu(EnbEcho3App *app);
void EnbEcho3App_InitHardwareAndIop(EnbEcho3App *app);
s32 EnbEcho3App_FadeIn(EnbEcho3App *app, s32 frames);
s32 EnbEcho3App_FadeOut(EnbEcho3App *app, s32 frames);
s32 EnbEcho3App_InvokeSceneCheck(EnbEcho3App *app, s32 a1, s32 a2, s32 a3, s32 a4);
u32 EnbEcho3App_PollDebugBreak(EnbEcho3App *app, const char *fmt, u32 button_mask);
void EnbEcho3App_RunStep(EnbEcho3App *app);
s32 EnbEcho3App_InitSubsystems(EnbEcho3App *app);
void *EnbPerfSpanArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbBootTaskArray_Destroy(void *self_raw, s16 delete_flag);
char *EnbDebugTag_Format(char *dst, const char *fmt, ...);
void *EnbEcho3App_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayDataSet_ClearEnvRoot(void *self_raw, s16 delete_flag);

#endif /* CORE_ECHO3_APP_H */
