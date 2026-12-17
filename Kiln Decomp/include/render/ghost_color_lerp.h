#ifndef ENB_RENDER_GHOST_COLOR_LERP_H
#define ENB_RENDER_GHOST_COLOR_LERP_H

#include "common.h"
#include "types/all_types.h"

void EnbColorLerp_Reset(EnbColorLerpState *state);
void EnbColorLerp_Update(u32 *out_rgba, const EnbColorLerpState *state);
s32 EnbColorLerp_IsFinished(const void *state_raw);
void EnbColorLerp_Start(void *state_raw, const void *target_rgba_raw, u8 ease_mode, f32 duration, f32 extra_val);
void EnbColorLerp_SetImmediate(void *state_raw, const void *color_rgba_raw);
void EnbValuePairLerp_Step(EnbValuePairLerpState *state, f32 dt);
void EnbScalarTimer_Advance(EnbScalarTimerState *timer, f32 dt);
void EnbScalarTimer_Reset(EnbScalarTimerState *timer, f32 duration);

#endif /* ENB_RENDER_GHOST_COLOR_LERP_H */
