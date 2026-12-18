#ifndef AUDIO_SOUND_SYSTEM_H
#define AUDIO_SOUND_SYSTEM_H

#include "types/all_types.h"

s32 EnbSoundController_UpdateFrame(EnbSoundController *ctrl);
void EnbSoundController_EnableDriver(EnbSoundController *ctrl);
s32 EnbSoundController_ShutdownDriver(EnbSoundController *ctrl);
s32 EnbSoundController_Init(EnbSoundController *ctrl, void *listener_state);
void *EnbSoundController_Destroy(void *self_raw, s16 delete_flag);
EnbSoundController *EnbSoundController_Construct(EnbSoundController *ctrl);
void EnbSoundController_SetReverbLevel(EnbSoundController *ctrl, s32 mode, s32 level);

void EnbSoundSystem_SelectBgmBank(EnbSoundSystem *sys, s32 bank_idx);
s32 EnbSoundSystem_StepInactiveBgmBank(EnbSoundSystem *sys);
s32 EnbSoundSystem_StartStereoBgm(EnbSoundSystem *sys, const EnbAudioBgmStartDesc *desc);
s32 EnbSoundSystem_Update(EnbSoundSystem *sys, f32 dt);
void EnbSoundSystem_Shutdown(EnbSoundSystem *sys);
s32 EnbSoundSystem_Init(EnbSoundSystem *sys);
void *EnbSoundSystem_Destroy(void *self_raw, s16 delete_flag);
EnbSoundSystem *EnbSoundSystem_Construct(EnbSoundSystem *sys);

#endif /* AUDIO_SOUND_SYSTEM_H */
