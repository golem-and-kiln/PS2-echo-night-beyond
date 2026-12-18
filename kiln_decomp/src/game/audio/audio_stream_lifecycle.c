/* Audio stream controller lifecycle (init, construct, destroy). */

#include "audio/audio_stream_lifecycle.h"
#include "audio/audio_stream_ctrl.h"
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

#if defined(__mips__)
STATIC_ASSERT(offsetof(EnbAudioStreamCtrlObjView, slots) == 0x14, "slots offset");
STATIC_ASSERT(offsetof(EnbAudioStreamCtrlObjView, fade_elapsed) == 0x494, "fade_elapsed offset");
STATIC_ASSERT(offsetof(EnbAudioStreamCtrlObjView, bgm_scale) == 0x4A0, "bgm_scale offset");
STATIC_ASSERT(offsetof(EnbAudioStreamCtrlObjView, flags) == 0x4A4, "flags offset");
#endif

static void enb_stream_ctrl_reset_fields(EnbAudioStreamCtrlObjView *state) {
    state->active_mode = 0;
    state->current_slot = -1;
    state->volume = 0x7D0;
    state->vol_dirty = 1;
    state->fade_duration = 0.0f;
    state->fade_elapsed = 0.0f;
    state->fade_stopped = 1U;
}

/* 0x00244090 */
void EnbAudioStreamCtrl_Init(void *ctrl) {
    EnbAudioStreamCtrlObjView *state = ctrl;
    s32 i;

    if ((state->flags & 1U) != 0U) {
        return;
    }

    state->flags = (u8)((state->flags & (u8)(~1U)) | 1U);
    state->flags = (u8)(state->flags & (u8)(~2U));
    state->flags = (u8)((state->flags & (u8)(~4U)) | 4U);
    CRT__memset(state->slots, 0, sizeof(state->slots));

    for (i = 0; i < 32; i++) {
        char path_buf[256];

        Sce_InternalHelper_960(path_buf, kEnbStr_ADX_BGM_02d_ADX_1, i);
        while (Sce_InternalHelper_806(&state->slots[i], path_buf) == 0) {
            if (sceCdGetError() == 0) {
                CRT__memset(&state->slots[i], 0, sizeof(state->slots[i]));
                break;
            }
        }
        FlushCache(0);
    }

    enb_stream_ctrl_reset_fields(state);
}

/* 0x002441E0 */
void *EnbAudioStreamCtrl_Destroy(void *ctrl, s16 delete_flag) {
    EnbAudioStreamCtrlObjView *state = ctrl;

    if (state == NULL) {
        return NULL;
    }

    state->vtable = gEnbData_Table_535;
    state->active_mode = 0;
    EnbAudio_StopStream(1);
    EnbAudio_SetStreamControl(1);
    enb_stream_ctrl_reset_fields(state);
    state->flags = (u8)(state->flags & (u8)(~2U));
    state->flags = (u8)(state->flags & (u8)(~1U));

    if (gEnbBss_Buffer_705 != NULL) {
        EnbFileSystemObj *fs_obj = gEnbBss_Buffer_705;
        fs_obj->vtable->destroy(fs_obj, 1);
    }
    gEnbBss_Buffer_705 = NULL;
    state->vtable = &kEnbMiBase_Vtable;

    if ((s32)delete_flag > 0) {
        if (gEnbMemoryArena_Initialized == 0) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_706);
            gEnbMemoryArena_Initialized = 1;
        }
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, state);
    }

    return state;
}

/* 0x00244340 */
void *EnbAudioStreamCtrl_Construct(void *ctrl) {
    EnbAudioStreamCtrlObjView *state = ctrl;

    state->vtable = &kEnbMiBase_Vtable;
    state->vtable = gEnbData_Table_535;
    state->flags = (u8)((state->flags & (u8)(~1U)) | 1U);
    state->flags = (u8)(state->flags & (u8)(~2U));
    state->bgm_scale = 1.0f;
    enb_stream_ctrl_reset_fields(state);
    return state;
}
