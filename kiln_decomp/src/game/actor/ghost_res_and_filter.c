#include "actor/ghost_res_and_filter.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include <string.h>

extern void *EnbMemoryArena_Destroy(void *self_raw, s16 delete_flag);

static EnbGhostResEntryObj *EnbGhostResManager_FindEntry(const EnbGhostResManagerView *mgr, const char *res_name) {
    s32 i;

    for (i = 0; i < mgr->count_0c; i++) {
        EnbGhostResEntryObj *entry = mgr->entries_08[i];
        if (entry != NULL && strcmp(res_name, entry->name_ebc) == 0) {
            return entry;
        }
    }
    return NULL;
}

static void EnbGhostResManager_EnsureArena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_640);
        gEnbMemoryArena_Initialized = 1U;
    }
}

/* 0x00236640 */
void EnbGhostResManager_Init(void *res_mgr) {
    EnbGhostResManagerView *mgr = (EnbGhostResManagerView *)res_mgr;
    mgr->count_0c = 0;
}

/* 0x00236650 */
void EnbGhostResManager_UnloadByName(void *res_mgr, const char *res_name) {
    EnbGhostResManagerView *mgr = (EnbGhostResManagerView *)res_mgr;
    EnbGhostResEntryObj *found = EnbGhostResManager_FindEntry(mgr, res_name);
    s32 idx;

    if (found == NULL) {
        return;
    }

    found->ref_count_edc -= 1;
    if (found->ref_count_edc != 0) {
        return;
    }

    for (idx = 0; idx < mgr->count_0c; idx++) {
        if (mgr->entries_08[idx] == found) {
            break;
        }
    }

    EnbGhostRes_EraseSlotAt(&mgr->list_vtable_04, idx);
    if (found != NULL) {
        found->vtable->destroy(found, 1);
    }
}

/* 0x002367A0 */
void *EnbGhostResManager_DestroyEntry(void *entry_raw, s16 delete_flag) {
    EnbGhostResEntryObj *entry = (EnbGhostResEntryObj *)entry_raw;

    if (entry != NULL) {
        entry->vtable = (const EnbGhostResEntryVtable *)gEnbData_Table_527;
        entry->group_vtable_08->cleanup_slot(&entry->group_vtable_08);

        entry->stay_buf_vtable_eac = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)&entry->stay_buf_vtable_eac);

        entry->group_vtable_08 = (const EnbGhostResGroupVtable *)kEnbGhostRenderGroup_Vtable;
        entry->group_vtable_08->cleanup_slot(&entry->group_vtable_08);

        EnbGhostVmdEffect_Destroy(entry->vmd_effect_d98, -1);
        EnbSceneVmdEffectObj_Destroy(entry->scene_vmd_c10, -1);
        EnbGhostVmdEffect_Destroy(entry->vmd_effect_b00, -1);
        EnbSceneVmdEffectObj_Destroy(entry->scene_vmd_978, -1);
        EnbSceneDataLoader_BaseCleanupDestroy(&entry->group_vtable_08, 0);
        entry->vtable = (const EnbGhostResEntryVtable *)&kEnbMiBase_Vtable;
    }

    if (delete_flag > 0) {
        EnbGhostResManager_EnsureArena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, entry);
    }

    return entry;
}

/* 0x002368F0 */
void *EnbGhostResManager_LoadByName(void *res_mgr, const char *res_name) {
    EnbGhostResManagerView *mgr = (EnbGhostResManagerView *)res_mgr;
    EnbGhostResEntryObj *existing = EnbGhostResManager_FindEntry(mgr, res_name);
    EnbGhostResEntryObj *entry;
    char path_buf[0x100];
    const char *formatted_path;

    if (existing != NULL) {
        existing->ref_count_edc += 1;
        return existing;
    }

    if (mgr->count_0c >= mgr->capacity_10) {
        return NULL;
    }

    EnbGhostResManager_EnsureArena();
    entry = (EnbGhostResEntryObj *)EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 0U, 0xEE0, kEnbStr_CGhostResource);
    if (entry != NULL) {
        EnbApp_SetMiBaseVtable(entry);
        entry->vtable = (const EnbGhostResEntryVtable *)gEnbData_Table_527;
        EnbGhostRenderGroup_Construct(&entry->group_vtable_08);
        EnbStayMemBuf_Init(&entry->stay_buf_tag_ea8);
        EnbName32_InitEmpty((EnbName32 *)entry->name_ebc);
        EnbGhostResEntry_ResetNameAndRef(entry);
    }

    entry->group_vtable_08->cleanup_slot(&entry->group_vtable_08);
    CRT__strcpy(entry->name_ebc, res_name);
    formatted_path = EnbPathStatic_Format(path_buf, 1, kEnbStr_char_ene_s_s_mlt, res_name, res_name);
    entry->group_vtable_08->load_path(&entry->group_vtable_08, formatted_path);
    entry->ref_count_edc += 1;

    mgr->entries_08[mgr->count_0c] = entry;
    mgr->count_0c += 1;
    return entry;
}

/* 0x00236AF0 */
void EnbGhostResManager_Cleanup(void *res_mgr) {
    EnbGhostResManagerView *mgr = (EnbGhostResManagerView *)res_mgr;
    s32 i;

    for (i = 0; i < mgr->count_0c; i++) {
        EnbGhostResEntryObj *entry = mgr->entries_08[i];
        if (entry != NULL) {
            entry->vtable->destroy(entry, 1);
        }
    }
    mgr->count_0c = 0;
}

/* 0x00236B70 */
void EnbGhostResEntry_ResetNameAndRef(void *entry_raw) {
    EnbGhostResEntryObj *entry = (EnbGhostResEntryObj *)entry_raw;
    char *nul_slot = (char *)Crt_InternalHelper_091(entry->name_ebc, 0);

    *nul_slot = '\0';
    entry->ref_count_edc = 0;
}

/* 0x00236BB0 */
void *EnbGhostRes_EraseSlotAt(void *list_raw, s32 index) {
    EnbGhostResArrayView *list = (EnbGhostResArrayView *)list_raw;
    s32 i;

    if (list->count_08 <= 0) {
        return &list->items_04[list->count_08];
    }

    list->count_08 -= 1;
    for (i = index; i < list->count_08; i++) {
        list->items_04[i] = list->items_04[i + 1];
    }
    return &list->items_04[index];
}

/* 0x00236C30 */
void EnbGhostFilterSlot_Release(void *slot_raw) {
    EnbGhostFilterSlotView *slot = (EnbGhostFilterSlotView *)slot_raw;
    slot->state_00 = 2U;
}

/* 0x00236C40 */
s32 EnbGhostFilterSlot_Apply(void *slot_raw, void *target, f32 duration) {
    EnbGhostFilterSlotView *slot = (EnbGhostFilterSlotView *)slot_raw;
    EnbGhostFilterTargetObj *target_obj = (EnbGhostFilterTargetObj *)target;
    s32 raw_res;
    u8 res;

    if (slot->state_00 != 0U) {
        return 2;
    }

    slot->state_00 = 1U;
    do {
        s32 prev_status = slot->step_status_3c;
        raw_res = target_obj->vtable->step(target_obj, &slot->cur_word_04, duration);
        res = (u8)raw_res;

        if (res == 4U || res == 2U) {
            slot->state_00 = 2U;
        } else if (res == 1U) {
            slot->cur_word_04 = *slot->stream_ptr_0c;
            slot->stream_ptr_0c += 1;
            slot->step_status_3c = 0;
            slot->sub_timer_40 = 0.0f;
            slot->total_timer_44 = 0.0f;
        } else if (res == 0U) {
            if (slot->step_status_3c == prev_status) {
                slot->sub_timer_40 += duration;
            }
            slot->total_timer_44 += duration;
        }
    } while (res == 1U);

    if (slot->state_00 == 1U) {
        slot->state_00 = 0U;
    }
    return raw_res;
}

/* 0x00236D80 */
void *EnbGhostFilterSlot_BindHandle(void *slot_raw) {
    EnbGhostFilterSlotView *slot = (EnbGhostFilterSlotView *)slot_raw;
    slot->state_00 = 2U;
    return slot;
}

/* 0x00236D90 */
void EnbGhostFilterSlot_SetTarget(void *slot_raw, void *target) {
    EnbGhostFilterSlotView *slot = (EnbGhostFilterSlotView *)slot_raw;
    const EnbGhostFilterTargetDesc *desc = (const EnbGhostFilterTargetDesc *)target;

    slot->table_word_08 = desc->table_word_00;
    slot->stream_ptr_0c = desc->stream_04;
    slot->buf_begin_10 = slot->inline_buf_1c;
    slot->buf_end_14 = &slot->inline_buf_1c[8];
    slot->buf_cur_18 = slot->buf_end_14;
    slot->cur_word_04 = *slot->stream_ptr_0c;
    slot->stream_ptr_0c += 1;
    slot->step_status_3c = 0;
    slot->sub_timer_40 = 0.0f;
    slot->total_timer_44 = 0.0f;
    slot->state_00 = 0U;
}

/* 0x00236DE0 */
void EnbGhostFilterSlot_Reset(void *slot_raw) {
    EnbGhostFilterSlotView *slot = (EnbGhostFilterSlotView *)slot_raw;
    slot->state_00 = 2U;
}
