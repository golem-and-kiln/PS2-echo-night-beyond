/* Echo Night - Beyond 3D positional audio stream player embedded in EnbSoundSystem. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "core/iop_rpc.h"
#include "audio/stream_iop.h"
#include "audio/stream_player.h"

#include <math.h>

static s32 enb_stream_is_aligned64(s32 value) {
    s32 rem = value & 0x3F;
    if (value < 0 && rem != 0) {
        rem -= 0x40;
    }
    return rem == 0;
}

static u32 enb_read_le32(const u8 *p) {
    return ((u32)p[0]) | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static void *enb_relocate_offset_ptr(u8 *rel_off_ptr, const void *base_obj) {
    return rel_off_ptr + (uptr)base_obj;
}

void EnbStreamAudioPlayer_RefreshLoopFlag(EnbStreamAudioPlayer *player) {
    const u8 *hd = player->hd_data;
    const u8 *smpl_table;
    u32 smpl_table_off;
    const u8 *smpl_entry;

    if (hd == NULL) {
        player->loop_enabled = 0U;
        return;
    }

    smpl_table_off = enb_read_le32(hd + 0x2CU);
    if (smpl_table_off == 0xFFFFFFFFU) {
        smpl_table = NULL;
    } else {
        smpl_table = hd + smpl_table_off;
    }

    if (smpl_table != NULL) {
        u32 sub_off = enb_read_le32(smpl_table + 0x10U);
        smpl_entry = smpl_table + sub_off;
        if ((smpl_entry[0x29] & 4U) == 0U) {
            player->loop_enabled = 1U;
            return;
        }
    }

    player->loop_enabled = 0U;
}

s32 EnbStreamAudioPlayer_BindAssetBundle(EnbStreamAudioPlayer *player, EnbStreamAssetBundle *bundle) {
    sptr hd_addr;
    sptr bd_addr;

    if (bundle == NULL) {
        return 0;
    }

    if (player->is_playing != 0U) {
        player->is_playing = 0U;
        player->fade_duration = 0.0f;
        player->hd_data = NULL;
        player->bd_data = NULL;
        EnbStreamIop_Stop();
    }

    if (bundle->relocated == 0) {
        bundle->hd_ptr = enb_relocate_offset_ptr(bundle->hd_ptr, bundle);
        bundle->bd_ptr = enb_relocate_offset_ptr(bundle->bd_ptr, bundle);
        bundle->relocated = 1;
    }

    hd_addr = (sptr)(uptr)bundle->hd_ptr;
    bd_addr = (sptr)(uptr)bundle->bd_ptr;
    if (!enb_stream_is_aligned64((s32)hd_addr) || !enb_stream_is_aligned64((s32)bd_addr)) {
        return 0;
    }

    player->hd_data = bundle->hd_ptr;
    player->bd_data = bundle->bd_ptr;
    return 1;
}

s32 EnbStreamAudioPlayer_UpdateSpatialMix(EnbStreamAudioPlayer *player, const f32 *target_pos, f32 listener_yaw, f32 min_dist, f32 max_dist) {
    const f32 k_pi = 3.1415927f;
    const f32 k_half_pi = 1.5707964f;
    const f32 k_two_pi = 6.2831855f;
    const u8 *listener;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 vol_f;

    player->base_volume = 0x7F;
    if (player->fade_duration != 0.0f) {
        return player->current_volume;
    }

    if (player->source_pos == NULL || player->listener_state == NULL) {
        player->current_volume = player->base_volume;
        player->current_pan = 0x100;
        return player->current_volume;
    }

    dx = target_pos[0] - player->source_pos[0];
    dy = target_pos[1] - player->source_pos[1];
    dz = target_pos[2] - player->source_pos[2];
    dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));

    if (dist <= min_dist) {
        vol_f = (f32)player->base_volume;
    } else {
        s32 attenuation_mode = 0;

        if (attenuation_mode == 1) {
            f32 db_val;
            if (dist < max_dist) {
                db_val = -2000.0f * Crt_InternalHelper_764(1.0f + ((max_dist - min_dist) / min_dist));
            } else {
                db_val = -2000.0f * Crt_InternalHelper_764(1.0f + ((dist - min_dist) / min_dist));
            }
            {
                f32 min_lin = Crt_InternalHelper_765(10.0f, -3.2f);
                f32 cur_lin = Crt_InternalHelper_765(10.0f, db_val / 2000.0f);
                vol_f = (127.0f * (1.0f - min_lin)) * (cur_lin - min_lin);
            }
        } else if (dist < max_dist) {
            f32 ratio = (dist - min_dist) / (max_dist - min_dist);
            vol_f = (f32)player->base_volume * (1.0f - ratio);
        } else {
            vol_f = 0.0f;
        }
    }

    player->current_volume = (s32)vol_f;
    listener = player->listener_state;
    if (listener[0x88] == 0U) {
        player->current_pan = 0x100;
    } else {
        f32 azim = Crt_InternalHelper_763(dx, dz) - (listener_yaw - k_pi);
        f32 pan_norm;
        f32 pan_scaled;

        if (player->azimuth_init_flag == 1) {
            while (azim < -k_pi) {
                azim += k_two_pi;
            }
            while (azim > k_pi) {
                azim -= k_two_pi;
            }
            player->prev_azimuth = azim;
            player->azimuth_init_flag = 0;
        } else {
            f32 diff;
            while (azim < 0.0f) {
                azim += k_two_pi;
            }
            while (azim > k_two_pi) {
                azim -= k_two_pi;
            }
            diff = azim - player->prev_azimuth;
            while (diff < -k_pi) {
                diff += k_two_pi;
            }
            while (diff > k_pi) {
                diff -= k_two_pi;
            }
            player->prev_azimuth += diff;
        }

        pan_norm = (k_half_pi + player->prev_azimuth) / k_two_pi;
        pan_scaled = 1024.0f * pan_norm;
        while (pan_scaled < -2048.0f) {
            pan_scaled += 4096.0f;
        }
        while (pan_scaled > 2048.0f) {
            pan_scaled -= 4096.0f;
        }

        player->current_pan = (s32)pan_scaled;
        if (listener[0x88] == 1U) {
            while (player->current_pan < -0x200) {
                player->current_pan += 0x400;
            }
            while (player->current_pan > 0x200) {
                player->current_pan -= 0x400;
            }
            player->current_pan = (s32)Sce_InternalHelper_887(player->current_pan);
        }
    }

    player->reserved_34 = 0;
    player->reserved_38 = 0;
    return player->current_volume;
}

s32 EnbStreamAudioPlayer_UpdateSpatialFromVec(EnbStreamAudioPlayer *player, const f32 *target_pos, const f32 *dist_range, f32 listener_yaw) {
    f32 local_pos[4];

    local_pos[0] = target_pos[0];
    local_pos[1] = target_pos[1];
    local_pos[2] = target_pos[2];
    local_pos[3] = 1.0f;
    return EnbStreamAudioPlayer_UpdateSpatialMix(player, local_pos, listener_yaw, dist_range[0], dist_range[1]);
}

void EnbStreamAudioPlayer_BeginFadeOut(EnbStreamAudioPlayer *player, f32 duration) {
    if (player->is_playing == 0U) {
        return;
    }

    if (duration <= 0.0f) {
        player->is_playing = 0U;
        player->fade_duration = 0.0f;
        player->hd_data = NULL;
        player->bd_data = NULL;
        EnbStreamIop_Stop();
    } else {
        player->fade_duration = duration;
    }
}

s32 EnbStreamAudioPlayer_PlayTrack(EnbStreamAudioPlayer *player, s32 track_idx) {
    s32 pan_vol[2] = {0, 0};
    s32 started;

    if (player->hd_data == NULL || player->bd_data == NULL) {
        return 0;
    }

    if (player->is_playing != 0U) {
        player->is_playing = 0U;
        player->fade_duration = 0.0f;
        player->hd_data = NULL;
        player->bd_data = NULL;
        EnbStreamIop_Stop();
    }

    if (EnbStreamIop_ParseTrackHeader(player->hd_data, player->bd_data, track_idx, &player->track_info) < 0) {
        return 0;
    }

    EnbStreamAudioPlayer_RefreshLoopFlag(player);
    player->azimuth_init_flag = 1;

    EnbAudio_CalcStereoPanDefault(
        &pan_vol[0],
        &pan_vol[1],
        player->current_volume,
        player->current_pan);
    EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0x800U, 0, 1);

    started = EnbStreamIop_Start(
        player->track_info.sample_ptr,
        player->track_info.sample_size,
        player->track_info.sample_rate,
        (s16)pan_vol[0],
        (s16)pan_vol[1],
        player->loop_enabled);
    if (started != 0) {
        player->is_playing = 1U;
    }
    return player->is_playing;
}

void EnbStreamAudioPlayer_Update(EnbStreamAudioPlayer *player, f32 dt) {
    f32 gain_scale = 1.0f;
    const u8 *listener;
    f32 vol_scale;
    s32 pan_vol[2] = {0, 0};

    EnbStreamIop_Update();
    if (player->is_playing == 0U) {
        return;
    }

    if (player->fade_duration != 0.0f) {
        f32 t;
        player->fade_elapsed += dt;
        t = player->fade_elapsed / player->fade_duration;
        gain_scale = 1.0f - *EnbMath_ClampF32Ptr(&kEnbStream_FadeMin, &t, &kEnbStream_FadeMax);
    }

    if (gain_scale <= 0.0f || EnbStreamIop_IsPlaying() == 0) {
        player->is_playing = 0U;
        player->fade_duration = 0.0f;
        player->hd_data = NULL;
        player->bd_data = NULL;
        EnbStreamIop_Stop();
        return;
    }

    listener = player->listener_state;
    vol_scale = (f32)listener[0x8C] * (1.0f / 127.0f);
    gain_scale *= vol_scale;

    EnbAudio_CalcStereoPanDefault(
        &pan_vol[0],
        &pan_vol[1],
        (s32)((f32)player->current_volume * gain_scale),
        player->current_pan);
    EnbStreamIop_SetVolume((s16)pan_vol[0], (s16)pan_vol[1]);
}

s32 EnbStreamAudioPlayer_Configure(EnbStreamAudioPlayer *player, void *listener_state) {
    player->listener_state = listener_state;
    player->is_playing = 0U;
    return EnbStreamIop_InitDriver();
}

void *EnbStreamAudioPlayer_Destroy(void *self_raw, s16 delete_flag) {
    EnbStreamAudioPlayer *player = self_raw;

    if (player != NULL) {
        player->vtable = &kEnbStreamAudioPlayer_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(player);
        }
    }
    return player;
}

EnbStreamAudioPlayer *EnbStreamAudioPlayer_Construct(EnbStreamAudioPlayer *player) {
    s32 init_vol = 100;

    player->vtable = &kEnbStreamAudioPlayer_Vtable;
    player->default_pos[3] = 1.0f;
    player->is_playing = 0U;
    player->fade_elapsed = 0.0f;
    player->fade_duration = 0.0f;
    player->listener_state = NULL;
    player->default_pos[2] = 0.0f;
    player->default_pos[1] = 0.0f;
    player->default_pos[0] = 0.0f;
    player->source_pos = player->default_pos;
    player->reserved_24 = 0U;

    player->base_volume = *EnbMath_ClampS32Ptr(&kEnbStream_VolMin, &init_vol, &kEnbStream_VolMax);
    player->current_volume = player->base_volume;
    player->current_pan = 0x100;
    player->reserved_34 = 0;
    player->reserved_38 = 0;
    player->hd_data = NULL;
    player->bd_data = NULL;
    player->loop_enabled = 0U;
    return player;
}
