#ifndef ENB_RENDER_GHOST_CAM_TINT_H
#define ENB_RENDER_GHOST_CAM_TINT_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GHOST_TINT_RGBA_MASK_ALPHA 0x80U
#define ENB_GHOST_TINT_Z_MAX           0x7FFF
#define ENB_GHOST_TINT_Z_SUBPIXEL_MAX  0x7FFF0
#define ENB_GHOST_TINT_STRIP_WIDTH     64
#define ENB_GHOST_TINT_TEX_CENTER_X    256.0f
#define ENB_GHOST_TINT_TEX_CENTER_Y    224.0f
#define ENB_GHOST_TINT_TEX_FULL_SPAN   512.0f

void EnbGhostTintOverlay_Render(EnbColorLerpState *state, EnbDrawViewport *viewport);
void EnbGhostTintOverlay_SetupTargets(void *state_raw, void *viewport_raw, s32 unused_arg, const EnbRect4i *rect);
void EnbGhostCamObj_Stub02(void *self_raw);
void EnbGhostCamShake_Step(EnbGhostTintOverlayState *state);
void EnbGhostTintOverlay_SyncEnv(EnbGhostTintOverlayState *state);
void EnbGhostTintOverlay_Init(EnbGhostTintOverlayState *state);
void *EnbGhostPacketSub_Destroy(void *sub_raw, s16 delete_flag);
void *EnbGhostPacketSub_Construct(void *state_raw);
void EnbGhostCamBlur_RenderSimple(EnbGhostBlurState *blur, EnbDrawViewport *viewport);

#endif /* ENB_RENDER_GHOST_CAM_TINT_H */
