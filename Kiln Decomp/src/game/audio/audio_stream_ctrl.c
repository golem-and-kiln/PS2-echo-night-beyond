/* Audio stream controller playback/fade state machine and ghost sound array setup. */

#include <stdarg.h>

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

static void enb_stream_ctrl_format_tag(char *tag_buf, const char *fmt, va_list args) {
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

static s32 enb_stream_ctrl_calc_pan_vol(const EnbAudioStreamCtrlState *state) {
    s32 pan_vol = (s32)((state->bgm_scale * (16383.0f * (f32)state->volume)) / 2000.0f);

    if (pan_vol < 0) {
        pan_vol = 0;
    }
    if (pan_vol >= 0x4000) {
        pan_vol = 0x3FFF;
    }
    return pan_vol;
}

static void enb_stream_ctrl_stop_and_reset(EnbAudioStreamCtrlState *state) {
    state->active_mode = 0;
    EnbAudio_StopStream(1);
    EnbAudio_SetStreamControl(1);
    state->active_mode = 0;
    state->current_slot = -1;
    state->volume = 0x7D0;
    state->vol_dirty = 1;
    state->fade_duration = 0.0f;
    state->fade_elapsed = 0.0f;
    state->fade_stopped = 1U;
    state->flags &= (u8)(~2U);
}

/* 0x002437C0 */
void EnbPlayerHud_DispatchSlotMsg(void *hud_raw, s32 slot_idx, u8 msg_tag, s32 param) {
    EnbPlayerHudCtrlView *hud = hud_raw;
    EnbPlayerHudSlotObj *slot = &hud->slots[slot_idx];

    slot->vtable->on_slot_msg(slot, msg_tag, param);
}

/* 0x002437F0 */
void EnbGhostSoundArray_BindFromConfig(void *sound_array, s32 count, const void *sound_cfg) {
    EnbArrayStorage *arr = sound_array;
    EnbGhostSoundArrayItem *items;
    s32 i;

    for (i = 0; i < arr->capacity; i++) {
        items = arr->data;
        items[i].vtable->unbind(&items[i]);
    }

    if (arr->owned != 0U) {
        CRT____destroy_new_array(arr->data, EnbGhostSoundRef_Destroy);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    EnbGhostSoundRefArray_Alloc(arr, count, kEnbStr_CapCtrl_x_d, count);

    for (i = 0; i < arr->capacity; i++) {
        items = arr->data;
        items[i].vtable->bind_cfg(&items[i], sound_cfg);
    }
}

/* 0x00243910 */
s32 EnbGhostSoundRefArray_Alloc(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    if (arr->owned != 0U) {
        CRT____destroy_new_array(arr->data, EnbGhostSoundRef_Destroy);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *raw_mem;

        va_start(args, fmt);
        enb_stream_ctrl_format_tag(tag_buf, fmt, args);
        va_end(args);

        raw_mem = EnbMemoryArena_OpNew((u32)(count * 0x14 + 0x10), tag_buf);
        arr->data = CRT____construct_new_array(
            raw_mem,
            EnbGhostSoundRef_Construct,
            EnbGhostSoundRef_Destroy,
            0x14,
            count);
        arr->capacity = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

/* 0x00243A80 */
void *EnbGhostSoundRef_Construct(void *ref_raw) {
    EnbGhostSoundArrayItem *item = ref_raw;
    const void *vt = kEnbGhostSoundRef_Vtable;

    item->vtable = vt;
    item->vtable->unbind(item);
    return item;
}

/* 0x00243AC0 */
void EnbAudioStreamCtrl_SetActiveFlag(void *ctrl, s32 active) {
    EnbAudioStreamCtrlState *state = ctrl;

    state->flags = (u8)((state->flags & (u8)(~4U)) | (u8)(((u32)active & 1U) << 2));
}

/* 0x00243AE0 */
void EnbAudioStreamCtrl_SetBgmScale(void *ctrl, f32 scale) {
    EnbAudioStreamCtrlState *state = ctrl;
    f32 scale_val = scale;
    const void *min_ptr = kEnbRoData_Table_1122;
    const void *max_ptr = kEnbRoData_Table_1123;

    state->bgm_scale = *EnbMath_ClampF32Ptr(min_ptr, &scale_val, max_ptr);
    state->vol_dirty = 1;
}

/* 0x00243B30 */
void EnbAudioStreamCtrl_SetFadeTarget(void *ctrl, f32 duration) {
    EnbAudioStreamCtrlState *state = ctrl;

    if (state->fade_stopped == 0U && duration != 0.0f) {
        f32 ratio = (state->fade_duration > 0.0f) ? (state->fade_elapsed / state->fade_duration) : 0.0f;

        state->fade_elapsed = duration * ratio;
        state->fade_duration = duration;
        state->flags &= (u8)(~2U);
        return;
    }

    enb_stream_ctrl_stop_and_reset(state);
}

/* 0x00243C10 */
void EnbAudioStreamCtrl_Shutdown(void *ctrl) {
    EnbAudioStreamCtrlState *state = ctrl;

    enb_stream_ctrl_stop_and_reset(state);
    EnbAudio_FlushAndResetDriver();

    if (gEnbBss_Buffer_705 != NULL) {
        EnbFileSystemObj *obj = gEnbBss_Buffer_705;
        obj->vtable->destroy(obj, 1);
    }
    gEnbBss_Buffer_705 = NULL;
}

/* 0x00243CC0 */
void EnbAudioStreamCtrl_Update(void *ctrl, f32 dt) {
    EnbAudioStreamCtrlState *state = ctrl;

    if (EnbAudio_ResetSoundDriver() == 0) {
        return;
    }

    if (state->active_mode == 2) {
        EnbAudio_QueryStreamPosition(1, 1);
        state->active_mode = 0;
        state->vol_dirty = 1;
    } else if (state->active_mode == 1) {
        EnbAudio_QueryStreamPosition(1, 0);
        state->active_mode = 0;
        state->vol_dirty = 1;
    }

    if (state->vol_dirty != 0) {
        s32 pan_vol = enb_stream_ctrl_calc_pan_vol(state);
        EnbAudio_SetStreamPanVolume(1, (u16)pan_vol, (u16)pan_vol);
        state->vol_dirty = 0;
    }

    if (state->fade_duration != 0.0f) {
        if (state->fade_elapsed == state->fade_duration) {
            enb_stream_ctrl_stop_and_reset(state);
        } else {
            f32 factor;
            s32 vol_s16;

            state->fade_elapsed += dt;
            if (state->fade_elapsed > state->fade_duration) {
                state->fade_elapsed = state->fade_duration;
            }
            factor = 2.0f - (2.0f * state->fade_elapsed) / state->fade_duration;
            vol_s16 = (s16)(s32)(1000.0f * factor);
            if (vol_s16 < 0) {
                vol_s16 = 0;
            }
            if (vol_s16 > 2000) {
                vol_s16 = 2000;
            }
            state->volume = (s16)vol_s16;
            state->vol_dirty = 1;
        }
    }
}

/* 0x00243EE0 */
void EnbAudioStreamCtrl_PlaySlot(void *ctrl, s32 slot_idx, u8 trigger_flag) {
    EnbAudioStreamCtrlState *state = ctrl;
    s32 pan_vol;
    s32 iop_addr;

    if (((state->flags >> 2) & 1U) == 0U) {
        return;
    }

    if (state->fade_stopped == 0U) {
        if ((s32)state->current_slot == slot_idx) {
            return;
        }
        enb_stream_ctrl_stop_and_reset(state);
    }

    state->fade_stopped = 0U;
    pan_vol = enb_stream_ctrl_calc_pan_vol(state);
    iop_addr = state->slots[slot_idx].iop_addr;
    if (iop_addr == 0) {
        return;
    }

    EnbAudio_SetStreamPanVolume(1, (u16)pan_vol, (u16)pan_vol);
    EnbAudio_StartStream(1, iop_addr, 0x00010000);
    if (state->active_mode == 0) {
        state->current_slot = (s8)slot_idx;
        state->active_mode = (s8)(trigger_flag + 1U);
    }
}
