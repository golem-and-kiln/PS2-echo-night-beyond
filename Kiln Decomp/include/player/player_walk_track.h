#ifndef PLAYER_PLAYER_WALK_TRACK_H
#define PLAYER_PLAYER_WALK_TRACK_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPlayerWalkTrackModelVtable {
    u32 reserved_00[4];
    void (*release_model)(void *self);
} EnbPlayerWalkTrackModelVtable;

typedef struct EnbPlayerWalkTrackModelSub {
    const EnbPlayerWalkTrackModelVtable *vtable;
} EnbPlayerWalkTrackModelSub;

typedef struct EnbPlayerWalkTrack {
    const void *vtable;
    const void *sub_vtable;
    void **items;
    s32 count;
    s32 state_flag;
    s32 active_clip_id;
    EnbPlayerWalkTrackModelSub model_sub_1c;
    u8 archive_body_20[0x968];
    EnbAnimCtrl anim_ctrl;
    f32 move_speed;
    f32 turn_speed;
    u32 reserved_9bc;
    EnbVec4f move_delta;
    u32 step_speed_bits;
    f32 anim_speed_scale;
} EnbPlayerWalkTrack;

typedef struct EnbPlayerTurnLerp {
    const void *vtable;
    f32 pitch_cur;
    f32 yaw_cur;
    f32 pitch_target;
    f32 yaw_target;
    f32 speed_scale;
    f32 delay_timer;
} EnbPlayerTurnLerp;

typedef struct EnbPlayerTurnPairInput {
    f32 pitch;
    f32 yaw;
} EnbPlayerTurnPairInput;

typedef struct EnbPlayerTurnModeState {
    u8 reserved_00[0x14];
    f32 yaw_speed_scale;
    u8 flags_18;
    u8 pad_19[3];
} EnbPlayerTurnModeState;

typedef struct EnbGhostEffectTableWork {
    const void *vtable;
    const void *sub_vtable;
    void **items;
    s32 count;
    s32 state_flag;
    void *inline_slot_14;
} EnbGhostEffectTableWork;

typedef struct EnbGhostEffectSubList {
    const void *vtable;
    u32 reserved_04;
    void **items;
    s32 count;
} EnbGhostEffectSubList;

typedef struct EnbGhostModelTargetVtable {
    u32 reserved_00[4];
    void (*on_msg)(void *self, void *unused, u32 msg_id, void *param, void *extra);
} EnbGhostModelTargetVtable;

typedef struct EnbGhostModelTargetObj {
    const EnbGhostModelTargetVtable *vtable;
} EnbGhostModelTargetObj;

typedef struct EnbGhostModelNodeWork {
    EnbGhostMatrixNode matrix_node;
    u32 reserved_88[2];
    EnbGhostModelTargetObj *stand_target;
    u32 reserved_94[3];
    EnbVec3f stand_pos;
    u32 reserved_ac;
    f32 scale_b0;
    f32 scale_b4;
    u32 reserved_b8[2];
    u32 stand_state_c0;
    f32 vertical_bias_c4;
} EnbGhostModelNodeWork;

typedef struct EnbGhostModelWorldRef {
    u8 reserved_00[0x2388];
    void *ray_world;
} EnbGhostModelWorldRef;

typedef struct EnbGhostModelRayHit {
    u8 reserved_00[0x10];
    EnbVec3f hit_delta;
    f32 hit_pad_1c;
    EnbGhostModelTargetObj *hit_target;
    u32 hit_state;
    u8 reserved_28[0x18];
} EnbGhostModelRayHit;

typedef struct EnbGhostEffectHolderEnvSub24 {
    u8 reserved_00[0x10];
    f32 turn_gain;
    f32 turn_hold_sec;
    f32 turn_max_rate;
    f32 turn_max_step;
    u8 reserved_20[0x08];
    f32 stand_scale_a;
    f32 stand_scale_b;
    u8 reserved_30[0x28];
    f32 eye_scale;
    u8 reserved_5c[0x38];
    f32 rand_time_scale;
    u8 reserved_98[0x10];
    f32 bias_max;
} EnbGhostEffectHolderEnvSub24;

typedef struct EnbGhostEffectHolderEnvCfg {
    u8 reserved_00[0x08];
    f32 breath_timer_init;
} EnbGhostEffectHolderEnvCfg;

typedef struct EnbGhostEffectHolderEnvHolder {
    u8 reserved_00[0x24];
    const EnbGhostEffectHolderEnvSub24 *sub_24;
    u8 reserved_28[0x4C];
    const EnbGhostEffectHolderEnvCfg *breath_cfg;
} EnbGhostEffectHolderEnvHolder;

typedef struct EnbGhostEffectHolderActSub {
    const void *vtable;
    void *owner;
    const void *sub_vtable_08;
    const void *sub_vtable_0c;
    void *event_items;
    u32 event_count;
    u32 event_capacity;
    u8 reserved_1c[0x10];
    void *vel_ptr;
    void *turn_speed_ptr;
} EnbGhostEffectHolderActSub;

typedef struct EnbGhostEffectHolderWork {
    const void *vtable;
    void *owner;
    u8 reserved_08[0x08];
    EnbPlayerWalkTrack walk_track;
    u32 track_aux_a;
    u32 track_aux_b;
    EnbGhostEffectHolderActSub *act_sub;
    void *act_state;
    s32 act_mode_id;
    u8 reserved_9fc[0x14];
    EnbGhostMatrixNode matrix_node;
    u32 reserved_a98[2];
    u32 active_flag;
    u32 reserved_aa4[3];
    EnbSceneObjTargetBox target_box_ab0;
    u32 target_box_aux_a;
    u32 target_box_aux_b;
    u32 reserved_ac8[2];
    s32 slot_offset_ad0;
    f32 eye_y_offset_ad4;
    u32 reserved_ad8[2];
    f32 breath_timer_ae0;
    u8 stress_ae4[0x1C];
    u8 heart_b00[0x14];
    EnbGhostEffectSubList sub_list_b14;
    u32 sub_list_capacity_b24;
    void *sub_list_inline_b28[4];
    EnbPlayerTurnLerp turn_lerp_b38;
    u8 turn_lerp_tail[0x0C];
    EnbVec3f look_dir_b60;
    f32 scale_b6c;
    u32 turn_speed_bits;
    f32 time_scale_b74;
    u32 reserved_b78[2];
    EnbVec3f vel_b80;
    f32 scale_b8c;
    void *target_node_b90;
    u8 target_node_flag_b94;
    u8 pad_b95[3];
    void *hud_ptr_b98;
} EnbGhostEffectHolderWork;

/* 0x002149D0 */
void EnbGhostEffectHolder_Cleanup(void *holder);
/* 0x00214C10 */
void *EnbGhostEffectHolder_Construct(void *holder_raw, void *owner_raw, void *hud_raw);
/* 0x00214E30 */
void *EnbGhostEffectTable_Init(void *table_raw);
/* 0x00214E80 */
void *EnbPlayerWalkTrack_GetLabel(void *unused_raw);
/* 0x00214E90 */
void EnbPlayerWalkTrack_Reset(void *track_raw);
/* 0x00214EC0 */
void EnbPlayerWalkTrack_BindActiveClip(EnbMi2TrackPlayer *out_player, const void *track_owner_raw);
/* 0x00214F30 */
s32 EnbPlayerWalkTrack_IsClipFinished(void *track_raw);
/* 0x00214F40 */
void EnbPlayerWalkTrack_EvalEyeOffset(EnbVec4f *out_vec, const void *track_owner_raw);
/* 0x00214FD0 */
s32 EnbPlayerWalkTrack_PlayClip(void *track_raw, s32 clip_id, s32 force_restart, f32 anim_scale);
/* 0x00215020 */
void EnbPlayerWalkTrack_Step(void *track_raw, f32 dt);
/* 0x00215450 */
void EnbGhostModelNode_UpdateStandPos(void *node_raw, void *ray_arg_raw);
/* 0x002155A0 */
void EnbGhostModelNode_SetVerticalBias(void *node_raw, f32 bias);
/* 0x002155F0 */
void EnbGhostModelNode_PlaceAt(void *node_raw, const EnbVec3f *pos, const f32 *yaw_ptr, s32 snap_ground);
/* 0x00215750 */
void *EnbPlayerFloatSlot_Set(void *slot_raw, f32 val);
/* 0x00215760 */
void EnbGhostEffectSub_Broadcast(void *sub_raw, void *world_raw, u32 msg_id, void *param_raw);
/* 0x00215810 */
s32 EnbGhostEffectSub_AppendItem(void *sub_raw, void *item_raw);
/* 0x00215840 */
void EnbPlayerTurnLerp_Init(void *dst_raw, const void *src_raw);
/* 0x00215870 */
void EnbPlayerTurnLerp_SetTargetWithDelay(void *lerp_raw, const f32 *yaw_ptr, const void *mode_state_raw, f32 delay_dt);
/* 0x00215A30 */
void EnbPlayerTurnLerp_SetTarget(void *lerp_raw, const void *src_pair_raw, f32 duration);
/* 0x00215B20 */
void EnbPlayerTurnLerp_Step(void *lerp_raw, f32 dt);

#endif /* PLAYER_PLAYER_WALK_TRACK_H */
