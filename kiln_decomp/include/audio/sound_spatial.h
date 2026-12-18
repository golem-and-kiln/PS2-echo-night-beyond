#ifndef AUDIO_SOUND_SPATIAL_H
#define AUDIO_SOUND_SPATIAL_H

#include "common.h"
#include "types/all_types.h"

#define ENB_AUDIO_EMITTER_MAX         63
#define ENB_AUDIO_EMITTER_CAPACITY    64
#define ENB_AUDIO_LOW_EMITTER_MAX     56
#define ENB_AUDIO_ONESHOT_ACTIVE_MAX  12
#define ENB_AUDIO_ERROR_POOL_FULL     (-82)
#define ENB_AUDIO_ERROR_OUT_OF_RANGE  (-84)
#define ENB_AUDIO_ERROR_BAD_SLOT      (-3)
#define ENB_AUDIO_ERROR_BAD_HANDLE    (-2)
#define ENB_AUDIO_BANK_MISSING_RET    0x51

typedef enum EnbAudioSpatialMode {
    ENB_AUDIO_SPATIAL_MONO   = 0,
    ENB_AUDIO_SPATIAL_STEREO = 1
} EnbAudioSpatialMode;

typedef enum EnbAudioEmitterMode {
    ENB_EMITTER_MODE_STATIC     = 0,
    ENB_EMITTER_MODE_ONESHOT_3D = 1,
    ENB_EMITTER_MODE_TRACKED_3D = 2,
    ENB_EMITTER_MODE_SPATIAL_3D = 3,
    ENB_EMITTER_MODE_FADE_OUT   = 0x64
} EnbAudioEmitterMode;

typedef enum EnbAudioLoopMode {
    ENB_EMITTER_LOOP_INFINITE = 1,
    ENB_EMITTER_LOOP_MEDIUM   = 2,
    ENB_EMITTER_LOOP_LONG     = 3
} EnbAudioLoopMode;

void EnbAudioListener_Update(void *listener_state);
void *EnbAudioListener_CopyConfig(void *listener_state, const void *src_cfg);
void EnbAudioListener_Shutdown(void *listener_state);
s32 EnbAudioListener_Init(void *listener_state);

s32 EnbSoundController_StopBanksFrom(EnbSoundController *ctrl, s32 min_bank_idx);
s32 EnbSoundController_PlayBankEntry(
    EnbSoundController *ctrl,
    s32 bank_idx,
    u32 entry_idx,
    u8 spatial_mode,
    const EnbVec4f *pos,
    f32 volume_scale);
s32 EnbSoundController_LoadBank(
    EnbSoundController *ctrl,
    s32 bank_idx,
    void *hd_buf,
    u32 hd_size,
    void *bd_buf,
    s32 bd_size,
    s32 bd_flags,
    void *bank_header);
s32 EnbSoundController_IsEmitterActive(const EnbSoundController *ctrl, u32 handle);
void EnbSoundController_SetAllEmittersMute(EnbSoundController *ctrl, s8 mute_flag);

f32 EnbAudioListener_ComputeWorldPose(const EnbSoundController *ctrl, EnbVec4f *out_pos);
void EnbAudioSpatial_CalcMix(
    const EnbSoundController *ctrl,
    const EnbVec4f *listener_pos,
    const EnbVec4f *source_pos,
    s32 base_volume,
    EnbAudioMidiFlushVoice *out_mix,
    f32 *prev_azimuth,
    s32 *azimuth_init_flag,
    f32 listener_yaw,
    f32 min_dist,
    f32 max_dist);
s32 EnbAudioSpatial_CalcMixVec3(
    const EnbSoundController *ctrl,
    const EnbVec3f *listener_pos,
    const EnbVec3f *source_pos,
    s32 base_volume,
    EnbAudioMidiFlushVoice *out_mix,
    u8 unused_mode,
    f32 *prev_azimuth,
    s32 *azimuth_init_flag,
    f32 listener_yaw,
    f32 min_dist,
    f32 max_dist);

s32 EnbSoundController_SpawnEmitter(EnbSoundController *ctrl, const EnbAudioEmitterRequest *req);
void EnbAudioListener_SetSpatialMode(EnbSoundController *ctrl, u8 mode, u8 force);
s32 EnbSoundController_SetEmitterVolume(EnbSoundController *ctrl, u32 handle, s16 volume);
s32 EnbSoundController_StopEmitter(EnbSoundController *ctrl, u32 handle, s32 fade_out);
s32 EnbSoundController_PlayBankEntrySpatial(
    EnbSoundController *ctrl,
    s32 bank_idx,
    u32 entry_idx,
    const EnbVec4f *pos,
    f32 volume_scale);
s32 EnbSoundController_PlayBankEntryTracked(
    EnbSoundController *ctrl,
    s32 bank_idx,
    u32 entry_idx,
    const EnbVec4f *pos,
    f32 volume_scale);
void EnbAudioEmitter_UpdateAll(EnbSoundController *ctrl);

#endif /* AUDIO_SOUND_SPATIAL_H */
