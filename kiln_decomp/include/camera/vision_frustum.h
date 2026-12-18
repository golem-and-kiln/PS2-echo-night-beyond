#ifndef ENB_CAMERA_VISION_FRUSTUM_H
#define ENB_CAMERA_VISION_FRUSTUM_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void EnbVisionFrustum_Build(EnbSpanFrustumState *frustum, const EnbVec4f *eye_pos, const EnbVec2f *rot_xy, s32 has_corners, const EnbVec4f *corner_a, const EnbVec4f *corner_b, const EnbVec4f *corner_c);
void EnbVisionFrustum_BuildFromPresetCorners(EnbSpanFrustumState *frustum, const EnbVec4f *eye_pos, const EnbVec2f *rot_xy, s32 has_corners, s32 use_preset_corners);
void EnbVisionFrustum_BuildFromMatrix(EnbSpanFrustumState *frustum, const EnbMat44 *cam_mat, s32 has_corners, s32 use_preset_corners);
void *EnbVisionFrustum_Destroy(void *self_raw, s16 delete_flag);

#ifdef __cplusplus
}
#endif

#endif /* ENB_CAMERA_VISION_FRUSTUM_H */
