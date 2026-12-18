/* Byte queues, text streams, inline buffers, and transfer window descriptors. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/stream_channels.h"

EnbChannelDescriptor *EnbChannelDescriptor_Init(EnbChannelDescriptor *descriptor) {
    descriptor->current_offset = 0;
    descriptor->total_length = 0;
    descriptor->is_active = 0;
    return descriptor;
}

void EnbStreamTransferWindow_BindTarget(EnbStreamTransferWindow *window, u32 start_value, s32 item_count) {
    window->target_block->start_value = start_value;
    window->target_block->item_count = item_count;
    window->current_index = -1;
    window->last_valid_index = item_count - 1;
}

void EnbByteQueueStorage_Reset(EnbByteQueueStorage *queue_storage) {
    queue_storage->write_offset = 0;
    queue_storage->read_offset = 0;
    queue_storage->active_flag = 0;
}

void EnbTextStreamStorage_Reset(EnbTextStreamStorage *stream_storage) {
    stream_storage->write_offset = 0;
    stream_storage->read_offset = 0;
    stream_storage->active_flag = 0;
}

EnbInlineByteStream *EnbInlineByteStream_Init(EnbInlineByteStream *stream) {
    stream->vtable_address = kEnbInlineByteStream_Vtable;
    stream->write_head = stream->inline_bytes;
    stream->write_offset = 0;
    stream->buffer_capacity = 0x40;
    return stream;
}
