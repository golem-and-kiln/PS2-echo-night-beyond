#ifndef MENU_TITLE_SCENE_VTABLES_H
#define MENU_TITLE_SCENE_VTABLES_H

#include "common.h"
#include "types/all_types.h"

void EnbTitleSubSlot_NoopA(void *self_raw);
s32 EnbTitleSubSlot_ReturnOneA(void *self_raw);
s32 EnbTitleSubSlot_ReturnOneB(void *self_raw);
s32 EnbTitleSubSlot_ReturnZeroA(void *self_raw);
s32 EnbTitleSubSlot_ReturnZeroB(void *self_raw);
void EnbTitleSubSlot_NoopB(void *self_raw);

void EnbTitleMenuSlot_NoopA(void *self_raw);
s32 EnbTitleMenuSlot_ReturnZeroA(void *self_raw);
s32 EnbTitleMenuSlot_ReturnZeroB(void *self_raw);
s32 EnbTitleMenuSlot_ReturnOne(void *self_raw);
void EnbTitleMenuSlot_NoopB(void *self_raw);

void EnbSlotScene_DrawSlotThunk(void *sub_self_raw, void *render_ctx);
void *EnbSlotScene_DestroyThunk(void *sub_self_raw, s16 delete_flag);

void EnbTitleMenuSlot_NoopAThunk(void *sub_self_raw);
s32 EnbTitleMenuSlot_ReturnZeroAThunk(void *sub_self_raw);
s32 EnbTitleMenuSlot_ReturnZeroBThunk(void *sub_self_raw);
s32 EnbTitleMenuSlot_ReturnOneThunk(void *sub_self_raw);
void EnbTitleMenuSlot_NoopBThunk(void *sub_self_raw);

void EnbMovieSceneSub_DrawSlotThunk(void *sub_self_raw, void *render_ctx);
void *EnbMovieSceneSub_DestroyThunk(void *sub_self_raw, s16 delete_flag);

void EnbTitleSubSlot_NoopAThunk(void *sub_self_raw);
s32 EnbTitleSubSlot_ReturnOneAThunk(void *sub_self_raw);
s32 EnbTitleSubSlot_ReturnOneBThunk(void *sub_self_raw);
s32 EnbTitleSubSlot_ReturnZeroAThunk(void *sub_self_raw);
s32 EnbTitleSubSlot_ReturnZeroBThunk(void *sub_self_raw);
void EnbTitleSubSlot_NoopBThunk(void *sub_self_raw);

void EnbTitleMenuBase_DrawSlotThunk(void *sub_self_raw, void *render_ctx);
void *EnbTitleMenuBase_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void *EnbOptionScene_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void *EnbTitleSubSlot_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void *EnbMainGameSceneManager_DestroyThunk(void *sub_self_raw, s16 delete_flag);

const char *EnbTitleSceneMgr_GetTypeName(void);
s32 EnbTitleSceneSlot_IsReady(void);
s32 EnbTitleSceneSlot_IsActive(void);
void *EnbPtrSlot_Index(void *base_raw, s32 index);

void EnbTitleSceneMgr_DrawThunk(void *sub_self_raw, void *render_ctx);
void *EnbTitleSceneManager_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void EnbTitleMenu_DrawThunk(void *sub_self_raw, void *render_ctx);
void *EnbTitleMenu_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void EnbTitleSubScene_DrawThunk(void *sub_self_raw, void *render_ctx);
void *EnbTitleSubScene_DestroyThunk(void *sub_self_raw, s16 delete_flag);

#endif /* MENU_TITLE_SCENE_VTABLES_H */
