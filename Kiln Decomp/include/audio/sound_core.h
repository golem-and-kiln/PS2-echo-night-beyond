#ifndef AUDIO_SOUND_CORE_H
#define AUDIO_SOUND_CORE_H

#include "types/all_types.h"

s32 EnbAudio_SetCoreMasterVolume(s32 core, u16 left_vol, u16 right_vol);
s32 EnbAudio_ResetSoundDriver(void);
s32 EnbAudio_SetStreamControl(s32 mode);
s32 EnbAudio_StopStream(s32 channel);
s32 EnbAudio_SetStreamPanVolume(s32 channel, u16 left_vol, u16 right_vol);
s32 EnbAudio_QueryStreamPosition(s32 channel, s32 param);
s32 EnbAudio_StartStream(s32 channel, s32 iop_addr, s32 size);
void EnbAudio_FlushAndResetDriver(void);

#endif /* AUDIO_SOUND_CORE_H */
