#include "field/world_scene_dtors.h"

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

static void enb_world_dtor_set_buf_vtable(EnbOwnedMemBuf *buf, const void *vtable_raw) {
    buf->vtable = vtable_raw;
}

static void enb_world_dtor_free_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbWorldDtor_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

/* 0x00155B00 */
void *EnbGhostCamCtrl_Construct(void *ctrl_raw) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;
    EnbGhostEnvViewLayout *env_view;
    void *env_view_raw;
    void *threshold_ptr;

    ctrl->vtable = kEnbBaseSceneObject_AltVtable;
    ctrl->vtable = kEnbBaseSceneObject_Vtable;
    ctrl->vtable = kEnbGhostModelNodeBase_Vtable;
    ctrl->sub_vtable_04 = kEnbGhostModelNodeSub_Vtable;
    ctrl->vtable = kEnbGhostModelNodeBase_Vtable;
    ctrl->sub_vtable_04 = kEnbGhostModelNodeSub_Vtable;
    ctrl->type_id_0c = EnbTypeId_GetDefault();
    EnbRefCountedTarget_Init(&ctrl->ref_target_14);
    EnbGhostActorSub_Init(ctrl);

    ctrl->vtable = gEnbData_Table_157;
    ctrl->sub_vtable_04 = gEnbData_Table_158;
    ctrl->unused_18.vtable = gEnbData_Table_160;
    EnbScreenFilter_Construct(&ctrl->cam_draw_28);
    EnbGhostFilterSub_Construct(&ctrl->cam_view_dd8);
    ctrl->type_ec8 = EnbTypeId_GetDefault();
    ctrl->type_ecc = EnbTypeId_GetDefault();
    EnbGhostCamAux_Construct(&ctrl->cam_file);
    ctrl->cam_file.vtable = gEnbData_Table_149;

    EnbCamAxisSmoother_Init(&ctrl->axis_x_142c);
    EnbCamAxisSmoother_Init(&ctrl->axis_y_1440);
    ctrl->ray_hit_pos.w = 1.0f;
    ctrl->pitch = 0.0f;
    ctrl->yaw = 0.0f;
    ctrl->fov_scale = 1.0f;
    ctrl->preset = &kEnbGhostCam_DefaultPreset;
    ctrl->state_ed0 = 0;
    ctrl->state_ed1 = 0;
    ctrl->flags_1470 &= 0xFEU;

    env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    env_view = env_view_raw;
    threshold_ptr = &env_view->cam_cfg_74->threshold_80;
    ctrl->axis_x_142c.threshold_ptr = threshold_ptr;
    ctrl->axis_y_1440.threshold_ptr = threshold_ptr;
    return ctrl;
}

/* 0x00155C70 */
void *EnbGhostCamWrapper_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostCamWrapper *wrapper = self_raw;

    if (wrapper != NULL) {
        wrapper->vtable = gEnbData_Table_149;
        wrapper->vtable = gEnbData_Table_148;
        EnbSceneCamFile_Clear(wrapper);
        EnbGhostWorldRegionNode_Destroy(&wrapper->node_08, -1);
        EnbMi3Obj_BaseDestroy(wrapper, 0);
        if (delete_flag > 0) {
            enb_world_dtor_free_slot0(wrapper);
        }
    }
    return wrapper;
}

/* 0x00155D50 */
void *EnbGhostWorldRegionNode_Destroy(void *node_raw, s16 delete_flag) {
    EnbGhostWorldRegionNode *node = node_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_147;
        node->sub_3c4.vtable = kEnbSceneLinkCursor_Vtable;
        node->sub_3c4.vtable = gEnbData_Table_145;
        EnbSceneTable7cSub_Cleanup(&node->sub_3c4);

        if (node->entries_3e0.owned != 0U) {
            CRT____destroy_new_array3(
                node->entries_3e0.data,
                &EnbGhostRegionEntryB_Destroy,
                &EnbMi3Obj_DeleteThunk,
                0);
            node->entries_3e0.owned = 0U;
        }
        node->entries_3e0.data = NULL;
        node->entries_3e0.capacity = 0;

        enb_world_dtor_set_buf_vtable(&node->mem_buf_3d0, kEnbSceneLinkCursor_Vtable);
        EnbOwnedMemBuf_Clear(&node->mem_buf_3d0);
        node->sub_3c4.vtable = &kEnbMiBase_Vtable;

        node->stream_2ac.vtable = kEnbInlineByteStream_Vtable;
        node->stream_2ac.vtable = gEnbData_Table_144;

        if (node->entries_70.owned != 0U) {
            CRT____destroy_new_array3(
                node->entries_70.data,
                &EnbGhostRegionEntryA_Destroy,
                &EnbMi3Obj_DeleteThunk,
                0);
            node->entries_70.owned = 0U;
        }
        node->entries_70.data = NULL;
        node->entries_70.capacity = 0;

        node->vtable = gEnbData_Table_143;
        EnbSceneTable7c_Destroy(&node->table_30, -1);
        EnbGhostWorldSubBase_Destroy(node, 0);

        if (delete_flag > 0) {
            enb_world_dtor_free_slot0(node);
        }
    }
    return node;
}

/* 0x00155F20 */
void *EnbGhostWorldSubBase_Destroy(void *sub_raw, s16 delete_flag) {
    EnbGhostWorldSubBase *sub = sub_raw;

    if (sub != NULL) {
        sub->vtable = gEnbData_Table_142;
        enb_world_dtor_set_buf_vtable(&sub->mem_buf_04, kEnbSceneLinkCursor_Vtable);
        EnbOwnedMemBuf_Clear(&sub->mem_buf_04);
        sub->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_world_dtor_free_slot0(sub);
        }
    }
    return sub;
}

/* 0x00155FF0 */
void *EnbSceneTable7c_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneTable7cObj *table = self_raw;

    if (table != NULL) {
        enb_world_dtor_set_buf_vtable(&table->mem_buf_30, kEnbSceneLinkCursor_Vtable);
        EnbOwnedMemBuf_Clear(&table->mem_buf_30);
        if (table->entries_24.owned != 0U) {
            CRT____destroy_new_array3(
                table->entries_24.data,
                &EnbSceneResourceEntry_Destroy,
                &EnbMi3Obj_DeleteThunk,
                0);
            table->entries_24.owned = 0U;
        }
        table->entries_24.data = NULL;
        table->entries_24.capacity = 0;

        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(table);
        }
    }
    return table;
}
