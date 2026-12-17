#ifndef PLAYER_PLAYER_STRESS_FX_H
#define PLAYER_PLAYER_STRESS_FX_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPlayerStressEnvCfg {
    u8 reserved_00[0x04];
    f32 stress_min;
    u8 reserved_08[0x24];
    f32 stress_max;
    f32 danger_threshold;
    f32 stress_denom;
    f32 pulse_chance_min;
    u8 reserved_3c[0x08];
    f32 decay_rate;
    f32 decay_delay_base;
    f32 rise_rate_low;
    f32 rise_rate_high;
} EnbPlayerStressEnvCfg;

typedef struct EnbPlayerStressEnvInner {
    u8 reserved_00[0x64];
    const EnbPlayerStressEnvCfg *stress_cfg;
} EnbPlayerStressEnvInner;

typedef struct EnbPlayerStressEnvRoot {
    u32 reserved_00;
    const EnbPlayerStressEnvInner *inner;
} EnbPlayerStressEnvRoot;

typedef struct EnbPlayerHeartWork {
    u8 active;
    u8 pad_01[3];
    f32 timer;
    u32 duration_bits;
    u8 triggered;
    u8 pad_0d[3];
} EnbPlayerHeartWork;

typedef struct EnbPlayerStressWork {
    f32 stress_val;
    f32 delta_rate;
    f32 prev_stress_val;
    f32 target_stress;
    f32 impulse_accum;
    f32 hold_timer;
    u8 flags;
    u8 pad_19[3];
    EnbPlayerHeartWork heart;
    f32 beat_timer;
    u8 sub_holder_30[0x10];
} EnbPlayerStressWork;

/* 0x00217210 */
f32 EnbPlayerStress_GetNormalized(const void *stress_raw);
/* 0x00217280 */
void EnbPlayerStress_Reset(void *stress_raw);
/* 0x00217290 */
void EnbPlayerStress_Add(void *stress_raw, s32 direct_flag, f32 delta);
/* 0x00217330 */
void EnbPlayerStress_Step(void *stress_raw, f32 dt);
/* 0x00217880 */
void EnbPlayerHeartState_Reset(void *heart_raw);
/* 0x002178A0 */
f32 EnbPlayerHeartState_CalcPulseChance(void *unused_raw, f32 stress);
/* 0x00217920 */
s32 EnbPlayerHeartState_Step(void *heart_raw, f32 stress, f32 dt);

#endif /* PLAYER_PLAYER_STRESS_FX_H */
