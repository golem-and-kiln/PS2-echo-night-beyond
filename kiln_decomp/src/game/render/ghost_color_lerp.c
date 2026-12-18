#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/ghost_color_lerp.h"

static f32 enb_lerp_channel(u32 start_ch, u32 target_ch, f32 t) {
    return (f32)start_ch + (t * ((f32)target_ch - (f32)start_ch));
}

static u8 enb_clamp_channel_u8(f32 val, const f32 *min_f, const f32 *max_f) {
    const f32 *clamped = EnbMath_ClampF32Ptr(min_f, &val, max_f);
    s32 rounded = (s32)(*clamped);

    return (u8)(rounded & 0xFF);
}

void EnbColorLerp_Reset(EnbColorLerpState *state) {
    state->elapsed = 0.0f;
    state->duration = 0.0f;
    state->cur_rgba = 0U;
    state->target_rgba = 0U;
    state->ease_mode = 0U;
}

void EnbColorLerp_Update(u32 *out_rgba, const EnbColorLerpState *state) {
    const void *s32_min_raw = kEnbRoData_Table_283;
    const void *s32_max_raw = kEnbRoData_Table_284;
    const void *f32_min_raw = kEnbRoData_Table_280;
    const void *f32_max_raw = kEnbRoData_Table_281;
    const s32 *s32_min = s32_min_raw;
    const s32 *s32_max = s32_max_raw;
    const f32 *f32_min = f32_min_raw;
    const f32 *f32_max = f32_max_raw;
    s32 deltas[4];
    f32 t;
    u32 c0;
    u32 c1;
    u8 out_r;
    u8 out_g;
    u8 out_b;
    u8 out_a;
    s32 i;

    if (state->elapsed >= state->duration) {
        *out_rgba = state->target_rgba;
        return;
    }

    c0 = state->cur_rgba;
    c1 = state->target_rgba;
    for (i = 0; i < 4; i++) {
        s32 shift = (3 - i) * 8;
        s32 b_target = (s32)((c1 >> shift) & 0xFFU);
        s32 b_cur = (s32)((c0 >> shift) & 0xFFU);

        deltas[i] = b_target - b_cur;
        (void)EnbMath_ClampS32Ptr(s32_max, &deltas[i], s32_min);
    }

    if (state->elapsed < state->duration) {
        t = state->elapsed / state->duration;
        if (state->ease_mode == 1U) {
            t = t * t;
        }
    } else {
        t = 1.0f;
    }

    if (t <= 0.0f) {
        *out_rgba = state->cur_rgba;
        return;
    }
    if (t >= 1.0f) {
        *out_rgba = state->target_rgba;
        return;
    }

    out_a = enb_clamp_channel_u8(enb_lerp_channel((c0 >> 24) & 0xFFU, (c1 >> 24) & 0xFFU, t), f32_min, f32_max);
    out_b = enb_clamp_channel_u8(enb_lerp_channel((c0 >> 16) & 0xFFU, (c1 >> 16) & 0xFFU, t), f32_min, f32_max);
    out_g = enb_clamp_channel_u8(enb_lerp_channel((c0 >> 8) & 0xFFU, (c1 >> 8) & 0xFFU, t), f32_min, f32_max);
    out_r = enb_clamp_channel_u8(enb_lerp_channel(c0 & 0xFFU, c1 & 0xFFU, t), f32_min, f32_max);

    *out_rgba = ((u32)out_a << 24) | ((u32)out_b << 16) | ((u32)out_g << 8) | (u32)out_r;
}

s32 EnbColorLerp_IsFinished(const void *state_raw) {
    const EnbColorLerpState *state = state_raw;
    return !(state->elapsed < state->duration) ? 1 : 0;
}

void EnbColorLerp_Start(void *state_raw, const void *target_rgba_raw, u8 ease_mode, f32 duration, f32 extra_val) {
    EnbColorLerpState *state = state_raw;
    const u32 *target_rgba = target_rgba_raw;
    if (duration <= 0.0f) {
        u32 color = *target_rgba;

        state->target_rgba = color;
        state->cur_rgba = color;
        state->duration = 0.0f;
        state->elapsed = 0.0f;
        return;
    }

    EnbColorLerp_Update(&state->cur_rgba, state);
    state->target_rgba = *target_rgba;
    state->elapsed = 0.0f;
    state->duration = duration;
    state->ease_mode = ease_mode;
    state->extra_val = extra_val;
}

void EnbColorLerp_SetImmediate(void *state_raw, const void *color_rgba_raw) {
    EnbColorLerpState *state = state_raw;
    const u32 *color_rgba = color_rgba_raw;
    u32 color = *color_rgba;

    state->target_rgba = color;
    state->cur_rgba = color;
    state->duration = 0.0f;
    state->elapsed = 0.0f;
}

void EnbValuePairLerp_Step(EnbValuePairLerpState *state, f32 dt) {
    f32 ratio = state->remaining / state->duration;
    f32 next_rem = state->remaining - dt;
    f32 inv_ratio;

    state->remaining = (next_rem < 0.0f) ? 0.0f : next_rem;
    inv_ratio = 1.0f - ratio;
    state->cur_b = (s32)((ratio * (f32)state->start_b) + (inv_ratio * (f32)state->target_b));
    state->cur_a = (s32)((ratio * (f32)state->start_a) + (inv_ratio * (f32)state->target_a));
}

void EnbScalarTimer_Advance(EnbScalarTimerState *timer, f32 dt) {
    timer->elapsed += dt;
}

void EnbScalarTimer_Reset(EnbScalarTimerState *timer, f32 duration) {
    timer->elapsed = 0.0f;
    timer->duration = duration;
}
