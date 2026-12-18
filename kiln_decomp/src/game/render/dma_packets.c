/* PS2 DMA packet tag builders and GIF quad stream writers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/dma_packets.h"

void DmaPacket_WriteRetTag(u32 *tag_out, u16 qwc) {
    *tag_out = ENB_DMA_TAG_RET_PREFIX | (u32)qwc;
}

void DmaPacket_WriteCntTag(u64 *tag_out, u32 qwc) {
    *tag_out = (u64)(ENB_DMA_TAG_CNT_PREFIX | qwc);
}

void GifPacket_PushQuad(EnbPacketCursor *cursor, const u32 *hi_word, const u64 *lo_qword) {
    EnbGifQuad *quad = cursor->write_ptr;

    quad->hi_word = *hi_word;
    quad->zero_word = 0;
    quad->lo_qword = *lo_qword;
    cursor->write_ptr += 1;
}

void EnbQuadWriter_PushTriple(EnbQuadWriterCursor *cursor, u32 word_x, u32 word_y, u32 word_z) {
    EnbQuadTuple *dest_quad = cursor->write_cursor;

    dest_quad->word_w = 0;
    dest_quad->word_z = word_z;
    dest_quad->word_y = word_y;
    dest_quad->word_x = word_x;
    cursor->write_cursor = dest_quad + 1;
}

EnbQuadWordBlock *EnbQuadWordBlock_Copy(EnbQuadWordBlock *dest_quad, const EnbQuadWordBlock *src_quad) {
    dest_quad->word_0 = src_quad->word_0;
    dest_quad->word_1 = src_quad->word_1;
    dest_quad->word_2 = src_quad->word_2;
    dest_quad->word_3 = src_quad->word_3;
    return dest_quad;
}

void EnbQuadStreamWriter_PushRgba(EnbQuadStreamWriter *writer, const EnbRgbaByteColor *color) {
    u32 red_byte = color->red;
    u32 green_byte = color->green;
    u32 blue_byte = color->blue;
    u32 alpha_byte = color->alpha;
    EnbQuadWordBlock *dest_quad = writer->write_cursor;

    dest_quad->word_3 = alpha_byte;
    dest_quad->word_2 = blue_byte;
    dest_quad->word_1 = green_byte;
    dest_quad->word_0 = red_byte;
    writer->write_cursor = dest_quad + 1;
}
