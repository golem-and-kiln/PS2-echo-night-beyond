#ifndef CORE_STREAM_CHANNELS_H
#define CORE_STREAM_CHANNELS_H

#include "types/all_types.h"

EnbChannelDescriptor *EnbChannelDescriptor_Init(EnbChannelDescriptor *descriptor);
void EnbStreamTransferWindow_BindTarget(EnbStreamTransferWindow *window, u32 start_value, s32 item_count);
void EnbByteQueueStorage_Reset(EnbByteQueueStorage *queue_storage);
void EnbTextStreamStorage_Reset(EnbTextStreamStorage *stream_storage);
EnbInlineByteStream *EnbInlineByteStream_Init(EnbInlineByteStream *stream);

#endif /* CORE_STREAM_CHANNELS_H */
