#ifndef FIELD_GHOST_RENDER_HOOK_OPS_H
#define FIELD_GHOST_RENDER_HOOK_OPS_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GHOST_HOOK_DEBUG_RGBA 0x80FF0000U

void EnbGhostRenderHook_DrawRange(EnbGhostRenderHookView *hook, EnbDrawViewport *viewport);
void EnbGhostRenderHook_Init(void *hook_raw);
s32 EnbGhostRenderHook_TestCylinder(const EnbGhostRenderHookView *hook, const EnbCylCollider *other, EnbGhostCylPushResult *out_push);
void EnbGhostRenderHook_SetRange(void *hook_obj, const void *pos_ref, f32 radius, f32 half_height);
s32 EnbGhostRenderHook_TestSegment(const EnbGhostRenderHookView *hook, const EnbSegment3f *seg, EnbVec2f *out_t_range);
s32 EnbGhostRenderHook_TestSegmentSub(const EnbGhostRenderHookView *hook, const EnbCylCollider *other, EnbCylCollider *out_push);
void EnbGhostRenderHook_DrawRangeThunk(void *sub_self_raw, EnbDrawViewport *viewport);
void *EnbGhostRenderHook_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void EnbHitProbeCtx_RenderHitModelThunk(void *sub_self_raw, EnbDrawViewport *viewport);
void *EnbHitProbeCtx_DestroyThunk(void *sub_self_raw, s16 delete_flag);

#endif /* FIELD_GHOST_RENDER_HOOK_OPS_H */
