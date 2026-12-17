#ifndef FIELD_HIT_DEBUG_PROBES_H
#define FIELD_HIT_DEBUG_PROBES_H

#include "common.h"
#include "types/all_types.h"

void EnbVmdHitRender_DrawDefaultScale(void *ctx_a, void *ctx_b, void *ctx_c);
void EnbVmdHitRender_Noop(void *self_raw);
void EnbVmdHitRender_SubmitPass(void *ctx_a, void *ctx_b, const EnbVmdHitBoundsArg *bounds_obj);
void EnbHitZOrder_EnqueueItem(EnbHitZOrderEntry *out_entry, EnbHitZOrderOwner *owner, s32 draw_layer,
                              void *draw_param, void *tag_obj, const EnbVec3f *pos, EnbHitCullNode *cull_node);
const f32 *EnbMath_MaxF32Ptr(const f32 *a, const f32 *b);
const f32 *EnbMath_MinF32Ptr(const f32 *a, const f32 *b);
void *EnbHitProbeCtx_Destroy(void *self_raw, s16 delete_flag);
void EnbHitProbeCtx_RenderHitModel(EnbHitProbeObj *probe, EnbDrawViewport *viewport);
s32 EnbHitProbeCtx_RunFloorRay(EnbHitProbeObj *probe, EnbHitRayResult *out_res, const EnbCollisionProbeInit *init_params);
s32 EnbHitProbeCtx_RunWallRay(EnbHitProbeObj *probe, EnbHitRayResult *out_res, const EnbCollisionProbeInit *init_params);
s32 EnbHitProbeCtx_RunSphereRay(EnbHitProbeObj *probe, EnbHitSphereResult *out_res, const EnbSegment3f *ray);

#endif /* FIELD_HIT_DEBUG_PROBES_H */
