#ifndef MENU_MONITOR_CAM_VIEWER_H
#define MENU_MONITOR_CAM_VIEWER_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbMonitorCamViewerVtable {
    u32 rtti_slots[2];
    void *slot_02;
    void *slot_03;
    s32 (*query_state)(void *obj_raw);
    void *slot_05;
    void *slot_06;
    void (*set_mode)(void *obj_raw, s32 mode);
    void *slot_08;
    void *slot_09;
    void *slot_0a;
    void (*step_input)(void *obj_raw, void *pad_input, f32 dt);
    void *slot_0c;
    void *slot_0d;
    void *slot_0e;
    void *slot_0f;
    void (*render_overlay)(void *obj_raw, void *render_ctx);
} EnbMonitorCamViewerVtable;

typedef struct EnbMonitorCamViewerHost {
    const EnbMonitorCamViewerVtable *vtable;
} EnbMonitorCamViewerHost;

typedef struct EnbMonitorCamViewerObj {
    const void *vtable;
    const void *sub_vtable;
    u8 scene_storage[0x1384];
    s32 cursor_state;
    u8 tail_storage[0x8];
} EnbMonitorCamViewerObj;

/* 0x002200C0 */ void EnbMonitorCamViewer_Init(void *viewer_raw);
/* 0x002203D0 */ void *EnbMonitorCamViewer_Construct(void *viewer_raw);
/* 0x00220620 */ const char *EnbMonitorCamViewer_GetTypeName(void *viewer_raw);
/* 0x00220630 */ void EnbMonitorCamViewer_LerpVec3EaseOut(void *out_vec_raw, const void *start_vec_raw, const void *end_vec_raw, f32 ratio);
/* 0x002206A0 */ void EnbMonitorCamViewer_SubSlot01Thunk(void *sub_raw, void *viewport_raw);
/* 0x002206B0 */ void *EnbMonitorCamViewer_SubDestroyThunk(void *sub_raw, s16 delete_flag);
/* 0x002206C0 */ void EnbMonitorCamViewer_PanelSlot02Thunk(void *panel_raw, void *init_arg);
/* 0x002206D0 */ void EnbMonitorCamViewer_SubmitOverlayThunk(void *viewer_raw);
/* 0x002206F0 */ s32 EnbMonitorCamViewer_DispatchTriggerMsg(void *viewer_raw, s32 msg_a, s32 msg_b, s32 msg_c, s32 msg_d);
/* 0x00220780 */ void EnbGhostTriggerGroup_Cleanup(void *group_raw);
/* 0x002207C0 */ s32 EnbMonitorCamViewer_LoadTriggerNames(void *viewer_raw, const void *trigger_list_raw, u8 active_flag);
/* 0x00220900 */ void EnbMonitorCamViewer_DrawFeedOverlay(void *viewer_raw, void *render_ctx);
/* 0x00220AB0 */ void EnbMonitorCamViewer_StepFeedAndFade(void *viewer_raw, void *pad_input, f32 dt);
/* 0x00220D00 */ void EnbMonitorCamViewer_CloseScene(void *viewer_raw);
/* 0x00220D40 */ void EnbMonitorCamViewer_OpenFeedScene(void *viewer_raw);
/* 0x00221180 */ void *EnbMonitorCamViewer_ConstructSubScene(void *viewer_raw);
/* 0x00221310 */ void EnbMonitorCamViewer_SubDrawThunk(void *sub_raw, void *render_ctx);
/* 0x00221320 */ void *EnbMonitorCamViewer_SubTriggerGroupDestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* MENU_MONITOR_CAM_VIEWER_H */
