#include "field/stay_data_ops.h"
#include "globals.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"

/* 0x0015DC70 */
void EnbStayData_AttachDebugMenu(EnbSceneDataLoader *stay_data, EnbDebugPanel *panel) {
    static const s32 kSlotIndices[5] = { 8, 7, 2, 6, 10 };
    const char *const folder_names[5] = {
        kEnbStr_DbgMenu_Debug,
        kEnbStr_DbgMenu_PlayerHeartRate,
        kEnbStr_DbgMenu_SoundSystem,
        kEnbStr_DbgMenu_VariousParams,
        kEnbStr_DbgMenu_System,
    };
    void *raw_store = stay_data;
    EnbStayAssetStoreView *store = raw_store;
    EnbOwnedMemBuf *bufs = store->owned_bufs.data;
    EnbTweakerPropSchema *schemas = store->dbg_menus.data;
    s32 i;

    for (i = 0; i < 5; ++i) {
        s32 idx = kSlotIndices[i];
        void *folder = EnbTweakerFolder_Create(panel, folder_names[i]);
        EnbTweakerFolder_Cleanup(&schemas[idx], folder, bufs[idx].data, (s32)bufs[idx].size);
    }
}

/* 0x0015DDA0 */
void *EnbDebugDrawList_GetSlot(void *list_raw, s32 index) {
    EnbStayAssetStoreView *store = list_raw;
    EnbDebugDrawSlotView *slots;

    if ((u32)index >= (u32)store->dbg_shaders.capacity) {
        return NULL;
    }

    slots = store->dbg_shaders.data;
    return &slots[index];
}

/* 0x0015DDD0 */
void *EnbStayData_GetMapObjSlot(EnbStayAssetStoreView *store, s32 index) {
    EnbSceneLoaderBaseView *slots;

    if ((u32)index >= (u32)store->dbg_models.capacity) {
        return NULL;
    }

    slots = store->dbg_models.data;
    return &slots[index];
}

/* 0x0015DE00 */
void *EnbStayResHolder_Destroy(void *self_raw, s16 delete_flag) {
    EnbStayResHolderView *holder = self_raw;
    const void *vt_base = &kEnbMiBase_Vtable;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;

    if (holder != NULL) {
        void *tex_raw = &holder->tex_buf;
        EnbOwnedMemBuf *tex_buf = tex_raw;

        holder->vtable = kEnbStayResHolder_Vtable;
        holder->sub_b0.vtable = gEnbData_Table_145;
        EnbSceneTable7cSub_Cleanup(&holder->sub_b0);

        if (holder->region_entries.owned != 0U) {
            if (holder->region_entries.data != NULL) {
                CRT____destroy_new_array3(
                    holder->region_entries.data,
                    EnbGhostRegionEntryB_Destroy,
                    EnbMi3Obj_DeleteThunk,
                    0
                );
            }
            holder->region_entries.owned = 0U;
        }
        holder->region_entries.data = NULL;
        holder->region_entries.capacity = 0;

        holder->buf_bc.vtable = vt_cur;
        EnbOwnedMemBuf_Clear(&holder->buf_bc);

        holder->sub_b0.vtable = vt_base;
        holder->sub_40.vtable = gEnbData_Table_143;
        EnbSceneTable7c_Destroy(&holder->table_70, -1);
        EnbGhostWorldSubBase_Destroy(&holder->sub_40, 0);

        tex_buf->vtable = vt_cur;
        EnbOwnedMemBuf_Clear(tex_buf);

        if (holder->owned_bufs.owned != 0U) {
            if (holder->owned_bufs.data != NULL) {
                CRT____destroy_new_array(holder->owned_bufs.data, EnbOwnedMemBuf_Destroy);
            }
            holder->owned_bufs.owned = 0U;
        }
        holder->owned_bufs.data = NULL;
        holder->owned_bufs.capacity = 0;

        gEnbStay_ActiveResHolderPtr = NULL;
        holder->vtable = vt_base;
    }

    if (delete_flag > 0) {
        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGp_State_242);
            gEnbMemoryArena_Initialized = 1U;
        }
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, holder);
    }

    return holder;
}

/* 0x0015E000 */
void *EnbStayData_FindEntrance(EnbStayAssetStoreView *store, s32 ctrl_id) {
    if (store->doc_factory == NULL) {
        return NULL;
    }
    return EnbEventObjectList_FindScriptById(store->doc_factory, ctrl_id);
}

/* 0x0015F830 */
void *EnbSceneDataLoader_SetActive(void *loader_raw) {
    gEnbScene_ActiveDataLoader = loader_raw;
    return loader_raw;
}

/* 0x0015F840 */
void *EnbSceneResDb_SetActiveFlag(void *sub_04_raw) {
    /* Binary stores (&sub_04[-1]) 32-bit guest ptr; host stores active boolean flag matching scene_resources.c */
    gEnbScene_ActiveResourceDbFlag = (sub_04_raw != NULL) ? 1 : 0;
    return sub_04_raw;
}

/* 0x0015F860 */
void *EnbStaySlotB0_Construct(void *slot_raw) {
    EnbStaySlotB0View *slot = slot_raw;
    const void *vt_base = &kEnbMiBase_Vtable;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;

    slot->vtable = vt_base;
    slot->vtable = gEnbData_Table_145;
    slot->buf_0c.vtable = vt_cur;
    slot->buf_0c.data = NULL;
    slot->buf_0c.size = 0U;
    slot->buf_0c.owned = 0U;
    slot->data_1c = NULL;
    slot->count_20 = 0;
    slot->owned_24 = 0U;
    slot->tail_ptr = NULL;
    slot->tail_state = 0U;
    slot->header_state_a = 0U;
    slot->header_state_b = 0U;
    return slot;
}

/* 0x0015F8C0 */
void *EnbSceneNameBuf_Construct(void *buf_raw) {
    EnbSceneNameBufView *buf = buf_raw;
    const char *src = kEnbStr_Empty;

    buf->vtable = kEnbSceneLinkCursor_Vtable;
    buf->reserved_04 = 0U;
    buf->reserved_08 = 0U;
    buf->active_0c = 0U;
    strncpy(buf->text, src, 31U);
    Crt_InternalHelper_091(buf->text, 31);
    buf->text[31] = '\0';
    return buf;
}

/* 0x0015F940 */
void *EnbStayResHolder_SetActive(void *sub_04_raw) {
    u32 *words = sub_04_raw;

    gEnbStay_ActiveResHolderPtr = words - 1;
    return sub_04_raw;
}

/* 0x0015F960 */
void *EnbStayFogClut_ClearBuffer(void *clut_buf) {
    EnbStayFogClutBlockView *blk = clut_buf;

    memset(blk->first_half, 0, sizeof(blk->first_half));
    memset(blk->second_half, 0, sizeof(blk->second_half));
    return clut_buf;
}
