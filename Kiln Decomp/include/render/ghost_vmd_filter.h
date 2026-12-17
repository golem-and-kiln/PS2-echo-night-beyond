#ifndef ENB_RENDER_GHOST_VMD_FILTER_H
#define ENB_RENDER_GHOST_VMD_FILTER_H

#include "common.h"
#include "types/all_types.h"

void EnbGhostVmdFilter_StepEnvelope(EnbGhostVmdEnvelope *filter, f32 dt);
void EnbGhostVmdFilter_ResetEnvelope(EnbGhostVmdEnvelope *filter);
void EnbGhostVmdFilter_SetPreset(EnbGhostVmdInterp *filter, s32 mode, f32 duration);
void EnbGhostVmdFilter_UpdateInterp(EnbGhostVmdInterp *filter, f32 step_dt);
void EnbGhostVmdPass_FlushDefault(void *adapter_raw, void *viewport_raw);
void EnbGhostVmdEffect_Init(EnbGhostRenderNode *node);
void EnbVmdCtrl_TriggerAction(void *vmd_ctrl, s32 action_id);
void EnbGhostVmdEffect_Render(void *node_raw, void *viewport_raw, f32 intensity);

#endif
