#ifndef AUDIO_ECHO_SOUND_BANKS_H
#define AUDIO_ECHO_SOUND_BANKS_H

#include "common.h"
#include "types/all_types.h"

/* 0x0015CFF0 */
void EnbEchoSoundSys_TriggerStreamSlot(void *snd_raw, s32 slot_idx, s32 trigger_flag);
/* 0x0015D020 */
void EnbEchoSoundSys_Update(EnbEchoSoundSystem *snd_base, f32 dt);
/* 0x0015D1A0 */
void EnbEchoSoundSys_Shutdown(EnbEchoSoundSystem *snd_base);
/* 0x0015D1F0 */
s32 EnbEchoSoundSys_ResetStreams(EnbEchoSoundSystem *snd_base);
/* 0x0015D410 */
void *EnbEchoSoundSys_Destroy(void *snd_raw, s16 delete_flag);
/* 0x0015D540 */
EnbEchoSoundSystem *EnbEchoSoundSys_Construct(EnbEchoSoundSystem *snd_base);
/* 0x0015D620 */
const void *EnbEchoSoundSys_GetDummyBgmDesc(void);
/* 0x0015D630 */
void EnbEchoSoundSys_LoadStayBanks(void *stay_res_tag);
/* 0x0015D750 */
void EnbSoundParam_LoadAllSoundTxt(void *param_db_raw, const char *base_path);
/* 0x0015DAD0 */
s32 EnbSoundParamArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
/* 0x0015DC30 */
void *EnbSoundParamData_Construct(void *self_raw);
/* 0x0015DC60 */
void *EnbEchoSoundSys_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* AUDIO_ECHO_SOUND_BANKS_H */
