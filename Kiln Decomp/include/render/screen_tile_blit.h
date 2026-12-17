#ifndef ENB_RENDER_SCREEN_TILE_BLIT_H
#define ENB_RENDER_SCREEN_TILE_BLIT_H

#include "common.h"
#include "types/all_types.h"

#define ENB_TILE_BLIT_QWC_ROW4      0x310U
#define ENB_TILE_BLIT_SPRITE_PRIM   0x408B4000ULL
#define ENB_TILE_BLIT_REGS_QUAD     0x5353ULL
#define ENB_TILE_BLIT_Z_MAX         0x7FFFU
#define ENB_TILE_BLIT_RGBA_MODULATE 0x80808080U

void EnbScreenBlit_TileDownsample(void *unused_self, EnbDrawViewport *viewport, const EnbScreenTexDesc *dst_tex);
void EnbScreenBlit_StripCopy(void *unused_self, EnbDrawViewport *viewport, const EnbScreenTexDesc *dst_tex, s32 clamp_zero_flag);

#endif /* ENB_RENDER_SCREEN_TILE_BLIT_H */
