#ifndef MATH_DOC_STATE_H
#define MATH_DOC_STATE_H

#include "types/all_types.h"

void EnbDocument_ResetPlayCounters(EnbDocument *doc);
void EnbDocument_ResetState(EnbDocument *doc);
void EnbDocument_ApplySpawnState(EnbDocument *doc, const EnbDocSpawnState *spawn);
s32 EnbDocument_IsEndingConditionMet(EnbDocument *doc);
s32 EnbDocument_GetGlobalFlag99High(EnbDocument *doc);
void *EnbDocument_FormatCurrentMapTag(void *out_str, EnbDocument *doc);
s32 EnbDocument_SetCurrentMapTag(EnbDocument *doc, const char *tag_str, s32 value);
s32 EnbDocument_RemoveItemByte(EnbDocument *doc, const u8 *item_id_ptr);
s32 EnbDocument_AddItemByte(EnbDocument *doc, const u8 *item_id_ptr);
s32 EnbDocument_ExportSaveRecord(EnbDocument *doc, EnbDocSaveRecord *out_rec);
s32 EnbDocument_ImportSaveRecord(EnbDocument *doc, const EnbDocSaveRecord *rec);
s32 EnbDocument_RemoveItemId(EnbDocument *doc, u32 item_id);
s32 EnbDocument_AddItemId(EnbDocument *doc, u32 item_id);
const void *EnbDocument_GetTypeToken(void);

void EnbDocSaveSlotList_Reset(EnbDocSaveSlotList *list);
void EnbDocSaveSlotList_PopulateAll(EnbDocSaveSlotList *list, const EnbDocMcHeader *mc_hdr, const EnbDocMcDir *mc_dir);
void EnbDocSaveSlotEntry_Reset(EnbDocSaveSlotEntry *entry);
void EnbDocSaveSlotEntry_PopulateFromMemCard(
    EnbDocSaveSlotEntry *entry,
    s32 slot_idx,
    const EnbDocMcHeader *mc_hdr,
    const EnbDocMcDir *mc_dir);

void EnbDocItemBag_Clear(EnbDocItemBag *bag);
s32 EnbDocItemBag_Contains(const EnbDocItemBag *bag, const u8 *item_id_ptr);
void EnbDocItemBag_GetAt(u8 *out_item, const EnbDocItemBag *bag, u32 index);
s32 EnbDocItemBag_GetCount(const EnbDocItemBag *bag);
s32 EnbDocItemBag_RemoveItem(EnbDocItemBag *bag, const u8 *item_id_ptr);
s32 EnbDocItemBag_AddItem(EnbDocItemBag *bag, const u8 *item_id_ptr);
s32 EnbDocItemBag_LoadFromSave(EnbDocItemBag *bag, const EnbDocSaveRecord *save_rec);

void EnbDocCore_SetKeyValue(EnbDocCore *core, s32 key, s32 val);
EnbDocCore *EnbDocCore_Copy(EnbDocCore *dst, const EnbDocCore *src);
EnbDocPosePair *EnbDocPosePair_Init(EnbDocPosePair *pair, s32 *key_ptr, EnbDocPoseSample *sample);
EnbDocPoseSample *EnbDynArrayDocPose_GetData(EnbDynArrayDocPose *arr);
void EnbDynArrayDocPose_InsertAt(EnbDynArrayDocPose *arr, s32 index, const EnbDocPoseSample *sample);
EnbDocPoseSample *EnbDocPoseSample_Copy(EnbDocPoseSample *dst, const EnbDocPoseSample *src);
EnbDocPoseSample *EnbDynArrayDocPose_At(EnbDynArrayDocPose *arr, s32 index);
void EnbDynArrayDocPose_InitWithCapacity(EnbDynArrayDocPose *arr, s32 capacity);
s32 EnbDynArrayDocPose_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
EnbDocPoseSample *EnbDocPoseSample_Reset(EnbDocPoseSample *sample);
void EnbDynArrayS32_ReinitWithCapacity(EnbDynArrayS32 *arr, s32 capacity);
s32 EnbDynArrayS32_ReallocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...);

s32 EnbDocCore_CheckAllKeyItemsFlag20(EnbDocCore *core);
s32 EnbDocCore_CheckAllMemosRead(EnbDocCore *core);
u32 EnbDoc_PackMemoKey(u32 memo_id);
s32 EnbDoc_ParseMapTag(const char *tag_str);
void EnbDocCore_GetPoseSample(EnbDocPoseSample *out_sample, EnbDocCore *core, s32 map_id, s32 sub_id);
void EnbDocCore_GetFlagPair(s32 *out_pair, EnbDocCore *core, u32 id);
void EnbDocCore_GetGlobalPair99(s32 *out_pair, EnbDocCore *core);
s32 EnbDocCore_GetAreaState(EnbDocCore *core);
s32 EnbDocCore_SetAreaState(EnbDocCore *core, s32 state);
s32 EnbDocCore_LogPoseSample(EnbDocCore *core, s32 map_id, s32 sub_id, const EnbVec3f *rot_rad, f32 heading_rad);
s32 EnbDocCore_CheckProgressThreshold(EnbDocCore *core, s32 val_a, s32 val_b, u8 check_flag);

#endif /* MATH_DOC_STATE_H */
