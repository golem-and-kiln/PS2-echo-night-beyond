#ifndef ENB_CAMERA_GHOST_CAM_CTRL_H
#define ENB_CAMERA_GHOST_CAM_CTRL_H

#include "common.h"
#include "types/all_types.h"

/* 0x00154B10 */
void EnbGhostCamRegion_ExtractTarget(void *out_mat_raw, const void *cam_ctrl_raw);
/* 0x00154D50 */
void *EnbGhostCamCtrl_UpdateInput(void *ctrl_raw, const EnbGhostCamStickInput *input, f32 dt);
/* 0x00155380 */
const char *EnbGhostCamCtrl_GetDefaultLabel(void *ctrl_raw);
/* 0x00155390 */
void EnbGhostCamCtrl_Noop(void *ctrl_raw);
/* 0x001553A0 */
void EnbGhostCamCtrl_ApplyCamera(void *ctrl_raw, void *viewport_raw);
/* 0x00155510 */
void EnbGhostCamCtrl_DrawDebugLos(void *ctrl_raw, void *viewport_raw);
/* 0x001555B0 */
void EnbGhostCamCtrl_Step(void *ctrl_raw, f32 dt);
/* 0x001556A0 */
void EnbGhostCamCtrl_ConfigureRegion(void *ctrl_raw, const void *scene_raw, const void *preset_raw);
/* 0x00155A50 */
char *EnbPath128_Format(char *dst, const char *fmt, ...);

#endif
