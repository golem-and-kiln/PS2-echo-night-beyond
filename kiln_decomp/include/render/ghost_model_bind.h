#ifndef RENDER_GHOST_MODEL_BIND_H
#define RENDER_GHOST_MODEL_BIND_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostModelBindPostVtable {
    u32 reserved_00[2];
    void (*destroy)(void *self, s32 delete_flag);
    u32 reserved_0c[4];
    void (*post_draw)(void *self);
} EnbGhostModelBindPostVtable;

typedef struct EnbGhostModelBindBlurObj {
    const EnbGhostModelBindPostVtable *vtable;
    f32 alpha;
    u32 timer_08;
    f32 scale_0c;
    s32 cur_r;
    s32 cur_g;
    s32 target_r;
    s32 target_g;
    s32 base_r;
    s32 base_g;
    s32 extra_28;
} EnbGhostModelBindBlurObj;

typedef struct EnbGhostModelBindColorRig {
    u8 reserved_00[0x4BF0];
    s32 start_r;
    s32 start_g;
    s32 peak_r;
    s32 peak_g;
    s32 end_r;
    s32 end_g;
} EnbGhostModelBindColorRig;

typedef struct EnbGhostModelBindEnvSub24 {
    u8 reserved_00[0x3C];
    f32 blur_rate;
    f32 blur_dir;
    u8 reserved_44[0x2C];
    f32 blur_alpha_target;
} EnbGhostModelBindEnvSub24;

typedef struct EnbGhostModelBindEnvSub64 {
    u8 reserved_00[0x1C];
    f32 default_turn_rate;
} EnbGhostModelBindEnvSub64;

typedef struct EnbGhostModelBindEnvSub70Base {
    u32 reserved_00;
    const void *cfg_ptr;
} EnbGhostModelBindEnvSub70Base;

typedef struct EnbGhostModelBindEnvSub70Cfg {
    u8 reserved_00[0x64];
    f32 alpha_min;
    f32 alpha_max;
} EnbGhostModelBindEnvSub70Cfg;

typedef struct EnbGhostModelBindEnvSub74 {
    u8 reserved_00[0x5C];
    f32 blur_bias;
    f32 stress_denom;
    f32 blur_alpha_min;
    f32 blur_alpha_max;
    s32 square_alpha;
    s32 square_color;
} EnbGhostModelBindEnvSub74;

typedef struct EnbGhostModelBindEnvSubB4 {
    u8 reserved_00[0x20];
    f32 alpha_min;
    f32 blur_hold_sec;
    f32 blur_pulse_sec;
} EnbGhostModelBindEnvSubB4;

typedef struct EnbGhostModelBindEnvInner {
    u8 reserved_00[0x24];
    const EnbGhostModelBindEnvSub24 *sub_24;
    u8 reserved_28[0x3C];
    const EnbGhostModelBindEnvSub64 *sub_64;
    u8 reserved_68[0x08];
    const EnbGhostModelBindEnvSub70Cfg *sub_70_cfg;
    const EnbGhostModelBindEnvSub74 *sub_74;
    u8 reserved_78[0x3C];
    const EnbGhostModelBindEnvSubB4 *sub_b4;
} EnbGhostModelBindEnvInner;

typedef struct EnbGhostModelBindEnvRoot {
    u32 reserved_00;
    const EnbGhostModelBindEnvInner *inner;
} EnbGhostModelBindEnvRoot;

typedef struct EnbGhostModelBindPtrList {
    u32 reserved_00;
    void **items;
    s32 count;
    s32 capacity;
} EnbGhostModelBindPtrList;

typedef struct EnbGhostModelBindUnit {
    u8 reserved_00[0x08];
    void *map_obj;
    u32 reserved_0c;
    EnbGhostModelBindColorRig *color_rig;
    u8 reserved_14[0x04];
    u8 sub_holder_18[0x08];
    EnbGhostModelBindPtrList bind_list;
    u8 reserved_30[0x34];
    EnbGhostModelBindBlurObj *post_obj;
    u8 reserved_68[0x156C];
    f32 stress_value;
} EnbGhostModelBindUnit;

typedef struct EnbGhostModelBindSmoother {
    f32 value;
    f32 vel;
    f32 target;
    u8 flags;
    u8 pad_0d[3];
    const EnbGhostModelBindEnvSubB4 *cfg;
} EnbGhostModelBindSmoother;

typedef struct EnbGhostModelBindWork {
    const void *vtable;
    u8 active_flag;
    u8 pad_05[3];
    EnbGhostModelBindUnit *unit;
    f32 alpha_cur;
    f32 blend_scale;
    f32 alpha_target;
    f32 cam_offset;
    f32 blur_vel;
    f32 blur_sign;
    f32 blur_timer;
    EnbGhostModelBindSmoother smooth_x;
    EnbGhostModelBindSmoother smooth_y;
    u8 pulse_active;
    u8 pad_51[3];
    f32 pulse_timer;
    f32 saved_alpha;
    u8 override_active;
    u8 pad_61[3];
    EnbGhostModelBindBlurObj *blur_obj;
} EnbGhostModelBindWork;

typedef struct EnbGhostModelBindDispEntry {
    u8 reserved_00[0x10];
    u32 display_lo;
    u8 display_hi_bytes[4];
    u8 reserved_18[0x10];
} EnbGhostModelBindDispEntry;

typedef struct EnbGhostModelBindBlurState {
    u32 reserved_00;
    f32 intensity;
} EnbGhostModelBindBlurState;

typedef struct EnbGhostModelBindStressFlag {
    u8 active_flag;
    u8 align_pad[3];
    u32 status_word;
} EnbGhostModelBindStressFlag;

typedef struct EnbGhostBlurSubState {
    u32 mode_word;
    u32 state_word;
    u32 param_word;
} EnbGhostBlurSubState;

typedef struct EnbGhostModelBindTurnLerp {
    f32 pitch_cur;
    f32 yaw_cur;
    f32 pitch_target;
    f32 yaw_target;
    f32 remaining_time;
    f32 duration;
    u8 flags;
    u8 pad_19[19];
    u32 state_word;
} EnbGhostModelBindTurnLerp;

/* 0x00215ED0 */
void *EnbGhostModelBind_GetLabel(void *unused_raw);
/* 0x00215EE0 */
void EnbGhostModelBind_Reset(void *bind_raw);
/* 0x00215F40 */
void EnbGhostModelBind_ResetView(void *bind_raw);
/* 0x00215F80 */
void EnbGhostModelBind_SetBlurAlpha(void *bind_raw, f32 alpha);
/* 0x00215FB0 */
void EnbGhostModelBind_StartBlurEffect(void *bind_raw, f32 alpha);
/* 0x00216080 */
void EnbRenderUnit_PostDraw(void *unit_raw, void *viewport_raw);
/* 0x002160C0 */
void EnbRenderUnit_CopyCamMatrix(void *out_mat, void *unit_raw);
/* 0x00216360 */
void EnbGhostModelBind_InitSmoothers(void *bind_raw);
/* 0x002163B0 */
void EnbGhostModelBind_Step(void *bind_raw, f32 dt);
/* 0x00216860 */
void EnbGhostModelBind_Cleanup(void *bind);
/* 0x00216970 */
void EnbGhostModelBind_AttachToUnit(void *bind_raw, void *unit_raw);
/* 0x00216A70 */
void EnbGhostModelBind_DrawBlurPass(const void *state_raw, void *viewport_raw);
/* 0x00217090 */
void EnbRenderGif_PushAdWord(EnbGifStreamCursor *cursor, const void *qword_ptr);
/* 0x002170C0 */
void EnbPlayerStressState_ClearFlags(void *state_raw);
/* 0x002170D0 */
void EnbGhostBlurSub_Reset(void *sub_raw);
/* 0x002170E0 */
void *EnbPtrList_RemoveAt(void *list_raw, s32 index);
/* 0x00217160 */
void EnbPlayerTurnLerp_ResetDefault(void *lerp_raw);
/* 0x002171C0 */
void EnbPlayerTurnLerp_ResetAngle(void *lerp_raw, f32 angle);

#endif /* RENDER_GHOST_MODEL_BIND_H */
