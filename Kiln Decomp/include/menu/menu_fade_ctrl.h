#ifndef ENB_MENU_MENU_FADE_CTRL_H
#define ENB_MENU_MENU_FADE_CTRL_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local internal structures (not used in exported prototypes) */

typedef f32 (*EnbMenuEaseFn)(f32 t);

typedef struct EnbMenuFadeSlot16 {
    f32 duration;
    f32 reserved_04;
    f32 step_delay;
    u32 reserved_0c;
} EnbMenuFadeSlot16;

typedef struct EnbMenuAnimTrack16 {
    f32 start_time;
    s32 ease_mode;
    union {
        s32 step_mode;
        u32 rgba_word;
        f32 value;
        f32 vec2[2];
    };
    s32 aux_0c;
} EnbMenuAnimTrack16;

typedef struct EnbMenuFadeTrigger {
    s32 slot_idx;
    f32 value;
    u32 mask_flags;
    u32 reserved_0c;
} EnbMenuFadeTrigger;

typedef struct EnbMenuFadeTarget {
    u8 reserved_00[0x08];
    EnbMenuFadeTrigger *triggers;
    u8 reserved_0c[0x04];
    s32 node_count;
    u8 reserved_14[0x04];
    f32 fade_in_dur;
    f32 fade_out_dur;
    u8 reserved_20[0x28];
    s32 trigger_count;
} EnbMenuFadeTarget;

typedef struct EnbMenuAnimLayout {
    u8 reserved_00[0x10];
    s32 grid_slot;
    u8 reserved_14[0x04];
    u8 active_flags_18;
    u8 pad_19[3];
    f32 extra_dur;
    EnbMenuAnimTrack16 *uv_keys;
    EnbMenuAnimTrack16 *color1_keys;
    EnbMenuAnimTrack16 *color2_keys;
    EnbMenuAnimTrack16 *alpha_keys;
    EnbMenuAnimTrack16 *pos_keys;
    EnbMenuAnimTrack16 *rot_keys;
    s32 uv_key_count;
    s32 color1_key_count;
    s32 color2_key_count;
    s32 alpha_key_count;
    s32 pos_key_count;
    s32 rot_key_count;
    s32 subpanel_slot_idx;
    s32 widget_ref_idx;
    u32 flags;
} EnbMenuAnimLayout;

typedef struct EnbMenuAnimState {
    const void *vtable;
    u8 reserved_04[0x4C];
    f32 timer;
    f32 duration;
    EnbMenuAnimLayout *layout;
    s32 uv_idx;
    s32 color1_idx;
    s32 color2_idx;
    s32 alpha_idx;
    s32 pos_idx;
    s32 rot_idx;
    s32 dir_flag;
} EnbMenuAnimState;

typedef struct EnbMenuFadeCtrl {
    const void *vtable;
    EnbMenuFadeSlot16 *fade_slots;
    EnbMenuFadeTrigger *triggers_08;
    u8 reserved_0c[0x10];
    EnbMenuAnimState *states;
    u32 state_count;
    u8 owned;
    u8 pad_25[3];
    EnbMenuFadeTarget *target;
    u32 reserved_2c;
    void *bound_nodes[64];
    f32 timer;
    f32 duration;
    void *callback_obj;
    EnbPtmf callback;
    u32 active_flags;
} EnbMenuFadeCtrl;

typedef struct EnbMenuRectF {
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
} EnbMenuRectF;

typedef struct EnbMenuUvPair {
    s32 u;
    s32 v;
} EnbMenuUvPair;

/* Exported function prototypes */
s32 EnbMenuFade_StepTimer(void *fade_raw, f32 dt);
void EnbMenuFade_Start(void *fade_raw, void *panel_raw, u32 flags);
void EnbMenuFade_ResetKeyIndices(void *state_raw, s32 forward_flag);
void EnbMenuFade_DrawDebugInfo(void *state_raw, f32 x, f32 y);
s32 EnbMenuFade_HasRotTrack(const void *state_raw);
s32 EnbMenuFade_EvalPosRect(const void *state_raw, void *out_rect_raw, const EnbRect4i *src_rect);
s32 EnbMenuFade_HasColor2Track(const void *state_raw);
s32 EnbMenuFade_HasUvTrack(const void *state_raw);
s32 EnbMenuFade_HasAlphaTrack(const void *state_raw);
s32 EnbMenuFade_HasColor1Track(const void *state_raw);
void EnbMenuFade_EvalRotAngle(const void *state_raw, f32 *out_rad);
void EnbMenuFade_ComputePosRect(const void *state_raw, void *out_rect_raw, const EnbRect4i *src_rect);
void EnbMenuFade_EvalColor2(const void *state_raw, u32 *out_rgba);
void EnbMenuFade_EvalAlpha(const void *state_raw, u32 *out_rgba);
void EnbMenuFade_EvalColor1(const void *state_raw, u32 *out_rgba);
void EnbMenuFade_EvalUvPair(const void *state_raw, void *out_uv_raw);
f32 EnbMenu_EaseOutQuad(f32 t);
f32 EnbMenu_EaseInvLinear(f32 t);
f32 EnbMenu_EaseQuadIn(f32 t);
f32 EnbMenu_EaseLinear(f32 t);
f32 EnbMenu_EaseOne(f32 t);
f32 EnbMenu_EaseZero(f32 t);

#endif
