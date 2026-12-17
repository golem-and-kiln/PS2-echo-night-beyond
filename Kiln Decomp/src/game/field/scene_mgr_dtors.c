/* Scene manager A/B destructors, StayDataSet destructor, and helper node dtors. */

#include "field/scene_mgr_dtors.h"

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

static void enb_mgr_free_arena_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_mgr_set_vtable(void *obj_raw, const void *vt) {
    EnbBaseSceneObject *obj = obj_raw;
    obj->vtable_address = vt;
}

static void enb_stay_clear_buf(EnbOwnedMemBuf *buf) {
    enb_mgr_set_vtable(buf, kEnbSceneLinkCursor_Vtable);
    EnbOwnedMemBuf_Clear(buf);
}

/* 0x00135830 */
void *EnbSceneMgrB_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneMgrB *mgr = self_raw;

    if (mgr != NULL) {
        enb_mgr_set_vtable(mgr, kEnbSceneMgrB_DerivedVtable);
        mgr->sub_vtable_14 = kEnbSceneMgrB_SubDerivedVtable;
        mgr->sub_vtable_14 = kEnbSceneMgrB_SubBaseVtable;
        enb_mgr_set_vtable(mgr, kEnbSceneMgrB_Vtable);
        if (delete_flag > 0) {
            enb_mgr_free_arena_slot0(mgr);
        }
    }
    return mgr;
}

/* 0x00135910 */
void *EnbSceneMgrB_SubDerivedDestroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbSceneMgrB_SubDerivedVtable;
        obj->vtable_address = kEnbSceneMgrB_SubBaseVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00135970 */
void *EnbSceneMgrB_SubBaseDestroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbSceneMgrB_SubBaseVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x001359C0 */
void *EnbSceneMgrB_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbSceneMgrB_Vtable;
        if (delete_flag > 0) {
            enb_mgr_free_arena_slot0(obj);
        }
    }
    return obj;
}

/* 0x00135A60 */
void *EnbSceneMgrA_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneMgrA *mgr = self_raw;

    if (mgr != NULL) {
        enb_mgr_set_vtable(mgr, kEnbSceneMgrA_BaseVtable);
        mgr->sub_vtable_04 = kEnbSceneMgrA_SubVtable;
        mgr->sub_60 = kEnbStayNodeSub_Vtable;
        mgr->sub_60 = kEnbStayNodeBase_Vtable;
        mgr->sub_10 = kEnbStayEntrySub_Vtable;
        mgr->sub_10 = kEnbStayEntryBase_Vtable;
        enb_mgr_set_vtable(mgr, kEnbSceneMgrA_Vtable);
        mgr->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems(mgr, 0);
        if (delete_flag > 0) {
            enb_mgr_free_arena_slot0(mgr);
        }
    }
    return mgr;
}

/* 0x00135B90 */
void *EnbStayNodeSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayNodeSub_Vtable;
        obj->vtable_address = kEnbStayNodeBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00135BF0 */
void *EnbStayNodeBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayNodeBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00135C40 */
void *EnbStayEntrySub_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayEntrySub_Vtable;
        obj->vtable_address = kEnbStayEntryBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00135CA0 */
void *EnbStayEntryBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayEntryBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00135CF0 */
void *EnbSceneMgrA_ExtDestroy(void *self_raw, s16 delete_flag) {
    EnbSceneMgrA *mgr = self_raw;

    if (mgr != NULL) {
        enb_mgr_set_vtable(mgr, kEnbSceneMgrA_Vtable);
        mgr->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems(mgr, 0);
        if (delete_flag > 0) {
            enb_mgr_free_arena_slot0(mgr);
        }
    }
    return mgr;
}

/* 0x00136230 */
void *EnbStayDataSet_Destroy(void *self_raw, s16 delete_flag) {
    EnbStayDataSetObj *stay = self_raw;

    if (stay != NULL) {
        stay->vtable = kEnbStayDataSet_Vtable;

        if (stay->sub_bc8.owned != 0U) {
            CRT____destroy_new_array(stay->sub_bc8.data, EnbGhostHandleSlot_Destroy);
            stay->sub_bc8.owned = 0U;
        }
        stay->sub_bc8.data = NULL;
        stay->sub_bc8.capacity = 0;

        if (stay->sub_bbc.owned != 0U) {
            CRT____destroy_new_array3(stay->sub_bbc.data, EnbSceneLoaderSubObj_Destroy, EnbMi3Obj_DeleteThunk, 0);
            stay->sub_bbc.owned = 0U;
        }
        stay->sub_bbc.data = NULL;
        stay->sub_bbc.capacity = 0;

        if (stay->sub_bb0.owned != 0U) {
            CRT____destroy_new_array3(stay->sub_bb0.data,
                                      EnbSceneDataLoader_BaseCleanupDestroy,
                                      EnbMi3Obj_DeleteThunk,
                                      0);
            stay->sub_bb0.owned = 0U;
        }
        stay->sub_bb0.data = NULL;
        stay->sub_bb0.capacity = 0;

        enb_stay_clear_buf(&stay->work_buf);
        enb_stay_clear_buf(&stay->stay_node.mem_buf);

        if (stay->manifest_entries.owned != 0U) {
            CRT____destroy_new_array(stay->manifest_entries.data, EnbSceneManifestEntry_Destroy);
            stay->manifest_entries.owned = 0U;
        }
        stay->manifest_entries.data = NULL;
        stay->manifest_entries.capacity = 0;

        if (stay->scene_ids.owned != 0U) {
            CRT____destroy_new_array(stay->scene_ids.data, EnbSceneIdEntry_Destroy);
            stay->scene_ids.owned = 0U;
        }
        stay->scene_ids.data = NULL;
        stay->scene_ids.capacity = 0;

        if (stay->resource_entries.owned != 0U) {
            CRT____destroy_new_array3(stay->resource_entries.data,
                                      EnbSceneResourceEntry_Destroy,
                                      EnbMi3Obj_DeleteThunk,
                                      0);
            stay->resource_entries.owned = 0U;
        }
        stay->resource_entries.data = NULL;
        stay->resource_entries.capacity = 0;

        if (stay->owned_bufs.owned != 0U) {
            CRT____destroy_new_array(stay->owned_bufs.data, EnbOwnedMemBuf_Destroy);
            stay->owned_bufs.owned = 0U;
        }
        stay->owned_bufs.data = NULL;
        stay->owned_bufs.capacity = 0;

        gEnbScene_DefaultEnvRootPtr = NULL;
        stay->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_mgr_free_arena_slot0(stay);
        }
    }
    return stay;
}

/* 0x001364E0 */
void *EnbStayListDerived_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayListDerived_Vtable;
        obj->vtable_address = kEnbStayDataNode_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136540 */
void *EnbStayDataNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayDataNode_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136590 */
void *EnbStayIdArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbStayIdArrayObj *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = kEnbStayIdArray_Vtable;
        arr->reserved_0c = 0U;
        arr->sub_vtable = kEnbStayManifestBase_Vtable;
        arr->sub_vtable = kEnbStayManifestContainer_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x00136610 */
void *EnbStayManifestBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayManifestBase_Vtable;
        obj->vtable_address = kEnbStayManifestContainer_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136670 */
void *EnbStayManifestContainer_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayManifestContainer_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x001366C0 */
void *EnbStayDataFull_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbStayDataFull_Vtable;
        obj->vtable_address = kEnbBaseSceneObject_Vtable;
        obj->vtable_address = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}
