#ifndef ENB_RENDER_CLUT_GAMMA_H
#define ENB_RENDER_CLUT_GAMMA_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void EnbClutGamma_UpdatePalette(const void *env_ctrl_raw, s32 reset_flag);

#ifdef __cplusplus
}
#endif

#endif /* ENB_RENDER_CLUT_GAMMA_H */
