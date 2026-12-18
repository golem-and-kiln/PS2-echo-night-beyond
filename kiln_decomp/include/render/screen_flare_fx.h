#ifndef ENB_RENDER_SCREEN_FLARE_FX_H
#define ENB_RENDER_SCREEN_FLARE_FX_H

#include "common.h"
#include "types/all_types.h"

#define ENB_FLARE_SCREEN_W          512.0f
#define ENB_FLARE_SCREEN_H          448.0f
#define ENB_FLARE_CENTER_X          256.0f
#define ENB_FLARE_CENTER_Y          224.0f
#define ENB_FLARE_Z_MAX             65535.0f
#define ENB_FLARE_SPRITE_COUNT      5
#define ENB_FLARE_SLOT_BASE         7
#define ENB_FLARE_RGBA_MODULATE     0x80808080U

EnbGhostFlareState *EnbGhostFlare_Construct(EnbGhostFlareState *flare);
void EnbGhostFlare_Render(void *unused_self, EnbDrawViewport *viewport);

#endif /* ENB_RENDER_SCREEN_FLARE_FX_H */
