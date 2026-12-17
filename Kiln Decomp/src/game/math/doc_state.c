/* Echo Night - Beyond document progress state, inventory bag, save slot summaries, and pose logs. */

#include <stdarg.h>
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
#include "boot/memory_containers.h"
#include "math/doc_state.h"

#define ENB_DOC_ITEM_HEAL_DOSE      0x4EU
#define ENB_DOC_ITEM_HEAL_BOX_EMPTY 0x4FU
#define ENB_DOC_ITEM_HEAL_BOX_MAX   0x52U
#define ENB_DOC_ITEM_IGNORED_TAG    0x54U
#define ENB_DOC_ITEM_MAX_ID         0x64U
#define ENB_DOC_MEMO_KEY_HIGH       0x7530U
#define ENB_DOC_RAD_TO_CENTIDEG_MUL 100.0f

static u32 enb_doc_pack_u16_key(s32 hi, s32 lo) {
    return (((u32)hi & 0xFFFFU) << 16) | ((u32)lo & 0xFFFFU);
}

static s32 enb_doc_bag_find_heal_box_index(const EnbDocItemBag *bag) {
    s32 i;

    for (i = 0; i < bag->count; i++) {
        u8 val = bag->items[i];

        if (val >= ENB_DOC_ITEM_HEAL_BOX_EMPTY && val <= ENB_DOC_ITEM_HEAL_BOX_MAX) {
            return i;
        }
    }
    return -1;
}

static s32 enb_doc_bag_find_item_index(const EnbDocItemBag *bag, u8 item_id) {
    s32 i;

    for (i = 0; i < bag->count; i++) {
        if (bag->items[i] == item_id) {
            return i;
        }
    }
    return -1;
}

static void enb_doc_format_alloc_tag(EnbName32 *tag_buf, const char *fmt, va_list args) {
    char *tail;

    if (fmt != NULL) {
        CRT__strncpy(tag_buf->text, fmt, 31);
        tail = Crt_InternalHelper_091(tag_buf->text, 31);
        *tail = '\0';
        SCE__vsnprintf(tag_buf->text, 32, fmt, args);
        tail = Crt_InternalHelper_091(tag_buf->text, 31);
        *tail = '\0';
    } else {
        tail = Crt_InternalHelper_091(tag_buf->text, 0);
        *tail = '\0';
    }
}

void EnbDocument_ResetPlayCounters(EnbDocument *doc) {
    doc->step_count = 0;
    doc->play_time = 0.0f;
}

void EnbDocument_ResetState(EnbDocument *doc) {
    char *term;

    CRT__strncpy(doc->current_map_name, kEnbStr_DocEmptyMap, 0x3F);
    term = EnbStr_OffsetPtr(doc->current_map_name, 0x3F);
    *term = '\0';
    EnbDocCore_Copy(&doc->core, gEnbDoc_DefaultCorePtr);
    doc->item_bag.count = 0;
    doc->max_vitality_or_mode = 2;
    doc->player_hp = 100.0f;
    doc->step_count = 0;
    doc->play_time = 0.0f;
}

void EnbDocument_ApplySpawnState(EnbDocument *doc, const EnbDocSpawnState *spawn) {
    if (doc->spawn.area_flag != spawn->area_flag ||
        doc->spawn.pos.x != spawn->pos.x ||
        doc->spawn.pos.y != spawn->pos.y ||
        doc->spawn.pos.z != spawn->pos.z) {
        doc->spawn.area_flag = spawn->area_flag;
        doc->spawn.pos = spawn->pos;
        EnbDispatchList_InvokeSlot10(&doc->watcher, 1, 0xA, &doc->spawn.area_flag);
    }

    if (doc->spawn.map_id != spawn->map_id ||
        doc->spawn.room_id != spawn->room_id ||
        doc->spawn.yaw != spawn->yaw) {
        doc->spawn.map_id = spawn->map_id;
        doc->spawn.room_id = spawn->room_id;
        doc->spawn.yaw = spawn->yaw;
        EnbDispatchList_InvokeSlot10(&doc->watcher, 1, 0xB, &doc->spawn.map_id);
    }

    if (doc->spawn.door_id_a != spawn->door_id_a ||
        doc->spawn.door_id_b != spawn->door_id_b) {
        doc->spawn.door_id_a = spawn->door_id_a;
        doc->spawn.door_id_b = spawn->door_id_b;
        EnbDispatchList_InvokeSlot10(&doc->watcher, 1, 0xC, &doc->spawn.door_id_a);
    }
}

s32 EnbDocument_IsEndingConditionMet(EnbDocument *doc) {
    if (!EnbDocCore_CheckAllKeyItemsFlag20(&doc->core)) {
        return 0;
    }
    if (EnbDocCore_GetKeyValueFlagAlt(&doc->core, EnbMath_PackU16Pair(0x99U, 0U), 0) != 1) {
        return 0;
    }
    if (EnbDocCore_GetKeyValueFlagAlt(&doc->core, EnbMath_PackU16Pair(0x9AU, 0U), 0) != 1) {
        return 0;
    }
    return 1;
}

s32 EnbDocument_GetGlobalFlag99High(EnbDocument *doc) {
    s32 pair[2];

    EnbDocCore_GetGlobalPair99(pair, &doc->core);
    return pair[1];
}

void *EnbDocument_FormatCurrentMapTag(void *out_str, EnbDocument *doc) {
    s32 pair[2];
    EnbName32 tmp_str;
    const char *cstr;

    EnbDocCore_GetGlobalPair99(pair, &doc->core);
    EnbString_InitEmpty(&tmp_str);
    EnbString_Format(&tmp_str, kEnbStr_m_03d_02d_2, pair[0] / 100, pair[0] % 100);
    cstr = EnbString_CStr(&tmp_str);
    return EnbString_AssignCStr(out_str, cstr);
}

s32 EnbDocument_SetCurrentMapTag(EnbDocument *doc, const char *tag_str, s32 value) {
    s32 pair[2];

    pair[0] = EnbDoc_ParseMapTag(tag_str);
    pair[1] = value;
    return EnbDocCore_SyncGlobalProgress(&doc->core, pair);
}

s32 EnbDocument_RemoveItemByte(EnbDocument *doc, const u8 *item_id_ptr) {
    u8 item_id = *item_id_ptr;

    return EnbDocItemBag_RemoveItem(&doc->item_bag, &item_id);
}

s32 EnbDocument_AddItemByte(EnbDocument *doc, const u8 *item_id_ptr) {
    u8 item_id = *item_id_ptr;

    return EnbDocItemBag_AddItem(&doc->item_bag, &item_id);
}

s32 EnbDocument_ExportSaveRecord(EnbDocument *doc, EnbDocSaveRecord *out_rec) {
    s32 count;
    s32 i;

    out_rec->play_time = doc->play_time;
    out_rec->step_count = doc->step_count;
    out_rec->max_vitality_or_mode = doc->max_vitality_or_mode;
    out_rec->player_hp = doc->player_hp;
    EnbDocPersist_ExportFromCore(&doc->core, out_rec);
    CRT__memset(out_rec->items, 0, 0x40);
    count = *EnbMath_MinS32Ptr(&doc->item_bag.capacity, &kEnbDoc_MaxExportItems);
    for (i = 0; i < count; i++) {
        out_rec->items[i] = (i < doc->item_bag.count) ? doc->item_bag.items[i] : 0U;
    }
    out_rec->spawn = doc->spawn;
    return 1;
}

s32 EnbDocument_ImportSaveRecord(EnbDocument *doc, const EnbDocSaveRecord *rec) {
    EnbDocument_ResetState(doc);
    doc->play_time = rec->play_time;
    doc->step_count = rec->step_count;
    doc->max_vitality_or_mode = rec->max_vitality_or_mode;
    doc->player_hp = rec->player_hp;
    EnbDocPersist_ImportIntoCore(&doc->core, rec);
    EnbDocItemBag_LoadFromSave(&doc->item_bag, rec);
    EnbDocument_ApplySpawnState(doc, &rec->spawn);
    return 1;
}

s32 EnbDocument_RemoveItemId(EnbDocument *doc, u32 item_id) {
    u8 item = (item_id < ENB_DOC_ITEM_MAX_ID) ? (u8)item_id : 0U;

    EnbDocument_RemoveItemByte(doc, &item);
    return 1;
}

s32 EnbDocument_AddItemId(EnbDocument *doc, u32 item_id) {
    u8 item = (item_id < ENB_DOC_ITEM_MAX_ID) ? (u8)item_id : 0U;

    EnbDocument_AddItemByte(doc, &item);
    return 1;
}

const void *EnbDocument_GetTypeToken(void) {
    return kEnbDoc_TypeToken;
}

void EnbDocSaveSlotList_Reset(EnbDocSaveSlotList *list) {
    s32 i;

    list->slot_tag = 0;
    list->valid_flag = 0U;
    for (i = 0; i < 8; i++) {
        EnbDocSaveSlotEntry_Reset(&list->slots[i]);
    }
}

void EnbDocSaveSlotList_PopulateAll(
    EnbDocSaveSlotList *list,
    const EnbDocMcHeader *mc_hdr,
    const EnbDocMcDir *mc_dir) {
    s32 i;

    list->slot_tag = mc_hdr->slot_tag;
    list->valid_flag = 1U;
    for (i = 0; i < 8; i++) {
        EnbDocSaveSlotEntry *slot = EnbDocSaveWork60_At(list->slots, i);

        EnbDocSaveSlotEntry_PopulateFromMemCard(slot, i, mc_hdr, mc_dir);
    }
}

void EnbDocSaveSlotEntry_Reset(EnbDocSaveSlotEntry *entry) {
    char *term;

    entry->status = 0U;
    entry->play_time = 0.0f;
    CRT__memset(entry->timestamp, 0, 8);
    entry->save_flags = 0U;
    entry->map_id = 0;
    entry->area_id = 0;
    term = Crt_InternalHelper_091(entry->label.text, 0);
    *term = '\0';
}

void EnbDocSaveSlotEntry_PopulateFromMemCard(
    EnbDocSaveSlotEntry *entry,
    s32 slot_idx,
    const EnbDocMcHeader *mc_hdr,
    const EnbDocMcDir *mc_dir) {
    char name_buf[32];
    const char *base_name;
    const EnbDocMcDirEntry *dir_entry;
    const EnbDocMcDirEntry *dir_end;
    u32 expected_magic;

    EnbDocSaveSlotEntry_Reset(entry);
    EnbMcDir_FormatSaveSlotName(name_buf, slot_idx);
    base_name = EnbPath_Basename(name_buf);
    dir_entry = EnbMcDir_FindEntry(mc_dir, base_name);
    dir_end = mc_dir->entries + mc_dir->count;
    if (dir_entry == dir_end) {
        return;
    }

    expected_magic = ((u32)(u8)kEnbStr_EN3[0]) |
                     ((u32)(u8)kEnbStr_EN3[1] << 8) |
                     ((u32)(u8)kEnbStr_EN3[2] << 16) |
                     ((u32)(u8)kEnbStr_EN3[3] << 24);
    if (mc_hdr->magic != expected_magic || (mc_hdr->slot_mask & (1U << slot_idx)) == 0U) {
        entry->status = 2U;
        return;
    }

    entry->status = 1U;
    entry->play_time = mc_hdr->slots[slot_idx].play_time;
    entry->timestamp[0] = dir_entry->timestamp[0];
    entry->timestamp[1] = dir_entry->timestamp[1];
    entry->timestamp[2] = dir_entry->timestamp[2];
    entry->timestamp[3] = dir_entry->timestamp[3];
    entry->timestamp[4] = dir_entry->timestamp[4];
    entry->timestamp[5] = dir_entry->timestamp[5];
    entry->timestamp[6] = (u8)(dir_entry->year & 0xFFU);
    entry->timestamp[7] = (u8)((dir_entry->year >> 8) & 0xFFU);
    entry->save_flags = mc_hdr->slots[slot_idx].save_flags;
    entry->map_id = (s32)mc_hdr->slots[slot_idx].map_id;
    entry->area_id = (s32)mc_hdr->slots[slot_idx].area_id;
}

void EnbDocItemBag_Clear(EnbDocItemBag *bag) {
    bag->count = 0;
}

s32 EnbDocItemBag_Contains(const EnbDocItemBag *bag, const u8 *item_id_ptr) {
    u8 target = *item_id_ptr;

    if (target == ENB_DOC_ITEM_HEAL_DOSE) {
        s32 idx = enb_doc_bag_find_heal_box_index(bag);

        if (idx < 0 || bag->items[idx] == ENB_DOC_ITEM_HEAL_BOX_EMPTY) {
            return 0;
        }
        return 1;
    }

    return (enb_doc_bag_find_item_index(bag, target) >= 0) ? 1 : 0;
}

void EnbDocItemBag_GetAt(u8 *out_item, const EnbDocItemBag *bag, u32 index) {
    if (index < (u32)bag->count) {
        *out_item = bag->items[index];
    } else {
        *out_item = 0U;
    }
}

s32 EnbDocItemBag_GetCount(const EnbDocItemBag *bag) {
    return bag->count;
}

s32 EnbDocItemBag_RemoveItem(EnbDocItemBag *bag, const u8 *item_id_ptr) {
    u8 target = *item_id_ptr;
    s32 idx;

    if (target == ENB_DOC_ITEM_HEAL_DOSE) {
        idx = enb_doc_bag_find_heal_box_index(bag);
        if (idx < 0) {
            if (gEnbDoc_WarnMissingHealBoxOnRemove != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_Document_cpp,
                    0x4DE,
                    kEnbStr_DocMissingHealBoxMsg);
                gEnbDoc_WarnMissingHealBoxOnRemove = ((keep & 0xFF) == 1) ? 1U : 0U;
            }
            return 0;
        }
        if (bag->items[idx] == ENB_DOC_ITEM_HEAL_BOX_EMPTY) {
            return 0;
        }
        {
            u32 dec = (u32)bag->items[idx] - 1U;
            bag->items[idx] = (dec < ENB_DOC_ITEM_MAX_ID) ? (u8)dec : 0U;
        }
        return 1;
    }

    idx = enb_doc_bag_find_item_index(bag, target);
    if (idx < 0) {
        return 0;
    }
    EnbByteArray_EraseAt(bag, idx);
    return 1;
}

s32 EnbDocItemBag_AddItem(EnbDocItemBag *bag, const u8 *item_id_ptr) {
    u8 target = *item_id_ptr;
    s32 idx;

    if (target == ENB_DOC_ITEM_IGNORED_TAG) {
        return 0;
    }

    if (target == ENB_DOC_ITEM_HEAL_DOSE) {
        idx = enb_doc_bag_find_heal_box_index(bag);
        if (idx < 0) {
            if (gEnbDoc_WarnMissingHealBoxOnAdd != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_Document_cpp,
                    0x4C7,
                    kEnbStr_DocMissingHealBoxMsg);
                gEnbDoc_WarnMissingHealBoxOnAdd = ((keep & 0xFF) == 1) ? 1U : 0U;
            }
            return 0;
        }
        if (bag->items[idx] == ENB_DOC_ITEM_HEAL_BOX_MAX) {
            return 0;
        }
        {
            u32 inc = (u32)bag->items[idx] + 1U;
            bag->items[idx] = (inc < ENB_DOC_ITEM_MAX_ID) ? (u8)inc : 0U;
        }
        return 1;
    }

    if (target == 0U) {
        return 0;
    }

    if (target == ENB_DOC_ITEM_HEAL_BOX_EMPTY) {
        idx = enb_doc_bag_find_heal_box_index(bag);
        if (idx >= 0 && bag->items[idx] != ENB_DOC_ITEM_HEAL_BOX_EMPTY) {
            return 1;
        }
    } else if (enb_doc_bag_find_item_index(bag, target) >= 0) {
        return 1;
    }

    bag->items[bag->count] = target;
    bag->count++;
    return 1;
}

s32 EnbDocItemBag_LoadFromSave(EnbDocItemBag *bag, const EnbDocSaveRecord *save_rec) {
    s32 count;
    s32 i;

    bag->count = 0;
    count = *EnbMath_MinS32Ptr(&bag->capacity, &kEnbDoc_MaxSaveItems);
    for (i = 0; i < count; i++) {
        u8 item = (save_rec->items[i] < ENB_DOC_ITEM_MAX_ID) ? save_rec->items[i] : 0U;
        EnbDocItemBag_AddItem(bag, &item);
    }
    return 1;
}

void EnbDocCore_SetKeyValue(EnbDocCore *core, s32 key, s32 val) {
    s32 *begin = EnbDynArrayS32_BeginPtr(&core->keys_a);
    s32 *end = EnbDynArrayS32_EndPtr(&core->keys_a);
    s32 *it = EnbAlgo_LowerBoundS32(begin, end, &key);
    s32 idx = (s32)(it - EnbDynArrayS32_BeginPtr(&core->keys_a));
    s32 *cur_end = EnbDynArrayS32_EndPtr(&core->keys_a);

    if (it != cur_end && *it == key) {
        *EnbDynArrayS32_At(&core->vals_a, idx) = val;
    } else {
        s32 pair[2];

        EnbDynArrayS32_InsertAtIdx(&core->keys_a, idx, &key);
        EnbDynArrayS32_InsertAt(&core->vals_a, idx, &val);
        EnbDynArrayS32_MakePair(pair, it, EnbDynArrayS32_GetData(&core->vals_a) + idx);
    }
}

EnbDocCore *EnbDocCore_Copy(EnbDocCore *dst, const EnbDocCore *src) {
    s32 i;

    dst->keys_a.count = 0;
    dst->vals_a.count = 0;
    if (dst->keys_a.capacity < src->keys_a.capacity) {
        EnbDynArrayS32_ReinitWithCapacity(&dst->keys_a, src->keys_a.capacity);
        EnbDynArrayS32_InitWithCapacity(&dst->vals_a, src->keys_a.capacity);
    }
    for (i = 0; i < src->keys_a.count; i++) {
        EnbDocCore_SetKeyValue(dst, src->keys_a.items[i], src->vals_a.items[i]);
    }

    dst->pose_keys.count = 0;
    dst->pose_vals.count = 0;
    if (dst->pose_keys.capacity < src->pose_keys.capacity) {
        EnbDynArrayS32_ReinitWithCapacity(&dst->pose_keys, src->pose_keys.capacity);
        EnbDynArrayDocPose_InitWithCapacity(&dst->pose_vals, src->pose_keys.capacity);
    }
    for (i = 0; i < src->pose_keys.count; i++) {
        s32 key = src->pose_keys.items[i];
        EnbDocPoseSample sample = src->pose_vals.items[i];
        s32 *begin = EnbDynArrayS32_BeginPtr(&dst->pose_keys);
        s32 *end = EnbDynArrayS32_EndPtr(&dst->pose_keys);
        s32 *it = EnbAlgo_LowerBoundS32(begin, end, &key);
        s32 idx = (s32)(it - EnbDynArrayS32_BeginPtr(&dst->pose_keys));

        if (it != EnbDynArrayS32_EndPtr(&dst->pose_keys) && *it == key) {
            EnbDocPoseSample_Copy(EnbDynArrayDocPose_At(&dst->pose_vals, idx), &sample);
        } else {
            EnbDocPosePair pair;

            EnbDynArrayS32_InsertAtIdx(&dst->pose_keys, idx, &key);
            EnbDynArrayDocPose_InsertAt(&dst->pose_vals, idx, &sample);
            EnbDocPosePair_Init(&pair, it, EnbDynArrayDocPose_GetData(&dst->pose_vals) + idx);
        }
    }

    EnbDocFlags_FillTail256Words(dst->flags_a, src->flags_a);
    EnbDocFlags_FillTail256Bytes(dst->flags_b, src->flags_b);
    return dst;
}

EnbDocPosePair *EnbDocPosePair_Init(EnbDocPosePair *pair, s32 *key_ptr, EnbDocPoseSample *sample) {
    pair->key_ptr = key_ptr;
    pair->sample = sample;
    return pair;
}

EnbDocPoseSample *EnbDynArrayDocPose_GetData(EnbDynArrayDocPose *arr) {
    return arr->items;
}

void EnbDynArrayDocPose_InsertAt(EnbDynArrayDocPose *arr, s32 index, const EnbDocPoseSample *sample) {
    s32 i;

    for (i = arr->count; i > index; i--) {
        arr->items[i] = arr->items[i - 1];
    }
    arr->items[index] = *sample;
    arr->count++;
}

EnbDocPoseSample *EnbDocPoseSample_Copy(EnbDocPoseSample *dst, const EnbDocPoseSample *src) {
    dst->rot_x_centideg = src->rot_x_centideg;
    dst->rot_y_centideg = src->rot_y_centideg;
    dst->yaw_centirad = src->yaw_centirad;
    dst->reserved_06 = src->reserved_06;
    return dst;
}

EnbDocPoseSample *EnbDynArrayDocPose_At(EnbDynArrayDocPose *arr, s32 index) {
    return &arr->items[index];
}

void EnbDynArrayDocPose_InitWithCapacity(EnbDynArrayDocPose *arr, s32 capacity) {
    EnbDynArrayDocPose_AllocStorage(&arr->storage, capacity, kEnbStr_TMemory_d_15, capacity);
    if (capacity > 0) {
        arr->items = arr->storage.data;
        arr->count = 0;
        arr->capacity = capacity;
    }
}

s32 EnbDynArrayDocPose_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            EnbNewArrayHeader *hdr = storage->data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
    if (count > 0) {
        EnbName32 tag_buf;
        void *raw_mem;

        enb_doc_format_alloc_tag(&tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * 8 + 16), EnbName32_Self(&tag_buf)->text);
        storage->data = CRT____construct_new_array(raw_mem, EnbDocPoseSample_Reset, NULL, 8, count);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

EnbDocPoseSample *EnbDocPoseSample_Reset(EnbDocPoseSample *sample) {
    sample->rot_x_centideg = 0;
    sample->rot_y_centideg = 0;
    sample->yaw_centirad = 0;
    sample->reserved_06 = 0;
    return sample;
}

void EnbDynArrayS32_ReinitWithCapacity(EnbDynArrayS32 *arr, s32 capacity) {
    EnbDynArrayS32_ReallocStorage(&arr->storage, capacity, kEnbStr_TMemory_d_17, capacity);
    if (capacity > 0) {
        arr->items = arr->storage.data;
        arr->count = 0;
        arr->capacity = capacity;
    }
}

s32 EnbDynArrayS32_ReallocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
    if (count > 0) {
        EnbName32 tag_buf;

        enb_doc_format_alloc_tag(&tag_buf, fmt, args);
        storage->data = EnbMemoryArena_OpNew((u32)(count * 4), EnbName32_Self(&tag_buf)->text);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

s32 EnbDocCore_CheckAllKeyItemsFlag20(EnbDocCore *core) {
    const EnbDocTemplateData *tpl = gEnbDoc_TemplateDataPtr;
    s32 i;

    for (i = 0; i < tpl->key_item_count; i++) {
        s32 item_id = tpl->key_items[i].item_id;
        const EnbItemTableEntry *desc = EnbItemTable_FindEntry(gEnbScene_ActiveDataLoader, item_id);

        if ((desc->flags_20 & 1U) != 0U) {
            if (EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)item_id, 0U), 0) != 0x14) {
                return 0;
            }
        }
    }
    return 1;
}

s32 EnbDocCore_CheckAllMemosRead(EnbDocCore *core) {
    const EnbDocTemplateData *tpl = gEnbDoc_TemplateDataPtr;
    s32 i;

    for (i = 0; i < tpl->memo_count; i++) {
        s32 memo_id = EnbDoc_ParseMapTag(tpl->memos[i].tag);
        u32 memo_key = EnbDoc_PackMemoKey((u32)memo_id);

        if (EnbDocCore_GetKeyValueFlagAlt(core, memo_key, 0) == 0) {
            return 0;
        }
    }
    return 1;
}

u32 EnbDoc_PackMemoKey(u32 memo_id) {
    return ((u32)ENB_DOC_MEMO_KEY_HIGH << 16) | (memo_id & 0xFFFFU);
}

s32 EnbDoc_ParseMapTag(const char *tag_str) {
    s32 major = 0;
    s32 minor = 0;

    if (SCE__sscanf(tag_str, kEnbStr_m_03d_02d, &major, &minor) == 2) {
        return major * 100 + minor;
    }
    return 0;
}

void EnbDocCore_GetPoseSample(EnbDocPoseSample *out_sample, EnbDocCore *core, s32 map_id, s32 sub_id) {
    s32 key = (s32)enb_doc_pack_u16_key(map_id, sub_id);
    s32 *begin = core->pose_keys.items;
    s32 *end = begin + core->pose_keys.count;
    s32 *it = EnbAlgo_LowerBoundU32(begin, end, &key);

    if (it != end && *it == key) {
        s32 idx = (s32)(it - begin);
        *out_sample = core->pose_vals.items[idx];
    } else {
        EnbDocPoseSample_Reset(out_sample);
    }
}

void EnbDocCore_GetFlagPair(s32 *out_pair, EnbDocCore *core, u32 id) {
    s32 second_val = EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair(id, 3U), 0);
    s32 first_val = EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair(id, 2U), 0);

    out_pair[0] = first_val;
    out_pair[1] = second_val;
}

void EnbDocCore_GetGlobalPair99(s32 *out_pair, EnbDocCore *core) {
    s32 second_val = EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair(0x63U, 1U), 0);
    s32 first_val = EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair(0x63U, 0U), 0);

    out_pair[0] = first_val;
    out_pair[1] = second_val;
}

s32 EnbDocCore_GetAreaState(EnbDocCore *core) {
    return EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair(0x7000U, 0U), 0);
}

s32 EnbDocCore_SetAreaState(EnbDocCore *core, s32 state) {
    return EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(0x7000U, 0U), state);
}

s32 EnbDocCore_LogPoseSample(
    EnbDocCore *core,
    s32 map_id,
    s32 sub_id,
    const EnbVec3f *rot_rad,
    f32 heading_rad) {
    EnbDocPoseSample sample;
    s32 key = (s32)enb_doc_pack_u16_key(map_id, sub_id);
    s32 *old_end = core->pose_keys.items + core->pose_keys.count;
    s32 *begin = EnbDynArrayS32_BeginPtr(&core->pose_keys);
    s32 *end = EnbDynArrayS32_EndPtr(&core->pose_keys);
    s32 *it = EnbAlgo_LowerBoundS32(begin, end, &key);
    s32 idx = (s32)(it - EnbDynArrayS32_BeginPtr(&core->pose_keys));

    EnbDocPoseSample_Reset(&sample);
    sample.rot_x_centideg = (s16)(s32)(ENB_DOC_RAD_TO_CENTIDEG_MUL * (rot_rad->x * kEnbMath_RadToDeg));
    sample.rot_y_centideg = (s16)(s32)(ENB_DOC_RAD_TO_CENTIDEG_MUL * (rot_rad->y * kEnbMath_RadToDeg));
    sample.yaw_centirad = (s16)(s32)(ENB_DOC_RAD_TO_CENTIDEG_MUL * heading_rad);
    sample.reserved_06 = 0;

    if (it != EnbDynArrayS32_EndPtr(&core->pose_keys) && *it == key) {
        EnbDocPoseSample_Copy(EnbDynArrayDocPose_At(&core->pose_vals, idx), &sample);
        return 1;
    }

    {
        EnbDocPosePair pair;

        EnbDynArrayS32_InsertAtIdx(&core->pose_keys, idx, &key);
        EnbDynArrayDocPose_InsertAt(&core->pose_vals, idx, &sample);
        EnbDocPosePair_Init(&pair, it, EnbDynArrayDocPose_GetData(&core->pose_vals) + idx);
        return (pair.key_ptr != old_end) ? 1 : 0;
    }
}

s32 EnbDocCore_CheckProgressThreshold(EnbDocCore *core, s32 val_a, s32 val_b, u8 check_flag) {
    s32 cur_val = EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair(0x7100U, 0U), 0);

    if (cur_val < val_b) {
        if (check_flag != 1U) {
            return 0;
        }
        EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(0x7100U, (u32)val_a), val_b);
        return 1;
    }

    if (cur_val < 2 && val_b < 2) {
        s32 next_idx = EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair(0x7300U, 0U), 0) + 1;

        EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(0x7300U, (u32)next_idx), val_a);
        EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(0x7300U, 0U), next_idx);
    }
    return 1;
}
