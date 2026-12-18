#ifndef RENDER_GS_BUFFER_CALC_H
#define RENDER_GS_BUFFER_CALC_H

#include "types/all_types.h"

u32 EnbGs_CalcColorBufferSize(u32 width, u32 height, u32 pixel_format);
u32 EnbGs_CalcDepthBufferSize(u32 width, u32 height, u32 depth_format);

#endif /* RENDER_GS_BUFFER_CALC_H */
