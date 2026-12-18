#ifndef ENB_MENU_SOLAR_PANEL_SCENE_H
#define ENB_MENU_SOLAR_PANEL_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbSolarPanelPadState {
    u8 pad_00[0x08];
    u32 pressed_08;
    u8 pad_0c[0x2C];
    u32 mask_38;
    u8 pad_3c[0x14];
} EnbSolarPanelPadState;

typedef struct EnbSolarPanelSubObjVtable {
    u32 reserved_00[3];
    void (*step)(void *self, void *pad_state, s32 flag, f32 dt);
    u32 reserved_10[2];
    void (*on_enter)(void *self, void *viewport);
    void (*step_draw)(void *self, f32 dt);
} EnbSolarPanelSubObjVtable;

typedef struct EnbSolarPanelSubObjView {
    const EnbSolarPanelSubObjVtable *vtable;
    u8 body_04[0x48];
} EnbSolarPanelSubObjView;

typedef struct EnbSolarPanelWorldSceneVtable {
    u32 reserved_00[6];
    void (*render)(void *self, void *viewport);
} EnbSolarPanelWorldSceneVtable;

typedef struct EnbSolarPanelWorldSceneView {
    const EnbSolarPanelWorldSceneVtable *vtable;
} EnbSolarPanelWorldSceneView;

typedef struct EnbSolarPanelBtnParentView {
    u8 pad_00[0x10];
    s32 base_id;
} EnbSolarPanelBtnParentView;

typedef struct EnbSolarPanelBtnSlotView {
    u32 pad_00;
    const EnbSolarPanelBtnParentView *parent;
    s32 offset_val;
} EnbSolarPanelBtnSlotView;

typedef struct EnbSolarPanelFocusTargetView {
    u8 pad_00[0x68];
    s32 selected_cmd;
} EnbSolarPanelFocusTargetView;

typedef struct EnbSolarPanelFocusOwnerView {
    u8 pad_00[0x58];
    EnbSolarPanelFocusTargetView *target;
} EnbSolarPanelFocusOwnerView;

typedef struct EnbSolarPanelSceneView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    void *owner_scene;
    EnbSolarPanelWorldSceneView *world_scene;
    s32 year;
    s32 month;
    s32 day;
    u8 date_matched;
    u8 success_flag;
    u8 exit_flag;
    u8 mismatch_se_pending;
    u8 task_pushed;
    u8 pad_29[3];
    u8 file_bind[0x14];
    u8 fs_handle[0x0C];
    u8 res_list[0x7C];
    u8 widget_ptrs[0xF4];
    u8 slot_array_1c8[0x130];
    u8 stream_2f8[0x118];
    u8 fade_ctrl[0x1C];
    EnbSolarPanelFocusOwnerView *focus_owner_42c;
    u8 pad_430[0x12C];
    EnbSolarPanelPadState pad_state;
    s32 digits[8];
    EnbSolarPanelSubObjView sub_5bc;
    u8 pad_608[0x24];
    u8 cursor_62c[0x1C];
    EnbSolarPanelSubObjView sub_648;
    u8 pad_694[0x24];
    u8 widget_6b8[0x10];
    u8 widget_6c8[0x10];
} EnbSolarPanelSceneView;

typedef struct EnbSolarPanelOwnerSceneView {
    u8 pad_00[0x10];
    void *dispatch_target;
} EnbSolarPanelOwnerSceneView;

typedef struct EnbSolarWorldDocView {
    u8 pad_00[0x04];
    EnbDocCore doc_core;
} EnbSolarWorldDocView;

typedef struct EnbSolarPanelWorldView {
    u8 pad_00[0x10];
    s32 active_id;
    u8 pad_14[0x153C];
    f32 target_mat_1550[4][4];
    u8 pad_1590[0xCA0];
    s32 cam_slot_2230;
    f32 cam_mat_2240[4][4];
    u8 pad_2280[0x70];
    EnbSolarWorldDocView *doc_holder_22f0;
    u8 pad_22f4[0x94];
    s32 saved_cam_slot_2388;
} EnbSolarPanelWorldView;

typedef struct EnbSolarGhostColliderView {
    f32 radius_00;
    f32 half_height_04;
} EnbSolarGhostColliderView;

typedef struct EnbSolarGhostTargetActorView {
    u8 pad_00[0x10];
    s32 target_id_10;
    u8 pad_14[0x30];
    const EnbSolarGhostColliderView *collider_44;
    u8 pad_48[0x128];
    EnbVec3f pos_170;
} EnbSolarGhostTargetActorView;

typedef struct EnbSolarGhostSyncWrapView {
    u32 pad_00;
    const EnbSolarGhostTargetActorView *actor_04;
} EnbSolarGhostSyncWrapView;

typedef struct EnbSolarGhostSyncCtrlView {
    const void *vtable;
    u8 pad_04[0x24];
    const EnbSolarGhostSyncWrapView *actor_wrap_28;
} EnbSolarGhostSyncCtrlView;

typedef struct EnbSolarGhostSyncStateOut {
    f32 mat_00[4][4];
    u8 ready_40;
    u8 pad_41[3];
    f32 dist_44;
    f32 dy_48;
} EnbSolarGhostSyncStateOut;

typedef struct EnbSolarEnvMetricsView {
    u8 pad_00[0x28];
    f32 player_radius;
    f32 player_half_height;
} EnbSolarEnvMetricsView;

typedef struct EnbSolarEnvSubView {
    u8 pad_00[0x24];
    const EnbSolarEnvMetricsView *metrics_24;
} EnbSolarEnvSubView;

typedef struct EnbSolarEnvRootView {
    u32 pad_00;
    const EnbSolarEnvSubView *sub_04;
} EnbSolarEnvRootView;

typedef struct EnbSolarGhostActorVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c[3];
    void (*bind_track)(void *self, void *owner, const EnbMi2TrackPlayer *track);
    void (*step)(void *self, f32 dt);
} EnbSolarGhostActorVtable;

typedef struct EnbSolarGhostActorHandleView {
    const EnbSolarGhostActorVtable *vtable;
} EnbSolarGhostActorHandleView;

typedef struct EnbSolarGhostAnimCommand {
    EnbMi2TrackPlayer track;
    u32 reserved_28;
    u32 reserved_2c;
    EnbVec3f pos_30;
    EnbVec3f rot_3c;
    EnbMi2TrackPlayer copy_48;
} EnbSolarGhostAnimCommand;

typedef struct EnbSolarPanelMi2CtrlView {
    u8 pad_00[0x28];
    u8 *sync_list_owner;
    EnbSolarGhostActorHandleView *actor_ptr;
    u8 name_buf_30[0x100];
    s32 active_anim_id;
    s32 pending_anim_id;
    u8 anim_pending;
    u8 pad_139[3];
    EnbMi2TrackPlayer track_13c;
    u32 reserved_164;
    u32 reserved_168;
    EnbVec3f pos_16c;
    EnbVec3f rot_178;
    EnbMi2TrackPlayer track_copy_184;
} EnbSolarPanelMi2CtrlView;

void *EnbSolarPanelScene_Destroy(void *scene_raw, s16 delete_flag);
void EnbSolarPanelScene_OnReset(void *scene_raw);
void EnbSolarPanelScene_Render(void *scene_raw, void *viewport_raw);
void EnbSolarPanelScene_ClearExitFlag(void *scene_raw);
void EnbSolarPanelScene_ClearSuccessFlag(void *scene_raw);
void EnbSolarPanelScene_Step(void *scene_raw, void *pad_raw, f32 dt);
void EnbSolarPanelScene_OnEnter(void *scene_raw);
s32 EnbSolarPanelScene_OpenScene(void *scene_raw, void *owner_raw);
void *EnbSolarPanelScene_Construct(void *scene_raw);
const void *EnbSolarPanelScene_GetTypeInfo(void);
void EnbSolarPanelScene_RenderThunk(void *sub_raw, void *viewport_raw);
void *EnbSolarPanelScene_DestroyThunk(void *sub_raw, s16 delete_flag);
s32 EnbSolarPanelGhostSync_UpdateTarget(void *sync_raw, void *out_state_raw);
void EnbSolarPanelMi2_TriggerAnim04(void *obj_raw, const void *track_raw);
void EnbSolarPanelMi2_TriggerAnim03(void *obj_raw, u32 pos_x_bits, u32 pos_y_bits, u32 pos_z_bits);
void EnbSolarPanelMi2_TriggerAnim02(void *obj_raw, const void *unused_a1, const void *pos_raw, const void *entry_raw);
void EnbSolarPanelMi2_TriggerAnim01(void *obj_raw, u32 word_a, u32 word_b, u32 word_c);
void EnbSolarPanelMi2_TriggerAnim00(void *obj_raw);
void EnbSolarPanelMi2_StepSync(void *obj_raw, f32 dt);

#endif
