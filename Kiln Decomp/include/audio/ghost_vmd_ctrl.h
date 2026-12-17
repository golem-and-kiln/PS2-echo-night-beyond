#ifndef AUDIO_GHOST_VMD_CTRL_H
#define AUDIO_GHOST_VMD_CTRL_H

/* Sound-backed ghost VMD controller slots, TypeId ref-counting, and reverb region polling. */

#include "common.h"
#include "types/all_types.h"

#define ENB_GHOST_VMD_CTRL_STRIDE 0x40

typedef struct EnbGhostVmdSlotView {
    const void *vtable;     /* +0x00 */
    s32 ref_count;          /* +0x04 */
    s32 sound_handle;       /* +0x08 */
    s32 sound_id;           /* +0x0C */
    u8 timeout_armed;       /* +0x10 */
    u8 keepalive_flag;      /* +0x11 */
    u8 reserved_12[0x1A];   /* +0x12 */
    f32 volume_scale;       /* +0x2C */
    void *owner_ptr;        /* +0x30 */
    u8 reserved_34[0x0C];   /* +0x34 */
} EnbGhostVmdSlotView;

typedef struct EnbReverbListenerView {
    EnbGhostSceneState *scene; /* +0x00 */
    u8 reserved_04[0x3C];      /* +0x04 */
    f32 pos_x;                 /* +0x40 */
    f32 pos_y;                 /* +0x44 */
    f32 pos_z;                 /* +0x48 */
} EnbReverbListenerView;

s32 EnbGhostVmdCtrlArray_Alloc(void *array_raw, s32 count, const char *fmt, ...);
void *EnbGhostVmdCtrl_InitSlot(void *ctrl_raw);
void EnbReverbListener_UpdateActiveRegion(void *listener_raw);
void EnbTypeId_ResetSlot(void *slot_raw);
void *EnbTypeId_GetDefault(void);
void *EnbTypeId_AcquirePtr(void *ref_holder);
void EnbTypeId_Release(void *type_desc);
void EnbGhostVmdCtrl_Cleanup(void *ctrl);
s32 EnbGhostVmdCtrl_Play2D(void *ctrl_raw, s32 sound_id, void *owner);
s32 EnbGhostVmdCtrl_PlayTracked(void *ctrl_raw, s32 sound_id, const EnbVec4f *pos, void *owner);
s32 EnbGhostVmdCtrl_PlaySpatial(void *ctrl_raw, s32 sound_id, const EnbVec4f *pos, void *owner);
s32 EnbGhostVmdCtrlAlt_NoopSlot03(void *ctrl_raw);
s32 EnbGhostVmdCtrlAlt_NoopSlot01(void *ctrl_raw);
void *EnbGhostVmdCtrlAlt_Destroy(void *self_raw, s16 delete_flag);

#endif /* AUDIO_GHOST_VMD_CTRL_H */
