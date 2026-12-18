#include "field/main_game_node_dtors.h"
#include "field/main_game_types.h"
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


static void *EnbMainGame_DestroyArrayNode(void *self_raw, s16 delete_flag, const void *final_vtable) {
    EnbMainGameDestructible *node = self_raw;

    if (node != NULL) {
        node->vtable = final_vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

static void *EnbMainGame_DestroyArenaSlotNode(void *self_raw, s16 delete_flag, const void *final_vtable) {
    EnbMainGameDestructible *node = self_raw;

    if (node != NULL) {
        node->vtable = final_vtable;
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_372);
                gEnbMemoryArena_Initialized = 1;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0, node);
        }
    }
    return node;
}

/* 0x001E3BA0 */
const void *EnbMainGameSceneMgr_GetPrimaryMsgMap(void) {
    return kEnbRoData_Table_2188;
}

/* 0x001E3BB0 */
void *EnbMainGameResNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainGameResNode *node = self_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_359;
        EnbTitleVoiceBank_Cleanup(node);
        node->owned_buf_vtable_38 = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((void *)&node->owned_buf_vtable_38);
        if (node->owned_34 != 0) {
            CRT____destroy_new_array3(
                node->items_2c,
                (void *)EnbSceneResourceEntry_Destroy,
                (void *)EnbMi3Obj_DeleteThunk,
                0);
            node->owned_34 = 0;
        }
        node->items_2c = NULL;
        node->count_30 = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

/* 0x001E3C70 */
void *EnbMainGameBaseNode_Destroy(void *self_raw, s16 delete_flag) {
    return EnbMainGame_DestroyArrayNode(self_raw, delete_flag, gEnbData_Table_360);
}

/* 0x001E3CC0 */
void *EnbMainGameDerivedNode_Destroy(void *self_raw, s16 delete_flag) {
    return EnbMainGame_DestroyArrayNode(self_raw, delete_flag, gEnbData_Table_360);
}

/* 0x001E3D20 */
void *EnbMainGameListNode_Destroy(void *self_raw, s16 delete_flag) {
    return EnbMainGame_DestroyArrayNode(self_raw, delete_flag, gEnbData_Table_362);
}

/* 0x001E3D70 */
void *EnbMainGameOwnedBufNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainGameOwnedBufNode *node = self_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_363;
        if (node->owned_18 != 0) {
            EnbMemoryArena_Delete(node->buf_10);
            node->owned_18 = 0;
        }
        node->buf_10 = NULL;
        node->size_14 = 0;
        node->vtable = gEnbData_Table_362;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

/* 0x001E3E20 */
void EnbMainGameTimer_ClearBounds(void *self_raw, void *out_rect_raw) {
    EnbMainGameRect4 *rect = out_rect_raw;

    (void)self_raw;
    rect->x0 = 0;
    rect->y0 = 0;
    rect->x1 = 0;
    rect->y1 = 0;
}

/* 0x001E3E40 */
void *EnbMainGameTimer_GetAnchorPtr(void *self_raw) {
    EnbMainGameTimerAnchor *timer = self_raw;

    return &timer->anchor_9c;
}

/* 0x001E3E50 */
u32 EnbMainGameState_IsBusyOrClosing(const void *state_raw) {
    const EnbMainGameStateFlags *state = state_raw;

    if (state->busy_bc != 0U) {
        return 1U;
    }
    return (state->closing_bd != 0U) ? 1U : 0U;
}

/* 0x001E3E70 */
s32 EnbMainGameState_GetActiveSlot(const void *state_raw) {
    const EnbMainGameStateWrap *wrap = state_raw;

    return wrap->sub_04->active_slot_14;
}

/* 0x001E3E80 */
s32 EnbMainGameState_GetInvalidSlot(void *self_raw) {
    (void)self_raw;
    return -1;
}

/* 0x001E3E90 */
void *EnbMainGameCamScene_Destroy(void *self_raw, s16 delete_flag) {
    return EnbMainGame_DestroyArenaSlotNode(self_raw, delete_flag, &kEnbMiBase_Vtable);
}

/* 0x001E3F60 */
void *EnbMainGameCamChild_Destroy(void *self_raw, s16 delete_flag) {
    return EnbMainGame_DestroyArenaSlotNode(self_raw, delete_flag, &kEnbMiBase_Vtable);
}
