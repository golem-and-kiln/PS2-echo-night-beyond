#ifndef ENB_RENDER_SCREEN_BLUR_PASS_B_H
#define ENB_RENDER_SCREEN_BLUR_PASS_B_H

#include "common.h"
#include "types/all_types.h"

#define ENB_SCREEN_BLUR_B_RGBA_WHITE 0x80808080U
#define ENB_SCREEN_BLUR_B_Z_VAL      0x5353EU

void EnbScreenBlur_SubmitStripPass(void *out_res, EnbDrawViewport *viewport,
                                   const EnbScreenTexDesc *tex_desc, s32 alpha,
                                   const EnbRect4i *bounds, s32 param_a, s32 param_b,
                                   f32 offset_x, f32 offset_y, f32 offset_z);

#endif
