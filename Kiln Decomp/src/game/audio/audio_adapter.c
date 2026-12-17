/* Audio channel adapter initialization. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/audio_adapter.h"

EnbAudioChannelAdapter *EnbAudioChannelAdapter_Init(EnbAudioChannelAdapter *channel_adapter, u32 channel_param) {
    channel_adapter->vtable_address = kEnbAudioChannelAdapter_Vtable;
    channel_adapter->channel_param = channel_param;
    return channel_adapter;
}
