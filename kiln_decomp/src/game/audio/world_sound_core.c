/* World positional/ambient voice core management and voice memory array allocator. */

#include <stdarg.h>
#include <string.h>

#include "audio/world_sound_core.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_world_sound_format_tag(char *tag_buf, const char *fmt, va_list args) {
    char *nul_slot;

    CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
    nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
    *nul_slot = '\0';

    if (fmt != NULL) {
        SCE__vsnprintf(tag_buf, 0x20, fmt, args);
        nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(tag_buf, 0);
        *nul_slot = '\0';
    }
}

/* 0x00241C70 */
void EnbWorldSoundCore_ConstructTail(void *sound_core) {
    EnbWorldSoundCoreView *core = sound_core;

    core->state = 0;
    core->observers.count = 0;
}

/* 0x00241C80 */
s32 EnbWorldSoundCore_ReleaseVoiceByName(void *core_raw, const char *voice_name) {
    EnbWorldSoundCoreView *core = core_raw;
    return EnbVoiceBankCtrl_ReleaseByName(&core->bank_slot, voice_name);
}

/* 0x00241C90 */
void EnbWorldSoundCore_StopAll(void *sound_core, f32 fade_sec) {
    EnbWorldSoundCoreView *core = sound_core;
    EnbSoundCoreAppRoot *app = gEnbEcho3_AppInstancePtr;
    EnbStreamAudioPlayer *player = &app->sound_sys.stream_player;

    if (player != NULL) {
        EnbStreamAudioPlayer_BeginFadeOut(player, fade_sec);
    }
    core->state = 0;
}

/* 0x00241CE0 */
void EnbWorldSoundCore_Update(void *sound_core, f32 dt) {
    EnbWorldSoundCoreView *core = sound_core;
    EnbSoundCoreAppRoot *app;
    EnbStreamAudioPlayer *player;

    (void)dt;
    if (core->state == 0) {
        return;
    }

    app = gEnbEcho3_AppInstancePtr;
    player = &app->sound_sys.stream_player;
    if (player == NULL) {
        return;
    }

    if (player->is_playing != 0U) {
        EnbVec4f listener_pos;
        EnbVec4f target_pos;
        f32 dist_range[2];
        f32 yaw;

        listener_pos.w = 1.0f;
        yaw = EnbAudioListener_ComputeWorldPose(&app->sound_sys.controller, &listener_pos);
        dist_range[0] = kEnbRoData_Table_1120;
        dist_range[1] = kEnbRoData_Table_1121;
        target_pos.x = listener_pos.x;
        target_pos.y = listener_pos.y;
        target_pos.z = listener_pos.z;
        target_pos.w = 1.0f;
        EnbStreamAudioPlayer_UpdateSpatialFromVec(player, &target_pos.x, dist_range, yaw);
        return;
    }

    if (core->state == 2) {
        if (EnbStreamAudioPlayer_PlayTrack(player, 0) != 0) {
            core->state = 3;
            EnbVoiceObserverList_Broadcast(&core->observers, 4, 1U, 0);
        }
        return;
    }

    if (core->state != 1) {
        core->state = 0;
        EnbVoiceObserverList_Broadcast(&core->observers, 4, 0U, 0);
    }
}

/* 0x00241E30 */
void EnbWorldSoundCore_PlayPositional(void *sound_core, const char *bank_name, const EnbVec3f *pos, s32 flag_a, s32 flag_b) {
    EnbWorldSoundCoreView *core = sound_core;
    EnbSoundCoreAppRoot *app = gEnbEcho3_AppInstancePtr;
    EnbStreamAudioPlayer *player = &app->sound_sys.stream_player;
    EnbVoiceMemory *mem;

    if (player == NULL) {
        return;
    }
    if (flag_b == 0 && player->is_playing != 0U) {
        return;
    }

    mem = EnbVoiceBankCtrl_AcquireVoice(&core->bank_slot, bank_name);
    if (mem == NULL) {
        return;
    }

    app = gEnbEcho3_AppInstancePtr;
    player = &app->sound_sys.stream_player;
    if (player == NULL) {
        return;
    }

    if (EnbStreamAudioPlayer_BindAssetBundle(player, mem->base_buf.data) != 0) {
        const void *src_pos = pos;
        player->source_pos = (void *)src_pos;
        if (pos != NULL) {
            memcpy(player->default_pos, pos, sizeof(player->default_pos));
        }
        core->state = (flag_a != 0) ? 2 : 1;
    }
}

/* 0x00241F30 */
void EnbWorldSoundCore_ReleaseGhostAll(void *core_raw, s32 ghost_id) {
    EnbWorldSoundCoreView *core = core_raw;
    char bank_name[16];
    s32 idx;

    for (idx = 0; idx < 0x63; idx++) {
        EnbWorld_FormatSoundBankName(bank_name, kEnbStr_PG_02d_03d_vpk, ghost_id, idx);
        if (EnbWorldSoundCore_ReleaseVoiceByName(core, bank_name) == 0) {
            break;
        }
    }
}

/* 0x00241FB0 */
void EnbWorldSoundCore_UnbindBankId(void *sound_core, s32 ctrl_id) {
    EnbWorldSoundCoreView *core = sound_core;
    char bank_name[16];
    s32 idx;

    for (idx = 0; idx < 5; idx++) {
        EnbWorld_FormatSoundBankName(bank_name, kEnbStr_rm_05d_d_vpk, ctrl_id, idx);
        EnbWorldSoundCore_ReleaseVoiceByName(core, bank_name);
    }
}

/* 0x00242020 */
void EnbWorldSoundChannel_ReleaseGhost(void *sound_chan, s32 ghost_id) {
    EnbWorldSoundCoreView *core = sound_chan;
    char bank_name[16];
    s32 idx;

    for (idx = 0; idx < 8; idx++) {
        EnbWorld_FormatSoundBankName(bank_name, kEnbStr_c_02d_20_d0_vpk, ghost_id, idx);
        EnbWorldSoundCore_ReleaseVoiceByName(core, bank_name);
    }
}

/* 0x00242090 */
s32 EnbWorldSoundCore_LoadGhostVoices(void *core_raw, s32 ghost_id) {
    EnbWorldSoundCoreView *core = core_raw;
    char bank_name[16];
    s32 loaded = 0;
    s32 idx;

    for (idx = 0; idx < 0x3E7; idx++) {
        EnbWorld_FormatSoundBankName(bank_name, kEnbStr_PG_02d_03d_vpk, ghost_id, idx);
        if (EnbVoiceBankCtrl_LoadVoice(&core->bank_slot, bank_name) == 0) {
            break;
        }
        loaded++;
    }
    return loaded;
}

/* 0x00242120 */
void EnbWorldSoundCore_BindBankId(void *sound_core, s32 ctrl_id) {
    EnbWorldSoundCoreView *core = sound_core;
    char bank_name[16];
    s32 idx;

    for (idx = 0; idx < 5; idx++) {
        EnbWorld_FormatSoundBankName(bank_name, kEnbStr_rm_05d_d_vpk, ctrl_id, idx);
        if (EnbVoiceBankCtrl_LoadVoice(&core->bank_slot, bank_name) == 0) {
            break;
        }
    }
}

/* 0x002421B0 */
void EnbWorldSoundChannel_RegisterGhost(void *sound_chan, s32 ghost_id) {
    EnbWorldSoundCoreView *core = sound_chan;
    char bank_name[16];
    s32 idx;

    for (idx = 0; idx < 8; idx++) {
        EnbWorld_FormatSoundBankName(bank_name, kEnbStr_c_02d_20_d0_vpk, ghost_id, idx);
        EnbVoiceBankCtrl_LoadVoice(&core->bank_slot, bank_name);
    }
}

/* 0x00242240 */
void EnbWorldSoundChannel_Cleanup(void *chan) {
    EnbWorldSoundCoreView *core = chan;

    if (core->voice_array.owned != 0U) {
        CRT____destroy_new_array(core->voice_array.data, EnbVoiceMemory_Destroy);
        core->voice_array.owned = 0U;
    }
    core->voice_array.data = NULL;
    core->voice_array.capacity = 0;
    EnbVoiceBankSlot_Cleanup(&core->bank_slot);
}

/* 0x00242290 */
void EnbWorldSoundCore_Init(void *sound_core, s32 capacity) {
    EnbWorldSoundCoreView *core = sound_core;

    EnbVoiceMemoryArray_Alloc(&core->voice_array, capacity, kEnbStr_TMemory_d_30, capacity);
    EnbVoiceBankCtrl_InitSlots(&core->bank_slot, capacity);
}

/* 0x002422E0 */
s32 EnbVoiceMemoryArray_Alloc(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    if (arr->owned != 0U) {
        CRT____destroy_new_array(arr->data, EnbVoiceMemory_Destroy);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *raw_mem;

        va_start(args, fmt);
        enb_world_sound_format_tag(tag_buf, fmt, args);
        va_end(args);

        raw_mem = EnbMemoryArena_OpNew((u32)(count * 0x14 + 0x10), tag_buf);
        arr->data = CRT____construct_new_array(
            raw_mem,
            EnbVoiceMemoryItem_Construct,
            EnbVoiceMemory_Destroy,
            0x14,
            count);
        arr->capacity = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

/* 0x00242450 */
void EnbVoiceMemoryPair_ResetTail(void *pair_raw) {
    EnbVoiceMemoryPairTail *pair = pair_raw;

    pair->data_ptr = NULL;
    pair->count_04 = 0;
    pair->tail_3c = 0;
}
