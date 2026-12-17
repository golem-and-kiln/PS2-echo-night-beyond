/* Echo Night: Beyond sound bank loading, listener configuration, and voice playback wrappers. */

#include <stdarg.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "audio/echo_sound_sys.h"

/* 0x0015C260 */
void *EnbAudioBankSlotArray_Destroy(void *arr_raw, s16 delete_flag) {
    EnbArrayStorage *arr = arr_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            EnbMemoryArena_Delete(arr->data);
            arr->owned = 0U;
        }
        arr->data = NULL;
        arr->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }

    return arr;
}

/* 0x0015C2D0 */
u8 EnbEchoSoundSys_LoadSoundBank(void *snd_raw, const char *bank_name) {
    EnbEchoSoundSystemView *snd = snd_raw;
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    const void *raw_fs_vt = fs->vtable;
    const EnbFileSystemEx2Vtable *fs_vt = raw_fs_vt;
    const void *vt_sub = kEnbPrintOwnedBufSub_Vtable;
    const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf hd_buf;
    EnbOwnedMemBuf bd_buf;
    char hd_path[0x110];
    char bd_path[0x110];
    const char *resolved_path;
    u8 loaded = 0U;

    hd_buf.vtable = vt_sub;
    hd_buf.data = NULL;
    hd_buf.size = 0;
    hd_buf.owned = 0U;

    bd_buf.vtable = vt_sub;
    bd_buf.data = NULL;
    bd_buf.size = 0;
    bd_buf.owned = 0U;

    resolved_path = EnbPathStatic_Format(hd_path, 4, kEnbStr_s_hd, bank_name);
    fs_vt->load_file(fs, &hd_buf, resolved_path, 0);

    resolved_path = EnbPathStatic_Format(bd_path, 4, kEnbStr_s_bd, bank_name);
    fs_vt->load_file(fs, &bd_buf, resolved_path, 0);

    if (hd_buf.size > 0 && bd_buf.size > 0) {
        EnbSoundParamDbView *param_db = gEnbSound_ParamDbPtr;
        const EnbSoundBankMetaView *selected_meta = NULL;
        s32 i;

        for (i = 0; i < param_db->count; i++) {
            const EnbSoundBankMetaView *meta = param_db->entries[i].meta;
            if (meta != NULL && SCE__strcasecmp(meta->bank_name, bank_name) == 0) {
                selected_meta = meta;
                break;
            }
        }
        if (selected_meta == NULL) {
            selected_meta = &kEnbSound_DummyBankMeta;
        }

        loaded = (u8)EnbSoundController_LoadBank(
            &snd->sound_sys.controller,
            (s32)selected_meta->bank_idx,
            hd_buf.data,
            (u32)hd_buf.size,
            bd_buf.data,
            bd_buf.size,
            0,
            selected_meta->raw_header
        );

        while (EnbAudio_StepBdDmaUpload() == 0) {
        }
    }

    bd_buf.vtable = vt_base;
    EnbOwnedMemBuf_Clear(&bd_buf);
    bd_buf.vtable = vt_cur;
    EnbOwnedMemBuf_Clear(&bd_buf);

    hd_buf.vtable = vt_base;
    EnbOwnedMemBuf_Clear(&hd_buf);
    hd_buf.vtable = vt_cur;
    EnbOwnedMemBuf_Clear(&hd_buf);

    return loaded;
}

/* 0x0015C550 */
void EnbEchoSoundSys_ApplyListenerCfg(void *snd_raw, const void *cfg_raw) {
    EnbEchoSoundSystemView *snd = snd_raw;
    const EnbAudioListenerCfgView *cfg = cfg_raw;
    EnbCoreEnvSoundView *env_view;
    s32 val;
    u8 spatial_mode;

    if (cfg == NULL) {
        if (gEnbSound_SpatialModeWarnPending != 0U) {
            if (EnbDebug_AssertPrompt(kEnbStr_EN3_Sound_cpp, 0x2B6, kEnbStr_UdpateSoundSetting_0) == 1) {
                gEnbSound_SpatialModeWarnPending = 0U;
            }
        }
        return;
    }

    snd->listener_cfg = *cfg;

    val = (s32)(ENB_ECHO_SOUND_VOL_SCALE * cfg->se_vol);
    snd->sound_sys.listener_state.se_master_vol =
        (u8)(*EnbMath_ClampS32Ptr(&kEnbSound_MinSeVol, &val, &kEnbSound_MaxSeVol));

    val = (s32)(ENB_ECHO_SOUND_VOL_SCALE * cfg->bgm_vol);
    snd->sound_sys.listener_state.bgm_master_vol =
        (u8)(*EnbMath_ClampS32Ptr(&kEnbSound_MinBgmVol, &val, &kEnbSound_MaxBgmVol));

    {
        void *raw_env = gEnbScene_DefaultEnvRootPtr->env_view;
        env_view = raw_env;
    }
    val = (s32)(cfg->stream_vol * (ENB_ECHO_SOUND_VOL_SCALE * env_view->audio_sub->stream_gain));
    snd->sound_sys.listener_state.stream_master_vol =
        (u8)(*EnbMath_ClampS32Ptr(&kEnbSound_MinStreamVol, &val, &kEnbSound_MaxStreamVol));

    EnbAudioStreamCtrl_SetBgmScale(&snd->stream_ctrl, cfg->bgm_vol);

    if (snd->listener_cfg.sound_mode == 2U) {
        spatial_mode = 2U;
    } else if (snd->listener_cfg.sound_mode == 0U) {
        spatial_mode = 0U;
    } else {
        spatial_mode = 1U;
    }
    EnbAudioListener_SetSpatialMode(&snd->sound_sys.controller, spatial_mode, 0U);
}

/* 0x0015C730 */
void EnbEchoSoundSys_EnableStreamFlag(void *snd_raw) {
    EnbEchoSoundSystemView *snd = snd_raw;

    EnbAudioStreamCtrl_SetActiveFlag(&snd->stream_ctrl, 1);
}

/* 0x0015C740 */
void EnbEchoSoundSys_StopStream(void *snd_raw) {
    EnbEchoSoundSystemView *snd = snd_raw;

    EnbAudioStreamCtrl_SetActiveFlag(&snd->stream_ctrl, 0);
    EnbAudioStreamCtrl_SetFadeTarget(&snd->stream_ctrl, 0.0f);
}

/* 0x0015C780 */
void *EnbEchoSoundSys_LookupBankEntry(const void *snd_raw, s32 sound_id) {
    const EnbEchoSoundSystemView *snd = snd_raw;
    u32 bank_idx = (u32)((sound_id / ENB_ECHO_SOUND_ENTRY_MOD) % ENB_ECHO_SOUND_BANK_MAX);
    s32 entry_idx = sound_id % ENB_ECHO_SOUND_ENTRY_MOD;
    EnbAudioBankHeader *bank;

    if (bank_idx >= 16U) {
        return NULL;
    }

    bank = snd->sound_sys.controller.bank_headers[bank_idx];
    if (bank == NULL || entry_idx >= (s32)bank->entry_count) {
        return NULL;
    }

    return &bank->entries[entry_idx];
}

/* 0x0015C820 */
void EnbEchoSoundSys_SetActive(EnbEchoSoundSystem *snd_base, s32 active) {
    void *raw_snd = snd_base;
    EnbEchoSoundSystemView *snd = raw_snd;
    EnbEchoSoundBankSlot *slots = snd->bank_slots.data;
    s32 prev_idx = snd->active_bgm_slot;
    s32 started_handle;
    s32 stopped_handle;
    s32 i;

    if (prev_idx == active) {
        return;
    }

    if (prev_idx >= 0 && slots[prev_idx].bgm_desc == slots[active].bgm_desc) {
        snd->target_reverb_depth = (s32)slots[active].reverb_depth;
        snd->prev_reverb_depth = snd->current_reverb_depth;
        snd->reverb_fade_elapsed = 0.0f;
        snd->reverb_fade_dur = ENB_ECHO_REVERB_FADE_DUR;
        snd->active_bgm_slot = active;
        return;
    }

    if (slots[active].stream_handle < 0) {
        started_handle = EnbSoundSystem_StartStereoBgm(&snd->sound_sys, slots[active].bgm_desc);
        if (started_handle == -2) {
            stopped_handle = EnbSoundSystem_StepInactiveBgmBank(&snd->sound_sys);
            for (i = 0; i < snd->bank_slots.capacity; i++) {
                if (slots[i].stream_handle == stopped_handle) {
                    slots[i].stream_handle = -1;
                    break;
                }
            }
            started_handle = EnbSoundSystem_StartStereoBgm(&snd->sound_sys, slots[active].bgm_desc);
        }
        slots[active].stream_handle = started_handle;
    }

    EnbSoundSystem_SelectBgmBank(&snd->sound_sys, slots[active].stream_handle);
    snd->active_bgm_slot = active;
    snd->current_reverb_depth = (s32)slots[active].reverb_depth;
    snd->prev_reverb_depth = (s32)slots[active].reverb_depth;
    snd->target_reverb_depth = (s32)slots[active].reverb_depth;
}

/* 0x0015C9A0 */
void EnbStayFileMgr_LoadScenePack(void *file_mgr, const char *scene_name) {
    EnbEchoSoundSystemView *snd = file_mgr;
    EnbName32 com_name;
    s32 rem;
    s32 max_chars = 5;
    s32 clamped_len;
    u8 mode;

    EnbName32_FormatArg(&com_name, scene_name);
    clamped_len = *EnbMath_MinS32Ptr(&kEnbSound_ScenePrefixMaxLen, &max_chars);
    com_name.text[clamped_len] = '\0';

    if (strcmp(snd->stay_scene_name, com_name.text) != 0) {
        CRT__strcpy(snd->stay_scene_name, com_name.text);
        rem = 31 - (s32)strlen(com_name.text);
        if (rem > 0) {
            CRT__strncpy(com_name.text + strlen(com_name.text), kEnbStr_com, rem);
        }
        com_name.text[31] = '\0';
        EnbEchoSoundSys_LoadSoundBank(snd, com_name.text);
    }

    EnbEchoSoundSys_LoadSoundBank(snd, scene_name);

    mode = snd->listener_cfg.sound_mode;
    if (mode == 2U) {
        EnbAudioListener_SetSpatialMode(&snd->sound_sys.controller, 2U, 0U);
    } else if (mode == 0U) {
        EnbAudioListener_SetSpatialMode(&snd->sound_sys.controller, 0U, 0U);
    } else {
        EnbAudioListener_SetSpatialMode(&snd->sound_sys.controller, 1U, 0U);
    }
}

/* 0x0015CAF0 */
void EnbEchoSoundSys_InitDriver(EnbEchoSoundSystem *snd_base) {
    void *raw_snd = snd_base;
    EnbEchoSoundSystemView *snd = raw_snd;
    void *raw_root = gEnbScene_DefaultEnvRootPtr;
    EnbStayBgmCfgRootView *bgm_root = raw_root;
    EnbEchoSoundBankSlot *slots;
    u8 mode;
    s32 i;

    EnbEchoSoundSys_LoadSoundBank(snd, kEnbStr_se_com);
    EnbEchoSoundSys_LoadSoundBank(snd, kEnbStr_camera_com);
    EnbEchoSoundSys_LoadSoundBank(snd, kEnbStr_obj_com);

    mode = snd->listener_cfg.sound_mode;
    if (mode == 2U) {
        EnbAudioListener_SetSpatialMode(&snd->sound_sys.controller, 2U, 0U);
    } else if (mode == 0U) {
        EnbAudioListener_SetSpatialMode(&snd->sound_sys.controller, 0U, 0U);
    } else {
        EnbAudioListener_SetSpatialMode(&snd->sound_sys.controller, 1U, 0U);
    }

    EnbAudioBankSlotArray_Alloc(
        &snd->bank_slots,
        bgm_root->sub_1c->bgm_cfg->bank_slot_count,
        kEnbStr_TMemory_d_9,
        bgm_root->sub_1c->bgm_cfg->bank_slot_count
    );

    slots = snd->bank_slots.data;
    for (i = 0; i < snd->bank_slots.capacity; i++) {
        slots[i].stream_handle = -1;
    }
}

/* 0x0015CC90 */
s32 EnbAudioBankSlotArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        CRT__strncpy(tag_buf, kEnbStr_Empty, 31);
        tag_buf[31] = '\0';
        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 32, fmt, args);
            tag_buf[31] = '\0';
        } else {
            tag_buf[0] = '\0';
        }
        storage->data = EnbMemoryArena_OpNew((u32)(count * 0x20), tag_buf);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);

    return (storage->data != NULL) ? 1 : 0;
}

/* 0x0015CDD0 */
void EnbEchoSoundSys_SetListenerMatrix(void *snd_raw, void *src_mat_raw) {
    EnbEchoSoundSystemView *snd = snd_raw;
    f32 tmp_mat[4][4];

    sceVu0UnitMatrix(tmp_mat);
    sceVu0CopyMatrix(tmp_mat, src_mat_raw);
    sceVu0CopyMatrix(snd->sound_sys.controller.work_matrix, tmp_mat);
}

/* 0x0015CE20 */
void EnbEchoSoundSys_SetAllEmittersMute(void *snd_raw, s8 mute_flag) {
    EnbEchoSoundSystemView *snd = snd_raw;

    EnbSoundController_SetAllEmittersMute(&snd->sound_sys.controller, mute_flag);
}

/* 0x0015CE30 */
s32 EnbEchoSoundSys_IsEmitterActive(const void *snd_raw, u32 handle) {
    const EnbEchoSoundSystemView *snd = snd_raw;

    return EnbSoundController_IsEmitterActive(&snd->sound_sys.controller, handle);
}

/* 0x0015CE40 */
s32 EnbEchoSoundSys_SetEmitterVolume(void *snd_raw, u32 handle, s16 volume) {
    EnbEchoSoundSystemView *snd = snd_raw;

    return EnbSoundController_SetEmitterVolume(&snd->sound_sys.controller, handle, volume);
}

/* 0x0015CE50 */
s32 EnbEchoSoundSys_StopEmitter(void *snd_raw, u32 handle) {
    EnbEchoSoundSystemView *snd = snd_raw;

    return EnbSoundController_StopEmitter(&snd->sound_sys.controller, handle, 0);
}

/* 0x0015CE60 */
s32 EnbEchoSoundSys_PlayEntryTracked(void *snd_raw, s32 sound_id, const EnbVec4f *pos, f32 volume_scale) {
    EnbEchoSoundSystemView *snd = snd_raw;
    s32 bank_idx = (sound_id / ENB_ECHO_SOUND_ENTRY_MOD) % ENB_ECHO_SOUND_BANK_MAX;
    u32 entry_idx = (u32)(sound_id % ENB_ECHO_SOUND_ENTRY_MOD);

    return EnbSoundController_PlayBankEntryTracked(&snd->sound_sys.controller, bank_idx, entry_idx, pos, volume_scale);
}

/* 0x0015CED0 */
s32 EnbEchoSoundSys_PlayEntrySpatial(void *snd_raw, s32 sound_id, const EnbVec4f *pos, f32 volume_scale) {
    EnbEchoSoundSystemView *snd = snd_raw;
    s32 bank_idx = (sound_id / ENB_ECHO_SOUND_ENTRY_MOD) % ENB_ECHO_SOUND_BANK_MAX;
    u32 entry_idx = (u32)(sound_id % ENB_ECHO_SOUND_ENTRY_MOD);

    return EnbSoundController_PlayBankEntrySpatial(&snd->sound_sys.controller, bank_idx, entry_idx, pos, volume_scale);
}

/* 0x0015CF40 */
s32 EnbEchoSoundSys_PlayEntry2D(void *snd_raw, s32 sound_id, f32 volume_scale) {
    EnbEchoSoundSystemView *snd = snd_raw;
    s32 bank_idx = (sound_id / ENB_ECHO_SOUND_ENTRY_MOD) % ENB_ECHO_SOUND_BANK_MAX;
    u32 entry_idx = (u32)(sound_id % ENB_ECHO_SOUND_ENTRY_MOD);

    return EnbSoundController_PlayBankEntryTracked(&snd->sound_sys.controller, bank_idx, entry_idx, NULL, volume_scale);
}

/* 0x0015CFB0 */
void EnbEchoSoundSys_SetStreamMasterVol(void *snd_raw, f32 volume) {
    EnbEchoSoundSystemView *snd = snd_raw;

    EnbAudioStreamCtrl_SetFadeTarget(&snd->stream_ctrl, volume);
}

/* 0x0015CFC0 */
void EnbEchoSoundSys_SetStreamSlotVol(void *snd_raw, s32 slot_idx, f32 volume) {
    EnbEchoSoundSystemView *snd = snd_raw;

    if (slot_idx == (s32)snd->stream_ctrl.active_slot) {
        EnbAudioStreamCtrl_SetFadeTarget(&snd->stream_ctrl, volume);
    }
}
