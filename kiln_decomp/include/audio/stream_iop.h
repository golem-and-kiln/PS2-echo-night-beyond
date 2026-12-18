#ifndef AUDIO_STREAM_IOP_H
#define AUDIO_STREAM_IOP_H

#include "types/all_types.h"

s32 EnbStreamIop_ParseTrackHeader(void *hd_base, void *bd_base, s32 bank_idx, EnbStreamTrackInfo *out_info);
s32 EnbStreamIop_IsPlaying(void);
s32 EnbStreamIop_SetVolume(s32 left_vol, s32 right_vol);
s32 EnbStreamIop_Stop(void);
s32 EnbStreamIop_Start(void *sample_ptr, u32 sample_size, u32 sample_rate, s32 left_vol, s32 right_vol, s32 loop_flag);
void EnbStreamIop_Update(void);
s32 EnbStreamIop_InitDriver(void);
void EnbStreamIop_StepState(void);
s32 EnbStreamIop_UploadChunk(u32 src_offset, u32 byte_count);
void *EnbStreamIop_RpcServerCallback(u32 subcmd, const void *data, s32 size, s32 *out_reply_size);
void EnbAudio_CalcStereoPanDefault(s32 *out_left, s32 *out_right, s32 volume, s32 pan);
s32 EnbAudio_EnqueueVolumeEvent(s32 voice_idx, s32 value);

#endif /* AUDIO_STREAM_IOP_H */
