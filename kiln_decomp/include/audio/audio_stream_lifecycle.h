#ifndef AUDIO_STREAM_LIFECYCLE_H
#define AUDIO_STREAM_LIFECYCLE_H

#include "common.h"
#include "types/all_types.h"
#include "audio/audio_stream_ctrl.h"


typedef struct EnbAudioStreamCtrlObjView {
    const void *vtable;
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
} EnbAudioStreamCtrlObjView;

/* Audio stream controller lifecycle (init, construct, destroy) (0x00244090..0x00244340). */

/* 0x00244090 */
void EnbAudioStreamCtrl_Init(void *ctrl);
/* 0x002441E0 */
void *EnbAudioStreamCtrl_Destroy(void *ctrl, s16 delete_flag);
/* 0x00244340 */
void *EnbAudioStreamCtrl_Construct(void *ctrl);

#endif /* AUDIO_STREAM_LIFECYCLE_H */
