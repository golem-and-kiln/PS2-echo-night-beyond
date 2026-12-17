#ifndef ENB_RENDER_SCREEN_BLUR_PASS_A_H
#define ENB_RENDER_SCREEN_BLUR_PASS_A_H

#include "common.h"
#include "types/all_types.h"

#define ENB_SCREEN_BLUR_A_RGBA_WHITE 0x80808080U
#define ENB_SCREEN_BLUR_A_Z_VAL      0x5353EU

void EnbScreenBlur_SubmitQuadPass(void *out_res, EnbDrawViewport *viewport,
                                  const EnbScreenTexDesc *tex_desc, u8 alpha,
                                  s32 unused_mode, u8 enable_a, u8 enable_b);

#endif
