/* Voice memory bank pairs, sorted bank-name index tables, and observer notifications. */

#include <stdarg.h>
#include <string.h>

#include "audio/voice_bank_ctrl.h"
#include "audio/world_sound_core.h"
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

static void enb_voice_bank_format_tag(char *tag_buf, const char *fmt, va_list args) {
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

/* 0x00242460 */
void EnbVoiceMemoryPair_Stop(void *pair_raw) {
    EnbVoiceMemoryPairView *pair = pair_raw;
    if (pair->state != 0) {
        EnbSoundCoreAppRoot *app = gEnbEcho3_AppInstancePtr;
        EnbStreamAudioPlayer *player = &app->sound_sys.stream_player;

        if (player != NULL) {
            EnbStreamAudioPlayer_BeginFadeOut(player, 0.0f);
        }
        pair->state = 0;
    }
}

/* 0x002424E0 */
void EnbVoiceMemoryPair_Update(void *pair_raw, f32 dt) {
    EnbVoiceMemoryPairView *pair = pair_raw;
    EnbSoundCoreAppRoot *app;
    EnbStreamAudioPlayer *player;

    (void)dt;
    if (pair->state == 0) {
        return;
    }

    app = gEnbEcho3_AppInstancePtr;
    player = &app->sound_sys.stream_player;
    if (player == NULL) {
        return;
    }

    if (player->is_playing != 0U) {
        EnbVec4f listener_pos;
        EnbVec4f target_pos;
        f32 dist_range[2];
        f32 yaw;

        listener_pos.w = 1.0f;
        yaw = EnbAudioListener_ComputeWorldPose(&app->sound_sys.controller, &listener_pos);
        dist_range[0] = kEnbRoData_Table_1120;
        dist_range[1] = kEnbRoData_Table_1121;
        target_pos.x = listener_pos.x;
        target_pos.y = listener_pos.y;
        target_pos.z = listener_pos.z;
        target_pos.w = 1.0f;
        EnbStreamAudioPlayer_UpdateSpatialFromVec(player, &target_pos.x, dist_range, yaw);
        return;
    }

    if (pair->state == 2) {
        if (EnbStreamAudioPlayer_PlayTrack(player, 0) != 0) {
            pair->state = 3;
            EnbVoiceObserverList_Broadcast(&pair->observers, 4, 1U, 0);
        }
        return;
    }

    if (pair->state != 1) {
        pair->state = 0;
        EnbVoiceObserverList_Broadcast(&pair->observers, 4, 0U, 0);
    }
}

/* 0x00242630 */
s32 EnbVoiceMemoryPair_Play(void *pair_raw, const char *path, const void *pos_raw, s32 aux_flag) {
    EnbVoiceMemoryPairView *pair = pair_raw;
    const void *pos = pos_raw;
    EnbVoiceLoaderGpObj *gp_loader = gEnbGp_State_68;
    EnbSoundCoreAppRoot *app;
    EnbStreamAudioPlayer *player;
    s32 slot_idx;

    if (pair->state != 0) {
        app = gEnbEcho3_AppInstancePtr;
        player = &app->sound_sys.stream_player;
        if (player != NULL) {
            EnbStreamAudioPlayer_BeginFadeOut(player, 0.0f);
        }
        pair->state = 0;
    }

    pair->active_slot = (pair->active_slot == 0) ? 1 : 0;
    slot_idx = pair->active_slot;
    if (gp_loader->vtable->load_voice_pair(gp_loader, &pair->entries[slot_idx].buf, path, aux_flag) == 0) {
        return 0;
    }

    app = gEnbEcho3_AppInstancePtr;
    player = &app->sound_sys.stream_player;
    if (player == NULL) {
        return 0;
    }

    slot_idx = pair->active_slot;
    if (EnbStreamAudioPlayer_BindAssetBundle(player, pair->entries[slot_idx].buf.data) == 0) {
        return 0;
    }

    {
        const void *src_pos = pos;
        player->source_pos = (void *)src_pos;
    }
    if (pos != NULL) {
        memcpy(player->default_pos, pos, sizeof(player->default_pos));
    }

    pair->state = 1;
    return 1;
}

/* 0x002427E0 */
s32 EnbVoiceMemoryPair_AllocBuffers(void *pair_raw, s32 buf_size) {
    EnbVoiceMemoryPairView *pair = pair_raw;
    const void *fmt_a = kEnbRoData_Table_2596;
    const void *fmt_b = kEnbRoData_Table_2597;

    EnbOwnedMemBuf_ReallocFormatted(&pair->entries[0].buf, buf_size, fmt_a);
    EnbOwnedMemBuf_ReallocFormatted(&pair->entries[1].buf, buf_size, fmt_b);
    return 1;
}

/* 0x00242840 */
EnbVoiceMemory *EnbVoiceBankCtrl_AcquireVoice(void *slot_raw, const char *name) {
    EnbVoiceBankSlotView *slot = slot_raw;
    EnbVoiceNameEntry *begin = slot->name_vec.items;
    EnbVoiceNameEntry *end = begin + slot->name_vec.count;
    EnbVoiceNameEntry *found = EnbVoiceName_LowerBound(begin, end, name);
    EnbVoiceMemory **mem_slot;

    end = slot->name_vec.items + slot->name_vec.count;
    if (found != end && strcmp(found->text, name) == 0) {
        s32 idx = (s32)(found - slot->name_vec.items);
        mem_slot = &slot->ptr_vec.items[idx];
    } else {
        found = slot->name_vec.items + slot->name_vec.count;
        mem_slot = &slot->ptr_vec.items[slot->ptr_vec.count];
    }

    end = slot->name_vec.items + slot->name_vec.count;
    if (found == end) {
        return NULL;
    }
    return *mem_slot;
}

/* 0x00242950 */
s32 EnbVoiceBankCtrl_ReleaseByName(void *slot_raw, const char *name) {
    EnbVoiceBankSlotView *slot = slot_raw;
    EnbVoiceNameEntry *begin = slot->name_vec.items;
    EnbVoiceNameEntry *end = begin + slot->name_vec.count;
    EnbVoiceNameEntry *found = EnbVoiceName_LowerBound(begin, end, name);
    EnbVoiceMemory **mem_slot;
    EnbVoiceMemory *mem;

    end = slot->name_vec.items + slot->name_vec.count;
    if (found != end && strcmp(found->text, name) == 0) {
        s32 idx = (s32)(found - slot->name_vec.items);
        mem_slot = &slot->ptr_vec.items[idx];
    } else {
        found = slot->name_vec.items + slot->name_vec.count;
        mem_slot = &slot->ptr_vec.items[slot->ptr_vec.count];
    }

    end = slot->name_vec.items + slot->name_vec.count;
    if (found == end) {
        return 0;
    }

    mem = *mem_slot;
    mem->ref_count--;
    if (mem->ref_count < 0) {
        u8 *assert_gate = (void *)kEnbRoData_Table_67;
        if (*assert_gate != 0U) {
            s32 keep = EnbDebug_AssertPrompt(
                kEnbStr_EN3_Voice_h_2,
                0x16,
                kEnbStr_Release_RefCount_d,
                mem->ref_count);
            *assert_gate = ((keep & 0xFF) == 1) ? 1U : 0U;
        }
    }

    if (mem->ref_count == 0) {
        EnbOwnedMemBuf_Clear(&mem->base_buf);
        begin = slot->name_vec.items;
        end = begin + slot->name_vec.count;
        found = EnbVoiceName_LowerBound(begin, end, name);
        end = slot->name_vec.items + slot->name_vec.count;
        if (found != end && strcmp(found->text, name) == 0) {
            s32 erase_idx = (s32)(found - slot->name_vec.items);
            EnbVoiceNameVec_EraseAt(&slot->name_vec, erase_idx);
            EnbVoicePtrVec_EraseAt(&slot->ptr_vec, erase_idx);
        }
    }

    return 1;
}

/* 0x00242B70 */
s32 EnbVoiceBankCtrl_LoadVoice(void *slot_raw, const char *name) {
    EnbVoiceBankSlotView *slot = slot_raw;
    EnbVoiceNameEntry *begin = slot->name_vec.items;
    EnbVoiceNameEntry *end = begin + slot->name_vec.count;
    EnbVoiceNameEntry *found = EnbVoiceName_LowerBound(begin, end, name);
    EnbVoiceMemory **mem_slot;
    char short_name[12];
    char vpk_path[272];
    EnbVoiceMemory *entries;
    EnbVoiceMemory *free_entry;
    s32 i;
    s32 idx;
    EnbFileSystemObj *fs;
    const void *raw_fs_vt;
    const EnbFileSystemExVtable *fs_vt;
    EnbVoiceNameSlotIter iter_out;

    end = slot->name_vec.items + slot->name_vec.count;
    if (found != end && strcmp(found->text, name) == 0) {
        idx = (s32)(found - slot->name_vec.items);
        mem_slot = &slot->ptr_vec.items[idx];
    } else {
        found = slot->name_vec.items + slot->name_vec.count;
        mem_slot = &slot->ptr_vec.items[slot->ptr_vec.count];
    }

    end = slot->name_vec.items + slot->name_vec.count;
    if (found != end) {
        (*mem_slot)->ref_count++;
        return 1;
    }

    CRT__strncpy(short_name, kEnbStr_EmptyVoiceBank, 8);
    *EnbStrBuf_OffsetPtr(short_name, 8) = '\0';
    CRT__strcpy(short_name, name);
    EnbPathStatic_Format(vpk_path, 4, kEnbStr_vag_s_vpk, short_name);

    fs = *gEnbFileSystem_ActivePtr;
    raw_fs_vt = fs->vtable;
    fs_vt = raw_fs_vt;
    if (fs_vt->file_exists(fs, vpk_path) == 0) {
        return 0;
    }

    entries = slot->voice_array.data;
    free_entry = NULL;
    for (i = 0; i < slot->voice_array.capacity; i++) {
        if (entries[i].base_buf.size == 0U) {
            free_entry = &entries[i];
            break;
        }
    }

    if (free_entry == NULL) {
        u8 *assert_gate = (void *)kEnbRoData_Table_1119;
        if (*assert_gate != 0U) {
            const void *msg_fmt = kEnbRoData_Table_2598;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Voice_cpp, 0x2D, msg_fmt);
            *assert_gate = ((keep & 0xFF) == 1) ? 1U : 0U;
        }
    }

    fs = *gEnbFileSystem_ActivePtr;
    raw_fs_vt = fs->vtable;
    fs_vt = raw_fs_vt;
    if (fs_vt->load_file(fs, &free_entry->base_buf, vpk_path, 0) == 0) {
        return 0;
    }

    free_entry->ref_count++;

    begin = EnbVoiceNameVec_Begin(&slot->name_vec);
    end = EnbVoiceNameVec_End(&slot->name_vec);
    found = EnbVoiceName_LowerBound(begin, end, name);
    idx = (s32)(found - begin);

    end = EnbVoiceNameVec_End(&slot->name_vec);
    if (found != end && EnbVoiceName_Equals(found->text, name) != 0) {
        *EnbVoicePtrVec_At(&slot->ptr_vec, idx) = free_entry;
    } else {
        EnbVoiceNameVec_InsertAt(&slot->name_vec, idx, name);
        EnbVoicePtrVec_InsertAt(&slot->ptr_vec, idx, &free_entry);
    }

    EnbVoiceNameSlotIter_Init(&iter_out, found, &EnbVoicePtrVec_Data(&slot->ptr_vec)[idx]);
    return 1;
}

/* 0x00242ED0 */
void *EnbVoiceNameSlotIter_Init(void *iter_raw, void *name_ptr, void *mem_ptr_slot) {
    EnbVoiceNameSlotIter *iter = iter_raw;
    iter->name_ptr = name_ptr;
    iter->mem_ptr_slot = mem_ptr_slot;
    return iter;
}

/* 0x00242EE0 */
EnbVoiceMemory **EnbVoicePtrVec_Data(void *vec_raw) {
    EnbVoicePtrVecView *vec = vec_raw;
    return vec->items;
}

/* 0x00242EF0 */
void EnbVoicePtrVec_InsertAt(void *vec_raw, s32 idx, EnbVoiceMemory *const *val_ptr) {
    EnbVoicePtrVecView *vec = vec_raw;
    s32 i;

    for (i = vec->count; idx < i; i--) {
        vec->items[i] = vec->items[i - 1];
    }
    vec->items[idx] = *val_ptr;
    vec->count++;
}

/* 0x00242F50 */
void EnbVoiceNameVec_InsertAt(void *vec_raw, s32 idx, const char *name) {
    EnbVoiceNameVecView *vec = vec_raw;
    s32 i;

    for (i = vec->count; idx < i; i--) {
        CRT__strcpy(vec->items[i].text, vec->items[i - 1].text);
    }
    CRT__strcpy(vec->items[idx].text, name);
    vec->count++;
}

/* 0x00243000 */
EnbVoiceMemory **EnbVoicePtrVec_At(void *vec_raw, s32 idx) {
    EnbVoicePtrVecView *vec = vec_raw;
    return &vec->items[idx];
}

/* 0x00243010 */
s32 EnbVoiceName_Equals(const char *lhs, const char *rhs) {
    return (strcmp(lhs, rhs) == 0) ? 1 : 0;
}

/* 0x00243040 */
void *EnbVoiceNameVec_End(void *vec_raw) {
    EnbVoiceNameVecView *vec = vec_raw;
    return vec->items + vec->count;
}

/* 0x00243060 */
void *EnbVoiceNameVec_Begin(void *vec_raw) {
    EnbVoiceNameVecView *vec = vec_raw;
    return vec->items;
}

/* 0x00243070 */
void EnbVoiceBankSlot_Cleanup(void *slot_raw) {
    EnbVoiceBankSlotView *slot = slot_raw;

    if (slot->voice_array.owned != 0U) {
        CRT____destroy_new_array(slot->voice_array.data, EnbVoiceMemory_Destroy);
        slot->voice_array.owned = 0U;
    }
    slot->voice_array.data = NULL;
    slot->voice_array.capacity = 0;

    EnbVoiceNameVec_Init(&slot->name_vec, 0);
    EnbVoicePtrVec_Init(&slot->ptr_vec, 0);
}

/* 0x002430D0 */
void EnbVoicePtrVec_Init(void *vec_raw, s32 capacity) {
    EnbVoicePtrVecView *vec = vec_raw;
    EnbVoicePtrVec_AllocStorage(&vec->storage, capacity, kEnbStr_TMemory_d_31, capacity);
    if (capacity > 0) {
        vec->items = vec->storage.data;
        vec->count = 0;
        vec->capacity = capacity;
    }
}

/* 0x00243130 */
s32 EnbVoicePtrVec_AllocStorage(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    if (arr->owned != 0U) {
        EnbMemoryArena_Delete(arr->data);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        va_start(args, fmt);
        enb_voice_bank_format_tag(tag_buf, fmt, args);
        va_end(args);

        arr->data = EnbMemoryArena_OpNew((u32)(count * 4), tag_buf);
        arr->capacity = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

/* 0x00243270 */
void EnbVoiceNameVec_Init(void *vec_raw, s32 capacity) {
    EnbVoiceNameVecView *vec = vec_raw;
    EnbVoiceNameVec_AllocStorage(&vec->storage, capacity, kEnbStr_TMemory_d_32, capacity);
    if (capacity > 0) {
        vec->items = vec->storage.data;
        vec->count = 0;
        vec->capacity = capacity;
    }
}

/* 0x002432D0 */
s32 EnbVoiceNameVec_AllocStorage(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    if (arr->owned != 0U) {
        if (arr->data != NULL) {
            EnbMemoryArena_Delete((u8 *)arr->data - 0x10);
        }
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *raw_mem;

        va_start(args, fmt);
        enb_voice_bank_format_tag(tag_buf, fmt, args);
        va_end(args);

        raw_mem = EnbMemoryArena_OpNew((u32)(count * 9 + 0x10), tag_buf);
        arr->data = CRT____construct_new_array(raw_mem, EnbVoiceNameEntry_Construct, NULL, 9, count);
        arr->capacity = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

/* 0x00243440 */
void *EnbVoiceNameEntry_Construct(void *entry_raw) {
    EnbVoiceNameEntry *entry = entry_raw;
    CRT__strncpy(entry->text, kEnbStr_EmptyVoiceBank, 8);
    *EnbStrBuf_OffsetPtr(entry->text, 8) = '\0';
    return entry;
}

/* 0x002434A0 */
void EnbVoiceBankCtrl_InitSlots(void *slot_raw, s32 capacity) {
    EnbVoiceBankSlotView *slot = slot_raw;
    EnbVoiceMemoryArray_Alloc(&slot->voice_array, capacity, kEnbStr_aVoiceMemory);
    EnbVoiceNameVec_Init(&slot->name_vec, capacity);
    EnbVoicePtrVec_Init(&slot->ptr_vec, capacity);
}

/* 0x002434F0 */
EnbVoiceMemory **EnbVoicePtrVec_EraseAt(void *vec_raw, s32 idx) {
    EnbVoicePtrVecView *vec = vec_raw;
    s32 i;

    if (vec->count <= 0) {
        return vec->items + vec->count;
    }

    vec->count--;
    for (i = idx; i < vec->count; i++) {
        vec->items[i] = vec->items[i + 1];
    }
    return &vec->items[idx];
}

/* 0x00243570 */
void *EnbVoiceNameVec_EraseAt(void *vec_raw, s32 idx) {
    EnbVoiceNameVecView *vec = vec_raw;
    s32 i;

    if (vec->count <= 0) {
        return vec->items + vec->count;
    }

    vec->count--;
    for (i = idx; i < vec->count; i++) {
        CRT__strcpy(vec->items[i].text, vec->items[i + 1].text);
    }
    return &vec->items[idx];
}

/* 0x00243630 */
void *EnbVoiceName_LowerBound(void *begin_raw, void *end_raw, const char *key) {
    EnbVoiceNameEntry *begin = begin_raw;
    EnbVoiceNameEntry *end = end_raw;
    s32 count = (s32)(end - begin);

    while (count > 0) {
        s32 half = count / 2;
        EnbVoiceNameEntry *mid = begin + half;

        if (strcmp(mid->text, key) < 0) {
            begin = mid + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return begin;
}

/* 0x00243700 */
void EnbVoiceObserverList_Broadcast(void *list_raw, s32 event_id, u16 tag_lo, s32 param) {
    EnbVoiceObserverList *list = list_raw;
    u32 msg_code = 0x004E0000U | (u32)tag_lo;
    s32 i;

    for (i = 0; i < list->count; i++) {
        EnbVoiceObserverObj *observer = list->items[i];
        observer->vtable->on_notify(observer, event_id, msg_code, param, 0);
    }
}

/* 0x002437B0 */
void *EnbVoiceBankCtrl_IdentityPtr(void *self_raw) {
    return self_raw;
}
