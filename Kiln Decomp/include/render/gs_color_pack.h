#ifndef RENDER_GS_COLOR_PACK_H
#define RENDER_GS_COLOR_PACK_H

#include "types/all_types.h"

u64 *EnbGsFrameReg_Copy(u64 *dest, const u64 *src);
void EnbRect2i_CombinePairs(EnbRect2i *out, const EnbPoint2i *origin, const EnbPoint2i *size);
u32 *EnbRgba32_PackReturn(u32 *out, u32 red, u32 green, u32 blue, u32 alpha);
void EnbRgba32_Pack(u32 *out, u32 red, u32 green, u32 blue, u32 alpha);

#endif /* RENDER_GS_COLOR_PACK_H */
