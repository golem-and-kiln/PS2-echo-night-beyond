/* Document, save-pose array, watcher, and grid-slot constructors/destructors. */

#include "save/doc_destructors.h"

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

static void enb_doc_free_arena_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_doc_storage_free_raw(EnbArrayStorage *storage) {
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

static void enb_doc_storage_free_hdr(EnbArrayStorage *storage) {
    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            EnbNewArrayHeader *hdr = storage->data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

static void enb_doc_clear_grid_set(EnbDocGridSet *grid) {
    grid->vtable = kEnbMapGridSet_Vtable;
    grid->slot_count = 0U;
    grid->layer_vtable = kEnbMapGridLayer_Vtable;
    grid->layer_vtable = kEnbMapGridSlot_Vtable;
}

/* 0x00134B10 */
void *EnbDocument_DestroyBase(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbBaseSceneObject_Vtable;
        obj->vtable_address = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00134B70 */
void *EnbDocCore_Destroy(void *self_raw, s16 delete_flag) {
    EnbDocCoreObj *core = self_raw;

    if (core != NULL) {
        core->vtable = kEnbDocCore_Vtable;
        EnbDocCore_ResetKeyValMap(core);

        EnbDocPoseArray_Destroy(&core->pose_pair.vals, -1);
        EnbDocDynArray_Destroy(&core->pose_pair.keys, -1);
        EnbDynArrayPtr_Destroy(&core->kv_pair.second, -1);
        EnbDocDynArray_Destroy(&core->kv_pair.first, -1);

        enb_doc_clear_grid_set(&core->grid_set);
        core->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_doc_free_arena_slot0(core);
        }
    }
    return core;
}

static void enb_doc_set_vtable(void *obj_raw, const void *vt) {
    EnbBaseSceneObject *obj = obj_raw;
    obj->vtable_address = vt;
}

/* 0x00134CB0 */
void *EnbDocDynArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayS32 *arr = self_raw;

    if (arr != NULL) {
        enb_doc_set_vtable(arr, kEnbDocDynArray_Vtable);
        enb_doc_storage_free_raw(&arr->storage);
        enb_doc_storage_free_raw(&arr->storage);
        enb_doc_set_vtable(arr, kEnbDocDynArrayBase_Vtable);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x00134D60 */
void *EnbDocPoseArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayDocPose *arr = self_raw;

    if (arr != NULL) {
        enb_doc_set_vtable(arr, kEnbDocPoseArray_Vtable);
        enb_doc_storage_free_hdr(&arr->storage);
        enb_doc_storage_free_hdr(&arr->storage);
        enb_doc_set_vtable(arr, kEnbDocPoseArrayBase_Vtable);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x00134E30 */
void *EnbDocWatcher_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *watcher = self_raw;

    if (watcher != NULL) {
        watcher->vtable_address = kEnbDocWatcher_Vtable;
        watcher->vtable_address = kEnbDocWatcherBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(watcher);
        }
    }
    return watcher;
}

/* 0x00134EA0 */
void *EnbDocSpawnState_Destroy(void *self_raw, s16 delete_flag) {
    EnbDocSpawnStateObj *spawn = self_raw;

    if (spawn != NULL) {
        spawn->vtable = kEnbDocSpawnState_Vtable;
        spawn->grid_set.slot_count = 0U;
        spawn->grid_set.vtable = kEnbDocSpawnBase_Vtable;
        spawn->grid_set.vtable = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(spawn);
        }
    }
    return spawn;
}

/* 0x00135DB0 */
void *EnbDocument_Destroy(void *self_raw, s16 delete_flag) {
    EnbDocumentObj *doc = self_raw;

    if (doc != NULL) {
        doc->vtable = kEnbDocument_Vtable;
        EnbDocument_ResetPlayCounters(self_raw);

        doc->spawn.vtable = kEnbDocSpawnState_Vtable;
        doc->spawn.grid_set.slot_count = 0U;
        doc->spawn.grid_set.vtable = kEnbDocSpawnBase_Vtable;
        doc->spawn.grid_set.vtable = kEnbMapGridSlot_Vtable;

        enb_doc_set_vtable(&doc->watcher.bag, kEnbDocWatcher_Vtable);
        enb_doc_set_vtable(&doc->watcher.bag, kEnbDocWatcherBase_Vtable);

        doc->core.vtable = kEnbDocCore_Vtable;
        EnbDocCore_ResetKeyValMap(&doc->core);
        EnbDocPoseKeyValPair_Destroy(&doc->core.pose_pair, -1);
        EnbDocDualDynArrayS32_Destroy(&doc->core.kv_pair, -1);
        EnbDocGridSet_Destroy(&doc->core.grid_set, -1);
        EnbMi3Obj_BaseDestroy(&doc->core, 0);

        doc->vtable = kEnbBaseSceneObject_Vtable;
        doc->vtable = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            enb_doc_free_arena_slot0(doc);
        }
    }
    return doc;
}

/* 0x00135F30 */
void *EnbDocGridSet_Destroy(void *self_raw, s16 delete_flag) {
    EnbDocGridSet *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = kEnbMapGridSet_Vtable;
        obj->slot_count = 0U;
        obj->layer_vtable = kEnbMapGridLayer_Vtable;
        obj->layer_vtable = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00135FB0 */
void *EnbDocDualDynArrayS32_Destroy(void *self_raw, s16 delete_flag) {
    EnbDocDynArrayPair *pair = self_raw;

    if (pair != NULL) {
        enb_doc_set_vtable(&pair->second, &kEnbDynArrayPtr_Vtable);
        enb_doc_storage_free_raw(&pair->second.storage);
        enb_doc_storage_free_raw(&pair->second.storage);
        enb_doc_set_vtable(&pair->second, &kEnbArrayStorageName32_Vtable);

        enb_doc_set_vtable(&pair->first, kEnbDocDynArray_Vtable);
        enb_doc_storage_free_raw(&pair->first.storage);
        enb_doc_storage_free_raw(&pair->first.storage);
        enb_doc_set_vtable(&pair->first, kEnbDocDynArrayBase_Vtable);

        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(pair);
        }
    }
    return pair;
}

/* 0x001360E0 */
void *EnbDocPoseKeyValPair_Destroy(void *self_raw, s16 delete_flag) {
    EnbDocPoseKeyValPair *pair = self_raw;

    if (pair != NULL) {
        enb_doc_set_vtable(&pair->vals, kEnbDocPoseArray_Vtable);
        enb_doc_storage_free_hdr(&pair->vals.storage);
        enb_doc_storage_free_hdr(&pair->vals.storage);
        enb_doc_set_vtable(&pair->vals, kEnbDocPoseArrayBase_Vtable);

        enb_doc_set_vtable(&pair->keys, kEnbDocDynArray_Vtable);
        enb_doc_storage_free_raw(&pair->keys.storage);
        enb_doc_storage_free_raw(&pair->keys.storage);
        enb_doc_set_vtable(&pair->keys, kEnbDocDynArrayBase_Vtable);

        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(pair);
        }
    }
    return pair;
}

/* 0x001367E0 */
void *EnbDocSpawnState_Init(void *self_raw) {
    EnbDocSpawnStateObj *spawn = self_raw;

    spawn->vtable = kEnbDocSpawnState_Vtable;
    spawn->grid_set.vtable = kEnbMapGridSlot_Vtable;
    spawn->grid_set.layer_vtable = spawn->inline_slots;
    spawn->grid_set.reserved_08 = 0U;
    spawn->grid_set.slot_count = 8U;
    spawn->grid_set.vtable = kEnbDocSpawnBase_Vtable;
    return spawn;
}

/* 0x00136830 */
void *EnbDocSpawnBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDocSpawnBase_Vtable;
        obj->vtable_address = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136890 */
void *EnbDocGridSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136950 */
void *EnbDocWatcher_Init(void *self_raw) {
    EnbDocWatcherObj *watcher = self_raw;
    u32 i;

    enb_doc_set_vtable(&watcher->bag, kEnbDocWatcherBase_Vtable);
    watcher->bag.items = watcher->bag_storage;
    watcher->bag.count = 0;
    watcher->bag.capacity = 0x40;
    enb_doc_set_vtable(&watcher->bag, kEnbDocWatcher_Vtable);
    for (i = 0U; i < 0x40U; i++) {
        watcher->bag_storage[i] = 0U;
    }
    EnbDocItemBag_Clear(self_raw);
    return watcher;
}

/* 0x001369D0 */
void *EnbDocWatcher_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDocWatcher_Vtable;
        obj->vtable_address = kEnbDocWatcherBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136A30 */
void *EnbDocWatcherBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDocWatcherBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136A80 */
void *EnbDocCore_Init(void *self_raw) {
    EnbDocCoreObj *core = self_raw;

    core->vtable = &kEnbMiBase_Vtable;
    core->vtable = kEnbDocCore_Vtable;

    core->grid_set.vtable = kEnbMapGridSet_Vtable;
    core->grid_set.layer_vtable = kEnbMapGridSlot_Vtable;
    core->grid_set.reserved_ptr = core->inline_grid_buf;
    core->grid_set.slot_count = 0U;
    core->grid_set.slot_capacity = 0x20U;
    core->grid_set.layer_vtable = kEnbMapGridLayer_Vtable;

    enb_doc_set_vtable(&core->kv_pair.first, kEnbDocDynArrayBase_Vtable);
    core->kv_pair.first.items = NULL;
    core->kv_pair.first.count = 0;
    core->kv_pair.first.capacity = 0;
    enb_doc_set_vtable(&core->kv_pair.first, kEnbDocDynArray_Vtable);
    core->kv_pair.first.storage.data = NULL;
    core->kv_pair.first.storage.capacity = 0;
    core->kv_pair.first.storage.owned = 0U;

    enb_doc_set_vtable(&core->kv_pair.second, &kEnbArrayStorageName32_Vtable);
    core->kv_pair.second.items = NULL;
    core->kv_pair.second.count = 0;
    core->kv_pair.second.capacity = 0;
    enb_doc_set_vtable(&core->kv_pair.second, &kEnbDynArrayPtr_Vtable);
    core->kv_pair.second.storage.data = NULL;
    core->kv_pair.second.storage.capacity = 0;
    core->kv_pair.second.storage.owned = 0U;

    enb_doc_set_vtable(&core->pose_pair.keys, kEnbDocDynArrayBase_Vtable);
    core->pose_pair.keys.items = NULL;
    core->pose_pair.keys.count = 0;
    core->pose_pair.keys.capacity = 0;
    enb_doc_set_vtable(&core->pose_pair.keys, kEnbDocDynArray_Vtable);
    core->pose_pair.keys.storage.data = NULL;
    core->pose_pair.keys.storage.capacity = 0;
    core->pose_pair.keys.storage.owned = 0U;

    enb_doc_set_vtable(&core->pose_pair.vals, kEnbDocPoseArrayBase_Vtable);
    core->pose_pair.vals.items = NULL;
    core->pose_pair.vals.count = 0;
    core->pose_pair.vals.capacity = 0;
    enb_doc_set_vtable(&core->pose_pair.vals, kEnbDocPoseArray_Vtable);
    core->pose_pair.vals.storage.data = NULL;
    core->pose_pair.vals.storage.capacity = 0;
    core->pose_pair.vals.storage.owned = 0U;

    CRT__memset(core->flags_a, 0, sizeof(core->flags_a));
    CRT__memset(core->flags_b, 0, sizeof(core->flags_b));
    EnbDocCore_ClearAll(core);
    return core;
}

/* 0x00136BE0 */
void *EnbDocPoseArrayBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDocPoseArrayBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136C30 */
void *EnbDocDynArrayBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDocDynArrayBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136C80 */
void *EnbDocGridLayer_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbMapGridLayer_Vtable;
        obj->vtable_address = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}
