/* PS2 GS texture header parser and TEX0 bitfield unpacker. */

#include "render/gs_tex_header.h"
#include <string.h>

static u8 *enb_gs_tex_unconst_ptr(const void *ptr) {
    union {
        const void *ro;
        u8 *rw;
    } cvt;

    cvt.ro = ptr;
    return cvt.rw;
}

/* 0x0018B660 */
void EnbGsTex_ParseHeaderInfo(void *tex_info_out, const void *raw_header) {
    EnbGsTexDesc *desc = tex_info_out;
    const EnbGsTexRawHeader *hdr = raw_header;
    u64 tex0;
    u32 tw;
    u32 th;

    desc->tex_data = enb_gs_tex_unconst_ptr(raw_header);
    memcpy(&desc->pad_04[4], &hdr->meta_words[0], sizeof(u32));
    desc->clut_offset = hdr->meta_words[1];
    memcpy(&desc->pad_10[0], &hdr->meta_words[2], sizeof(u32) * 2U);
    desc->tex0 = hdr->tex0;
    memcpy(desc->pad_20, &hdr->tex1_or_pal, sizeof(u64));

    tex0 = desc->tex0;
    tw = (u32)((tex0 >> ENB_GS_TEX0_TW_SHIFT) & ENB_GS_TEX0_DIM_MASK);
    th = (u32)((tex0 >> ENB_GS_TEX0_TH_SHIFT) & ENB_GS_TEX0_DIM_MASK);

    desc->upload_width = (s32)(1U << tw);
    desc->upload_height = (s32)(1U << th);
    desc->upload_dbw = (s32)((tex0 >> ENB_GS_TEX0_TBW_SHIFT) & ENB_GS_TEX0_TBW_MASK);
    desc->upload_psm = (s32)((tex0 >> ENB_GS_TEX0_PSM_SHIFT) & ENB_GS_TEX0_PSM_MASK);
}
