#ifndef AUDIO_WORLD_SOUND_CORE_H
#define AUDIO_WORLD_SOUND_CORE_H

#include "common.h"
#include "types/all_types.h"
#include "audio/voice_bank_ctrl.h"

typedef struct EnbWorldSoundCoreView {
    s32 state;
    EnbArrayStorage voice_array;
    EnbVoiceBankSlotView bank_slot;
    EnbVoiceObserverList observers;
} EnbWorldSoundCoreView;

typedef struct EnbVoiceMemoryPairTail {
    void *data_ptr;
    s32 count_04;
    u8 pad_08[0x34];
    s32 tail_3c;
} EnbVoiceMemoryPairTail;

/* 0x00241C70 */
void EnbWorldSoundCore_ConstructTail(void *sound_core);
/* 0x00241C80 */
s32 EnbWorldSoundCore_ReleaseVoiceByName(void *core, const char *voice_name);
/* 0x00241C90 */
void EnbWorldSoundCore_StopAll(void *sound_core, f32 fade_sec);
/* 0x00241CE0 */
void EnbWorldSoundCore_Update(void *sound_core, f32 dt);
/* 0x00241E30 */
void EnbWorldSoundCore_PlayPositional(void *sound_core, const char *bank_name, const EnbVec3f *pos, s32 flag_a, s32 flag_b);
/* 0x00241F30 */
void EnbWorldSoundCore_ReleaseGhostAll(void *core, s32 ghost_id);
/* 0x00241FB0 */
void EnbWorldSoundCore_UnbindBankId(void *sound_core, s32 ctrl_id);
/* 0x00242020 */
void EnbWorldSoundChannel_ReleaseGhost(void *sound_chan, s32 ghost_id);
/* 0x00242090 */
s32 EnbWorldSoundCore_LoadGhostVoices(void *core, s32 ghost_id);
/* 0x00242120 */
void EnbWorldSoundCore_BindBankId(void *sound_core, s32 ctrl_id);
/* 0x002421B0 */
void EnbWorldSoundChannel_RegisterGhost(void *sound_chan, s32 ghost_id);
/* 0x00242240 */
void EnbWorldSoundChannel_Cleanup(void *chan);
/* 0x00242290 */
void EnbWorldSoundCore_Init(void *sound_core, s32 capacity);
/* 0x002422E0 */
s32 EnbVoiceMemoryArray_Alloc(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
/* 0x00242450 */
void EnbVoiceMemoryPair_ResetTail(void *pair_raw);

#endif /* AUDIO_WORLD_SOUND_CORE_H */
