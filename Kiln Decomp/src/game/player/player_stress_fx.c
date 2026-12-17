#include "player/player_stress_fx.h"
#include "player/player_act_modes.h"
#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* 0x00217210 */
f32 EnbPlayerStress_GetNormalized(const void *stress_raw) {
    const EnbPlayerStressWork *stress = (const EnbPlayerStressWork *)stress_raw;
    const EnbPlayerStressEnvRoot *env = (const EnbPlayerStressEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    f32 ratio = stress->stress_val / env->inner->stress_cfg->stress_denom;
    return *EnbMath_ClampF32Ptr((const f32 *)(const void *)kEnbRoData_Table_909, &ratio,
                                (const f32 *)(const void *)kEnbRoData_Table_910);
}

/* 0x00217280 */
void EnbPlayerStress_Reset(void *stress_raw) {
    EnbPlayerStressWork *stress = (EnbPlayerStressWork *)stress_raw;
    stress->impulse_accum = 0.0f;
    stress->delta_rate = 0.0f;
}

/* 0x00217290 */
void EnbPlayerStress_Add(void *stress_raw, s32 direct_flag, f32 delta) {
    EnbPlayerStressWork *stress = (EnbPlayerStressWork *)stress_raw;
    const EnbPlayerStressEnvRoot *env = (const EnbPlayerStressEnvRoot *)gEnbScene_DefaultEnvRootPtr;

    if (direct_flag == 0) {
        f32 room_raw = env->inner->stress_cfg->stress_max - (stress->stress_val + stress->impulse_accum);
        f32 room = *EnbMath_MaxF32Ptr((const f32 *)(const void *)kEnbRoData_Table_907, &room_raw);
        f32 clamped = *EnbMath_ClampF32Ptr((const f32 *)(const void *)kEnbRoData_Table_908, &delta, &room);
        stress->impulse_accum += clamped;
    } else {
        stress->impulse_accum += delta;
    }
}

/* 0x00217330 */
void EnbPlayerStress_Step(void *stress_raw, f32 dt) {
    EnbPlayerStressWork *stress = (EnbPlayerStressWork *)stress_raw;
    const EnbPlayerStressEnvRoot *env = (const EnbPlayerStressEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    const EnbPlayerStressEnvCfg *cfg = env->inner->stress_cfg;
    EnbDebugTextWriterStorage writer;
    f32 beat_period;

    stress->flags |= 1U;
    stress->prev_stress_val = stress->stress_val;

    if (((stress->flags >> 1) & 1U) != 0U) {
        stress->stress_val = 0.0f;
        return;
    }

    if (stress->hold_timer > 0.0f) {
        f32 dropped = stress->stress_val - stress->hold_timer;
        stress->stress_val = *EnbMath_MaxF32Ptr(&cfg->stress_min, &dropped);
        stress->impulse_accum = 0.0f;
        stress->delta_rate = 0.0f;
        stress->flags |= 1U;
        EnbPlayerSubsysGroup_Broadcast(stress->sub_holder_30, 0x520AU, 2U, NULL);
    }

    stress->hold_timer = 0.0f;

    if (stress->impulse_accum > 0.0f) {
        f32 clamped_imp;
        f32 new_val;

        EnbDebugTextWriter_Construct(&writer);
        clamped_imp = *EnbMath_MinF32Ptr(&stress->impulse_accum, &cfg->decay_rate);
        EnbDebugTextWriter_DrawFormatted(&writer, (const char *)(const void *)kEnbRoData_Table_2426, 32.0f, 200.0f,
                                         SCE__fptodp(clamped_imp));
        new_val = stress->stress_val + clamped_imp * dt;
        stress->stress_val = *EnbMath_ClampF32Ptr(&cfg->stress_min, &new_val, &cfg->stress_denom);
        stress->impulse_accum = 0.0f;
        EnbDebugTextWriter_Destroy(&writer, -1);
    } else {
        f32 diff = stress->target_stress - stress->stress_val;
        f32 rise_rate = (diff <= 0.0f) ? cfg->rise_rate_high : cfg->rise_rate_low;
        f32 accel = (2.0f * (diff - stress->delta_rate * rise_rate)) / (rise_rate * rise_rate);
        f32 clamped_accel;
        f32 min_accel;
        f32 next_rate;
        f32 min_rate;

        EnbDebugTextWriter_Construct(&writer);
        EnbDebugTextWriter_DrawFormatted(&writer, (const char *)(const void *)kEnbRoData_Table_2427, 32.0f, 120.0f,
                                         SCE__fptodp(stress->target_stress));
        EnbDebugTextWriter_DrawFormatted(&writer, (const char *)(const void *)kEnbRoData_Table_2428, 32.0f, 140.0f,
                                         SCE__fptodp(diff));
        EnbDebugTextWriter_DrawFormatted(&writer, (const char *)(const void *)kEnbRoData_Table_2429, 32.0f, 160.0f,
                                         SCE__fptodp(accel));

        min_accel = -cfg->decay_delay_base;
        clamped_accel = *EnbMath_ClampF32Ptr(&min_accel, &accel, &cfg->decay_delay_base);
        next_rate = stress->delta_rate + clamped_accel * dt;
        min_rate = -cfg->decay_rate;
        stress->delta_rate = *EnbMath_ClampF32Ptr(&min_rate, &next_rate, &cfg->decay_rate);

        EnbDebugTextWriter_DrawFormatted(&writer, (const char *)(const void *)kEnbRoData_Table_2430, 32.0f, 180.0f,
                                         SCE__fptodp(stress->delta_rate));
        stress->stress_val += stress->delta_rate * dt;
        EnbDebugTextWriter_Destroy(&writer, -1);
    }

    EnbDebugTextWriter_Construct(&writer);
    EnbDebugTextWriter_DrawFormatted(&writer, (const char *)(const void *)kEnbRoData_Table_2431, 0.0f, 100.0f,
                                     SCE__fptodp(stress->stress_val));
    EnbDebugTextWriter_Destroy(&writer, -1);

    if (((stress->flags >> 1) & 1U) == 0U &&
        stress->stress_val >= cfg->danger_threshold &&
        stress->heart.active == 0) {
        stress->heart.active = 1;
        stress->heart.duration_bits = 0x3F800000U;
        stress->heart.timer = 1.0f;
        stress->heart.triggered = 0;
    }

    if (stress->heart.active != 0) {
        if ((EnbPlayerHeartState_Step(&stress->heart, stress->stress_val, dt) & 0xFF) == 1) {
            stress->flags |= 2U;
            EnbPlayerSubsysGroup_Broadcast(stress->sub_holder_30, 0x520AU, 0U, NULL);
        }
    }

    if (((stress->flags >> 1) & 1U) != 0U) {
        return;
    }

    stress->beat_timer += dt;
    beat_period = 60.0f / stress->stress_val;
    if (beat_period > 0.0f && stress->beat_timer > beat_period) {
        stress->beat_timer -= beat_period * (f32)(s32)(stress->beat_timer / beat_period);
        stress->flags |= 1U;
    }

    if ((stress->flags & 1U) != 0U) {
        EnbPlayerSubsysGroup_Broadcast(stress->sub_holder_30, 0x520AU, 0U,
                                       (void *)(uptr)(s32)stress->stress_val);
    }
}

/* 0x00217880 */
void EnbPlayerHeartState_Reset(void *heart_raw) {
    EnbPlayerHeartWork *heart = (EnbPlayerHeartWork *)heart_raw;
    heart->active = 0;
    heart->duration_bits = 0;
    heart->timer = 0.0f;
    heart->triggered = 0;
}

/* 0x002178A0 */
f32 EnbPlayerHeartState_CalcPulseChance(void *unused_raw, f32 stress) {
    const EnbPlayerStressEnvRoot *env = (const EnbPlayerStressEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    const EnbPlayerStressEnvCfg *cfg = env->inner->stress_cfg;
    f32 danger = cfg->danger_threshold;
    (void)unused_raw;

    if (stress <= danger) {
        return 0.0f;
    }
    if (stress > cfg->stress_denom) {
        return 1.0f;
    }
    return cfg->pulse_chance_min +
           ((stress - danger) / (cfg->stress_denom - danger)) * (1.0f - cfg->pulse_chance_min);
}

/* 0x00217920 */
s32 EnbPlayerHeartState_Step(void *heart_raw, f32 stress, f32 dt) {
    EnbPlayerHeartWork *heart = (EnbPlayerHeartWork *)heart_raw;

    if (heart->active != 0) {
        EnbDebugTextWriterStorage writer;
        f32 rem;

        EnbDebugTextWriter_Construct(&writer);
        EnbDebugTextWriter_DrawFormatted(&writer, (const char *)(const void *)kEnbRoData_Table_2432, 400.0f, 130.0f,
                                         (s32)(60.0f * heart->timer));

        rem = heart->timer - dt;
        if (rem < 0.0f) {
            f32 chance_pct = 100.0f * EnbPlayerHeartState_CalcPulseChance(heart, stress);
            f32 roll_pct = (f32)(SCE__rand() % 100);
            heart->triggered = (u8)((chance_pct < roll_pct) ? 0U : 1U);
            if (heart->triggered == 1U || chance_pct <= 0.0f) {
                heart->active = 0;
            }
        } else {
            heart->timer = rem;
        }

        EnbDebugTextWriter_Destroy(&writer, -1);
    }

    return (s32)(s8)heart->triggered;
}
