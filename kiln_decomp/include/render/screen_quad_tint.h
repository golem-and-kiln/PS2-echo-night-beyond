#ifndef ENB_RENDER_SCREEN_QUAD_TINT_H
#define ENB_RENDER_SCREEN_QUAD_TINT_H

#include "common.h"
#include "types/all_types.h"

#define ENB_SCREEN_QUAD_RGBA_WHITE   0x80808080U
#define ENB_SCREEN_QUAD_RGBA_ALPHA0  0x00808080U
#define ENB_SCREEN_QUAD_Z_MAX        0x7FFF0U

void EnbScreenQuad_SubmitFullTint(void *sret_out, void *viewport_raw);
void EnbScreenQuad_SubmitAlphaOverlay(void *sret_out, void *viewport_raw, const void *tex_desc_raw, s32 alpha_val);
void EnbDraw_BlitScreenTex(void *out_res, EnbDrawViewport *viewport, const void *src_rect, const void *dst_rect, s32 enable_flag);

#endif
