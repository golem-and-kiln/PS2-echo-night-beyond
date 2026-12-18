#ifndef AUDIO_SOUND_SYNTH_H
#define AUDIO_SOUND_SYNTH_H

#include "types/all_types.h"

s16 EnbAudio_FixedCos(s32 angle);
s16 EnbAudio_FixedSin(s32 angle);
void EnbAudio_CalcSignedStereoPan(s32 *out_left, s32 *out_right, s32 volume, s32 pan, s32 pan_range);
void EnbAudio_CalcStereoPanVolumes(s32 *out_left, s32 *out_right, s32 volume, s32 pan, s32 pan_range);
void EnbAudio_WriteMidiEventPacket(u8 *dst, u32 key_idx, s32 bank_slot, s32 prog, s32 note, s32 mode, s32 vel);
s32 EnbAudio_SetVoicePitchOrGain(s32 channel, s32 value);
s32 EnbAudio_SetEffectParam(s32 cmd, s32 value);
s32 EnbAudio_SetSoundMasterVolume(s32 volume);
s32 EnbAudio_SetEffectMode(s32 mode);
void *EnbAudio_PollIopStatus(void);
void EnbAudio_FlushVoiceBatch(s32 unused_a0, s32 count, const EnbAudioMidiFlushVoice *voices);
s32 EnbAudio_EnqueueNoteOff(s32 voice_idx);
s32 EnbAudio_EnqueueNoteOnDefault(s32 voice_idx, s32 bank_idx, s32 key_slot, s32 prog, s32 note);
s32 EnbAudio_EnqueueNoteOn(s32 voice_idx, s32 bank_idx, s32 key_slot, s32 prog, s32 note, s32 flag_mode, s32 pan_or_vel);
s32 EnbAudio_ConfigureBankSlot(s32 bank_idx, s32 mode);

#endif /* AUDIO_SOUND_SYNTH_H */
