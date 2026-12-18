#ifndef PLAYER_PLAYER_COORD_H
#define PLAYER_PLAYER_COORD_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPlayerCoordStateVtable {
    u32 reserved_00[2];
    void (*destroy)(void *self, s32 delete_flag);
    u32 reserved_0c[3];
    void (*enter)(void *self, void *act_sub, void *pos);
    void (*exit_mode)(void *self, void *act_sub);
    void (*step)(void *self, void *act_sub, void *extra, f32 dt);
    s32 (*get_mode_id)(void *self);
    u32 reserved_28;
    f32 (*get_stress_rate)(void *self);
    s32 (*blocks_turn)(void *self);
    void (*step_idle)(void *self, void *act_sub, void *extra);
    u32 reserved_38[4];
    void (*align_a)(void *self, void *act_sub);
    void (*notify_ladder)(void *self, void *act_sub);
    u32 reserved_50[2];
    void (*align_b)(void *self, void *act_sub);
} EnbPlayerCoordStateVtable;

typedef struct EnbPlayerCoordStateObj {
    const EnbPlayerCoordStateVtable *vtable;
} EnbPlayerCoordStateObj;

typedef struct EnbPlayerCoordModelSubVtable {
    u32 reserved_00[3];
    void (*load_model)(void *self, const char *path);
    void (*release_model)(void *self);
} EnbPlayerCoordModelSubVtable;

typedef struct EnbPlayerCoordModelSub {
    const EnbPlayerCoordModelSubVtable *vtable;
} EnbPlayerCoordModelSub;

typedef struct EnbPlayerCoordTargetEntry {
    u8 reserved_00[0x10];
    u8 trigger_flag;
    u8 pad_11[0x0F];
} EnbPlayerCoordTargetEntry;

typedef struct EnbPlayerCoordTargetList {
    u32 reserved_00;
    EnbPlayerCoordTargetEntry *entries;
    s32 count;
} EnbPlayerCoordTargetList;

typedef struct EnbPlayerCoordEnvSoundCfg {
    u8 reserved_00[0x10];
    f32 vol_min;
    f32 rand_range;
    u8 reserved_18[0x38];
    f32 eye_offset_x;
    f32 eye_offset_y;
    f32 eye_offset_z;
} EnbPlayerCoordEnvSoundCfg;

typedef struct EnbPlayerCoordEnvCfg {
    s32 stress_lo;
    s32 stress_hi;
    f32 breath_max_sec;
    f32 breath_min_sec;
    f32 breath_vol_min;
    f32 breath_jitter_amp;
    u8 reserved_18[0x04];
    f32 step_yaw_speed;
    u8 reserved_20[0x04];
    f32 time_scale_param;
    f32 step_height_min;
    f32 step_height_max;
    u8 reserved_30[0x0C];
    f32 step_height_cap;
    u8 step_sfx_lo_r;
    u8 step_sfx_lo_g;
    u8 step_sfx_hi_r;
    u8 step_sfx_hi_g;
} EnbPlayerCoordEnvCfg;

typedef struct EnbPlayerCoordEnvHolder {
    u8 reserved_00[0x24];
    const EnbPlayerCoordEnvSoundCfg *sound_cfg;
    u8 reserved_28[0x3C];
    const EnbPlayerCoordEnvCfg *coord_cfg;
    u8 reserved_68[0x0C];
    const EnbPlayerCoordEnvCfg *breath_cfg;
} EnbPlayerCoordEnvHolder;

typedef struct EnbPlayerCoordTurnPair {
    f32 pitch;
    f32 yaw;
} EnbPlayerCoordTurnPair;

typedef struct EnbPlayerCoordActSubVtable {
    u32 reserved_00[7];
    void (*set_time_scale)(void *self, f32 val);
} EnbPlayerCoordActSubVtable;

typedef struct EnbPlayerCoordActSub {
    const EnbPlayerCoordActSubVtable *vtable;
    void *owner;
    const void *sub_vtable_08;
} EnbPlayerCoordActSub;

typedef struct EnbPlayerCoordWork {
    const void *vtable;
    void *owner;
    u8 reserved_08[0x08];
    const void *effect_vtable;
    const void *effect_sub_vtable;
    void *effect_items;
    s32 effect_count;
    u32 effect_slot_20;
    s32 state_28;
    EnbPlayerCoordModelSub model_sub_2c;
    u8 archive_body_30[0x44];
    u8 ani_file_74[0x924];
    EnbAnimCtrl anim_ctrl_998;
    EnbVec3f pos_delta_9c4;
    s32 forward_dir_x;
    u32 forward_dir_y;
    u32 forward_dir_z;
    u32 reserved_9dc;
    u32 move_speed_bits;
    f32 scale_9e4;
    u8 reserved_9e8[0x08];
    EnbPlayerCoordActSub *act_sub;
    EnbPlayerCoordStateObj *act_state;
    s32 act_mode_id;
    EnbVec3f mode_pos;
    u8 reserved_a08[0x08];
    EnbGhostMatrixNode matrix_node;
    u32 reserved_a98[0x02];
    u32 active_flag;
    u32 reserved_aa4[0x03];
    EnbSceneObjTargetBox target_box_ab0;
    u32 reserved_ac8[0x02];
    s32 slot_offset_ad0;
    f32 eye_y_offset_ad4;
    u32 reserved_ad8[0x02];
    f32 breath_timer_ae0;
    u8 stress_ae4[0x0C];
    f32 stress_rate_af0;
    u8 stress_af4[0x08];
    u8 stress_flags_afc;
    u8 pad_afd[3];
    u8 stress_tail_b00[0x14];
    const void *sub_list_vtable;
    u32 sub_list_reserved;
    void *sub_list_items;
    s32 sub_list_count;
    u8 sub_list_tail[0x14];
    const void *turn_vtable;
    f32 turn_pitch;
    f32 turn_yaw;
    f32 turn_pitch_target;
    f32 turn_yaw_target;
    f32 turn_rate;
    u8 turn_tail[0x14];
    EnbVec3f look_dir_b60;
    f32 scale_b6c;
    u32 turn_speed_bits;
    f32 time_scale_b74;
    u32 reserved_b78[0x02];
    EnbVec3f vel_b80;
    f32 scale_b8c;
    const u8 *target_node_b90;
    u8 target_node_flag_b94;
    u8 pad_b95[3];
    void *hud_ptr_b98;
} EnbPlayerCoordWork;

/* 0x002135C0 */
void EnbPlayerCoord_AlignFacingA(void *coord_raw);
/* 0x002136F0 */
void EnbPlayerCoord_OnLadderChecked(void *coord_raw, s32 has_param);
/* 0x00213770 */
void EnbPlayerCoord_AlignFacingB(void *coord_raw);
/* 0x002138A0 */
void EnbPlayerCoord_TriggerStepImpact(void *coord_raw, s32 step_height);
/* 0x002139E0 */
void EnbPlayerCoord_NotifySlot06(void *coord_raw);
/* 0x00213A00 */
void EnbPlayerCoord_UpdateFacing(void *coord_raw);
/* 0x00213A60 */
void EnbPlayerCoord_NotifySlotBase10(void *coord_raw);
/* 0x00213A80 */
void EnbPlayerCoord_NotifySlotBase20(void *coord_raw);
/* 0x00213AA0 */
void EnbPlayerCoord_NotifySlot13(void *coord_raw);
/* 0x00213AC0 */
void EnbPlayerCoord_NotifySlotBase10Alt(void *coord_raw);
/* 0x00213AE0 */
void EnbPlayerCoord_AccumVisionStress(void *coord_raw, const void *list_raw, f32 scale);
/* 0x00213B80 */
void EnbPlayerCoord_AddStress(void *coord_raw, f32 delta);
/* 0x00213B90 */
void EnbPlayerCoord_ApplyStress(void *coord_raw, s32 force_flag, f32 delta);
/* 0x00213BA0 */
void EnbPlayerCoord_FaceTargetPoint(void *coord_raw, const void *look_target_raw);
/* 0x00213E70 */
void EnbPlayerCoord_SetLocomotionModePos(void *coord_raw, u32 mode_id, const void *pos_raw);
/* 0x00213F80 */
void EnbPlayerCoord_SetLocomotionMode(void *coord_raw, u32 mode_id);
/* 0x00214080 */
void EnbPlayerCoord_SetTimeScale(void *coord_raw, f32 time_scale);
/* 0x002140E0 */
void EnbPlayerCoord_ResetMotionState(void *coord_raw);
/* 0x00214120 */
void EnbPlayerCoord_BindTargetNode(void *coord_raw, void *target_node);
/* 0x00214140 */
void EnbPlayerCoord_GetViewOrigin(EnbVec4f *out_pos, void *coord_raw);
/* 0x00214330 */
void EnbPlayerCoord_GetEyeOffset(EnbVec4f *out_offset, void *coord_raw);
/* 0x002143A0 */
void EnbPlayerCoord_InitTransform(void *coord_raw, const void *pos_raw, const void *rot_raw);
/* 0x00214500 */
void EnbPlayerCoord_Step(void *coord_raw, void *extra_raw, f32 dt);
/* 0x00214AF0 */
s32 EnbPlayerCoord_Construct(void *coord_raw);

#endif /* PLAYER_PLAYER_COORD_H */
