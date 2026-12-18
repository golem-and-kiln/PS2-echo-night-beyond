#ifndef FIELD_GHOST_SHADOW_RENDER_H
#define FIELD_GHOST_SHADOW_RENDER_H

#include "common.h"
#include "types/all_types.h"

void EnbGhostShadowGroup_DrawCylinders(void *self_raw, void *viewport_raw);
s32 EnbGhostShadowGroup_AddCylinder(void *group_raw, const void *mat_raw, const f32 *start_angle_ptr,
                                    const f32 *end_angle_ptr, const void *rgba_raw, f32 radius, f32 half_height);
void *EnbGhostShadowItem_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostShadowGroup_ResetCount(void *group_raw);
void EnbGhostShadowGroup_Clear(void *group_raw);
s32 EnbGhostShadowArray_Alloc(void *slot_raw, s32 count);
s32 EnbGhostShadowArray_AllocFormatted(void *slot_raw, s32 count, const char *fmt, ...);
void *EnbGhostShadowItem_Construct(void *item_raw);

void EnbGhostRenderChannel_SubmitPass(void *chan_raw, void *viewport_raw);
s32 EnbGhostRenderChannel_AddQuad(void *chan_raw, const void *p0_raw, const void *p1_raw, const void *rgba_raw);
void EnbGhostRenderChannel_ResetCount(void *chan_raw);
void EnbGhostRenderChannel_Clear(void *chan_raw);
void *EnbGhostRenderQuad_Destroy(void *self_raw, s16 delete_flag);

void *EnbGhostShadowGroup_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostShadowArrayBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostShadowArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRenderChannel_Destroy(void *self_raw, s16 delete_flag);

void EnbGhostRenderChannel_SubmitPassThunk(void *sub_raw, void *viewport_raw);
void *EnbGhostRenderChannel_DestroyThunk(void *sub_raw, s16 delete_flag);
void EnbGhostShadowGroup_DrawCylindersThunk(void *sub_raw, void *viewport_raw);
void *EnbGhostShadowGroup_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* FIELD_GHOST_SHADOW_RENDER_H */
