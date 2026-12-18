#ifndef RENDER_POLYG_NOISE_MATH_H
#define RENDER_POLYG_NOISE_MATH_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPolygNoiseState {
    s32 perm_table[512];
    f32 grad_table[512];
    u8 reserved_storage[0xDC];
    f32 cached_gain;
    u32 state_flags;
} EnbPolygNoiseState;

/* 0x002252E0 */ f32 EnbPolygNoise_EvalOctaves(void *noise_raw, f32 x, f32 lacunarity, f32 gain, f32 octaves);
/* 0x00225670 */ s32 EnbPolygNoise_SampleDisplacement(void *noise_raw, void *out_vec_raw, const void *cfg_raw, f32 t, f32 duration);
/* 0x00225B10 */ void EnbPolygNoise_InitTable(void *noise_raw);
/* 0x00225CD0 */ void EnbPolygMath_BuildAxisAngleMat(void *out_mat_raw, const void *axis_raw, f32 angle_rad);
/* 0x00225D60 */ void EnbPolygMath_CrossVec3(void *out_vec_raw, const void *lhs_raw, const void *rhs_raw);
/* 0x00225D90 */ void EnbPolygMath_NormalizeVec3(void *out_vec_raw, const void *in_vec_raw);
/* 0x00225DD0 */ void EnbPolygMath_MulMat33Vec3(void *out_vec_raw, const void *vec_raw, const void *mat_raw);
/* 0x00225E10 */ void EnbPolygMath_BuildBasisFromYawPitch(void *out_mat_raw, f32 yaw_rad, f32 pitch_rad, f32 roll_rad);
/* 0x00225EB0 */ void EnbPolygMath_BuildBasisFromEulerYXZ(void *out_mat_raw, f32 yaw_rad, f32 pitch_rad, f32 roll_rad);
/* 0x00225F50 */ void EnbPolygMath_MulMat44(void *out_mat_raw, const void *lhs_raw, const void *rhs_raw);
/* 0x00225FD0 */ void EnbPolygMath_SetTranslateMat44(void *out_mat_raw, f32 x, f32 y, f32 z);
/* 0x00226030 */ void EnbPolygMath_SetScaleMat44(void *out_mat_raw, f32 sx, f32 sy, f32 sz);
/* 0x00226090 */ void EnbPolygMath_QuatToMat44(void *out_mat_raw, const void *quat_raw);
/* 0x002261A0 */ void EnbPolygMath_EvalBezierVec4(void *out_vec_raw, const void *p0_raw, const void *p1_raw, const void *t0_raw, const void *t1_raw, f32 t);
/* 0x00226250 */ void EnbPolygMath_LerpVec4(void *out_vec_raw, const void *a_raw, const void *b_raw, f32 ratio);
/* 0x00226290 */ void EnbPolygMath_SetIdentityMat44(void *out_mat_raw);
/* 0x002262C0 */ s32 EnbPolygEmitter_BuildScene(void *emitter_raw);
/* 0x00226320 */ f32 EnbPolygEmitter_StepAll(void *emitter_raw);
/* 0x002265D0 */ void EnbPolygEmitter_NoopSlot01(void *emitter_raw);
/* 0x002265E0 */ void EnbPolygEmitter_NoopSlot00(void *emitter_raw);

#endif /* RENDER_POLYG_NOISE_MATH_H */
