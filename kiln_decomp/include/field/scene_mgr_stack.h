#ifndef FIELD_SCENE_MGR_STACK_H
#define FIELD_SCENE_MGR_STACK_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

#ifndef ENB_SWG_C3_FIELD_STACK_TYPES_DEFINED
#define ENB_SWG_C3_FIELD_STACK_TYPES_DEFINED

/* Scene stack / switch node vtable (slots +0x00..+0x3C on PS2). */
typedef struct EnbSceneNodeVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
    s32 (*handle_msg)(void *self, s32 a1, s32 a2, s32 a3, s32 a4);
    u32 reserved_14[5];
    void (*on_attach)(void *self);
    void (*step_draw)(void *self, void *sprite_cfg, f32 dt);
    void (*on_draw)(void *self);
    void (*on_exit)(void *self);
    void (*on_resume)(void *self);
    void (*on_pause)(void *self);
} EnbSceneNodeVtable;

/* Scene stack / switch node base header (0x10 bytes on PS2). */
typedef struct EnbSceneStackNode {
    const EnbSceneNodeVtable *vtable;
    u32 reserved_04;
    u32 reserved_08;
    void *owner_0c;
} EnbSceneStackNode;

/* Stacked scene entry (0x08 bytes on PS2). */
typedef struct EnbSceneStackEntry {
    EnbSceneStackNode *node;
    s32 param;
} EnbSceneStackEntry;

/* Scene stack manager base view (stack array at +0x14, count at +0x18). */
typedef struct EnbSceneStackMgr {
    const void *vtable;
    u8 reserved_04[0x10];
    EnbSceneStackEntry *stack_entries;
    s32 stack_count;
} EnbSceneStackMgr;

/* Scene transition / fade switch state (0x2C bytes on PS2). */
typedef struct EnbSceneSwitch {
    const void *vtable;
    u8 reserved_04[0x0C];
    EnbSceneStackNode *active_10;
    EnbSceneStackNode *next_14;
    s32 delay_frames_18;
    f32 fade_in_dur_1c;
    f32 fade_out_dur_20;
    u8 fade_in_enable_24;
    u8 fade_out_enable_25;
    u8 pad_26[2];
    s32 phase_28;
} EnbSceneSwitch;

/* Ghost camera view preset list header (array at +0x64, count at +0x68). */
typedef struct EnbGhostCamPresetView {
    u8 reserved_00[0x64];
    EnbGhostCamPresetEntry *presets_64;
    s32 preset_count_68;
} EnbGhostCamPresetView;

#endif /* ENB_SWG_C3_FIELD_STACK_TYPES_DEFINED */

void EnbSceneMgr_ClearStack(void *mgr_raw);
void EnbSceneMgrExt_NoOpSlot05(void);
void EnbSceneMgr_PopScene(void *mgr_raw);
void EnbSceneMgr_PushScene(void *mgr_raw, void *scene_raw, s32 param);
void EnbSceneMgrSub_NoOpSlot02(void);
s32 EnbSceneMgr_DispatchMessage(void *mgr_raw, s32 a1, s32 a2, s32 a3, s32 a4);
void EnbGhostCamView_PushDefaultPreset(void *view);
void EnbGhostCamView_PushAltPreset(void *view);
void EnbSceneMgrExt_NoOpSlot08(void *self_raw);
void EnbSceneMgr_DrawStack(void *mgr_raw);
void EnbSceneMgrSub_NoOpSlot03(void);
const char *EnbSceneMgrA_GetBaseTypeName(void);
s32 EnbSceneSwitch_DispatchMessage(void *sw_raw, s32 a1, s32 a2, s32 a3, s32 a4);
void EnbSceneSwitch_StartFadeTransition(void *sw_raw, void *next_raw, u8 fade_out_en, u8 fade_in_en, f32 fade_out_dur, f32 fade_in_dur);
void EnbSceneSwitch_ResetAll(void *sw_raw);

#endif /* FIELD_SCENE_MGR_STACK_H */
