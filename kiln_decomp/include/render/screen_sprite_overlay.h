#ifndef ENB_RENDER_SCREEN_SPRITE_OVERLAY_H
#define ENB_RENDER_SCREEN_SPRITE_OVERLAY_H

#include "common.h"
#include "types/all_types.h"

#define ENB_SPRITE_OVERLAY_RGBA_WHITE 0x80808080U
#define ENB_SPRITE_OVERLAY_Z_MAX      0x7FFFU

void EnbFilter_RenderOverlayPass01(void *param_a, EnbDrawViewport *viewport, void *bounds,
                                   const EnbRect4i *view_rect, u8 mono_flag, u64 color_reg);
void EnbScreenQuad_DrawStripOverlay(void *param_a, void *viewport_raw,
                                    const void *desc_raw);

#endif
