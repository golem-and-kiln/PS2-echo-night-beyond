#ifndef AUDIO_SFX_MANAGER_H
#define AUDIO_SFX_MANAGER_H

#include "types/all_types.h"
#include "audio/sfx_bank_loader.h"
#include "game_protos.h"
#include "globals.h"

#ifndef ENB_SWG_C3_AUDIO_MGR_TYPES_DEFINED
#define ENB_SWG_C3_AUDIO_MGR_TYPES_DEFINED

/* Top-level SFX manager runtime state (emitter pool + resource bank + BND handle). */
typedef struct EnbSfxManagerState {
    const void *vtable;               /* +0x00 */
    u32 reserved_04;                  /* +0x04 */
    EnbArrayStorage emitter_storage;  /* +0x08..+0x13 */
    EnbSfxDataBank bank_14;           /* +0x14..+0x3B */
    EnbOwnedMemBuf bnd_buf_3c;        /* +0x3C..+0x4B */
} EnbSfxManagerState;

/* Lightweight wrapper holding scene/z-order target at +0x04 for SFX draw tags. */
typedef struct EnbSfxTagWrapper {
    const void *vtable;
    void *target_04;
} EnbSfxTagWrapper;

#endif /* ENB_SWG_C3_AUDIO_MGR_TYPES_DEFINED */

/* Cross-cluster external callees in Super-Wave G C4 / H C1. */
void EnbSfxEmitter_StopRecursive(void *emitter_raw, s32 recursive);
void EnbSfxEmitter_ResetFields(void *emitter_raw);
void *EnbSfxBank_SpawnEmitter(const void *sfx_bank, s32 sfx_id, const void *pos_vec, const void *rot_vec, void *owner_raw);

void EnbSfxManager_InitHook(void *sfx_mgr);
void EnbSfxManager_StepHook(void *sfx_mgr, f32 width, f32 height);
void EnbGhostActiveMgr_Cleanup(void *mgr);
void EnbSfxManager_LoadBank(void *sfx_mgr);
s32 EnbSfxManager_AllocEmitterPool(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
void *EnbSfxEmitter_Construct(void *emitter_raw);
void EnbSfxActiveSlot_InitHook(void *slot_obj);
void *EnbSfxHandle_AcquireDir(void *out_handle, const void *sfx_bank, s32 sfx_id, void *emitter, const void *pos_vec, const void *rot_vec);
void EnbSfxHandle_Clear(void *handle_raw);
void EnbSfxHandle_Acquire(void *out_handle, const void *sfx_bank, s32 mode, void *sfx_emitter);
void EnbSfxHandle_PlayAt(void *out_handle, void *emitter, s32 mode, const void *pos_vec, f32 delay);
void EnbRefCountedHandle_Release(void *handle_slot);
void EnbSfxEmitter_AttachHandle(void *emitter_slot, void *handle);
void EnbSfxEmitter_DetachAndRelease(void *handle_slot);
void *EnbRefCountedTarget_Init(void *target_handle);
void EnbSfxTag_EnqueueProjected(void *tag_raw, s32 unused_slot, void *payload, const EnbVec4f *pos);
void EnbSfxTag_EnqueueDirect(void *tag_raw, s32 unused_slot, void *payload);
void EnbSfxAudioTag_EnqueueProjected(void *tag_raw, s32 slot_id, void *payload, const EnbVec4f *pos);
void EnbSfxAudioTag_EnqueueDirect(void *tag_raw, s32 slot_id, void *payload);

#endif /* AUDIO_SFX_MANAGER_H */
