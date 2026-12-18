#ifndef AUDIO_STREAM_PLAYER_H
#define AUDIO_STREAM_PLAYER_H

#include "types/all_types.h"

void EnbStreamAudioPlayer_RefreshLoopFlag(EnbStreamAudioPlayer *player);
s32 EnbStreamAudioPlayer_BindAssetBundle(EnbStreamAudioPlayer *player, EnbStreamAssetBundle *bundle);
s32 EnbStreamAudioPlayer_UpdateSpatialMix(EnbStreamAudioPlayer *player, const f32 *target_pos, f32 listener_yaw, f32 min_dist, f32 max_dist);
s32 EnbStreamAudioPlayer_UpdateSpatialFromVec(EnbStreamAudioPlayer *player, const f32 *target_pos, const f32 *dist_range, f32 listener_yaw);
void EnbStreamAudioPlayer_BeginFadeOut(EnbStreamAudioPlayer *player, f32 duration);
s32 EnbStreamAudioPlayer_PlayTrack(EnbStreamAudioPlayer *player, s32 track_idx);
void EnbStreamAudioPlayer_Update(EnbStreamAudioPlayer *player, f32 dt);
s32 EnbStreamAudioPlayer_Configure(EnbStreamAudioPlayer *player, void *listener_state);
void *EnbStreamAudioPlayer_Destroy(void *self_raw, s16 delete_flag);
EnbStreamAudioPlayer *EnbStreamAudioPlayer_Construct(EnbStreamAudioPlayer *player);

#endif /* AUDIO_STREAM_PLAYER_H */
