#ifndef ENB_ACTOR_GHOST_STEER_STATES_H
#define ENB_ACTOR_GHOST_STEER_STATES_H

#include "common.h"
#include "types/all_types.h"


typedef struct EnbGhostSteerState {
    const void *vtable; /* +0x00 */
    f32 elapsed;        /* +0x04 */
    f32 vel_y;          /* +0x08 */
} EnbGhostSteerState;

typedef struct EnbGhostLeapState {
    const void *vtable; /* +0x00 */
    f32 elapsed;        /* +0x04 */
    s32 phase;          /* +0x08 */
} EnbGhostLeapState;

typedef struct EnbGhostSteerCtrlVtable {
    u32 reserved_00[2];
    void (*on_land_done)(void *ctrl_raw);                       /* +0x08 */
    u32 reserved_0c[3];
    void (*on_leap_done)(void *ctrl_raw);                       /* +0x18 */
    void (*enter_land)(void *ctrl_raw, f32 fall_speed);         /* +0x1C */
    u32 reserved_20[2];
    void (*enter_hard_land)(void *ctrl_raw);                    /* +0x28 */
} EnbGhostSteerCtrlVtable;

typedef struct EnbGhostSteerBodyView {
    u32 reserved_00;    /* +0x00 */
    f32 vel_y;          /* +0x04 */
} EnbGhostSteerBodyView;

typedef struct EnbGhostSteerCtrlView {
    const EnbGhostSteerCtrlVtable *vtable; /* +0x00 */
    u8 reserved_04[0x04];                  /* +0x04 */
    u8 subsys_group_08[0x24];              /* +0x08 */
    EnbGhostSteerBodyView *body_2c;        /* +0x2C */
} EnbGhostSteerCtrlView;

typedef struct EnbGhostSteerInputVec {
    f32 x;       /* +0x00 */
    f32 y;       /* +0x04 */
    f32 z;       /* +0x08 */
    f32 pad_0c;  /* +0x0C */
    f32 extra_10;/* +0x10 */
} EnbGhostSteerInputVec;

typedef struct EnbGhostSteerParam24 {
    u8 reserved_00[0xA0];
    f32 soft_land_threshold; /* +0xA0 */
    f32 hard_land_threshold; /* +0xA4 */
    f32 land_blend_duration; /* +0xA8 */
    f32 land_rise_accel;     /* +0xAC */
    f32 land_fall_accel;     /* +0xB0 */
    f32 land_max_fall_speed; /* +0xB4 */
    u8 reserved_b8[0x18];
    f32 steer_blend_time;    /* +0xD0 */
    u8 reserved_d4[0x0C];
    f32 leap_delay;          /* +0xE0 */
    f32 leap_accel;          /* +0xE4 */
    f32 leap_max_speed;      /* +0xE8 */
    f32 leap_air_speed;      /* +0xEC */
    f32 leap_jump_vel;       /* +0xF0 */
} EnbGhostSteerParam24;

typedef struct EnbGhostSteerParam64 {
    u8 reserved_00[0x1C];
    f32 gravity_scale; /* +0x1C */
} EnbGhostSteerParam64;

typedef struct EnbGhostSteerParam74 {
    u8 reserved_00[0x9C];
    f32 fall_timeout; /* +0x9C */
} EnbGhostSteerParam74;

typedef struct EnbGhostSteerEnvView {
    u8 reserved_00[0x24];
    const EnbGhostSteerParam24 *cfg_24; /* +0x24 */
    u8 reserved_28[0x3C];
    const EnbGhostSteerParam64 *cfg_64; /* +0x64 */
    u8 reserved_68[0x0C];
    const EnbGhostSteerParam74 *cfg_74; /* +0x74 */
} EnbGhostSteerEnvView;

typedef struct EnbGhostSteerEnvRootView {
    u32 header_word;
    const EnbGhostSteerEnvView *env_view;
} EnbGhostSteerEnvRootView;

/* Ghost landing, falling, leap, walk, glide, and idle steering states (0x00249540..0x00249E40). */

void EnbGhostLandState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt);
void EnbGhostLandState_Enter(void *state_raw, void *ctrl_raw, const f32 *vel_ptr);
void EnbGhostFallState_OnGroundContact(void *state_raw, void *ctrl_raw);
void EnbGhostFallState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt);
void EnbGhostFallState_Enter(void *state_raw, void *ctrl_raw, const void *param_raw);
void EnbGhostSteerState_ResetTimers(void *state_raw);
void EnbGhostLeapState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt);
void EnbGhostWalkSteerState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt);
void EnbGhostGlideSteerState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt);
void EnbGhostIdleSteerState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt);
void *EnbGhostLandState_Cleanup(void *state_raw);
s32 EnbGhostLandState_GetId(void *state_raw);
const void *EnbGhostLandState_GetName(void *state_raw);
f32 EnbGhostLandState_GetParam1C(void *state_raw);
void EnbGhostLandState_NoOpSlot20(void *state_raw);
void EnbGhostLandState_NoOpSlot12(void *state_raw);
void EnbGhostLandState_NoOpSlot13(void *state_raw);
void EnbGhostLandState_NoOpSlot14(void *state_raw);
void EnbGhostLandState_NoOpSlot15(void *state_raw);
void *EnbGhostFallState_Cleanup(void *state_raw);
s32 EnbGhostFallState_GetId(void *state_raw);
const void *EnbGhostFallState_GetName(void *state_raw);

#endif /* ENB_ACTOR_GHOST_STEER_STATES_H */
