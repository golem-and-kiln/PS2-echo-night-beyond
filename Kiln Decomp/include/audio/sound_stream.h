#ifndef AUDIO_SOUND_STREAM_H
#define AUDIO_SOUND_STREAM_H

#include "types/all_types.h"

void EnbAudio_StartStreamSlot(s32 slot_idx);
s32 EnbAudio_ClearStreamSlot(s32 slot_idx);
s32 EnbAudio_AllocStreamSlot(s32 flags, s32 left_vol, s32 right_vol, s32 spu_lo, s32 size_lo, s32 loop_start, s32 pitch, s32 mode);
s32 EnbAudio_FlushMidiQueue(void);
s32 EnbAudio_EnqueuePitchOrPanEvent(s32 mode, s32 voice_idx, s32 value);
s32 EnbAudio_FreeBankSlot(s32 bank_idx);
s32 EnbAudio_LoadSoundBank(s32 bank_idx, void *hd_buf, u32 hd_size, void *bd_buf, s32 bd_size, s32 bd_flags);
void EnbAudio_ResetAllBanksAndStreams(void);
void EnbAudio_EnableDriver(void);
s32 EnbAudio_StepBdDmaUpload(void);
s32 EnbAudio_StartBdDmaUpload(u32 iop_dest, void *ee_src, s32 size);
void EnbAudio_ShutdownDriver(void);
s32 EnbAudio_InitDriver(void);

#endif /* AUDIO_SOUND_STREAM_H */
