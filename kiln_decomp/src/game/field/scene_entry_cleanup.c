/* StayData / scene manifest entry destructors, array teardown, and pad cleanup. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "field/scene_entry_cleanup.h"

static void enb_clear_buf_to_base_vtable(EnbOwnedMemBuf *buf) {
    if (buf != NULL) {
        const void *vt = kEnbSceneLinkCursor_Vtable;
        buf->vtable = vt;
        EnbOwnedMemBuf_Clear(buf);
    }
}

static void enb_clear_entry_buf_with_vtable(EnbOwnedMemBuf *buf, const void *derived_vtable) {
    if (buf != NULL) {
        buf->vtable = derived_vtable;
        EnbOwnedMemBuf_Clear(buf);
        enb_clear_buf_to_base_vtable(buf);
    }
}

/* 0x00132910 */
void *EnbSpriteDrawConfig_Destroy(void *self_raw, s16 delete_flag) {
    EnbSpriteDrawConfig *cfg = self_raw;

    if (cfg != NULL) {
        cfg->vtable_address = kEnbSpriteDrawConfig_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(cfg);
        }
    }
    return cfg;
}

/* 0x00132960 */
void *EnbPadManager_Destroy(void *self_raw, s16 delete_flag) {
    EnbPadManager *mgr = self_raw;

    if (mgr != NULL) {
        const void *vt_base;

        mgr->vtable = &kEnbPadManager_Vtable;
        EnbPadManager_ReleaseAll(mgr);
        vt_base = kEnbBaseSceneObject_Vtable;
        mgr->vtable = vt_base;
        vt_base = kEnbBaseSceneObject_AltVtable;
        mgr->vtable = vt_base;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(mgr);
        }
    }
    return mgr;
}

/* 0x00133BF0 */
void *EnbOwnedMemBufArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array(arr->data, EnbOwnedMemBuf_Destroy);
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

/* 0x00133C70 */
void *EnbSceneResourceArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array3(arr->data, EnbSceneResourceEntry_Destroy, EnbMi3Obj_DeleteThunk, 0);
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

/* 0x00133CF0 */
void *EnbSceneResourceEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneResourceEntry *entry = self_raw;

    if (entry != NULL) {
        entry->vtable = kEnbSceneResourceEntry_Vtable;
        EnbTextureSlot_Reset(entry);
        enb_clear_buf_to_base_vtable(&entry->mem_buf);
        entry->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, entry);
        }
    }
    return entry;
}

/* 0x00133DD0 */
void *EnbSceneIdArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array(arr->data, EnbSceneIdEntry_Destroy);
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

/* 0x00133E50 */
void *EnbSceneIdEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneIdEntry *entry = self_raw;

    if (entry != NULL) {
        enb_clear_entry_buf_with_vtable(&entry->scene_name_buf, kEnbSceneManifestEntry_Vtable);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(entry);
        }
    }
    return entry;
}

/* 0x00133ED0 */
void *EnbSceneManifestArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array(arr->data, EnbSceneManifestEntry_Destroy);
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

/* 0x00133F50 */
void *EnbSceneManifestEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneManifestEntry *entry = self_raw;

    if (entry != NULL) {
        enb_clear_entry_buf_with_vtable(&entry->desc_buf, kEnbSceneManifestEntry_Vtable);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(entry);
        }
    }
    return entry;
}

/* 0x00133FD0 */
void *EnbStayDataEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbStayDataEntry *entry = self_raw;

    if (entry != NULL) {
        enb_clear_buf_to_base_vtable(&entry->buffer);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(entry);
        }
    }
    return entry;
}
