/* Draw/print system destructors, draw-chain node cleanup, and arena allocators. */

#include "render/draw_system_dtors.h"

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

static void enb_draw_set_vtable(void *obj_raw, const void *vt) {
    EnbBaseSceneObject *obj = obj_raw;
    obj->vtable_address = vt;
}

static void enb_draw_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_draw_free_array_raw(EnbArrayStorage *arr, s16 delete_flag) {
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

/* 0x00134F20 */
void *EnbMapEnvSystem_Destroy(void *self_raw, s16 delete_flag) {
    EnbMapEnvSystemFull *sys = self_raw;

    if (sys != NULL) {
        sys->vtable = kEnbDrawCore_BaseVtableA;
        sys->chain_head.link_vtable_a = kEnbDrawCore_BaseVtableB;
        EnbDrawCore_SyncAndShutdown(sys);

        CRT____destroy_arr(sys->dma_packet_bufs, EnbPrintLineItem_Destroy, 0x20, 3);

        sys->tint_pass.vtable = kEnbScreenTintPass_Vtable;
        sys->tint_pass.vtable = kEnbDrawBase_Vtable;
        sys->alpha_pass.vtable = kEnbScreenAlphaPass_Vtable;
        sys->alpha_pass.vtable = kEnbDrawBase_Vtable;
        sys->quad_pass.vtable = kEnbScreenQuadPass_Vtable;
        sys->quad_pass.vtable = kEnbDrawBase_Vtable;

        CRT____destroy_arr(sys->main_packet_bufs, EnbPrintLineItem_Destroy, 0x20, 2);

        sys->zorder.vtable = kEnbRenderBufferSet_Vtable;
        EnbGhostTrailNode_Cleanup(&sys->zorder);
        EnbArrayStoragePtr_DestroyFree(&sys->zorder.array_64, -1);
        EnbUiPtrSlot_Destroy(&sys->zorder.ui_ptr, -1);
        EnbUiNodeSlot_Destroy(&sys->zorder.ui_node_b, -1);
        EnbUiNodeSlot_Destroy(&sys->zorder.ui_node_a, -1);
        EnbUiElementSlot_Destroy(&sys->zorder.ui_elem, -1);
        EnbGhostUiSlot_Destroy(&sys->zorder, 0);

        sys->chain_head.link_vtable_a = kEnbDrawCore_LinkVtableA;
        sys->chain_head.tail_cursor = NULL;
        sys->chain_head.link_vtable_b = kEnbDrawCore_SubVtableB;
        sys->chain_head.link_vtable_b = kEnbDrawCore_LinkVtableB;

        gEnbScene_MapEnvSystemPtr = NULL;
        sys->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_draw_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, sys);
        }
    }
    return sys;
}

/* 0x00135140 */
void *EnbGhostUiSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00135190 */
void *EnbUiElementSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array(arr->data, EnbDrawChainNode_Destroy);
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

/* 0x00135210 */
void *EnbDrawChainNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *node = self_raw;

    if (node != NULL) {
        node->vtable_address = kEnbDrawOrderNode_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

/* 0x00135260 */
void *EnbUiNodeSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    enb_draw_free_array_raw(arr, delete_flag);
    return arr;
}

/* 0x001352D0 */
void *EnbUiPtrSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    enb_draw_free_array_raw(arr, delete_flag);
    return arr;
}

/* 0x001370A0 */
void *EnbDrawLinkVtableB_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDrawCore_LinkVtableB;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x001370F0 */
void *EnbDrawSubVtableB_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDrawCore_SubVtableB;
        obj->vtable_address = kEnbDrawCore_LinkVtableB;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00137150 */
void *EnbDrawLinkHead_Destroy(void *self_raw, s16 delete_flag) {
    EnbDrawLinkHead *head = self_raw;

    if (head != NULL) {
        head->vtable = kEnbDrawCore_LinkVtableA;
        head->tail_cursor = NULL;
        head->sub_vtable = kEnbDrawCore_SubVtableB;
        head->sub_vtable = kEnbDrawCore_LinkVtableB;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(head);
        }
    }
    return head;
}

/* 0x00137830 */
void *EnbDrawSystemBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbDrawSystemBase *sys = self_raw;

    if (sys != NULL) {
        sys->vtable = kEnbPrintSystem_Vtable;
        CRT____destroy_arr(sys->lines, EnbPrintLineItem_Destroy, 0x20, 2);
        CRT____destroy_arr(sys->slots, EnbPrintSlot_Destroy, 0x130, 2);

        enb_draw_set_vtable(&sys->shared_buf, kEnbSceneLinkCursor_Vtable);
        EnbOwnedMemBuf_Clear(&sys->shared_buf);

        gEnbPrint_SystemPtr = NULL;
        sys->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_draw_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, sys);
        }
    }
    return sys;
}

/* 0x00137940 */
s32 EnbDrawSlot_ReturnOne(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x00137950 */
void EnbDrawSlot_Noop(void *self_raw) {
    (void)self_raw;
}

/* 0x00137C70 */
void *EnbArenaSlot0_Alloc64(void *self_unused, s32 size) {
    (void)self_unused;
    enb_draw_ensure_arena();
    return EnbMemoryArena_AllocAlignedInSlot(&gEnbMemoryArena, 0U, size, 64);
}

/* 0x00137CF0 */
void EnbArenaSlot0_Free(void *self_unused, void *ptr) {
    (void)self_unused;
    enb_draw_ensure_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

/* 0x00137D70 */
void *EnbArenaSlot3_Alloc16(void *self_unused, s32 size) {
    (void)self_unused;
    enb_draw_ensure_arena();
    return EnbMemoryArena_AllocAlignedInSlot(&gEnbMemoryArena, 3U, size, 16);
}

/* 0x00137DF0 */
void EnbArenaSlot3_Free(void *self_unused, void *ptr) {
    (void)self_unused;
    enb_draw_ensure_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, ptr);
}
