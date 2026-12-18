#ifndef ENB_RENDER_GHOST_NOISE_OVERLAY_H
#define ENB_RENDER_GHOST_NOISE_OVERLAY_H

#include "common.h"

#define ENB_NOISE_OVERLAY_RGBA_WHITE     0x80808080U
#define ENB_NOISE_OVERLAY_RGBA_BLUE_HALF 0x80800000U
#define ENB_NOISE_OVERLAY_RGBA_DELTA_A   0x7F000000U
#define ENB_NOISE_OVERLAY_Z_MAX          0x7FFF0U

void EnbGhostFilter_DrawNoiseOverlay(void *out_res, void *viewport, const void *rect,
                                     s32 r_val, s32 g_val, s32 b_val);

#endif
