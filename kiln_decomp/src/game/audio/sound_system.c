/* Echo Night - Beyond high-level sound controller and sound system lifecycle. */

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
#include "audio/sound_core.h"
#include "audio/sound_synth.h"
#include "audio/sound_stream.h"
#include "audio/sound_system.h"

s32 EnbSoundController_UpdateFrame(EnbSoundController *ctrl) {
    EnbAudio_PollIopStatus();
    EnbAudioEmitter_UpdateAll(ctrl);
    EnbAudio_FlushMidiQueue();
    return 0;
}

void EnbSoundController_EnableDriver(EnbSoundController *ctrl) {
    (void)ctrl;
    EnbAudio_EnableDriver();
}

s32 EnbSoundController_ShutdownDriver(EnbSoundController *ctrl) {
    (void)ctrl;
    EnbAudio_ShutdownDriver();
    return 0;
}

s32 EnbSoundController_Init(EnbSoundController *ctrl, void *listener_state) {
    s32 i;
    s32 slot;

    ctrl->listener_state = listener_state;
    EnbAudio_InitDriver();
    EnbAudio_SetVoicePitchOrGain(0x0A, 0x800);
    CRT__memset(ctrl->emitters, 0, sizeof(ctrl->emitters));
    CRT__memset(ctrl->bank_headers, 0, sizeof(ctrl->bank_headers));

    for (i = 0; i < 2; i++) {
        for (slot = 0; slot < 8; slot++) {
            ctrl->channel_slots[i][slot] = -1;
        }
    }

    EnbAudio_ResetAllBanksAndStreams();
    for (i = 0; i < ENB_AUDIO_BANK_MAX; i++) {
        EnbAudio_ConfigureBankSlot(i, 0);
    }
    return 0;
}

void *EnbSoundController_Destroy(void *self_raw, s16 delete_flag) {
    EnbSoundController *ctrl = self_raw;

    if (ctrl != NULL) {
        ctrl->vtable = &kEnbSoundController_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(ctrl);
        }
    }
    return ctrl;
}

EnbSoundController *EnbSoundController_Construct(EnbSoundController *ctrl) {
    ctrl->vtable = &kEnbSoundController_Vtable;
    sceVu0UnitMatrix(ctrl->work_matrix);
    ctrl->active_oneshot_count = 0;
    ctrl->next_instance_id = 0xFFF0U;
    return ctrl;
}

void EnbSoundController_SetReverbLevel(EnbSoundController *ctrl, s32 mode, s32 level) {
    s32 enabled = (mode != 0) ? 1 : 0;

    (void)ctrl;
    EnbAudio_SetEffectParam((enabled | 0xB80) & 0xFFFF, level & 0xFFFF);
    EnbAudio_SetEffectParam((enabled | 0xC80) & 0xFFFF, level & 0xFFFF);
}

void EnbSoundSystem_SelectBgmBank(EnbSoundSystem *sys, s32 bank_idx) {
    if (sys->active_bgm_bank != bank_idx) {
        EnbAudio_StartStreamSlot(sys->stream_pairs[bank_idx].left_slot);
        EnbAudio_StartStreamSlot(sys->stream_pairs[bank_idx].right_slot);
        sys->active_bgm_bank = bank_idx;
    }
}

s32 EnbSoundSystem_StepInactiveBgmBank(EnbSoundSystem *sys) {
    s32 alt_bank = 1 - sys->stream_pair_idx;

    if (EnbAudio_ClearStreamSlot(sys->stream_pairs[alt_bank].left_slot) != 0) {
        return -1;
    }
    sys->stream_pairs[alt_bank].left_slot = -1;

    if (EnbAudio_ClearStreamSlot(sys->stream_pairs[alt_bank].right_slot) != 0) {
        return -1;
    }
    sys->stream_pairs[alt_bank].right_slot = -1;

    if (sys->active_bgm_bank == alt_bank) {
        sys->active_bgm_bank = -1;
    }
    return alt_bank;
}

s32 EnbSoundSystem_StartStereoBgm(EnbSoundSystem *sys, const EnbAudioBgmStartDesc *desc) {
    s32 left_slot;
    s32 right_slot;
    s32 prev_idx;

    left_slot = EnbAudio_AllocStreamSlot(
        desc->mode,
        desc->left_vol,
        desc->right_vol,
        desc->spu_lo,
        desc->size_lo,
        desc->loop_start,
        desc->pitch,
        0);
    if (left_slot < 0) {
        return left_slot;
    }

    right_slot = EnbAudio_AllocStreamSlot(
        desc->mode,
        desc->left_vol,
        desc->right_vol,
        desc->spu_lo,
        desc->size_lo,
        desc->loop_start,
        desc->pitch,
        1);
    if (right_slot < 0) {
        return right_slot;
    }

    prev_idx = sys->stream_pair_idx;
    sys->stream_pair_idx = sys->stream_pair_alt_idx;
    sys->stream_pair_alt_idx = prev_idx;
    sys->stream_pairs[sys->stream_pair_idx].left_slot = left_slot;
    sys->stream_pairs[sys->stream_pair_idx].right_slot = right_slot;
    return sys->stream_pair_idx;
}

s32 EnbSoundSystem_Update(EnbSoundSystem *sys, f32 dt) {
    EnbSoundController_UpdateFrame(&sys->controller);
    EnbStreamAudioPlayer_Update(&sys->stream_player, dt);
    EnbAudioListener_Update(&sys->listener_state);
    return 0;
}

void EnbSoundSystem_Shutdown(EnbSoundSystem *sys) {
    EnbSoundController_ShutdownDriver(&sys->controller);
    EnbAudioListener_Shutdown(&sys->listener_state);
}

s32 EnbSoundSystem_Init(EnbSoundSystem *sys) {
    SCE__sceSdRemoteInit();
    EnbIopRpc_InitClient();
    EnbAudio_SetCoreMasterVolume(0, ENB_AUDIO_VOL_MAX, ENB_AUDIO_VOL_MAX);
    EnbAudio_SetCoreMasterVolume(1, ENB_AUDIO_VOL_MAX, ENB_AUDIO_VOL_MAX);
    EnbSoundController_Init(&sys->controller, &sys->listener_state);
    EnbStreamAudioPlayer_Configure(&sys->stream_player, &sys->listener_state);
    EnbAudio_SetSoundMasterVolume(ENB_AUDIO_VOL_MAX);
    EnbAudioListener_Init(&sys->listener_state);
    EnbSoundController_EnableDriver(&sys->controller);
    sys->active_bgm_bank = 0;
    sys->stream_pair_idx = 0;
    sys->stream_pair_alt_idx = 1;
    CRT__memset(sys->stream_pairs, 0, sizeof(sys->stream_pairs));
    return 0;
}

void *EnbSoundSystem_Destroy(void *self_raw, s16 delete_flag) {
    EnbSoundSystem *sys = self_raw;

    if (sys != NULL) {
        sys->vtable = &kEnbSoundSystem_Vtable;
        EnbStreamAudioPlayer_Destroy(&sys->stream_player, -1);
        EnbSoundController_Destroy(&sys->controller, -1);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(sys);
        }
    }
    return sys;
}

EnbSoundSystem *EnbSoundSystem_Construct(EnbSoundSystem *sys) {
    sys->vtable = &kEnbSoundSystem_Vtable;
    EnbSoundController_Construct(&sys->controller);
    EnbStreamAudioPlayer_Construct(&sys->stream_player);
    sys->initialized_flags = 0U;
    return sys;
}
