#ifndef FIELD_GHOST_MANIPULATOR_H
#define FIELD_GHOST_MANIPULATOR_H

#include "types/all_types.h"

#define ENB_GHOST_DEBUG_COLOR_BLUE 0x80FF0000U

void EnbGhostActor_OnRenderSlot20(void *actor_raw);
void EnbGhostActor_OnRenderSlot19(void *actor_raw, void *render_ctx);
EnbGhostTargetInfo *EnbGhostActor_EvalTargetState(EnbGhostTargetInfo *out_info, void *actor_raw);
s32 EnbGhostActor_CheckSphereHit(void *actor_raw, EnbGhostRangeOut *out_hit, const EnbCylCollider *sphere);
s32 EnbGhostActor_CheckVisibilityCone(void *actor_raw, void *probe_out_raw, const void *seg_raw);
EnbGhostObj *EnbGhostActor_GetModelObjAlt(const void *actor_raw);
EnbGhostObj *EnbGhostActor_GetModelObj(const void *actor_raw);
s32 EnbGhostActor_IsTargetRangeActive(const void *actor_raw);
s32 EnbGhostActor_ReturnZeroSlot09(void);
void EnbGhostActor_EnterExitProfileScope(void);
void EnbGhostActor_ApplyTransformPose(void *actor_raw, const EnbGhostTransformParams *params);
void EnbGhostActor_BuildTransformMatPair(
    EnbGhostRenderMatrixPair *out_pair,
    const EnbVec3f *pos,
    const EnbVec3f *rot);
EnbMat44 *EnbGhostMat44_RotateY(EnbMat44 *mat, f32 angle_rad);
EnbMat44 *EnbGhostMat44_RotateZ(EnbMat44 *mat, f32 angle_rad);
EnbMat44 *EnbGhostMat44_RotateX(EnbMat44 *mat, f32 angle_rad);
f32 EnbGhostManip_ReadFloatPtr(const f32 *val_ptr);
EnbMat44 *EnbGhostMat44_SetIdentity(EnbMat44 *mat);
void EnbGhostActor_DrawOrEnqueueRender(void *actor_raw, void *render_ctx_raw, void *cam_ctx_raw);
s32 EnbGhostActor_HookSlot02Zero(void);
s32 EnbGhostActor_HookSlot05Zero(void);
void EnbGhostActor_StepVmdCtrlClear(void *actor_raw);
void EnbGhostActor_StepSoundSlotsAndTarget(void *actor_raw, f32 dt);

#endif /* FIELD_GHOST_MANIPULATOR_H */
