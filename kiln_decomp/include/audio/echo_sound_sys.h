#ifndef AUDIO_ECHO_SOUND_SYS_H
#define AUDIO_ECHO_SOUND_SYS_H

#include "common.h"
#include "types/all_types.h"

#define ENB_ECHO_SOUND_BANK_MAX     10
#define ENB_ECHO_SOUND_ENTRY_MOD    100
#define ENB_ECHO_SOUND_VOL_SCALE    128.0f
#define ENB_ECHO_REVERB_FADE_DUR    2.0f

/* 0x0015C260 */
void *EnbAudioBankSlotArray_Destroy(void *arr_raw, s16 delete_flag);
/* 0x0015C2D0 */
u8 EnbEchoSoundSys_LoadSoundBank(void *snd_raw, const char *bank_name);
/* 0x0015C550 */
void EnbEchoSoundSys_ApplyListenerCfg(void *snd_raw, const void *cfg_raw);
/* 0x0015C730 */
void EnbEchoSoundSys_EnableStreamFlag(void *snd_raw);
/* 0x0015C740 */
void EnbEchoSoundSys_StopStream(void *snd_raw);
/* 0x0015C780 */
void *EnbEchoSoundSys_LookupBankEntry(const void *snd_raw, s32 sound_id);
/* 0x0015C820 */
void EnbEchoSoundSys_SetActive(EnbEchoSoundSystem *snd_base, s32 active);
/* 0x0015C9A0 */
void EnbStayFileMgr_LoadScenePack(void *file_mgr, const char *scene_name);
/* 0x0015CAF0 */
void EnbEchoSoundSys_InitDriver(EnbEchoSoundSystem *snd_base);
/* 0x0015CC90 */
s32 EnbAudioBankSlotArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
/* 0x0015CDD0 */
void EnbEchoSoundSys_SetListenerMatrix(void *snd_raw, void *src_mat_raw);
/* 0x0015CE20 */
void EnbEchoSoundSys_SetAllEmittersMute(void *snd_raw, s8 mute_flag);
/* 0x0015CE30 */
s32 EnbEchoSoundSys_IsEmitterActive(const void *snd_raw, u32 handle);
/* 0x0015CE40 */
s32 EnbEchoSoundSys_SetEmitterVolume(void *snd_raw, u32 handle, s16 volume);
/* 0x0015CE50 */
s32 EnbEchoSoundSys_StopEmitter(void *snd_raw, u32 handle);
/* 0x0015CE60 */
s32 EnbEchoSoundSys_PlayEntryTracked(void *snd_raw, s32 sound_id, const EnbVec4f *pos, f32 volume_scale);
/* 0x0015CED0 */
s32 EnbEchoSoundSys_PlayEntrySpatial(void *snd_raw, s32 sound_id, const EnbVec4f *pos, f32 volume_scale);
/* 0x0015CF40 */
s32 EnbEchoSoundSys_PlayEntry2D(void *snd_raw, s32 sound_id, f32 volume_scale);
/* 0x0015CFB0 */
void EnbEchoSoundSys_SetStreamMasterVol(void *snd_raw, f32 volume);
/* 0x0015CFC0 */
void EnbEchoSoundSys_SetStreamSlotVol(void *snd_raw, s32 slot_idx, f32 volume);

#endif /* AUDIO_ECHO_SOUND_SYS_H */
