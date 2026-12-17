#ifndef ENB_MOVIE_PSS_DISPATCH_H
#define ENB_MOVIE_PSS_DISPATCH_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPssMenuWidgetDataView {
    u8 pad_00[0x20];
    s32 base_x_20; /* +0x20 */
    s32 base_y_24; /* +0x24 */
} EnbPssMenuWidgetDataView;

typedef struct EnbPssMenuWidgetView {
    u8 pad_00[0x04];
    EnbPssMenuWidgetDataView *data_04; /* +0x04 */
    u8 pad_08[0x04];
    s32 x_0C;                          /* +0x0C */
    s32 y_10;                          /* +0x10 */
    u32 color_14;                      /* +0x14 */
    u8 pad_18[0x1C];
    f32 anim_val_34;                   /* +0x34 */
    u8 pad_38[0x08];
    s32 w_40;                          /* +0x40 */
    s32 h_44;                          /* +0x44 */
    EnbVec3f pos_48;                   /* +0x48 */
    u8 pad_54[0x1C];
    const void *str_70;                /* +0x70 */
} EnbPssMenuWidgetView;

typedef struct EnbPssWorldDocView {
    const void *vtable_00;             /* +0x000 */
    u8 doc_core_04[0x960];             /* +0x004 */
    f32 play_time_964;                 /* +0x964 */
} EnbPssWorldDocView;

typedef struct EnbPssWorldView {
    u8 pad_00[0x2230];
    u32 cam_slot_2230;                 /* +0x2230 */
    u8 pad_2234[0x0C];
    f32 cam_mat_2240[4][4];            /* +0x2240 */
    u8 pad_2280[0x70];
    EnbPssWorldDocView *doc_holder_22F0; /* +0x22F0 */
    u8 pad_22F4[0x94];
    u32 saved_cam_slot_2388;           /* +0x2388 */
} EnbPssWorldView;

void EnbShaderCScene_ClearFlag(void *scene_raw);
void EnbShaderCScene_Render(void *scene_raw, void *viewport_raw);
void EnbShaderCScene_StepAnim(void *scene_raw, f32 dt);
void EnbShaderCScene_StepTimer(void *scene_raw, f32 dt);
void EnbShaderCScene_HandleInput(void *scene_raw, void *pad_raw, f32 dt);
void EnbShaderCScene_Update(
    void *scene_raw, void *pad_ctrl_raw, f32 dt);
void EnbShaderCScene_OnEnter(void *scene_raw);
void EnbShaderCScene_RenderThunk(void *sub_raw, void *viewport_raw);
void *EnbShaderCScene_DestroyThunk(void *sub_raw, s16 delete_flag);

void EnbShaderOsc_StepPhase(void *osc_raw);
void EnbShaderAScene_ClearFlag(void *scene_raw);
void EnbShaderAScene_Render(void *scene_raw, void *viewport_raw);
void EnbShaderAScene_StepTimers(void *scene_raw, f32 dt);
void EnbShaderAScene_HandleInput(void *scene_raw, void *pad_raw, f32 dt);
void EnbShaderAScene_Update(
    void *scene_raw, void *pad_ctrl_raw, f32 dt);
void EnbShaderAScene_OnEnter(void *scene_raw);
void EnbShaderAScene_RenderThunk(void *sub_raw, void *viewport_raw);
void *EnbShaderAScene_DestroyThunk(void *sub_raw, s16 delete_flag);

void EnbShaderBScene_ClearDone(void *scene_raw);
s32 EnbShaderBScene_ApplySelection(void *scene_raw);
void EnbShaderBScene_ConfirmSelection(void *scene_raw);
void EnbShaderBScene_StepClose(void *scene_raw);
void EnbShaderBScene_FinishSetup(void *scene_raw);
void EnbShaderBScene_TriggerStart(void *scene_raw);
void EnbShaderBScene_ClearExitFlag(void *scene_raw);
void EnbShaderBScene_DrawWidgets(void *scene_raw, void *viewport_raw);
void EnbShaderBScene_Render(void *scene_raw, void *viewport_raw);
void EnbShaderBScene_HandleMainInput(void *scene_raw, void *pad_raw);
void EnbShaderBScene_AdvanceReveal(void *scene_raw);
void EnbShaderBScene_BeginReveal(void *scene_raw);
void EnbShaderBScene_NoopCallback(void);
void EnbShaderBScene_HandlePromptInput(void *scene_raw, void *pad_raw);
void EnbShaderBScene_Update(
    void *scene_raw, void *pad_ctrl_raw, f32 dt);
void EnbShaderBScene_OnEnter(void *scene_raw);

#endif /* ENB_MOVIE_PSS_DISPATCH_H */
