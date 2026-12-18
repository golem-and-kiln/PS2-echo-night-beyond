/* Echo Night: Beyond sound system frame updates, lifecycle, and soundparam database loader. */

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
#include "audio/echo_sound_banks.h"

/* 0x0015CFF0 */
void EnbEchoSoundSys_TriggerStreamSlot(void *snd_raw, s32 slot_idx, s32 trigger_flag) {
    EnbEchoSoundSystemView *snd = snd_raw;

    if (slot_idx >= 0) {
        EnbAudioStreamCtrl_PlaySlot(&snd->stream_ctrl, slot_idx, (u8)(trigger_flag != 0));
    }
}

/* 0x0015D020 */
void EnbEchoSoundSys_Update(EnbEchoSoundSystem *snd_base, f32 dt) {
    void *raw_snd = snd_base;
    EnbEchoSoundSystemView *snd = raw_snd;
    void *raw_env = gEnbScene_DefaultEnvRootPtr->env_view;
    EnbCoreEnvSoundView *env_view = raw_env;
    EnbCoreSoundSettingsView *env_audio = env_view->audio_sub;
    EnbAudioListenerCfgCopyView listener_copy;
    s32 clamped_vol;
    f32 fade_t;
    f32 start_depth;
    f32 end_depth;

    clamped_vol = (s32)(gEnbSound_StreamMasterScale * (ENB_ECHO_SOUND_VOL_SCALE * env_audio->stream_gain));
    snd->sound_sys.listener_state.stream_master_vol =
        (u8)(*EnbMath_ClampS32Ptr(&kEnbSound_MinUpdateVol, &clamped_vol, &kEnbSound_MaxUpdateVol));

    listener_copy.cfg_enabled = env_audio->cfg_enabled;
    listener_copy.cfg_max_voices = env_audio->cfg_max_voices;
    listener_copy.cfg_dist_scale = env_audio->cfg_dist_scale;
    listener_copy.cfg_gain_scale = env_audio->cfg_gain_scale;
    listener_copy.cfg_forward_offset = env_audio->cfg_forward_offset;
    listener_copy.cfg_active_flag = env_audio->cfg_active_flag;
    EnbAudioListener_CopyConfig(&snd->sound_sys.listener_state, &listener_copy);

    snd->reverb_fade_elapsed += dt;
    fade_t = snd->reverb_fade_elapsed / snd->reverb_fade_dur;
    if (fade_t > 1.0f) {
        snd->reverb_fade_elapsed = snd->reverb_fade_dur;
        fade_t = 1.0f;
    }

    start_depth = (f32)snd->prev_reverb_depth;
    end_depth = (f32)snd->target_reverb_depth;
    snd->current_reverb_depth = (s32)(start_depth + (fade_t * (end_depth - start_depth)));

    EnbSoundController_SetReverbLevel(&snd->sound_sys.controller, 0, snd->current_reverb_depth);
    EnbSoundController_SetReverbLevel(&snd->sound_sys.controller, 1, snd->current_reverb_depth);
    EnbAudioStreamCtrl_Update(&snd->stream_ctrl, dt);
    EnbSoundSystem_Update(&snd->sound_sys, dt);
}

/* 0x0015D1A0 */
void EnbEchoSoundSys_Shutdown(EnbEchoSoundSystem *snd_base) {
    void *raw_snd = snd_base;
    EnbEchoSoundSystemView *snd = raw_snd;

    if (snd->bank_slots.owned != 0U) {
        EnbMemoryArena_Delete(snd->bank_slots.data);
        snd->bank_slots.owned = 0U;
    }
    snd->bank_slots.data = NULL;
    snd->bank_slots.capacity = 0;

    EnbAudioStreamCtrl_Shutdown(&snd->stream_ctrl);
    EnbSoundSystem_Shutdown(&snd->sound_sys);
}

/* 0x0015D1F0 */
s32 EnbEchoSoundSys_ResetStreams(EnbEchoSoundSystem *snd_base) {
    void *raw_snd = snd_base;
    EnbEchoSoundSystemView *snd = raw_snd;

    snd->active_bgm_slot = -1;
    snd->current_reverb_depth = 0;
    snd->reverb_fade_dur = ENB_ECHO_REVERB_FADE_DUR;
    snd->reverb_fade_elapsed = 0.0f;
    snd->prev_reverb_depth = 0;
    snd->target_reverb_depth = 0;

    if (EnbSoundSystem_Init(&snd->sound_sys) != 0) {
        return 0;
    }

    EnbAudioStreamCtrl_Init(&snd->stream_ctrl);
    EnbEchoSoundSys_ApplyListenerCfg(snd, &snd->listener_cfg);
    return 0;
}

/* 0x0015D410 */
void *EnbEchoSoundSys_Destroy(void *snd_raw, s16 delete_flag) {
    EnbEchoSoundSystemView *snd = snd_raw;

    if (snd != NULL) {
        const void *sub_vt = kEnbEchoSoundSystem_SubVtable;
        snd->vtable = kEnbEchoSoundSystem_Vtable;
        snd->sound_sys.vtable = sub_vt;
        if (snd->bank_slots.owned != 0U) {
            EnbMemoryArena_Delete(snd->bank_slots.data);
            snd->bank_slots.owned = 0U;
        }
        snd->bank_slots.data = NULL;
        snd->bank_slots.capacity = 0;

        EnbAudioStreamCtrl_Destroy(&snd->stream_ctrl, -1);
        gEnbStay_FileIoMgrPtr = NULL;
        EnbSoundSystem_Destroy(&snd->sound_sys, 0);

        snd->vtable = kEnbBaseSceneObject_Vtable;
        snd->vtable = kEnbBaseSceneObject_AltVtable;

        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(
                    &gEnbMemoryArena,
                    EnbMemoryArena_Destroy,
                    &gEnbEchoSoundSys_ArenaAtexitNode
                );
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, snd);
        }
    }

    return snd;
}

/* 0x0015D540 */
EnbEchoSoundSystem *EnbEchoSoundSys_Construct(EnbEchoSoundSystem *snd_base) {
    void *raw_snd = snd_base;
    EnbEchoSoundSystemView *snd = raw_snd;
    const void *sub_vt = kEnbEchoSoundSystem_SubVtable;

    snd->vtable = kEnbBaseSceneObject_AltVtable;
    snd->vtable = kEnbBaseSceneObject_Vtable;
    EnbSoundSystem_Construct(&snd->sound_sys);

    gEnbStay_FileIoMgrPtr = snd;
    snd->vtable = kEnbEchoSoundSystem_Vtable;
    snd->sound_sys.vtable = sub_vt;

    CRT__strncpy(snd->stay_scene_name, kEnbStr_Empty, 31);
    snd->stay_scene_name[31] = '\0';

    EnbAudioStreamCtrl_Construct(&snd->stream_ctrl);

    snd->listener_cfg.sound_mode = 1U;
    snd->listener_cfg.bgm_vol = 1.0f;
    snd->listener_cfg.se_vol = 1.0f;
    snd->listener_cfg.stream_vol = 1.0f;
    snd->bank_slots.data = NULL;
    snd->bank_slots.capacity = 0;
    snd->bank_slots.owned = 0U;

    return snd_base;
}

/* 0x0015D620 */
const void *EnbEchoSoundSys_GetDummyBgmDesc(void) {
    return &kEnbAudio_DummyBgmDesc;
}

/* 0x0015D630 */
void EnbEchoSoundSys_LoadStayBanks(void *stay_res_tag) {
    EnbStaySoundTagView *tag = stay_res_tag;
    EnbStayBgmTableView *table = tag->bgm_table;
    EnbEchoSoundSystemView *snd = gEnbEcho3_AppInstancePtr;
    EnbEchoSoundBankSlot *slots = snd->bank_slots.data;
    s32 i;

    for (i = 0; i < table->count; i++) {
        const EnbStayBgmEntryView *src = &table->entries[i];
        EnbEchoSoundBankSlot dst_slot;

        dst_slot.bgm_desc = NULL;
        dst_slot.mode = src->mode;
        dst_slot.left_vol = (s16)src->vol;
        dst_slot.right_vol = (s16)src->vol;
        dst_slot.spu_lo = src->spu_lo;
        dst_slot.size_lo = src->size_lo;
        dst_slot.loop_start = (s16)src->pitch;
        dst_slot.pitch = (s16)src->pitch;
        dst_slot.reverb_depth = src->reverb_depth;
        dst_slot.stream_handle = -1;

        CRT__memcpy(&slots[i], &dst_slot, sizeof(dst_slot));
        slots[i].stream_handle = -1;
        slots[i].bgm_desc = NULL;
    }
}

/* 0x0015D750 */
void EnbSoundParam_LoadAllSoundTxt(void *param_db_raw, const char *base_path) {
    EnbSoundParamDbContainerView *db = param_db_raw;
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    const void *raw_fs_vt = fs->vtable;
    const EnbFileSystemEx2Vtable *fs_vt = raw_fs_vt;
    EnbStayIniScopeParserView ini_parser;
    EnbSoundParamDbHeaderView *db_hdr;
    EnbOwnedMemBuf *entry_bufs;
    EnbName32 key_buf;
    char file_name[128];
    char resolved_path[0x110];
    const char *path_str;
    const void *vt_reverb = kEnbReverbIniBuf_Vtable;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;
    void *ini_raw = &ini_parser;
    s32 count;
    s32 i;

    fs_vt->load_file(fs, &db->header_buf, base_path, 0);
    db_hdr = db->header_buf.data;
    if (db_hdr->table_offset != 0U) {
        u8 *hdr_bytes = db->header_buf.data;
        db_hdr->table_ptr = hdr_bytes + db_hdr->table_offset;
    }

    ini_parser.ini_vtable = kEnbIniParser_StreamVtable;
    {
        EnbTextStreamStorage *ts = ini_raw;
        EnbTextStreamStorage_Reset(ts);
    }
    ini_parser.ini_vtable = kEnbIniParser_Vtable;
    ini_parser.tail_buf.vtable = vt_reverb;
    ini_parser.tail_buf.data = NULL;
    ini_parser.tail_buf.size = 0;
    ini_parser.tail_buf.owned = 0U;
    EnbIniTextParser_ResetCursor(&ini_parser);

    key_buf.text[0] = '\0';
    file_name[0] = '\0';

    path_str = EnbPathStatic_Format(resolved_path, 4, kEnbStr_all_sound_txt);
    EnbIniParser_OpenFile(ini_raw, path_str, 1);
    EnbIniParser_SelectSection(ini_raw, kEnbStr_SOUNDLIST, 0);
    count = (s32)EnbIniParser_GetU8(ini_raw, NULL, kEnbStr_FileNum);

    EnbSoundParamArray_Alloc(&db->entries, count, kEnbStr_TMemory_d_10, count);
    entry_bufs = db->entries.data;

    for (i = 0; i < count; i++) {
        const char *entry_name;
        EnbSoundParamFileHeader *hdr;

        EnbName32_Format(&key_buf, kEnbStr_SoundListIndexFmt, i);
        entry_name = EnbIniParser_GetString(ini_raw, kEnbStr_SoundListEmptySec, key_buf.text);
        if (entry_name != NULL) {
            CRT__strncpy(file_name, entry_name, 127);
            file_name[127] = '\0';
        } else {
            file_name[0] = '\0';
        }

        path_str = EnbPathStatic_Format(resolved_path, 4, kEnbStr_new_param_s, file_name);
        if (fs_vt->load_file(fs, &entry_bufs[i], path_str, 1) == 0) {
            continue;
        }

        hdr = entry_bufs[i].data;
        if (hdr != NULL) {
            void *str_base = &hdr->entries[hdr->entry_count];
            const char *str_cursor;
            s32 j;

            hdr->string_table = str_base;
            str_cursor = hdr->string_table + strlen(hdr->string_table) + 1;
            for (j = 0; j < hdr->entry_count; j++) {
                hdr->entries[j].name = str_cursor;
                str_cursor += strlen(str_cursor) + 1;
            }
        }
    }

    ini_parser.ini_vtable = kEnbIniParser_Vtable;
    ini_parser.tail_buf.vtable = vt_reverb;
    EnbOwnedMemBuf_Clear(&ini_parser.tail_buf);
    ini_parser.tail_buf.vtable = vt_cur;
    EnbOwnedMemBuf_Clear(&ini_parser.tail_buf);
    ini_parser.ini_vtable = kEnbIniParser_StreamVtable;
    {
        EnbByteQueueStorage *bq = ini_raw;
        EnbByteQueueStorage_Reset(bq);
    }
}

/* 0x0015DAD0 */
s32 EnbSoundParamArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array(storage->data, EnbOwnedMemBuf_Destroy);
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
        storage->data = CRT____construct_new_array(
            EnbMemoryArena_OpNew((u32)(count * 0x10 + 0x10), tag_buf),
            EnbSceneLinkCursor_Init,
            EnbOwnedMemBuf_Destroy,
            0x10,
            count
        );
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);

    return (storage->data != NULL) ? 1 : 0;
}

/* 0x0015DC30 */
void *EnbSoundParamData_Construct(void *self_raw) {
    EnbSoundParamDbContainerView *self = self_raw;

    const void *vt_cur = kEnbSceneLinkCursor_Vtable;
    self->header_buf.vtable = vt_cur;
    self->header_buf.data = NULL;
    self->header_buf.size = 0;
    self->header_buf.owned = 0U;
    self->entries.data = NULL;
    self->entries.capacity = 0;
    self->entries.owned = 0U;

    return self;
}

/* 0x0015DC60 */
void *EnbEchoSoundSys_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *base = sub_raw;

    return EnbEchoSoundSys_Destroy(base - 0x10, delete_flag);
}
