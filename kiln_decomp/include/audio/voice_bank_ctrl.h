#ifndef AUDIO_VOICE_BANK_CTRL_H
#define AUDIO_VOICE_BANK_CTRL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbVoiceNameEntry {
    char text[9];
} EnbVoiceNameEntry;

typedef struct EnbVoiceNameVecView {
    const void *vtable;
    EnbVoiceNameEntry *items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbVoiceNameVecView;

typedef struct EnbVoicePtrVecView {
    const void *vtable;
    EnbVoiceMemory **items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbVoicePtrVecView;

typedef struct EnbVoiceBankSlotView {
    EnbArrayStorage voice_array;
    EnbVoiceNameVecView name_vec;
    EnbVoicePtrVecView ptr_vec;
} EnbVoiceBankSlotView;

typedef struct EnbVoiceObserverVtable {
    u32 reserved_00[4];
    void (*on_notify)(void *self, s32 event_id, u32 msg_code, s32 param, s32 extra);
} EnbVoiceObserverVtable;

typedef struct EnbVoiceObserverObj {
    const EnbVoiceObserverVtable *vtable;
} EnbVoiceObserverObj;

typedef struct EnbVoiceObserverList {
    const void *vtable;
    void *owner;
    EnbVoiceObserverObj **items;
    s32 count;
} EnbVoiceObserverList;

typedef struct EnbVoicePairBufSlot {
    EnbOwnedMemBuf buf;
    u32 reserved_10;
} EnbVoicePairBufSlot;

typedef struct EnbVoiceMemoryPairView {
    s32 state;
    s32 active_slot;
    EnbVoicePairBufSlot entries[2];
    EnbVoiceObserverList observers;
} EnbVoiceMemoryPairView;

typedef struct EnbVoiceNameSlotIter {
    void *name_ptr;
    void *mem_ptr_slot;
} EnbVoiceNameSlotIter;

typedef struct EnbVoiceLoaderGpVtable {
    u32 reserved_00[4];
    s32 (*load_voice_pair)(void *gp_state, EnbOwnedMemBuf *dst_buf, const char *path, s32 aux_flag);
} EnbVoiceLoaderGpVtable;

typedef struct EnbVoiceLoaderGpObj {
    const EnbVoiceLoaderGpVtable *vtable;
} EnbVoiceLoaderGpObj;

typedef struct EnbSoundCoreAppRoot {
    const void *vtable;
    u8 pad_04[0x0C];
    EnbSoundSystem sound_sys;
} EnbSoundCoreAppRoot;

/* 0x00242460 */
void EnbVoiceMemoryPair_Stop(void *pair);
/* 0x002424E0 */
void EnbVoiceMemoryPair_Update(void *pair, f32 dt);
/* 0x00242630 */
s32 EnbVoiceMemoryPair_Play(void *pair, const char *path, const void *pos_raw, s32 aux_flag);
/* 0x002427E0 */
s32 EnbVoiceMemoryPair_AllocBuffers(void *pair, s32 buf_size);
/* 0x00242840 */
EnbVoiceMemory *EnbVoiceBankCtrl_AcquireVoice(void *slot, const char *name);
/* 0x00242950 */
s32 EnbVoiceBankCtrl_ReleaseByName(void *slot, const char *name);
/* 0x00242B70 */
s32 EnbVoiceBankCtrl_LoadVoice(void *slot, const char *name);
/* 0x00242ED0 */
void *EnbVoiceNameSlotIter_Init(void *iter, void *name_ptr, void *mem_ptr_slot);
/* 0x00242EE0 */
EnbVoiceMemory **EnbVoicePtrVec_Data(void *vec);
/* 0x00242EF0 */
void EnbVoicePtrVec_InsertAt(void *vec, s32 idx, EnbVoiceMemory *const *val_ptr);
/* 0x00242F50 */
void EnbVoiceNameVec_InsertAt(void *vec, s32 idx, const char *name);
/* 0x00243000 */
EnbVoiceMemory **EnbVoicePtrVec_At(void *vec, s32 idx);
/* 0x00243010 */
s32 EnbVoiceName_Equals(const char *lhs, const char *rhs);
/* 0x00243040 */
void *EnbVoiceNameVec_End(void *vec);
/* 0x00243060 */
void *EnbVoiceNameVec_Begin(void *vec);
/* 0x00243070 */
void EnbVoiceBankSlot_Cleanup(void *slot);
/* 0x002430D0 */
void EnbVoicePtrVec_Init(void *vec, s32 capacity);
/* 0x00243130 */
s32 EnbVoicePtrVec_AllocStorage(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
/* 0x00243270 */
void EnbVoiceNameVec_Init(void *vec, s32 capacity);
/* 0x002432D0 */
s32 EnbVoiceNameVec_AllocStorage(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
/* 0x00243440 */
void *EnbVoiceNameEntry_Construct(void *entry);
/* 0x002434A0 */
void EnbVoiceBankCtrl_InitSlots(void *slot, s32 capacity);
/* 0x002434F0 */
EnbVoiceMemory **EnbVoicePtrVec_EraseAt(void *vec, s32 idx);
/* 0x00243570 */
void *EnbVoiceNameVec_EraseAt(void *vec, s32 idx);
/* 0x00243630 */
void *EnbVoiceName_LowerBound(void *begin, void *end, const char *key);
/* 0x00243700 */
void EnbVoiceObserverList_Broadcast(void *list, s32 event_id, u16 tag_lo, s32 param);
/* 0x002437B0 */
void *EnbVoiceBankCtrl_IdentityPtr(void *self_raw);

#endif /* AUDIO_VOICE_BANK_CTRL_H */
