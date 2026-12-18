#ifndef TYPES_CAMERA_H
#define TYPES_CAMERA_H

#include "common.h"
#include "types/objects.h"


/* Super-Wave D Types (camera.h) */

/* SwD c3 */
/* Super-Wave D Cluster C3 Types (camera.h) */

typedef struct EnbVisionEnvMetrics {
    f32 fov_deg;
    f32 scale_x;
    f32 scale_y;
    f32 aspect;
    f32 near_z;
    f32 far_z;
    u8 reserved_18[0x18];
    EnbVec4f default_eye;
} EnbVisionEnvMetrics;

typedef struct EnbSpanFrustumState {
    const void *vtable;
    u8 reserved_04[0x0C];
    EnbMat44 inv_view_mat;
    EnbMat44 proj_mat;
    EnbMat44 view_proj_mat;
    EnbVec3f axis_vec;
    f32 axis_w;
    EnbVec4f world_corner_a;
    EnbVec4f world_corner_b;
    EnbVec4f world_corner_c;
    EnbVec4f color_ramp_rows[3];
    EnbVec3f anchor_140;
    f32 anchor_140_w;
    EnbVec3f origin_150;
    f32 origin_150_w;
    EnbVec3f extent_160;
    f32 extent_160_w;
    u32 reserved_170;
    f32 gain_174;
    s32 mode_178;
    f32 active_scalar;
    EnbVec4f band_180;
    EnbVec4f band_190;
    f32 unknown_1a0;
    f32 first_start;
    f32 first_end;
    f32 second_start;
    f32 second_end;
    f32 span_secondary_a;
    f32 span_secondary_b;
    u8 is_active;
    u8 pad_1bd[7];
    u8 state_1c4;
    u8 pad_1c5[3];
    u32 flags_1c8;
} EnbSpanFrustumState;

typedef struct EnbGhostCamStickInput {
    f32 pitch_axis;
    f32 yaw_axis;
    f32 zoom_axis;
} EnbGhostCamStickInput;

typedef struct EnbGhostCamPreset {
    s32 room_id;
    s32 doc_id;
    u8 reserved_08[0x28];
    EnbVec4f origin;
    f32 default_pitch;
    f32 default_yaw;
    f32 reserved_48;
    f32 default_fov;
    f32 pitch_min;
    f32 pitch_max;
    f32 yaw_min;
    f32 yaw_max;
    f32 fov_min;
    f32 fov_max;
} EnbGhostCamPreset;

typedef struct EnbGhostCamDrawSlotVtable {
    void *reserved_00[7];
    void (*update)(void *self, void *viewport);
} EnbGhostCamDrawSlotVtable;

typedef struct EnbGhostCamDrawSlot {
    const EnbGhostCamDrawSlotVtable *vtable;
    u8 body_04[0x0C];
} EnbGhostCamDrawSlot;

typedef struct EnbGhostCamView {
    const void *vtable;
    u8 body_04[0xE8];
} EnbGhostCamView;

typedef struct EnbGhostCamFile {
    const void *vtable;
    u8 body_04[0x554];
} EnbGhostCamFile;

typedef struct EnbGhostCamAxisSmoother {
    f32 output;
    f32 velocity;
    f32 timer;
    u8 flags;
    u8 pad_0d[3];
    void *threshold_ptr;
} EnbGhostCamAxisSmoother;

typedef struct EnbGhostEnvCamCfgB4 {
    u8 reserved_00[0x30];
    f32 fov_rad;
} EnbGhostEnvCamCfgB4;

typedef struct EnbGhostEnvCamCfg74 {
    u8 reserved_00[0x80];
    u32 threshold_80;
} EnbGhostEnvCamCfg74;

typedef struct EnbGhostEnvViewLayout {
    u8 reserved_00[0x74];
    EnbGhostEnvCamCfg74 *cam_cfg_74;
    u8 reserved_78[0x3C];
    EnbGhostEnvCamCfgB4 *cam_cfg_b4;
    u8 reserved_b8[0x2C];
    void *cam_track_e4;
} EnbGhostEnvViewLayout;

typedef struct EnbGhostActorNameVtable {
    void *reserved_00[4];
    void (*on_msg)(void *self, s32 msg_arg0, s32 msg_id, s32 msg_arg2, s32 msg_arg3);
    void *reserved_14[12];
    const char *(*get_name)(void *self);
} EnbGhostActorNameVtable;


/* Super-Wave E Types (camera.h) */

/* SwE c1 */
/* ---- Super-Wave E C1 Types (Camera) ---- */
typedef struct EnbGhostEnvCamRayCfgB4 {
    u8 reserved_00[0x3C];
    f32 ray_dir_scale;
} EnbGhostEnvCamRayCfgB4;

typedef struct EnbGhostEnvViewRayLayout {
    u8 reserved_00[0xB4];
    const EnbGhostEnvCamRayCfgB4 *cam_cfg_b4;
} EnbGhostEnvViewRayLayout;

typedef struct EnbMonitorEnvFadeCfg14 {
    u8 reserved_00[0x08];
    f32 fade_duration;
} EnbMonitorEnvFadeCfg14;

typedef struct EnbMonitorEnvBlitCfg44 {
    s32 enable_flag;
} EnbMonitorEnvBlitCfg44;

typedef struct EnbMonitorEnvLabelCfg104 {
    u8 reserved_00[0x18];
    s16 label_x_18;
    s16 label_y_1a;
    u8 enabled_1c;
    u8 pad_1d;
    s16 scale_1e;
} EnbMonitorEnvLabelCfg104;

typedef struct EnbMonitorEnvViewLayout {
    u8 reserved_00[0x14];
    const EnbMonitorEnvFadeCfg14 *fade_cfg_14;
    u8 reserved_18[0x2C];
    const EnbMonitorEnvBlitCfg44 *blit_cfg_44;
    u8 reserved_48[0xBC];
    const EnbMonitorEnvLabelCfg104 *label_cfg_104;
} EnbMonitorEnvViewLayout;

typedef struct EnbStayEntryPair {
    void *slot_ptr;
    u32 slot_tag;
} EnbStayEntryPair;

typedef struct EnbStayEntryList {
    const void *vtable;
    EnbStayEntryPair *items;
    u32 count;
    u32 capacity;
    EnbStayEntryPair entries[8];
} EnbStayEntryList;

typedef struct EnbStayNodeList {
    const void *vtable;
    EnbStayEntryPair *items;
    u32 count;
    u32 capacity;
    EnbStayEntryPair entries[16];
} EnbStayNodeList;

typedef struct EnbMonitorCamSlotObj {
    const void *vtable;
    const void *sub_vtable_04;
    u32 reserved_08;
    void *type_id_0c;
    u8 active_10;
    u8 pad_11[3];
    EnbGhostCamView view_14;
} EnbMonitorCamSlotObj;

typedef struct EnbMonitorOwnedVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
} EnbMonitorOwnedVtable;

typedef struct EnbMonitorOwnedObj {
    const EnbMonitorOwnedVtable *vtable;
} EnbMonitorOwnedObj;

typedef struct EnbMonitorSceneMgr {
    const void *vtable;
    const void *sub_vtable_04;
    u32 reserved_08[2];
    EnbStayEntryList stay_entries_10;
    EnbStayNodeList stay_nodes_60;
    u8 reserved_e8[0xC8];
    u8 state_1b0;
    u8 pad_1b1[3];
    EnbMonitorCamSlotObj slot_1b4;
    void *ctrl_2b4;
    void *past_vision_2b8;
    s32 scene_id_2bc;
} EnbMonitorSceneMgr;

typedef struct EnbMonitorCamInput {
    u32 words[3];
} EnbMonitorCamInput;

typedef struct EnbMonitorCamRef {
    const void *vtable;
    s32 index_04;
    void *slot_08;
} EnbMonitorCamRef;

typedef struct EnbMonitorCamSub {
    const void *vtable;
    const void *sub_vtable_04;
    u32 reserved_08[2];
    EnbArrayStorage cam_entries_10;
    u8 cam_1c[0x810];
    f32 cam_scale_82c;
    u8 reserved_830[0x08];
    u32 cam_flag_838;
    u8 reserved_83c[0x428];
    void *scene_c64;
    s32 active_cam_idx_c68;
    s32 preview_cam_idx_c6c;
    u8 tex_saved_flag_c70;
    u8 pad_c71[3];
    void *type_id_c74;
    EnbMonitorCamInput input_c78;
} EnbMonitorCamSub;

typedef struct EnbPadStickAxisInput {
    u32 flags_00;
    u32 reserved_04[2];
    f32 stick_y;
    f32 stick_x;
} EnbPadStickAxisInput;

typedef struct EnbDebugPollPadBuf {
    u32 reserved_00[2];
    u32 cur_buttons;
    u8 reserved_0c[0x2C];
    u32 pressed_buttons;
    u32 reserved_3c;
} EnbDebugPollPadBuf;

typedef struct EnbMonitorCamTransform {
    u32 tag_00;
    u32 pad_04[3];
    EnbMat44 mat_10;
} EnbMonitorCamTransform;

typedef struct EnbGhostCamPresetExt {
    s32 room_id;
    s32 doc_id;
    u8 reserved_08[0x60];
    u32 mode_flags_68;
} EnbGhostCamPresetExt;

typedef struct EnbGhostSceneTimer {
    u8 reserved_00[0x48];
    u32 cb_trigger_48[3];
    u32 cb_update_54[3];
    u8 reserved_60[0x0C];
    void *flush_target_6c;
} EnbGhostSceneTimer;

typedef struct EnbGhostMsgTargetVtable {
    void *reserved_00[7];
    void (*slot_1c)(void *self, void *arg);
} EnbGhostMsgTargetVtable;

typedef struct EnbGhostMsgTargetObj {
    const EnbGhostMsgTargetVtable *vtable;
} EnbGhostMsgTargetObj;

#endif /* TYPES_CAMERA_H */
