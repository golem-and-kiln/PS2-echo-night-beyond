#ifndef FIELD_SCENE_SWITCH_CORE_H
#define FIELD_SCENE_SWITCH_CORE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbSceneSwitchNodeVtable {
    u32 reserved_00[11];
    void (*step_draw)(void *self, void *input, f32 dt);
    void (*on_draw)(void *self);
    void (*on_exit)(void *self);
    void (*on_resume)(void *self);
    void (*on_pause)(void *self);
    s32 (*on_render_ctx)(void *self, void *render_ctx);
} EnbSceneSwitchNodeVtable;

typedef struct EnbSceneStepNodeVtable {
    u32 reserved_00[11];
    void (*step_draw)(void *self, void *input, f32 dt);
    u32 reserved_30[4];
    void (*on_step_active)(void *self);
} EnbSceneStepNodeVtable;

typedef struct EnbSceneSwitchNode {
    const EnbSceneSwitchNodeVtable *vtable;
    u32 reserved_04;
    u32 reserved_08;
    void *owner_0c;
} EnbSceneSwitchNode;

typedef struct EnbSceneStepNode {
    const EnbSceneStepNodeVtable *vtable;
    u32 reserved_04;
    u32 reserved_08;
    void *owner_0c;
} EnbSceneStepNode;

typedef struct EnbSceneSwitchStackEntry {
    EnbSceneSwitchNode *node;
    s32 param;
} EnbSceneSwitchStackEntry;

typedef struct EnbSceneSwitchState {
    const void *vtable;
    u8 order_payload_04[0x0C];
    union {
        EnbSceneSwitchNode *active_10;
        EnbSceneStepNode *active_step_10;
    };
    EnbSceneSwitchNode *next_14;
    s32 delay_frames_18;
    f32 fade_in_dur_1c;
    f32 fade_out_dur_20;
    u8 fade_in_enable_24;
    u8 fade_out_enable_25;
    u8 reserved_26[2];
    s32 phase_28;
} EnbSceneSwitchState;

typedef struct EnbSceneStackPresetMgr {
    const void *vtable;
    u8 reserved_04[0x10];
    EnbSceneSwitchStackEntry *stack_entries;
    s32 stack_count;
    u8 reserved_1c[0x44];
    u32 preset_arr_60;
    EnbGhostCamPresetEntry *presets_64;
    s32 preset_count_68;
} EnbSceneStackPresetMgr;

typedef struct EnbSceneMgrAInitView {
    const void *vtable;
    const void *sub_vtable_04;
    u32 reserved_08;
    void *sub_0c;
    u8 reserved_10[0x54];
    EnbGhostCamPresetEntry *presets_64;
    s32 preset_count_68;
} EnbSceneMgrAInitView;

void EnbSceneMgrA_InitSubChannels(void *mgr_a);
f32 EnbSceneMgrA_InitSubsystems(EnbSceneMgrA *mgr_a, EnbSceneController *scene_ctrl, s32 mode);
s32 EnbGhostScene_ClearAndReset(void *scene);
s32 EnbGhostScene_DispatchRender(void *scene, void *render_ctx);
f32 EnbGhostScene_StepCam(void *scene, void *input, f32 dt);
void EnbSceneSwitch_ClearSlots(void *mgr_raw);
void EnbSceneSwitch_BeginTransition(void *mgr_raw, void *target_scene, f32 fade_out, f32 fade_in);
void EnbSceneSwitch_StepActive(void *mgr_raw);
void EnbSceneSwitch_InitActive(void *mgr_raw);
s32 EnbSceneMgrA_ShutdownSubsystems(EnbSceneMgrA *mgr_a, s32 mode);

#endif /* FIELD_SCENE_SWITCH_CORE_H */
