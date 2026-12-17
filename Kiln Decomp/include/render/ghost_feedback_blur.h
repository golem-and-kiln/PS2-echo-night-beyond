#ifndef ENB_RENDER_GHOST_FEEDBACK_BLUR_H
#define ENB_RENDER_GHOST_FEEDBACK_BLUR_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GHOST_BLUR_ALPHA_SCALE   128.0f
#define ENB_GHOST_BLUR_RGBA_WHITE_80 0x80808080U
#define ENB_GHOST_BLUR_BASE_RGB      0x00808080U

void *EnbGhostBlur_Destroy(EnbGhostBlurState *blur, s16 delete_flag);
EnbGhostBlurState *EnbGhostBlur_Construct(EnbGhostBlurState *blur);
void EnbGhostBlur_Render(EnbGhostFeedbackPass *pass, EnbDrawViewport *viewport);

#endif /* ENB_RENDER_GHOST_FEEDBACK_BLUR_H */
