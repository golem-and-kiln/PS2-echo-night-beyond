#include <stdarg.h>
#include <stdio.h>
#include "field/scene_archive_init.h"
#include "globals.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"

static void enb_init_stream_slot(EnbSceneStreamSlotView *slot, const EnbSceneStreamSlotVtable *final_vt) {
    const void *vt_mi = &kEnbMiBase_Vtable;
    const void *vt_tmp = kEnbVmdTempObject_Vtable;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;
    const void *vt_buf_base = kEnbPrintOwnedBufBase_Vtable;
    const void *vt_buf_sub = kEnbPrintOwnedBufSub_Vtable;

    slot->vtable = vt_mi;
    slot->vtable = vt_tmp;
    slot->slot_array_data = 0U;
    slot->slot_array_capacity = 0U;
    slot->slot_array_owned = 0U;
    slot->pkt_array_data = 0U;
    slot->pkt_array_capacity = 0U;
    slot->pkt_array_owned = 0U;

    slot->buf_38.vtable = vt_cur;
    slot->buf_38.data = NULL;
    slot->buf_38.size = 0U;
    slot->buf_38.owned = 0U;
    slot->buf_38.vtable = vt_buf_base;
    slot->buf_38.vtable = vt_buf_sub;

    slot->pkt_list_data = 0U;
    slot->pkt_list_capacity = 0U;
    slot->pkt_list_owned = 0U;
    EnbVmd_InitDefaultRenderOpts(slot->render_opts);
    slot->slot_enabled = 1U;
    slot->vtable->init_slot(slot);
    if (final_vt != NULL) {
        slot->vtable = final_vt;
    }
}

static void *enb_destroy_vmd_stream_slot(void *self_raw, const void *leaf_vt, s16 delete_flag) {
    EnbSceneStreamSlotView *slot = self_raw;

    if (slot != NULL) {
        const void *vt_tmp = kEnbVmdTempObject_Vtable;
        slot->vtable = leaf_vt;
        slot->vtable = vt_tmp;
        EnbVmdMeshPktList_Destroy(&slot->pkt_list_data, -1);
        EnbPrintOwnedBufSub_Destroy(&slot->buf_38, -1);
        EnbVmdMeshPktArray_Destroy(&slot->pkt_array_data, -1);
        EnbMi3Obj_BaseDestroy(slot, 0);
    }

    if (delete_flag > 0) {
        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGp_State_242);
            gEnbMemoryArena_Initialized = 1U;
        }
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, slot);
    }

    return slot;
}

static void enb_init_empty_buf_array(EnbStayTypedBufArrayView *arr, const void *base_vt, const void *leaf_vt) {
    arr->vtable = base_vt;
    arr->vtable = leaf_vt;
    arr->items = NULL;
    arr->count = 0;
    arr->owned = 0U;
}

static void *enb_destroy_base_buf_slot(void *self_raw, const void *base_vt, s16 delete_flag) {
    EnbStayTypedBufArrayView *arr = self_raw;

    if ((arr != NULL) && (delete_flag > 0)) {
        arr->vtable = base_vt;
        EnbMemoryArena_DeleteArray(arr);
    }
    return arr;
}

static void enb_format_alloc_tag(char *out_buf, const char *fmt, va_list ap) {
    strncpy(out_buf, kEnbStr_Empty, 31U);
    Crt_InternalHelper_091(out_buf, 31);
    out_buf[31] = '\0';

    if (fmt != NULL) {
        vsnprintf(out_buf, 32U, fmt, ap);
        Crt_InternalHelper_091(out_buf, 31);
        out_buf[31] = '\0';
    } else {
        Crt_InternalHelper_091(out_buf, 0);
        out_buf[0] = '\0';
    }
}

/* 0x0015ED80 */
void *EnbSceneArchive_Construct(void *loader_raw) {
    static EnbOwnedMemBuf *const kUnusedMemSentinel = NULL;
    const void *const slot_vtables[8] = {
        NULL,
        &kEnbVmdAltObject_Vtable,
        NULL,
        kEnbVmdStreamSlotAlt3_Vtable,
        &kEnbVmdMapObject_Vtable,
        kEnbVmdAltMesh_Vtable,
        &kEnbVmdObject_Vtable,
        kEnbVmdStreamSlotMain_Vtable,
    };
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;
    const void *vt_mi = &kEnbMiBase_Vtable;
    EnbSceneLoaderBaseView *loader = loader_raw;
    void *raw_ani = &loader->ani_48;
    s32 i;

    (void)kUnusedMemSentinel;
    loader->vtable = vt_mi;
    loader->vtable = &kEnbSceneDataLoader_BaseVtable;

    for (i = 0; i < 4; ++i) {
        loader->base_bufs[i].vtable = vt_cur;
        loader->base_bufs[i].data = NULL;
        loader->base_bufs[i].size = 0U;
        loader->base_bufs[i].owned = 0U;
    }

    loader->empty_hit_hdr = &gEnbHit_DefaultEmptyHeader;
    loader->ani_48.vtable = vt_mi;
    loader->ani_48.vtable = kEnbSceneArchive_Vtable;
    loader->ani_48.motion_slot_word_a = 0U;
    loader->ani_48.motion_slot_word_b = 0U;
    loader->ani_48.cim_count = 0U;
    loader->ani_48.group_masks_word = 0U;
    loader->ani_48.group_mask_count = 0U;
    loader->ani_48.clip_entries_word = 0U;
    loader->ani_48.clip_count = 0U;
    loader->ani_48.plpm_table_word = 0U;
    loader->ani_48.plpm_count = 0U;
    EnbMi2AniFile_ResetChunkRefs(raw_ani);

    loader->sub_98 = 0U;
    loader->sub_9c = 0U;
    loader->sub_a0 = 0U;
    loader->sub_a4 = 0U;

    loader->buf_a8.vtable = vt_cur;
    loader->buf_a8.data = NULL;
    loader->buf_a8.size = 0U;
    loader->buf_a8.owned = 0U;

    for (i = 0; i < 4; ++i) {
        loader->res_refs[i].res_data = &gEnbModel_EmptyResSentinel;
        loader->res_refs[i].state = 0U;
        loader->res_refs[i].active = 1U;
    }

    for (i = 0; i < 8; ++i) {
        enb_init_stream_slot(&loader->stream_slots[i], slot_vtables[i]);
    }

    loader->stream_state = 0U;
    return loader;
}

/* 0x0015F3B0 */
void *EnbSceneStreamSlot_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_vmd_stream_slot(self_raw, kEnbVmdStreamSlotMain_Vtable, delete_flag);
}

/* 0x0015F4A0 */
void *EnbSceneStreamSlotAlt1_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_vmd_stream_slot(self_raw, &kEnbVmdObject_Vtable, delete_flag);
}

/* 0x0015F590 */
void *EnbSceneStreamSlotAlt2_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_vmd_stream_slot(self_raw, kEnbVmdAltMesh_Vtable, delete_flag);
}

/* 0x0015F680 */
void *EnbSceneStreamSlotAlt4_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_vmd_stream_slot(self_raw, kEnbVmdStreamSlotAlt3_Vtable, delete_flag);
}

/* 0x0015F740 */
void *EnbSceneStreamSlotAlt6_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_vmd_stream_slot(self_raw, &kEnbVmdAltObject_Vtable, delete_flag);
}

/* 0x0015F9A0 */
void *EnbDocPoseMap_Construct(void *pair_raw) {
    EnbStayDualArrayPairView *pair = pair_raw;

    enb_init_empty_buf_array(&pair->primary, kEnbDocDynArrayBase_Vtable, kEnbDocDynArray_Vtable);
    enb_init_empty_buf_array(&pair->secondary, kEnbDocPoseArrayBase_Vtable, kEnbDocPoseArray_Vtable);
    return pair;
}

/* 0x0015FA10 */
void *EnbDocKeyMap_Construct(void *pair_raw) {
    EnbStayDualArrayPairView *pair = pair_raw;

    enb_init_empty_buf_array(&pair->primary, kEnbDocDynArrayBase_Vtable, kEnbDocDynArray_Vtable);
    enb_init_empty_buf_array(&pair->secondary, &kEnbArrayStorageName32_Vtable, &kEnbDynArrayPtr_Vtable);
    return pair;
}

/* 0x0015FA80 */
void *EnbDocGridSet_Construct(void *grid_raw) {
    EnbDocGridSetView *grid = grid_raw;

    grid->vtable = kEnbMapGridSet_Vtable;
    grid->slot_vtable = kEnbMapGridSlot_Vtable;
    grid->slot_items = &grid->slot_vtable + 4;
    grid->slot_count = 0;
    grid->slot_capacity = 32;
    grid->slot_vtable = kEnbMapGridLayer_Vtable;
    return grid;
}

/* 0x0015FAD0 */
void *EnbDocDynArrayPair_Construct(void *pair_raw) {
    EnbStayDualArrayPairView *pair = pair_raw;

    enb_init_empty_buf_array(&pair->primary, kEnbDocDynArrayBase_Vtable, kEnbDocDynArray_Vtable);
    enb_init_empty_buf_array(&pair->secondary, kEnbStayPtrBufBase_Vtable, kEnbStayPtrBufSub_Vtable);
    return pair;
}

/* 0x0015FB40 */
void *EnbDocDynArrayPair_Destroy(void *self_raw, s16 delete_flag) {
    EnbStayTypedBufArrayView *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = kEnbStayPtrBufSub_Vtable;
        if (arr->owned != 0U) {
            EnbMemoryArena_Delete(arr->items);
            arr->owned = 0U;
        }
        arr->items = NULL;
        arr->count = 0;

        if (arr->owned != 0U) {
            EnbMemoryArena_Delete(arr->items);
            arr->owned = 0U;
        }
        arr->items = NULL;
        arr->count = 0;
        arr->vtable = kEnbStayPtrBufBase_Vtable;
    }

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(arr);
    }

    return arr;
}

/* 0x0015FBF0 */
void *EnbDocDynArrayBase_ResetVtable(void *self_raw, s16 delete_flag) {
    return enb_destroy_base_buf_slot(self_raw, kEnbStayPtrBufBase_Vtable, delete_flag);
}

/* 0x0015FC40 */
void *EnbStayOwnedBufSub_Construct(void *self_raw) {
    EnbStayTypedBufArrayView *arr = self_raw;

    enb_init_empty_buf_array(arr, kEnbStayOwnedBufBase_Vtable, kEnbStayOwnedBufSub_Vtable);
    return arr;
}

/* 0x0015FC80 */
void *EnbStayOwnedBufBase_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_base_buf_slot(self_raw, kEnbStayOwnedBufBase_Vtable, delete_flag);
}

/* 0x0015FCD0 */
void *EnbStayDataNodeList_Construct(void *self_raw) {
    EnbStayTypedBufArrayView *arr = self_raw;

    enb_init_empty_buf_array(arr, kEnbStayDataNodeBase_Vtable, kEnbStayDataNodeArray_Vtable);
    return arr;
}

/* 0x0015FD10 */
void *EnbStayDataNodeBase_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_base_buf_slot(self_raw, kEnbStayDataNodeBase_Vtable, delete_flag);
}

/* 0x0015FD60 */
void *EnbArrayStorage_ConstructZero9(void *arr_raw) {
    EnbArrayStorage *arr = arr_raw;

    arr->data = NULL;
    arr->capacity = 0;
    arr->owned = 0U;
    return arr;
}

/* 0x0015FD80 */
s32 EnbDebugShaderArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            void *raw_data = storage->data;
            EnbNewArrayHeader *hdr = raw_data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }

    storage->data = NULL;
    storage->capacity = 0;
    if (count > 0) {
        void *mem;
        va_start(ap, fmt);
        enb_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGp_State_242);
            gEnbMemoryArena_Initialized = 1U;
        }
        mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, (count * 0x18) + 0x10, tag_buf);
        storage->data = CRT____construct_new_array(
            mem,
            EnbDebugShaderEntry_Construct,
            EnbSceneLoaderSubObj_Destroy,
            0x18U,
            (u32)count
        );
        storage->capacity = count;
        storage->owned = 1U;
    }

    return (storage->data != NULL) ? 1 : 0;
}

/* 0x0015FF60 */
void *EnbDebugShaderEntry_Construct(void *entry_raw) {
    EnbDebugDrawSlotView *entry = entry_raw;

    entry->vtable = &kEnbMiBase_Vtable;
    entry->vtable = kEnbSceneLoaderSubObj_Vtable;
    EnbSceneLoaderSubObj_InitZero(entry);
    return entry;
}

/* 0x0015FFA0 */
s32 EnbMapEnvLayer_LoadCharaModels(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            void *raw_data = storage->data;
            EnbNewArrayHeader *hdr = raw_data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }

    storage->data = NULL;
    storage->capacity = 0;
    if (count > 0) {
        void *mem;
        va_start(ap, fmt);
        enb_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGp_State_242);
            gEnbMemoryArena_Initialized = 1U;
        }
        mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, (count * 0x96C) + 0x10, tag_buf);
        storage->data = CRT____construct_new_array(
            mem,
            EnbSceneArchive_Construct,
            EnbSceneDataLoader_BaseCleanupDestroy,
            0x96CU,
            (u32)count
        );
        storage->capacity = count;
        storage->owned = 1U;
    }

    return (storage->data != NULL) ? 1 : 0;
}
