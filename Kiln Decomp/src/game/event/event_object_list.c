/* Echo Night - Beyond event object script table and fog link INI loader. */

#include <string.h>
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
#include "event/event_containers.h"
#include "event/event_object_list.h"

static const char *enb_event_default_str_arg(sptr imm_val) {
    union {
        sptr imm;
        const char *str;
    } arg;

    arg.imm = imm_val;
    return arg.str;
}

static s32 enb_event_parse_map_tag_mod100(const char *tag_str) {
    s32 major = 0;
    s32 minor = 0;

    if (SCE__sscanf(tag_str, kEnbStr_m_03d_02d, &major, &minor) == 2) {
        return major * 100 + (minor % 100);
    }
    return 0;
}

static void enb_event_free_script_bank(EnbEventScriptBank *bank) {
    if (bank->owned != 0U) {
        if (bank->items != NULL) {
            void *items_raw = bank->items;
            u8 *raw = items_raw;

            EnbMemoryArena_Delete(raw - 16);
        }
        bank->owned = 0U;
    }
    bank->items = NULL;
    bank->count = 0;
}

static void enb_event_init_memory_arena_once(void) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbBss_Buffer_48);
        gEnbMemoryArena_Initialized = 1;
    }
}

void EnbEventObjectList_ParseCategory(
    EnbEventObjectList *list,
    EnbEventScriptBank *bank,
    u8 category,
    EnbIniTextParser *ini,
    const char *section_fmt) {
    s32 i;

    for (i = 0; i < bank->count; i++) {
        EnbEventScriptEntry *entry = &bank->items[i];
        const char *prefix;
        const char *script_val;
        EnbEventScriptEntry **begin;
        EnbEventScriptEntry **end;
        EnbEventScriptEntry **pos;
        s32 idx;
        s32 j;

        EnbIniParser_SelectSection(ini, section_fmt, i);
        entry->category = category;
        entry->ctrl_id = (s32)EnbIniParser_GetU8(ini, enb_event_default_str_arg(-1), kEnbStr_DocIdKey);

        prefix = kEnbEvent_ScriptDirPrefixes[entry->category];
        if (prefix != NULL) {
            CRT__strncpy(entry->script_name, prefix, 31);
            entry->script_name[31] = '\0';
        } else {
            entry->script_name[0] = '\0';
        }

        script_val = EnbIniParser_GetString(ini, kEnbStr_DocEmptyMap, kEnbStr_Script);
        if (script_val != NULL) {
            s32 cur_len = (s32)strlen(entry->script_name);
            s32 rem = 31 - cur_len;

            if (rem > 0) {
                CRT__strncpy(entry->script_name + cur_len, script_val, (size_t)rem);
            }
            entry->script_name[31] = '\0';
        } else {
            entry->script_name[0] = '\0';
        }

        {
            void *sorted_raw = list->sorted_scripts.items;
            begin = sorted_raw;
        }
        end = begin + list->sorted_scripts.count;
        pos = EnbEventScriptPtr_LowerBound(begin, end, &entry, 0);
        if (pos != end && (*pos)->ctrl_id == entry->ctrl_id) {
            continue;
        }

        idx = (s32)(pos - begin);
        for (j = list->sorted_scripts.count; j > idx; j--) {
            list->sorted_scripts.items[j] = list->sorted_scripts.items[j - 1];
        }
        list->sorted_scripts.items[idx] = entry;
        list->sorted_scripts.count += 1;
    }
}

void *EnbEventObjectList_GetFogLinkIds(void *list_raw, u32 key) {
    EnbEventObjectList *list = list_raw;
    void *keys_raw = list->link_keys.items;
    u32 *begin = keys_raw;
    u32 *end = begin + list->link_keys.count;
    u32 *pos = EnbAlgo_LowerBoundU32(begin, end, &key);

    if (pos != end && *pos == key) {
        s32 idx = (s32)(pos - begin);

        return list->link_lists.items[idx];
    }

    if (gEnbEvent_DefaultEntryInit == 0U) {
        gEnbEvent_DefaultScriptEntry.vtable = &kEnbDynArrayPtr_Vtable;
        gEnbEvent_DefaultScriptEntry.items = NULL;
        gEnbEvent_DefaultScriptEntry.count = 0;
        gEnbEvent_DefaultScriptEntry.capacity = 0;
        gEnbEvent_DefaultScriptEntry.storage.data = NULL;
        gEnbEvent_DefaultScriptEntry.storage.capacity = 0;
        gEnbEvent_DefaultScriptEntry.storage.owned = 0U;
        Crt_InternalHelper_103(
            &gEnbEvent_DefaultScriptEntry,
            EnbDynArrayEventLink_Destroy,
            &gEnbBss_Buffer_47);
        gEnbEvent_DefaultEntryInit = 1U;
    }
    return &gEnbEvent_DefaultScriptEntry;
}

void *EnbDynArrayEventLink_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayS32 *arr = self_raw;

    if (arr != NULL) {
        EnbDynArrayEventS32_ClearStorage(arr);
        arr->vtable = &kEnbDynArrayPtr_Vtable;
        if (arr->storage.owned != 0U) {
            EnbMemoryArena_Delete(arr->storage.data);
            arr->storage.owned = 0U;
        }
        arr->storage.data = NULL;
        arr->storage.capacity = 0;
        arr->vtable = &kEnbArrayStorageName32_Vtable;
        if (delete_flag > 0) {
            enb_event_init_memory_arena_once();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, arr);
        }
    }
    return arr;
}

EnbEventScriptEntry *EnbEventObjectList_FindScriptById(void *list_raw, s32 ctrl_id) {
    EnbEventObjectList *list = list_raw;
    EnbEventScriptEntry query;
    EnbEventScriptEntry *query_ptr = &query;
    EnbEventScriptPtrPair range;
    EnbEventScriptEntry **begin;
    EnbEventScriptEntry **end;

    CRT__strncpy(query.script_name, kEnbStr_Empty, 31);
    query.script_name[31] = '\0';
    query.ctrl_id = ctrl_id;

    {
        void *sorted_raw = list->sorted_scripts.items;
        begin = sorted_raw;
    }
    end = begin + list->sorted_scripts.count;
    EnbEventScriptPtr_EqualRange(&range, begin, end, &query_ptr, 0);
    if (range.first != range.second) {
        return *range.first;
    }
    return NULL;
}

void EnbEventObjectList_Clear(EnbEventObjectList *list) {
    s32 i;

    list->sorted_scripts.count = 0;
    enb_event_free_script_bank(&list->script_banks[0]);
    enb_event_free_script_bank(&list->script_banks[1]);
    enb_event_free_script_bank(&list->script_banks[2]);
    list->fog_links.count = 0;

    for (i = 0; i < list->link_keys.count; i++) {
        EnbDynArrayS32 *sub = list->link_lists.items[i];

        if (sub != NULL) {
            EnbDynArrayEventS32_ClearStorage(sub);
            EnbDynArrayPtr_Destroy(sub, -1);
            EnbDynArrayEventPtr_FreeRaw(sub);
        }
    }
    EnbDynArrayS32_ReinitWithCapacity(&list->link_keys, 0);
    EnbArrayStorageEventPtr_Reset(&list->link_lists, 0);
}

static void enb_event_ini_init(EnbIniTextParser *parser) {
    union {
        const void *ptr;
        u32 word;
    } vt_cast;

    EnbTextStreamStorage_Reset(&parser->stream.text_stream);
    vt_cast.ptr = kEnbIniParser_StreamVtable;
    parser->stream.text_stream.vtable_word = vt_cast.word;
    vt_cast.ptr = kEnbIniParser_Vtable;
    parser->stream.byte_queue.vtable_word = vt_cast.word;
    parser->tail_buf.vtable = NULL;
    parser->tail_buf.data = NULL;
    parser->tail_buf.size = 0U;
    parser->tail_buf.owned = 0U;
    EnbIniTextParser_ResetCursor(parser);
}

static void enb_event_ini_close(EnbIniTextParser *parser) {
    const void *vt_buf = kEnbReverbIniBuf_Vtable;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    parser->tail_buf.vtable = vt_buf;
    EnbOwnedMemBuf_Clear(&parser->tail_buf);
    parser->tail_buf.vtable = vt_link;
    EnbOwnedMemBuf_Clear(&parser->tail_buf);
    parser->stream.byte_queue.vtable_word = 0U;
    EnbByteQueueStorage_Reset(&parser->stream.byte_queue);
}

s32 EnbEventObjectList_LoadIni(
    void *list_raw,
    const char *event_ini_path,
    const char *fog_ini_path,
    const void *fog_tags_raw) {
    EnbEventObjectList *list = list_raw;
    const EnbEventFogTagList *fog_tags = fog_tags_raw;
    EnbIniTextParser event_ini;
    EnbIniTextParser fog_ini;
    s32 obj_num;
    s32 item_num;
    s32 char_num;
    s32 total_scripts;
    s32 i;
    s32 j;

    EnbEventObjectList_Clear(list);

    enb_event_ini_init(&event_ini);

    if (EnbIniParser_OpenFile(&event_ini, event_ini_path, 1) == 0) {
        enb_event_ini_close(&event_ini);
        return 0;
    }

    EnbIniParser_SelectSection(&event_ini, kEnbStr_EventObjectList, 0);
    obj_num = (s32)EnbIniParser_GetU8(&event_ini, NULL, kEnbStr_ObjectNum);
    EnbEventScriptBank_Alloc(&list->script_banks[1], obj_num, kEnbStr_TMemory_d_20);

    item_num = (s32)EnbIniParser_GetU8(&event_ini, NULL, kEnbStr_ItemNum);
    EnbEventScriptBank_Alloc(&list->script_banks[0], item_num, kEnbStr_TMemory_d_20);

    char_num = (s32)EnbIniParser_GetU8(&event_ini, NULL, kEnbStr_CharacterNum);
    EnbEventScriptBank_Alloc(&list->script_banks[2], char_num, kEnbStr_TMemory_d_20);

    total_scripts = list->script_banks[0].count + list->script_banks[1].count + list->script_banks[2].count;
    EnbDynArrayEventPtr_InitStorage(&list->sorted_scripts.storage, total_scripts);
    if (total_scripts > 0) {
        EnbDynArrayEventPtr_SetRange(
            &list->sorted_scripts,
            EnbEventScriptPtrStorage_At(&list->sorted_scripts.storage, 0),
            total_scripts);
    }

    EnbEventObjectList_ParseCategory(list, &list->script_banks[1], 1U, &event_ini, kEnbStr_Object_d);
    EnbEventObjectList_ParseCategory(list, &list->script_banks[0], 0U, &event_ini, kEnbStr_Item_d);
    EnbEventObjectList_ParseCategory(list, &list->script_banks[2], 2U, &event_ini, kEnbStr_Character_d);

    enb_event_ini_close(&event_ini);

    enb_event_ini_init(&fog_ini);
    EnbIniParser_OpenFile(&fog_ini, fog_ini_path, 1);

    EnbIniParser_SelectSection(&fog_ini, kEnbStr_FOG_INIT_DATA, 0);
    EnbEventFogLinkArray_Alloc(&list->fog_links.storage, fog_tags->count);
    if (fog_tags->count > 0) {
        EnbEventFogLinkEntry *first_link = EnbEventFogLinkStorage_At(&list->fog_links.storage, 0);

        EnbDynArrayEventFogLink_SetRange(&list->fog_links, first_link, fog_tags->count);
    }

    for (i = 0; i < fog_tags->count; i++) {
        char tag_copy[16];
        char key_buf[8];
        s32 map_id;
        s32 fog_level;
        EnbEventFogLinkEntry *dst_entry;

        CRT__strncpy(tag_copy, fog_tags->items[i].text, 15);
        *EnbStr_AdvanceBytes(tag_copy, 15) = '\0';
        map_id = enb_event_parse_map_tag_mod100(tag_copy);
        EnbEvent_FormatTag8(key_buf, kEnbStr_DocFmtPercentD, map_id);
        fog_level = (s32)EnbIniParser_GetU8(&fog_ini, NULL, key_buf);
        dst_entry = &list->fog_links.items[list->fog_links.count];
        CRT__strcpy(dst_entry->map_tag, tag_copy);
        dst_entry->fog_level = fog_level;
        list->fog_links.count += 1;
    }

    EnbDynArrayS32_ReinitWithCapacity(&list->link_keys, 0x40);
    EnbArrayStorageEventPtr_Reset(&list->link_lists, 0x40);

    for (i = 0; i < list->fog_links.count; i++) {
        s32 map_id = enb_event_parse_map_tag_mod100(list->fog_links.items[i].map_tag);
        EnbDynArrayS32 *link_arr;
        s32 *begin;
        s32 *end;
        s32 *pos;
        s32 idx;

        if (EnbIniParser_SelectSection(&fog_ini, kEnbStr_DocFmtPercentD, map_id) == 0) {
            continue;
        }
        enb_event_init_memory_arena_once();
        link_arr = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, sizeof(EnbDynArrayS32), kEnbStr_FogLinkInfo);
        if (link_arr != NULL) {
            link_arr->vtable = &kEnbDynArrayPtr_Vtable;
            link_arr->items = NULL;
            link_arr->count = 0;
            link_arr->capacity = 0;
            link_arr->storage.data = NULL;
            link_arr->storage.capacity = 0;
            link_arr->storage.owned = 0U;
        }

        EnbEventFogLinkList_LoadFromIni(link_arr, &fog_ini);

        begin = EnbDynArrayS32_BeginPtr(&list->link_keys);
        end = EnbDynArrayS32_EndPtr(&list->link_keys);
        pos = EnbAlgo_LowerBoundS32(begin, end, &map_id);
        idx = (s32)(pos - begin);
        if (pos != end && *pos == map_id) {
            *EnbDynArrayEventPtr_At(&list->link_lists, idx) = link_arr;
        } else {
            EnbDynArrayS32_InsertAtIdx(&list->link_keys, idx, &map_id);
            EnbDynArrayEventPtr_InsertAt(&list->link_lists, idx, &link_arr);
        }
        {
            EnbEventVoidPair inserted_pair;

            EnbEventPair_Init(
                &inserted_pair,
                pos,
                EnbDynArrayEventPtr_GetData(&list->link_lists) + idx);
        }
        (void)j;
    }

    enb_event_ini_close(&fog_ini);
    return 1;
}

EnbEventScriptEntry **EnbEventScriptPtr_LowerBound(
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag) {
    s32 count = (s32)(end - begin);
    s32 target_id;

    (void)unused_flag;
    if (count <= 0) {
        return begin;
    }

    target_id = (*key_ptr)->ctrl_id;
    while (count > 0) {
        s32 half = count / 2;
        EnbEventScriptEntry **mid = begin + half;

        if ((*mid)->ctrl_id < target_id) {
            begin = mid + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return begin;
}

EnbEventScriptPtrPair *EnbEventScriptPtr_EqualRange(
    EnbEventScriptPtrPair *out_pair,
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag) {
    s32 count = (s32)(end - begin);
    s32 target_id;

    if (count <= 0) {
        out_pair->first = begin;
        out_pair->second = begin;
        return out_pair;
    }

    target_id = (*key_ptr)->ctrl_id;
    while (count > 0) {
        s32 half = count / 2;
        EnbEventScriptEntry **mid = begin + half;
        s32 mid_id = (*mid)->ctrl_id;

        if (mid_id < target_id) {
            begin = mid + 1;
            count -= half + 1;
        } else if (target_id < mid_id) {
            count = half;
            end = mid;
        } else {
            EnbEventScriptEntry **upper = EnbEventScriptPtr_UpperBound(mid + 1, end, key_ptr, unused_flag);
            EnbEventScriptEntry **lower = EnbEventScriptPtr_LowerBoundAlt(begin, mid, key_ptr, unused_flag);

            out_pair->first = lower;
            out_pair->second = upper;
            return out_pair;
        }
    }
    out_pair->first = begin;
    out_pair->second = begin;
    return out_pair;
}

EnbEventScriptEntry **EnbEventScriptPtr_UpperBound(
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag) {
    s32 count = (s32)(end - begin);
    s32 target_id;

    (void)unused_flag;
    if (count <= 0) {
        return begin;
    }

    target_id = (*key_ptr)->ctrl_id;
    while (count > 0) {
        s32 half = count / 2;
        EnbEventScriptEntry **mid = begin + half;

        if (target_id < (*mid)->ctrl_id) {
            count = half;
        } else {
            begin = mid + 1;
            count -= half + 1;
        }
    }
    return begin;
}

EnbEventScriptEntry **EnbEventScriptPtr_LowerBoundAlt(
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag) {
    return EnbEventScriptPtr_LowerBound(begin, end, key_ptr, unused_flag);
}
