/* Echo Night - Beyond 3D audio listener pose, spatial pan/attenuation, and emitter pool. */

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
#include "audio/sound_synth.h"
#include "audio/sound_stream.h"
#include "audio/sound_spatial.h"

#include <math.h>

static s16 enb_audio_scale_master_vol(s16 vol, u8 master_vol) {
    return (s16)(((s32)vol * (s32)master_vol) / 127);
}

static f32 enb_audio_vec3_dist(const EnbVec4f *a, const EnbVec4f *b) {
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    return sqrtf((dx * dx) + (dy * dy) + (dz * dz));
}

static s32 enb_emitter_is_expired(s8 loop_mode, s32 elapsed_ticks, s32 mode_two_limit) {
    if (loop_mode == ENB_EMITTER_LOOP_INFINITE) {
        return 0;
    }
    if (loop_mode == ENB_EMITTER_LOOP_MEDIUM) {
        return elapsed_ticks >= mode_two_limit;
    }
    if (loop_mode == ENB_EMITTER_LOOP_LONG) {
        return elapsed_ticks >= 0x401;
    }
    return elapsed_ticks >= 0x3D;
}

static void enb_emitter_clear_slot(EnbAudioEmitterSlot *slot) {
    slot->active = 0;
    slot->state = 0;
    slot->instance_id = 0U;
}

void EnbAudioListener_Update(void *listener_state) {
    (void)listener_state;
}

void *EnbAudioListener_CopyConfig(void *listener_state, const void *src_cfg) {
    EnbAudioListenerState *listener = listener_state;
    return CRT__memcpy(&listener->cfg_enabled, src_cfg, 0x40U);
}

void EnbAudioListener_Shutdown(void *listener_state) {
    (void)listener_state;
}

s32 EnbAudioListener_Init(void *listener_state) {
    EnbAudioListenerState *listener = listener_state;

    listener->active_id = -1;
    listener->spatial_mode = ENB_AUDIO_SPATIAL_STEREO;
    listener->se_master_vol = 0x7FU;
    listener->bgm_master_vol = 0x7FU;
    listener->stream_master_vol = 0x7FU;

    CRT__memset(&listener->cfg_enabled, 0, 0x40U);
    listener->cfg_enabled = 1;
    listener->cfg_max_voices = 0x14;
    listener->cfg_dist_scale = 50.0f;
    listener->cfg_gain_scale = 1.0f;
    listener->cfg_forward_offset = 0.0f;
    listener->cfg_active_flag = 1U;
    return 0;
}

s32 EnbSoundController_StopBanksFrom(EnbSoundController *ctrl, s32 min_bank_idx) {
    EnbAudioBankHeader **bank_headers = ctrl->bank_headers;
    s32 slot_idx;
    s32 bank_idx;

    for (slot_idx = 0; slot_idx < ENB_AUDIO_EMITTER_MAX; slot_idx++) {
        const EnbAudioEmitterSlot *slot = (&ctrl->emitters[slot_idx]);
        u32 handle = ((u32)slot_idx << 16) | (slot->instance_id & 0xFFFFU);
        EnbSoundController_StopEmitter(ctrl, handle, 0);
    }

    EnbAudio_FlushMidiQueue();
    sceGsSyncV(0);
    sceGsSyncV(0);

    if (min_bank_idx < ENB_AUDIO_BANK_MAX) {
        for (bank_idx = ENB_AUDIO_BANK_MAX - 1; bank_idx >= min_bank_idx && bank_idx >= 0; bank_idx--) {
            s32 hw_slot = ctrl->channel_slots[bank_idx >> 3][bank_idx & 7];
            if (hw_slot >= 0) {
                EnbAudio_SetEffectMode(bank_idx);
                EnbAudio_FlushMidiQueue();
                EnbAudio_FreeBankSlot(ctrl->channel_slots[bank_idx >> 3][bank_idx & 7]);
                sceGsSyncV(0);
                sceGsSyncV(0);
                ctrl->channel_slots[bank_idx >> 3][bank_idx & 7] = -1;
                bank_headers[bank_idx] = NULL;
            }
        }
    }

    return 1;
}

s32 EnbSoundController_PlayBankEntry(
    EnbSoundController *ctrl,
    s32 bank_idx,
    u32 entry_idx,
    u8 spatial_mode,
    const EnbVec4f *pos,
    f32 volume_scale) {
    EnbAudioBankHeader **bank_headers = ctrl->bank_headers;
    const EnbAudioBankHeader *bank = NULL;
    const EnbAudioBankEntry *entry = NULL;
    EnbAudioEmitterRequest *req = &gEnbAudio_EmitterNoteReq;
    s32 raw_vol;

    if ((u32)bank_idx < ENB_AUDIO_BANK_MAX) {
        bank = bank_headers[bank_idx];
        if (bank != NULL && entry_idx < (u32)(s32)bank->entry_count) {
            entry = &bank->entries[entry_idx];
        }
    }

    if (entry == NULL) {
        return ENB_AUDIO_BANK_MISSING_RET;
    }

    if (pos == NULL) {
        req->spatial_mode = ENB_EMITTER_MODE_STATIC;
    } else {
        req->spatial_mode = (s8)spatial_mode;
        req->inline_pos = *pos;
        if (spatial_mode == ENB_EMITTER_MODE_TRACKED_3D) {
            req->pos_ptr = pos;
        } else {
            req->pos_ptr = NULL;
        }
    }

    raw_vol = (s32)((f32)entry->base_volume * volume_scale);
    req->base_volume = (s16)(*EnbMath_ClampS32Ptr(&kEnbStream_VolMin, &raw_vol, &kEnbStream_VolMax));
    req->prog = (s32)entry->prog;
    req->note = (s16)entry->note;
    req->loop_mode = (s8)entry->loop_mode;
    req->allow_high_slots = 0;
    req->bank_slot = (s16)ctrl->channel_slots[bank_idx >> 3][bank_idx & 7];
    req->min_dist = entry->min_dist;
    req->max_dist = entry->max_dist;

    return EnbSoundController_SpawnEmitter(ctrl, req);
}

s32 EnbSoundController_LoadBank(
    EnbSoundController *ctrl,
    s32 bank_idx,
    void *hd_buf,
    u32 hd_size,
    void *bd_buf,
    s32 bd_size,
    s32 bd_flags,
    void *bank_header) {
    EnbAudioBankHeader **bank_headers = ctrl->bank_headers;
    s32 loaded_slot;

    if (ctrl->channel_slots[bank_idx >> 3][bank_idx & 7] >= 0) {
        EnbSoundController_StopBanksFrom(ctrl, bank_idx);
    }

    loaded_slot = EnbAudio_LoadSoundBank(bank_idx, hd_buf, hd_size, bd_buf, bd_size, bd_flags);
    if (loaded_slot >= 0) {
        bank_headers[bank_idx] = bank_header;
        ctrl->channel_slots[bank_idx >> 3][bank_idx & 7] = loaded_slot;
        return 1;
    }

    return (loaded_slot != 0) ? 1 : 0;
}

s32 EnbSoundController_IsEmitterActive(const EnbSoundController *ctrl, u32 handle) {
    u32 slot_idx = (handle >> 16) & 0xFFFFU;
    const EnbAudioEmitterSlot *slot;

    if (slot_idx >= ENB_AUDIO_EMITTER_CAPACITY) {
        return 0;
    }

    slot = (&ctrl->emitters[(s32)slot_idx]);
    if (slot->active == 0) {
        return 0;
    }

    return (slot->instance_id == (handle & 0xFFFFU)) ? 1 : 0;
}

void EnbSoundController_SetAllEmittersMute(EnbSoundController *ctrl, s8 mute_flag) {
    s32 slot_idx;

    for (slot_idx = 0; slot_idx < ENB_AUDIO_EMITTER_CAPACITY; slot_idx++) {
        EnbAudioEmitterSlot *slot = (&ctrl->emitters[slot_idx]);
        slot->muted = mute_flag;
    }
}

f32 EnbAudioListener_ComputeWorldPose(const EnbSoundController *ctrl, EnbVec4f *out_pos) {
    const EnbAudioListenerState *listener = ctrl->listener_state;
    f32 yaw;
    f32 offset;

    out_pos->x = ctrl->work_matrix[3][0];
    out_pos->y = ctrl->work_matrix[3][1];
    out_pos->z = ctrl->work_matrix[3][2];
    out_pos->w = 1.0f;

    yaw = Crt_InternalHelper_763(ctrl->work_matrix[2][0], ctrl->work_matrix[2][2]);
    offset = listener->cfg_forward_offset;
    out_pos->x += offset * CRT__sinf(yaw);
    out_pos->y += 0.0f;
    out_pos->z += offset * CRT__cosf(yaw);
    return yaw;
}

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
    f32 max_dist) {
    const f32 k_pi = 3.1415927f;
    const f32 k_half_pi = 1.5707964f;
    const f32 k_two_pi = 6.2831855f;
    const EnbAudioListenerState *listener = ctrl->listener_state;
    f32 dx = listener_pos->x - source_pos->x;
    f32 dy = listener_pos->y - source_pos->y;
    f32 dz = listener_pos->z - source_pos->z;
    f32 dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    f32 vol_f = 0.0f;
    s32 attenuation_mode = 0;
    s32 vol_i;
    s32 pan_out;

    if (dist <= min_dist) {
        vol_f = (f32)base_volume;
    } else if (attenuation_mode == 1) {
        f32 db_val;
        f32 min_lin;
        f32 cur_lin;

        if (dist < max_dist) {
            db_val = -2000.0f * Crt_InternalHelper_764(1.0f + ((max_dist - min_dist) / min_dist));
        } else {
            db_val = -2000.0f * Crt_InternalHelper_764(1.0f + ((dist - min_dist) / min_dist));
        }
        min_lin = Crt_InternalHelper_765(10.0f, -3.2f);
        cur_lin = Crt_InternalHelper_765(10.0f, db_val / 2000.0f);
        vol_f = (127.0f * (1.0f - min_lin)) * (cur_lin - min_lin);
    } else if (dist < max_dist) {
        f32 ratio = (dist - min_dist) / (max_dist - min_dist);
        vol_f = (f32)base_volume * (1.0f - ratio);
    } else {
        vol_f = 0.0f;
    }

    vol_i = (s32)vol_f;
    if (listener->spatial_mode == ENB_AUDIO_SPATIAL_MONO) {
        pan_out = -0x100;
    } else {
        f32 azim = Crt_InternalHelper_763(dx, dz) - (listener_yaw - k_pi);
        f32 pan_scaled;
        s32 pan_int;

        if (*azimuth_init_flag == 1) {
            while (azim < -k_pi) {
                azim += k_two_pi;
            }
            while (azim >= k_pi) {
                azim -= k_two_pi;
            }
            *prev_azimuth = azim;
            *azimuth_init_flag = 0;
        } else {
            f32 diff;
            while (azim < 0.0f) {
                azim += k_two_pi;
            }
            while (azim >= k_two_pi) {
                azim -= k_two_pi;
            }
            diff = azim - *prev_azimuth;
            while (diff < -k_pi) {
                diff += k_two_pi;
            }
            while (diff >= k_pi) {
                diff -= k_two_pi;
            }
            *prev_azimuth += diff;
        }

        pan_scaled = 1024.0f * ((k_half_pi + *prev_azimuth) / k_two_pi);
        while (pan_scaled < -2048.0f) {
            pan_scaled += 4096.0f;
        }
        while (pan_scaled >= 2048.0f) {
            pan_scaled -= 4096.0f;
        }

        pan_int = (s32)pan_scaled;
        if (listener->spatial_mode == ENB_AUDIO_SPATIAL_STEREO) {
            while (pan_int < -0x200) {
                pan_int += 0x400;
            }
            while (pan_int >= 0x200) {
                pan_int -= 0x400;
            }
            pan_out = -ABS(pan_int);
        } else {
            pan_out = -pan_int;
        }
    }

    out_mix->volume = vol_i;
    out_mix->pan = pan_out;
    out_mix->reserved_08 = 0U;
    out_mix->reserved_0c = 0U;
}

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
    f32 max_dist) {
    EnbVec4f listener_vec4;
    EnbVec4f source_vec4;

    (void)unused_mode;
    listener_vec4.x = listener_pos->x;
    listener_vec4.y = listener_pos->y;
    listener_vec4.z = listener_pos->z;
    listener_vec4.w = 1.0f;

    source_vec4.x = source_pos->x;
    source_vec4.y = source_pos->y;
    source_vec4.z = source_pos->z;
    source_vec4.w = 1.0f;

    EnbAudioSpatial_CalcMix(
        ctrl,
        &listener_vec4,
        &source_vec4,
        base_volume,
        out_mix,
        prev_azimuth,
        azimuth_init_flag,
        listener_yaw,
        min_dist,
        max_dist);
    return out_mix->volume;
}

s32 EnbSoundController_SpawnEmitter(EnbSoundController *ctrl, const EnbAudioEmitterRequest *req) {
    EnbAudioListenerState *listener = ctrl->listener_state;
    s32 max_slots = (req->allow_high_slots != 0) ? ENB_AUDIO_EMITTER_MAX : ENB_AUDIO_LOW_EMITTER_MAX;
    s32 slot_idx = -1;
    EnbAudioEmitterSlot *slot = NULL;
    EnbVec4f listener_pos;
    f32 yaw;
    s32 i;

    for (i = 0; i < max_slots; i++) {
        EnbAudioEmitterSlot *cand = (&ctrl->emitters[i]);
        if (cand->active == 0) {
            slot_idx = i;
            slot = cand;
            break;
        }
    }

    if (slot_idx == -1) {
        return -1;
    }

    if (req->allow_high_slots == 0 && req->loop_mode != ENB_EMITTER_LOOP_INFINITE) {
        ctrl->active_oneshot_count++;
        if (ctrl->active_oneshot_count >= ENB_AUDIO_ONESHOT_ACTIVE_MAX) {
            return ENB_AUDIO_ERROR_POOL_FULL;
        }
    }

    slot->reserved_36 = 0;
    slot->reserved_34 = 0;
    slot->reserved_32 = 0;
    slot->reserved_30 = 0;
    slot->elapsed_ticks = 0;
    slot->reserved_02 = 0;
    slot->note = req->note;
    slot->loop_mode = req->loop_mode;
    slot->base_volume = req->base_volume;
    slot->min_dist = req->min_dist;
    slot->max_dist = req->max_dist;
    slot->allow_high_slots = req->allow_high_slots;
    slot->bank_slot = req->bank_slot;
    slot->prog = (s16)(req->prog % 10000);
    slot->bank_sub_idx = 0;
    slot->azimuth_init_flag = 1;
    slot->muted = 0;

    yaw = EnbAudioListener_ComputeWorldPose(ctrl, &listener_pos);
    CRT__memcpy(&listener->world_pos, &listener_pos, sizeof(listener->world_pos));
    listener->yaw = yaw;

    slot->spatial_mode = req->spatial_mode;
    switch ((EnbAudioEmitterMode)req->spatial_mode) {
        case ENB_EMITTER_MODE_STATIC: {
            slot->current_volume = req->base_volume;
            if (slot->muted != 0) {
                slot->current_volume = 0;
            } else {
                slot->current_volume = enb_audio_scale_master_vol(slot->current_volume, listener->se_master_vol);
            }
            slot->current_pan = -0x100;
            slot->voice_idx = (s16)EnbAudio_EnqueueNoteOnDefault(
                slot_idx,
                slot->bank_slot,
                0,
                (s8)slot->prog,
                (s8)slot->note);
            if (slot->voice_idx < 0) {
                return ENB_AUDIO_ERROR_POOL_FULL;
            }
            slot->active = 1;
            slot->state = 1;
            slot->instance_id = ctrl->next_instance_id;
            ctrl->next_instance_id++;
            break;
        }

        case ENB_EMITTER_MODE_ONESHOT_3D: {
            EnbAudioMidiFlushVoice mix_out;
            const EnbVec3f listener_v3 = { listener_pos.x, listener_pos.y, listener_pos.z };
            EnbVec3f src_v3;
            s32 vol;

            if (req->pos_ptr == NULL) {
                slot->inline_pos = req->inline_pos;
                slot->pos_ptr = &slot->inline_pos;
            } else {
                slot->pos_ptr = req->pos_ptr;
            }

            slot->distance_mm = (s32)(1000.0f * enb_audio_vec3_dist(slot->pos_ptr, &listener_pos));
            src_v3.x = slot->pos_ptr->x;
            src_v3.y = slot->pos_ptr->y;
            src_v3.z = slot->pos_ptr->z;

            vol = EnbAudioSpatial_CalcMixVec3(
                ctrl,
                &listener_v3,
                &src_v3,
                slot->base_volume,
                &mix_out,
                listener->spatial_mode,
                &slot->prev_azimuth,
                &slot->azimuth_init_flag,
                yaw,
                slot->min_dist,
                slot->max_dist);
            slot->current_volume = (s16)vol;
            slot->current_pan = (s16)mix_out.pan;
            slot->last_pan_unused = (s16)mix_out.reserved_08;

            if (slot->muted != 0) {
                slot->current_volume = 0;
            } else {
                slot->current_volume = enb_audio_scale_master_vol(slot->current_volume, listener->se_master_vol);
            }

            if (slot->current_volume == 0) {
                return ENB_AUDIO_ERROR_OUT_OF_RANGE;
            }

            slot->spatial_mode = ENB_EMITTER_MODE_STATIC;
            slot->voice_idx = (s16)EnbAudio_EnqueueNoteOnDefault(
                slot_idx,
                slot->bank_slot,
                0,
                (s8)slot->prog,
                (s8)slot->note);
            if (slot->voice_idx < 0) {
                return ENB_AUDIO_ERROR_POOL_FULL;
            }
            slot->active = 1;
            slot->state = 1;
            slot->instance_id = ctrl->next_instance_id;
            ctrl->next_instance_id++;
            break;
        }

        case ENB_EMITTER_MODE_TRACKED_3D:
        case ENB_EMITTER_MODE_SPATIAL_3D: {
            EnbAudioMidiFlushVoice mix_out;
            const EnbVec3f listener_v3 = { listener_pos.x, listener_pos.y, listener_pos.z };
            EnbVec3f src_v3;
            s32 vol;

            if (req->pos_ptr == NULL) {
                slot->inline_pos = req->inline_pos;
                slot->pos_ptr = &slot->inline_pos;
            } else {
                slot->pos_ptr = req->pos_ptr;
            }

            slot->distance_mm = (s32)(1000.0f * enb_audio_vec3_dist(slot->pos_ptr, &listener_pos));
            slot->max_dist = req->max_dist;
            src_v3.x = slot->pos_ptr->x;
            src_v3.y = slot->pos_ptr->y;
            src_v3.z = slot->pos_ptr->z;

            vol = EnbAudioSpatial_CalcMixVec3(
                ctrl,
                &listener_v3,
                &src_v3,
                slot->base_volume,
                &mix_out,
                listener->spatial_mode,
                &slot->prev_azimuth,
                &slot->azimuth_init_flag,
                yaw,
                slot->min_dist,
                slot->max_dist);
            slot->current_volume = enb_audio_scale_master_vol((s16)vol, listener->se_master_vol);
            slot->current_pan = (s16)mix_out.pan;
            slot->last_pan_unused = (s16)mix_out.reserved_08;

            if (slot->muted != 0) {
                slot->current_volume = 0;
            } else {
                slot->current_volume = enb_audio_scale_master_vol(slot->current_volume, listener->se_master_vol);
            }

            slot->voice_idx = (s16)EnbAudio_EnqueueNoteOnDefault(
                slot_idx,
                slot->bank_slot,
                0,
                (s8)slot->prog,
                (s8)slot->note);
            if (slot->voice_idx < 0) {
                return ENB_AUDIO_ERROR_POOL_FULL;
            }
            slot->active = 1;
            slot->state = 1;
            slot->instance_id = ctrl->next_instance_id;
            ctrl->next_instance_id++;
            break;
        }

        default:
            break;
    }

    ctrl->next_instance_id = (ctrl->next_instance_id & 0xFFFFU) + ((ctrl->next_instance_id == 0U) ? 1U : 0U);
    return (s32)(((u32)slot_idx << 16) | slot->instance_id);
}

void EnbAudioListener_SetSpatialMode(EnbSoundController *ctrl, u8 mode, u8 force) {
    EnbAudioListenerState *listener = ctrl->listener_state;

    if (listener != NULL) {
        if (listener->spatial_mode != mode || force != 0U) {
            listener->spatial_mode = mode;
        }
    }
}

s32 EnbSoundController_SetEmitterVolume(EnbSoundController *ctrl, u32 handle, s16 volume) {
    s32 slot_idx = (s32)((handle >> 16) & 0xFFFFU);
    u32 inst_id = handle & 0xFFFFU;
    EnbAudioEmitterSlot *slot;
    EnbAudioListenerState *listener;

    if (slot_idx >= ENB_AUDIO_EMITTER_MAX) {
        return ENB_AUDIO_ERROR_BAD_SLOT;
    }

    slot = (&ctrl->emitters[slot_idx]);
    if (slot->instance_id != inst_id) {
        return ENB_AUDIO_ERROR_BAD_HANDLE;
    }
    if (slot->active == 0) {
        return 0;
    }

    slot->base_volume = volume;
    listener = ctrl->listener_state;
    slot->current_volume = enb_audio_scale_master_vol(volume, listener->se_master_vol);
    if (slot->spatial_mode == ENB_EMITTER_MODE_STATIC) {
        EnbAudio_EnqueueVolumeEvent(slot->voice_idx, slot->current_volume);
    }
    return 0;
}

s32 EnbSoundController_StopEmitter(EnbSoundController *ctrl, u32 handle, s32 fade_out) {
    s32 slot_idx = (s32)((handle >> 16) & 0xFFFFU);
    u32 inst_id = handle & 0xFFFFU;
    EnbAudioEmitterSlot *slot;

    if (slot_idx >= ENB_AUDIO_EMITTER_MAX) {
        return ENB_AUDIO_ERROR_BAD_SLOT;
    }

    slot = (&ctrl->emitters[slot_idx]);
    if (slot->instance_id != inst_id) {
        return ENB_AUDIO_ERROR_BAD_HANDLE;
    }
    if (slot->active == 0) {
        return 0;
    }

    if (fade_out == 0) {
        slot->active = 0;
        slot->elapsed_ticks = 0;
        slot->state = 0;
        slot->instance_id = 0U;
        EnbAudio_EnqueueNoteOff(slot->voice_idx);
    } else {
        slot->spatial_mode = ENB_EMITTER_MODE_FADE_OUT;
        slot->elapsed_ticks = 0;
    }
    return 0;
}

s32 EnbSoundController_PlayBankEntrySpatial(
    EnbSoundController *ctrl,
    s32 bank_idx,
    u32 entry_idx,
    const EnbVec4f *pos,
    f32 volume_scale) {
    return EnbSoundController_PlayBankEntry(ctrl, bank_idx, entry_idx, ENB_EMITTER_MODE_SPATIAL_3D, pos, volume_scale);
}

s32 EnbSoundController_PlayBankEntryTracked(
    EnbSoundController *ctrl,
    s32 bank_idx,
    u32 entry_idx,
    const EnbVec4f *pos,
    f32 volume_scale) {
    u8 mode = (pos != NULL) ? ENB_EMITTER_MODE_TRACKED_3D : ENB_EMITTER_MODE_STATIC;
    return EnbSoundController_PlayBankEntry(ctrl, bank_idx, entry_idx, mode, pos, volume_scale);
}

void EnbAudioEmitter_UpdateAll(EnbSoundController *ctrl) {
    EnbAudioListenerState *listener = ctrl->listener_state;
    EnbVec4f listener_pos;
    f32 yaw;
    s32 slot_idx;

    ctrl->active_oneshot_count = 0;
    yaw = EnbAudioListener_ComputeWorldPose(ctrl, &listener_pos);
    CRT__memcpy(&listener->world_pos, &listener_pos, sizeof(listener->world_pos));
    listener->yaw = yaw;

    ctrl->active_emitter_count = 0;

    for (slot_idx = 0; slot_idx < ENB_AUDIO_EMITTER_MAX; slot_idx++) {
        EnbAudioEmitterSlot *slot = (&ctrl->emitters[slot_idx]);

        if (slot->active == 0) {
            continue;
        }

        ctrl->active_emitter_count++;

        switch ((EnbAudioEmitterMode)slot->spatial_mode) {
            case ENB_EMITTER_MODE_STATIC:
                if (enb_emitter_is_expired(slot->loop_mode, slot->elapsed_ticks, 0x385)) {
                    enb_emitter_clear_slot(slot);
                }
                break;

            case ENB_EMITTER_MODE_TRACKED_3D:
            case ENB_EMITTER_MODE_SPATIAL_3D: {
                EnbAudioMidiFlushVoice mix_out;
                const EnbVec3f listener_v3 = { listener_pos.x, listener_pos.y, listener_pos.z };
                EnbVec3f src_v3;
                s32 distance_mm = (s32)(1000.0f * enb_audio_vec3_dist(slot->pos_ptr, &listener_pos));

                slot->distance_mm = distance_mm;
                src_v3.x = slot->pos_ptr->x;
                src_v3.y = slot->pos_ptr->y;
                src_v3.z = slot->pos_ptr->z;

                slot->current_volume = (s16)EnbAudioSpatial_CalcMixVec3(
                    ctrl,
                    &listener_v3,
                    &src_v3,
                    slot->base_volume,
                    &mix_out,
                    listener->spatial_mode,
                    &slot->prev_azimuth,
                    &slot->azimuth_init_flag,
                    yaw,
                    slot->min_dist,
                    slot->max_dist);

                if (slot->current_volume > 0) {
                    slot->current_volume = enb_audio_scale_master_vol(slot->current_volume, listener->se_master_vol);
                    slot->current_pan = (s16)mix_out.pan;
                    slot->last_pan_unused = (s16)mix_out.reserved_08;
                }

                slot->distance_mm = distance_mm;
                if (slot->muted != 0) {
                    slot->current_volume = 0;
                } else {
                    slot->current_volume = enb_audio_scale_master_vol(slot->current_volume, listener->se_master_vol);
                }

                if (enb_emitter_is_expired(slot->loop_mode, slot->elapsed_ticks, 0x295)) {
                    enb_emitter_clear_slot(slot);
                }
                break;
            }

            case ENB_EMITTER_MODE_FADE_OUT: {
                if (slot->current_volume <= 0) {
                    slot->current_volume = 0;
                }
                if (slot->current_volume >= 0x7F) {
                    slot->current_volume = 0x7F;
                } else {
                    slot->current_volume -= 4;
                    if (slot->current_volume < 4) {
                        slot->current_volume = 0;
                    }
                }

                if (slot->muted != 0) {
                    slot->current_volume = 0;
                } else {
                    slot->current_volume = enb_audio_scale_master_vol(slot->current_volume, listener->se_master_vol);
                }

                EnbAudio_EnqueueVolumeEvent(slot->voice_idx, slot->current_volume);
                if (slot->current_volume == 0) {
                    slot->active = 0;
                    EnbAudio_EnqueueNoteOff(slot->voice_idx);
                    slot->state = 0;
                    slot->elapsed_ticks = 0;
                    slot->instance_id = 0U;
                }
                break;
            }

            default:
                break;
        }

        if (slot->active != 0) {
            ctrl->voice_flush[slot_idx].volume = slot->current_volume;
            ctrl->voice_flush[slot_idx].pan = slot->current_pan;
            slot->elapsed_ticks++;
        }
    }

    EnbAudio_FlushVoiceBatch(4, ENB_AUDIO_EMITTER_MAX, ctrl->voice_flush);
}
