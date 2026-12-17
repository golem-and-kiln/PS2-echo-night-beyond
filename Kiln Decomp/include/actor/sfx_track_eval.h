#ifndef ACTOR_SFX_TRACK_EVAL_H
#define ACTOR_SFX_TRACK_EVAL_H

#include "common.h"
#include "types/all_types.h"
#include "actor/sfx_types.h"

void *EnbSfxTrackData_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxTrackBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxTrackEvalBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxTrackEvalScalar_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxTrackEvalVec_Destroy(void *self_raw, s16 delete_flag);

f32 EnbSfxCurve_ConstZeroFloat(f32 t);
f32 EnbSfxCurve_LinearFloat(f32 t);
f32 EnbSfxCurve_EaseOutQuadFloat(f32 t);
f32 EnbSfxCurve_EaseInQuadFloat(f32 t);
f32 EnbSfxCurve_EaseOutCubicFloat(f32 t);
f32 EnbSfxCurve_EaseInCubicFloat(f32 t);
s32 EnbSfxTrackFloat_Sample(EnbSfxTrackEval *eval, s32 frame);

void *EnbSfxTrackVec2Slot_Init(void *self_raw);
void *EnbSfxTrackFloatSlot_Init(void *self_raw);
void *EnbSfxFloatPair_Init(void *pair_raw);
void *EnbSfxVec2f_Init(void *vec_raw);
void *EnbSfxTrackU8Slot_Init(void *self_raw);
void *EnbSfxTrackRgb8Slot_Init(void *self_raw);
void *EnbSfxTrackVec3Slot_Init(void *self_raw);
EnbSfxTrackList *EnbSfxTrackList_Init(EnbSfxTrackList *list);
void *EnbSfxTrackList_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxRotVec3_Init(void *vec_raw);
void *EnbSfxVec3f_Init(void *vec_raw);
s32 EnbSfxTrackEval_AlwaysActive(void *self_raw);
void EnbSfxTrackEval_NoopA(void);
void EnbSfxTrackEval_NoopB(void);
void EnbSfxTrackEval_InitTargetsNoop(void *self_raw, u32 param, void *a, void *b);
void EnbSfxTrackEval_InitTargetsThunk(void *sub_self_raw, u32 param, void *a, void *b);

f32 EnbSfxCurve_ConstZeroU8(f32 t);
f32 EnbSfxCurve_LinearU8(f32 t);
f32 EnbSfxCurve_EaseOutQuadU8(f32 t);
f32 EnbSfxCurve_EaseInQuadU8(f32 t);
f32 EnbSfxCurve_EaseOutCubicU8(f32 t);
f32 EnbSfxCurve_EaseInCubicU8(f32 t);

f32 EnbSfxCurve_ConstZeroRgb8(f32 t);
f32 EnbSfxCurve_LinearRgb8(f32 t);
f32 EnbSfxCurve_EaseOutQuadRgb8(f32 t);
f32 EnbSfxCurve_EaseInQuadRgb8(f32 t);
f32 EnbSfxCurve_EaseOutCubicRgb8(f32 t);
f32 EnbSfxCurve_EaseInCubicRgb8(f32 t);

f32 EnbSfxCurve_ConstZeroVec2(f32 t);
f32 EnbSfxCurve_LinearVec2(f32 t);
f32 EnbSfxCurve_EaseOutQuadVec2(f32 t);
f32 EnbSfxCurve_EaseInQuadVec2(f32 t);
f32 EnbSfxCurve_EaseOutCubicVec2(f32 t);
f32 EnbSfxCurve_EaseInCubicVec2(f32 t);

f32 EnbSfxCurve_ConstZeroVec3(f32 t);
f32 EnbSfxCurve_LinearVec3(f32 t);
f32 EnbSfxCurve_EaseOutQuadVec3(f32 t);
f32 EnbSfxCurve_EaseInQuadVec3(f32 t);
f32 EnbSfxCurve_EaseOutCubicVec3(f32 t);
f32 EnbSfxCurve_EaseInCubicVec3(f32 t);

s32 EnbSfxTrackVec3_Sample(EnbSfxTrackEval *eval, s32 frame);
s32 EnbSfxTrackVec2_Sample(EnbSfxTrackEval *eval, s32 frame);
s32 EnbSfxTrackRgb8_Sample(EnbSfxTrackEval *eval, s32 frame);
s32 EnbSfxTrackU8_Sample(EnbSfxTrackEval *eval, s32 frame);

#endif /* ACTOR_SFX_TRACK_EVAL_H */
