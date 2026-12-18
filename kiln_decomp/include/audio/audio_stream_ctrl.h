#ifndef AUDIO_STREAM_CTRL_H
#define AUDIO_STREAM_CTRL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPlayerHudSlotVtable {
    u32 reserved_00[5];
    void (*on_slot_msg)(void *slot, u8 msg_tag, s32 param);
} EnbPlayerHudSlotVtable;

typedef struct EnbPlayerHudSlotObj {
    const EnbPlayerHudSlotVtable *vtable;
    u8 pad_04[0x10];
} EnbPlayerHudSlotObj;

typedef struct EnbPlayerHudCtrlView {
    EnbPlayerHudSlotObj *slots;
} EnbPlayerHudCtrlView;

typedef struct EnbGhostSoundArrayItemVtable {
    u32 reserved_00[3];
    void (*bind_cfg)(void *item, const void *cfg);
    void (*unbind)(void *item);
} EnbGhostSoundArrayItemVtable;

typedef struct EnbGhostSoundArrayItem {
    const EnbGhostSoundArrayItemVtable *vtable;
    u8 pad_04[0x10];
} EnbGhostSoundArrayItem;

typedef struct EnbAudioStreamSlotEntry {
    s32 iop_addr;
    u8 pad_04[0x20];
} EnbAudioStreamSlotEntry;

typedef struct EnbAudioStreamCtrlState {
    u32 header_00;
    s8 active_mode;
    s8 current_slot;
    s8 vol_dirty;
    u8 pad_07;
    s16 volume;
    u8 pad_0a[0x0A];
    EnbAudioStreamSlotEntry slots[32];
    f32 fade_elapsed;
    f32 fade_duration;
    u8 fade_stopped;
    u8 pad_49d[3];
    f32 bgm_scale;
    u8 flags;
    u8 pad_4a5[3];
} EnbAudioStreamCtrlState;

/* 0x002437C0 */
void EnbPlayerHud_DispatchSlotMsg(void *hud_raw, s32 slot_idx, u8 msg_tag, s32 param);
/* 0x002437F0 */
void EnbGhostSoundArray_BindFromConfig(void *sound_array, s32 count, const void *sound_cfg);
/* 0x00243910 */
s32 EnbGhostSoundRefArray_Alloc(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
/* 0x00243A80 */
void *EnbGhostSoundRef_Construct(void *ref_raw);
/* 0x00243AC0 */
void EnbAudioStreamCtrl_SetActiveFlag(void *ctrl, s32 active);
/* 0x00243AE0 */
void EnbAudioStreamCtrl_SetBgmScale(void *ctrl, f32 scale);
/* 0x00243B30 */
void EnbAudioStreamCtrl_SetFadeTarget(void *ctrl, f32 duration);
/* 0x00243C10 */
void EnbAudioStreamCtrl_Shutdown(void *ctrl);
/* 0x00243CC0 */
void EnbAudioStreamCtrl_Update(void *ctrl, f32 dt);
/* 0x00243EE0 */
void EnbAudioStreamCtrl_PlaySlot(void *ctrl, s32 slot_idx, u8 trigger_flag);

#endif /* AUDIO_STREAM_CTRL_H */
