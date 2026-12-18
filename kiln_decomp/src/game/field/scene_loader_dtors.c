/* Scene loader, VMD packet/object, and stay-data sub-object destructors. */

#include "field/scene_loader_dtors.h"

#include "game_protos.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_scene_free_arena_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_scene_set_vtable(void *obj_raw, const void *vt) {
    EnbBaseSceneObject *obj = obj_raw;
    obj->vtable_address = vt;
}

static void enb_scene_clear_owned_buf(EnbOwnedMemBuf *buf) {
    enb_scene_set_vtable(buf, kEnbSceneLinkCursor_Vtable);
    EnbOwnedMemBuf_Clear(buf);
}

static void enb_scene_destroy_array_raw(EnbArrayStorage *arr, s16 delete_flag) {
    if (arr != NULL) {
        if (arr->owned != 0U) {
            EnbMemoryArena_Delete(arr->data);
            arr->owned = 0U;
        }
        arr->data = NULL;
        arr->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
}

/* 0x00134040 */
void *EnbStaySubObjA_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array3(arr->data, EnbSceneDataLoader_BaseCleanupDestroy, EnbMi3Obj_DeleteThunk, 0);
            arr->owned = 0U;
        }
        arr->data = NULL;
        arr->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x001340C0 */
void *EnbSceneDataLoader_BaseCleanupDestroy(void *self_raw, s16 delete_flag) {
    EnbSceneLoaderBaseObj *loader = self_raw;

    if (loader != NULL) {
        loader->base_vtable = &kEnbSceneDataLoader_BaseVtable;
        loader->base_vtable->cleanup(loader);

        loader->stream_slots[7].vtable = kEnbVmdStreamSlotMain_Vtable;
        EnbVmdObject_Destroy(&loader->stream_slots[7], 0);

        loader->stream_slots[6].vtable = &kEnbVmdObject_Vtable;
        EnbVmdObject_Destroy(&loader->stream_slots[6], 0);

        loader->stream_slots[5].vtable = kEnbVmdAltMesh_Vtable;
        EnbVmdObject_Destroy(&loader->stream_slots[5], 0);

        loader->stream_slots[4].vtable = &kEnbVmdMapObject_Vtable;
        EnbVmdObject_Destroy(&loader->stream_slots[4], 0);

        loader->stream_slots[3].vtable = kEnbVmdStreamSlotAlt3_Vtable;
        EnbSceneStreamSlotAlt3_Destroy(&loader->stream_slots[3], 0);

        loader->stream_slots[2].vtable = kEnbVmdTempObject_Vtable;
        EnbVmdMeshPktList_Destroy(&loader->stream_slots[2].ctrl.mesh_packets, -1);
        EnbPrintOwnedBufSub_Destroy(&loader->stream_slots[2].ctrl.scratch_buf_38, -1);
        EnbVmdMeshPktArray_Destroy(&loader->stream_slots[2].ctrl.bone_matrices, -1);
        EnbMi3Obj_BaseDestroy(&loader->stream_slots[2], 0);

        loader->stream_slots[1].vtable = &kEnbVmdAltObject_Vtable;
        EnbVmdObject_Destroy(&loader->stream_slots[1], 0);

        loader->stream_slots[0].vtable = kEnbVmdTempObject_Vtable;
        EnbVmdMeshPktList_Destroy(&loader->stream_slots[0].ctrl.mesh_packets, -1);
        EnbPrintOwnedBufSub_Destroy(&loader->stream_slots[0].ctrl.scratch_buf_38, -1);
        EnbVmdMeshPktArray_Destroy(&loader->stream_slots[0].ctrl.bone_matrices, -1);
        EnbMi3Obj_BaseDestroy(&loader->stream_slots[0], 0);

        enb_scene_clear_owned_buf(&loader->sub_table_7c.res_buf);
        if (loader->sub_table_7c.res_array.owned != 0U) {
            CRT____destroy_new_array3(loader->sub_table_7c.res_array.data,
                                      EnbSceneResourceEntry_Destroy,
                                      EnbMi3Obj_DeleteThunk,
                                      0);
            loader->sub_table_7c.res_array.owned = 0U;
        }
        loader->sub_table_7c.res_array.data = NULL;
        loader->sub_table_7c.res_array.capacity = 0;

        loader->sub_archive_4c.vtable = kEnbSceneArchive_Vtable;
        {
            void *arch_sub = &loader->sub_archive_4c;
            EnbMi2AniFile_ClearChunkRefs(arch_sub);
        }
        loader->sub_archive_4c.vtable = &kEnbMiBase_Vtable;

        enb_scene_clear_owned_buf(&loader->base_buf_38);
        enb_scene_clear_owned_buf(&loader->base_buf_28);
        enb_scene_clear_owned_buf(&loader->base_buf_18);
        enb_scene_clear_owned_buf(&loader->base_buf_08);

        loader->base_vtable_raw = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_free_arena_slot0(loader);
        }
    }
    return loader;
}

/* 0x001343D0 */
void *EnbVmdMeshPktArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    enb_scene_destroy_array_raw(arr, delete_flag);
    return arr;
}

/* 0x00134440 */
void *EnbVmdMeshPktList_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array3(arr->data, EnbVmdMeshPacket_DestroyElem, EnbMi3Obj_DeleteThunk, 0);
            arr->owned = 0U;
        }
        arr->data = NULL;
        arr->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x001344C0 */
void EnbVmdMeshPacket_DestroyElem(void *elem, s16 delete_flag) {
    EnbVmdMeshPacket *pkt = elem;

    if (pkt != NULL) {
        pkt->vtable = kEnbVmdSortHead_Vtable;
        if (pkt->owned != 0U) {
            CRT____destroy_new_array3(pkt->sort_packets, EnbVmdSortPacket_DtorElem, EnbMi3Obj_DeleteThunk, 0);
            pkt->owned = 0U;
        }
        pkt->sort_packets = NULL;
        pkt->sort_count = 0;
        pkt->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_free_arena_slot0(pkt);
        }
    }
}

/* 0x001345C0 */
void EnbVmdSortPacket_DtorElem(void *elem, s16 delete_flag) {
    EnbVmdSortPacket *pkt = elem;

    if (pkt != NULL) {
        pkt->vtable = kEnbVmdSortPacket_Vtable;
        pkt->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_free_arena_slot0(pkt);
        }
    }
}

/* 0x00134670 */
void *EnbSceneStreamSlotAlt3_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneVmdSlot *slot = self_raw;

    if (slot != NULL) {
        slot->vtable = &kEnbVmdMapObject_Vtable;
        slot->vtable = kEnbVmdTempObject_Vtable;
        EnbVmdMeshPktList_Destroy(&slot->ctrl.mesh_packets, -1);
        EnbPrintOwnedBufSub_Destroy(&slot->ctrl.scratch_buf_38, -1);
        EnbVmdMeshPktArray_Destroy(&slot->ctrl.bone_matrices, -1);
        EnbMi3Obj_BaseDestroy(slot, 0);
        if (delete_flag > 0) {
            enb_scene_free_arena_slot0(slot);
        }
    }
    return slot;
}

/* 0x00134760 */
void *EnbVmdObject_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneVmdSlot *slot = self_raw;

    if (slot != NULL) {
        slot->vtable = kEnbVmdTempObject_Vtable;
        if (slot->ctrl.owned_mesh_packets != 0U) {
            CRT____destroy_new_array3(slot->ctrl.mesh_packets, EnbVmdMeshPacket_DestroyElem, EnbMi3Obj_DeleteThunk, 0);
            slot->ctrl.owned_mesh_packets = 0U;
        }
        slot->ctrl.mesh_packets = NULL;
        slot->ctrl.mesh_packet_count = 0;

        enb_scene_set_vtable(&slot->ctrl.scratch_buf_38, kEnbPrintOwnedBufSub_Vtable);
        enb_scene_set_vtable(&slot->ctrl.scratch_buf_38, kEnbPrintOwnedBufBase_Vtable);
        EnbOwnedMemBuf_Clear(&slot->ctrl.scratch_buf_38);
        enb_scene_clear_owned_buf(&slot->ctrl.scratch_buf_38);

        if (slot->ctrl.owned_bones != 0U) {
            EnbMemoryArena_Delete(slot->ctrl.bone_matrices);
            slot->ctrl.owned_bones = 0U;
        }
        slot->ctrl.bone_matrices = NULL;
        slot->ctrl.bone_count = 0;

        slot->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_free_arena_slot0(slot);
        }
    }
    return slot;
}

/* 0x001348D0 */
void *EnbStaySubObjB_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array3(arr->data, EnbSceneLoaderSubObj_Destroy, EnbMi3Obj_DeleteThunk, 0);
            arr->owned = 0U;
        }
        arr->data = NULL;
        arr->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x00134950 */
void *EnbSceneLoaderSubObj_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneLoaderSubObj *sub = self_raw;

    if (sub != NULL) {
        sub->vtable = kEnbSceneLoaderSubObj_Vtable;
        sub->ops->cleanup(sub);
        sub->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_free_arena_slot0(sub);
        }
    }
    return sub;
}

/* 0x00134A20 */
void *EnbStaySubObjC_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array(arr->data, EnbGhostHandleSlot_Destroy);
            arr->owned = 0U;
        }
        arr->data = NULL;
        arr->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x00134AA0 */
void *EnbGhostHandleSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbStayDataEntry *slot = self_raw;

    if (slot != NULL) {
        EnbTweakerPropSchema_ResetState(slot);
        enb_scene_clear_owned_buf(&slot->buffer);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(slot);
        }
    }
    return slot;
}

/* 0x001371D0 */
void *EnbSceneArchive4c_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneArchiveObj *arch = self_raw;

    if (arch != NULL) {
        arch->vtable = kEnbSceneArchive_Vtable;
        EnbMi2AniFile_ClearChunkRefs(self_raw);
        arch->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_free_arena_slot0(arch);
        }
    }
    return arch;
}

/* 0x00137290 */
void *EnbSceneArchiveBuf_Destroy(void *self_raw, s16 delete_flag) {
    EnbOwnedMemBuf *buf = self_raw;

    if (buf != NULL) {
        enb_scene_set_vtable(buf, kEnbSceneManifestEntry_Vtable);
        EnbOwnedMemBuf_Clear(buf);
        enb_scene_clear_owned_buf(buf);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(buf);
        }
    }
    return buf;
}
