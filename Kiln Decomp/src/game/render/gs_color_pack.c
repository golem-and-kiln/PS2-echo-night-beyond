/* PS2 GS register copy, 2D integer rectangle assembly, and 32-bit RGBA color packers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gs_color_pack.h"

static u32 EnbRgba32_Encode(u32 red, u32 green, u32 blue, u32 alpha) {
    return (red & 0xFFU) |
           ((green & 0xFFU) << 8) |
           ((blue & 0xFFU) << 16) |
           ((alpha & 0xFFU) << 24);
}

u64 *EnbGsFrameReg_Copy(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

void EnbRect2i_CombinePairs(EnbRect2i *out, const EnbPoint2i *origin, const EnbPoint2i *size) {
    out->x = origin->x;
    out->y = origin->y;
    out->width = size->x;
    out->height = size->y;
}

u32 *EnbRgba32_PackReturn(u32 *out, u32 red, u32 green, u32 blue, u32 alpha) {
    *out = EnbRgba32_Encode(red, green, blue, alpha);
    return out;
}

void EnbRgba32_Pack(u32 *out, u32 red, u32 green, u32 blue, u32 alpha) {
    *out = EnbRgba32_Encode(red, green, blue, alpha);
}
