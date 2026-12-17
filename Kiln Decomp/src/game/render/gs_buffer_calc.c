/* PS2 Graphics Synthesizer VRAM page-aligned color and depth buffer size calculators. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gs_buffer_calc.h"

u32 EnbGs_CalcColorBufferSize(u32 width, u32 height, u32 pixel_format) {
    u32 aligned_width;
    u32 aligned_height;

    switch (pixel_format) {
        case 0:
        case 1:
            aligned_width = (width + 63u) & ~63u;
            aligned_height = (height + 31u) & ~31u;
            return (aligned_width * aligned_height) << 2;
        case 2:
        case 10:
            aligned_width = (width + 63u) & ~63u;
            aligned_height = (height + 63u) & ~63u;
            return (aligned_width * aligned_height) << 1;
        default:
            return (width * height) << 2;
    }
}

u32 EnbGs_CalcDepthBufferSize(u32 width, u32 height, u32 depth_format) {
    u32 aligned_width;
    u32 aligned_height;

    switch (depth_format) {
        case 0x30:
        case 0x31:
            aligned_width = (width + 63u) & ~63u;
            aligned_height = (height + 31u) & ~31u;
            return (aligned_width * aligned_height) << 2;
        case 0x32:
        case 0x3A:
            aligned_width = (width + 63u) & ~63u;
            aligned_height = (height + 63u) & ~63u;
            return (aligned_width * aligned_height) << 1;
        default:
            return (width * height) << 2;
    }
}
