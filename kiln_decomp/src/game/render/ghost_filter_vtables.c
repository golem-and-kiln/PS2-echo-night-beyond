#include <string.h>
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/ghost_cam_tint.h"
#include "render/ghost_feedback_blur.h"
#include "render/ghost_filter_vtables.h"

static void *enb_vtable_adjust_mi_this(void *draw_sub_raw) {
    u8 *bytes = draw_sub_raw;

    return bytes - 4;
}

void *EnbGhostFilterVtableA_Destroy(EnbGhostDestructibleObj *obj, s16 delete_flag) {
    if (obj != NULL) {
        obj->vtable = gEnbData_Table_258;
        obj->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

void *EnbGhostFlareVtable_Destroy(EnbGhostDestructibleObj *obj, s16 delete_flag) {
    if (obj != NULL) {
        obj->vtable = gEnbData_Table_263;
        obj->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

void *EnbColorLerp_Destroy(EnbColorLerpState *state, s16 delete_flag) {
    if (state != NULL && delete_flag > 0) {
        EnbMemoryArena_DeleteArray(state);
    }
    return state;
}

void EnbGhostCamBlur_RenderSimpleThunk(void *draw_sub_raw, EnbDrawViewport *viewport) {
    void *base_raw = enb_vtable_adjust_mi_this(draw_sub_raw);
    EnbGhostBlurState *blur = base_raw;

    EnbGhostCamBlur_RenderSimple(blur, viewport);
}

void *EnbGhostBlur_DestroyThunk(void *draw_sub_raw, s16 delete_flag) {
    void *base_raw = enb_vtable_adjust_mi_this(draw_sub_raw);
    EnbGhostBlurState *blur = base_raw;

    return EnbGhostBlur_Destroy(blur, delete_flag);
}

void EnbGhostCamObj_Stub02Thunk(void *draw_sub_raw) {
    void *base_raw = enb_vtable_adjust_mi_this(draw_sub_raw);

    EnbGhostCamObj_Stub02(base_raw);
}

void *EnbGhostPacketSub_DestroyThunk(void *draw_sub_raw, s16 delete_flag) {
    void *base_raw = enb_vtable_adjust_mi_this(draw_sub_raw);

    return EnbGhostPacketSub_Destroy(base_raw, delete_flag);
}

void EnbScreenFilter_RenderThunk(void *draw_sub_raw, EnbDrawViewport *viewport) {
    void *base_raw = enb_vtable_adjust_mi_this(draw_sub_raw);
    EnbScreenFilterState *filter = base_raw;

    EnbScreenFilter_Render(filter, viewport);
}

void *EnbGhostRegionDrawObj_DestroyThunk(void *draw_sub_raw, s16 delete_flag) {
    void *base_raw = enb_vtable_adjust_mi_this(draw_sub_raw);

    return EnbGhostRegionDrawObj_Destroy(base_raw, delete_flag);
}

void EnbGhostFilter_StubNoOpA(void) {
}

void EnbGhostFilter_StubNoOpB(void) {
}

void *EnbTaskNode_DestroyCounterTest(EnbTaskCounterNode *node, s16 delete_flag) {
    if (node != NULL) {
        node->vtable = gEnbData_Table_264;
        node->vtable = kEnbSceneMgrB_Vtable;
        if (delete_flag > 0) {
            if (!gEnbMemoryArena_Initialized) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, node);
        }
    }
    return node;
}

void *EnbTaskNode_ConstructCounterTest(void *task_mem) {
    EnbTaskCounterNode *node = task_mem;
    char *tail;

    node->vtable = kEnbSceneMgrB_Vtable;
    strncpy(node->name, kEnbStr_ReverbDefaultEmpty, 15U);
    tail = EnbStr_AdvanceBytes(node->name, 15);
    *tail = '\0';
    node->vtable = gEnbData_Table_264;
    return node;
}
