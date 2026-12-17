#ifndef RENDER_DMA_PACKETS_H
#define RENDER_DMA_PACKETS_H

#include "types/all_types.h"

void DmaPacket_WriteRetTag(u32 *tag_out, u16 qwc);
void DmaPacket_WriteCntTag(u64 *tag_out, u32 qwc);
void GifPacket_PushQuad(EnbPacketCursor *cursor, const u32 *hi_word, const u64 *lo_qword);
void EnbQuadWriter_PushTriple(EnbQuadWriterCursor *cursor, u32 word_x, u32 word_y, u32 word_z);
EnbQuadWordBlock *EnbQuadWordBlock_Copy(EnbQuadWordBlock *dest_quad, const EnbQuadWordBlock *src_quad);
void EnbQuadStreamWriter_PushRgba(EnbQuadStreamWriter *writer, const EnbRgbaByteColor *color);

#endif /* RENDER_DMA_PACKETS_H */
