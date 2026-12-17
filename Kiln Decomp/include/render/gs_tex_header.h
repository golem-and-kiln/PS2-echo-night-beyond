#ifndef RENDER_GS_TEX_HEADER_H
#define RENDER_GS_TEX_HEADER_H

/* PS2 GS texture header parser and TEX0 bitfield unpacker. */

#include "common.h"
#include "types/all_types.h"

#define ENB_GS_TEX0_TBW_SHIFT 14U
#define ENB_GS_TEX0_TBW_MASK  0x3FU
#define ENB_GS_TEX0_PSM_SHIFT 20U
#define ENB_GS_TEX0_PSM_MASK  0x3FU
#define ENB_GS_TEX0_TW_SHIFT  26U
#define ENB_GS_TEX0_TH_SHIFT  30U
#define ENB_GS_TEX0_DIM_MASK  0x0FU

typedef struct EnbGsTexRawHeader {
    u32 meta_words[4];
    u64 tex0;
    u64 tex1_or_pal;
} EnbGsTexRawHeader;

void EnbGsTex_ParseHeaderInfo(void *tex_info_out, const void *raw_header);

#endif /* RENDER_GS_TEX_HEADER_H */
