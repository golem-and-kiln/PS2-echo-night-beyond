#ifndef ENB_FIELD_SCENE_EXTRA_DEBUG_H
#define ENB_FIELD_SCENE_EXTRA_DEBUG_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

EnbSpanFrustumState *EnbVisionFrustum_Construct(EnbSpanFrustumState *frustum, f32 contrast_val);
void EnbSceneExtra4CE0_SetNegNormCol(EnbMat44 *mat, s32 col_idx, const void *vec_raw);
void EnbSceneExtra4CE0_Reset(void *extra_obj);

#ifdef __cplusplus
}
#endif

#endif /* ENB_FIELD_SCENE_EXTRA_DEBUG_H */
