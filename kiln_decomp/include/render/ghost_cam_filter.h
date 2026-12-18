#ifndef ENB_RENDER_GHOST_CAM_FILTER_H
#define ENB_RENDER_GHOST_CAM_FILTER_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GHOST_CAM_PHASE_IDLE     0U
#define ENB_GHOST_CAM_PHASE_ACTIVE   1U
#define ENB_GHOST_CAM_PHASE_FADEOUT  2U
#define ENB_GHOST_CAM_MIN_ALPHA_DONE 0.01f
#define ENB_GHOST_CAM_MAX_WEIGHT     0.5f
#define ENB_GHOST_CAM_SCAN_SCALE     0.1f
#define ENB_GHOST_CAM_CUTOFF_RATIO   0.3f

f32 EnbGhostCamFilter_EvalWeight(const void *filter);
void EnbGhostCamView_Step(void *view_raw, f32 dt);
void EnbGhostCamFilter_Init(EnbGhostCamViewFilter *filter);
void *EnbOwnedObj_ReleaseAndFree(void *slot_ptr, s16 delete_flag);
void *EnbGhostFilterSub_Construct(void *sub_raw);
void EnbWorldStepTimer_Update(void *timer_state, f32 dt);

#endif /* ENB_RENDER_GHOST_CAM_FILTER_H */
