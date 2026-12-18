#include "field/ghost_layout_init.h"
#include "globals.h"
#include "game_protos.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_ghost_init_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(
            &gEnbMemoryArena,
            EnbMemoryArena_Destroy,
            &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_ghost_free_new_array_raw(EnbArrayStorage *storage) {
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

const char *EnbGhostLayout_GetDefaultEmptyName(void *unused_obj) {
    (void)unused_obj;
    return kEnbStr_EmptySceneName;
}

void *EnbMapEnvLayerC_Destroy(void *layer_raw, s16 delete_flag) {
    EnbMapEnvLayerC *layer = layer_raw;

    if (layer != NULL) {
        layer->vtable = kEnbMapEnvLayerD_Vtable;
        if (layer->owned_18 != 0U) {
            EnbMemoryArena_Delete(layer->entries_data);
            layer->owned_18 = 0U;
        }
        layer->entries_data = NULL;
        layer->entries_capacity = 0U;
        if (layer->owned_18 != 0U) {
            EnbMemoryArena_Delete(layer->entries_data);
            layer->owned_18 = 0U;
        }
        layer->entries_data = NULL;
        layer->entries_capacity = 0U;
        layer->vtable = kEnbMapEnvLayerC_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(layer);
        }
    }
    return layer;
}

void *EnbRefCountedHandle_Destroy(void *handle_raw, s16 delete_flag) {
    if (handle_raw != NULL) {
        EnbRefCountedHandle_Release(handle_raw);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(handle_raw);
        }
    }
    return handle_raw;
}

void *EnbMapObjGroupNode_Destroy(void *node_raw, s16 delete_flag) {
    EnbMapObjGroupNode *node = node_raw;

    if (node != NULL) {
        node->vtable = kEnbGhostLayout_BaseVtable;
        node->sub_vtable_04 = kEnbGhostLayout_SubNode_Vtable;

        node->sub_group.vtable = kEnbMapObjSubGroup_Vtable;
        enb_ghost_free_new_array_raw(&node->sub_group.data_array);
        enb_ghost_free_new_array_raw(&node->sub_group.data_array);
        node->sub_group.vtable = kEnbMapObjSubGroup_BaseVtable;

        node->vtable = kEnbGhostModelNodeBase_Vtable;
        node->sub_vtable_04 = kEnbGhostModelNodeSub_Vtable;
        EnbRefCountedTarget_Release(&node->ref_target);
        if (EnbTypeId_IsDefaultSentinel(node->type_desc) == 0) {
            EnbTypeId_Release(node->type_desc);
            node->type_desc = EnbTypeId_GetDefault();
        }
        node->sub_vtable_04 = kEnbDrawBase_Vtable;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = kEnbBaseSceneObject_AltVtable;

        if (delete_flag > 0) {
            enb_ghost_init_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, node);
        }
    }
    return node;
}

void *EnbMapEnvLayerB_Destroy(void *layer_raw, s16 delete_flag) {
    EnbMapEnvLayerB *layer = layer_raw;

    if (layer != NULL) {
        layer->vtable = kEnbMapEnvLayerB_Vtable;
        enb_ghost_free_new_array_raw(&layer->items);
        layer->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_ghost_init_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, layer);
        }
    }
    return layer;
}

void *EnbMapEnvLayerA_Destroy(void *layer_raw, s16 delete_flag) {
    EnbMapEnvLayerA *layer = layer_raw;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    if (layer != NULL) {
        layer->vtable = kEnbMapEnvLayerA_Vtable;
        EnbMapEnvLayer_Cleanup(layer);

        layer->mem_buf.vtable = vt_link;
        EnbOwnedMemBuf_Clear(&layer->mem_buf);

        if (layer->env_groups.owned != 0U) {
            CRT____destroy_new_array3(
                layer->env_groups.data,
                EnbMapEnvGroup_Destroy,
                EnbMi3Obj_DeleteThunk,
                0);
            layer->env_groups.owned = 0U;
        }
        layer->env_groups.data = NULL;
        layer->env_groups.capacity = 0;

        if (layer->render_groups.owned != 0U) {
            CRT____destroy_new_array3(
                layer->render_groups.data,
                EnbGhostRenderGroup_Destroy,
                EnbMi3Obj_DeleteThunk,
                0);
            layer->render_groups.owned = 0U;
        }
        layer->render_groups.data = NULL;
        layer->render_groups.capacity = 0;

        CRT____destroy_arr(layer->name_slots, EnbArrayStorageName32_DestroyFree, 0x0CU, 2U);
        CRT____destroy_arr(layer->link_slots, EnbStaySubObjA_Destroy, 0x0CU, 2U);
        layer->vtable = &kEnbMiBase_Vtable;

        if (delete_flag > 0) {
            enb_ghost_init_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, layer);
        }
    }
    return layer;
}

void *EnbGhostSub4E60_Construct(void *sub_raw) {
    EnbGhostSub4E60 *sub = sub_raw;

    sub->scale_1c = 1.0f;
    sub->active_flag = 0U;
    sub->dirty_flag = 0U;
    return sub;
}

void *EnbGhostDrawHookNode_Construct(void *node_raw) {
    EnbGhostDrawHookNode *node = node_raw;
    EnbGhostStreamRefSlot *sub_slot;
    void *sub_raw = &node->pad_04[0];

    sub_slot = sub_raw;

    node->vtable = kEnbDrawBase_Vtable;
    node->vtable = kEnbMapEnvGroup_SubB_Vtable;
    EnbSceneDrawHookSub_Init(sub_slot);
    EnbSceneDrawHook_Init(node);
    return node;
}

void *EnbMapEnvGroupSubA_Destroy(void *sub_raw, s16 delete_flag) {
    EnbGhostDrawHookNode *node = sub_raw;

    if (node != NULL) {
        node->vtable = kEnbMapEnvGroup_SubA_Vtable;
        node->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

void *EnbMapEnvGroupSubB_Destroy(void *sub_raw, s16 delete_flag) {
    EnbGhostDrawHookNode *node = sub_raw;

    if (node != NULL) {
        node->vtable = kEnbMapEnvGroup_SubB_Vtable;
        node->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

void *EnbMapEnvLayerC_Construct(void *layer_raw) {
    EnbMapEnvLayerC *layer = layer_raw;

    layer->vtable = kEnbMapEnvLayerC_Vtable;
    layer->base_data_word = 0U;
    layer->base_count = 0U;
    layer->base_owned_word = 0U;
    layer->vtable = kEnbMapEnvLayerD_Vtable;
    layer->entries_data = NULL;
    layer->entries_capacity = 0U;
    layer->owned_18 = 0U;
    return layer;
}

void *EnbMapEnvLayerC_DestroyBase(void *layer_raw, s16 delete_flag) {
    EnbMapEnvLayerC *layer = layer_raw;

    if (layer != NULL) {
        layer->vtable = kEnbMapEnvLayerC_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(layer);
        }
    }
    return layer;
}

void *EnbGhostHandle4D6C_Construct(void *handle_raw) {
    u32 *slot = handle_raw;

    *slot = 0U;
    return slot;
}

void *EnbArrayStorage_ConstructEmpty(void *arr_raw) {
    EnbArrayStorage *arr = arr_raw;

    arr->data = NULL;
    arr->capacity = 0;
    arr->owned = 0U;
    return arr;
}

void *EnbGhostExtra4CE0_Construct(void *extra_raw) {
    EnbVec4f *vecs = extra_raw;
    s32 i;

    for (i = 0; i < 3; i++) {
        vecs[i].w = 1.0f;
    }
    return extra_raw;
}

void *EnbMapObjGroupNode_Construct(void *node_raw) {
    EnbMapObjGroupNode *node = node_raw;

    node->vtable = kEnbBaseSceneObject_AltVtable;
    node->vtable = kEnbBaseSceneObject_Vtable;
    node->sub_vtable_04 = kEnbDrawBase_Vtable;
    node->vtable = kEnbGhostModelNodeBase_Vtable;
    node->sub_vtable_04 = kEnbGhostModelNodeSub_Vtable;
    node->type_desc = EnbTypeId_GetDefault();
    EnbRefCountedTarget_Init(&node->ref_target);
    EnbGhostActorSub_Init(node);
    node->vtable = kEnbGhostLayout_BaseVtable;
    node->sub_vtable_04 = kEnbGhostLayout_SubNode_Vtable;
    node->sub_group.vtable = kEnbMapObjSubGroup_BaseVtable;
    node->sub_group.vtable = kEnbMapObjSubGroup_Vtable;
    node->sub_group.data_array.data = NULL;
    node->sub_group.data_array.capacity = 0;
    node->sub_group.data_array.owned = 0U;
    return node;
}

void *EnbMapObjSubGroup_DestroyBase(void *sub_raw, s16 delete_flag) {
    EnbMapObjSubGroup *sub = sub_raw;

    if (sub != NULL) {
        sub->vtable = kEnbMapObjSubGroup_BaseVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(sub);
        }
    }
    return sub;
}

void *EnbArrayStorage_ConstructAltA(void *arr_raw) {
    EnbArrayStorage *arr = arr_raw;

    arr->data = NULL;
    arr->capacity = 0;
    arr->owned = 0U;
    return arr;
}

void *EnbArrayStorage_ConstructAltB(void *arr_raw) {
    EnbArrayStorage *arr = arr_raw;

    arr->data = NULL;
    arr->capacity = 0;
    arr->owned = 0U;
    return arr;
}

void *EnbNavCountPair_Construct(void *pair_raw) {
    u32 *pair = pair_raw;

    pair[0] = 0U;
    pair[1] = 0U;
    return pair;
}

void *EnbMapEnvLayerB_Construct(void *layer_raw) {
    EnbMapEnvLayerB *layer = layer_raw;

    layer->vtable = &kEnbMiBase_Vtable;
    layer->vtable = kEnbMapEnvLayerB_Vtable;
    layer->items.data = NULL;
    layer->items.capacity = 0;
    layer->items.owned = 0U;
    return layer;
}

void *EnbGhostFogWrap_ConstructWrap(void *wrap_raw) {
    EnbGhostFogWrap_Construct(wrap_raw);
    return wrap_raw;
}

void *EnbMapEnvLayerA_Construct(void *layer_raw) {
    EnbMapEnvLayerA *layer = layer_raw;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;
    const char *empty_name = kEnbStr_Empty;
    const char *empty_id = kEnbStr_ReverbDefaultEmpty;
    char *p;

    layer->vtable = &kEnbMiBase_Vtable;
    layer->vtable = kEnbMapEnvLayerA_Vtable;

    if (empty_name != NULL) {
        CRT__strncpy(layer->name_32, empty_name, 0x1F);
        p = Crt_InternalHelper_091(layer->name_32, 0x1F);
        *p = '\0';
    } else {
        p = Crt_InternalHelper_091(layer->name_32, 0);
        *p = '\0';
    }

    if (empty_id != NULL) {
        CRT__strncpy(layer->id_str, empty_id, 0x0F);
        p = EnbStr_AdvanceBytes(layer->id_str, 0x0F);
        *p = '\0';
    } else {
        p = EnbStr_AdvanceBytes(layer->id_str, 0);
        *p = '\0';
    }

    CRT____construct_array(layer->link_slots, EnbSceneLinkSlot_Reset2, EnbStaySubObjA_Destroy, 0x0CU, 2U);
    CRT____construct_array(layer->name_slots, EnbArrayStorage_ConstructNameSlot, EnbArrayStorageName32_DestroyFree, 0x0CU, 2U);

    layer->render_groups.data = NULL;
    layer->render_groups.capacity = 0;
    layer->render_groups.owned = 0U;

    layer->env_groups.data = NULL;
    layer->env_groups.capacity = 0;
    layer->env_groups.owned = 0U;

    layer->mem_buf.vtable = vt_link;
    layer->mem_buf.data = NULL;
    layer->mem_buf.size = 0U;
    layer->mem_buf.owned = 0U;
    return layer;
}

void *EnbArrayStorage_ConstructNameSlot(void *arr_raw) {
    EnbArrayStorage *arr = arr_raw;

    arr->data = NULL;
    arr->capacity = 0;
    arr->owned = 0U;
    return arr;
}

void *EnbGhostModelSystem_Construct(void *sys_raw) {
    EnbGhostModelSystem *sys = sys_raw;
    EnbGhostModelSub42B0 *sub = &sys->sub_42b0;

    EnbDrawCamera_Construct(sys->draw_camera);
    EnbDrawCameraExtra_Construct(sys->camera_extra);
    EnbDrawZOrderTable_Construct(sys->zorder_table);

    sys->path_vtable = kEnbDrawBase_Vtable;
    sys->path_vtable = kEnbGhostLightRig_Vtable;
    CRT____construct_array(
        sys->path_chains,
        EnbGhostPathChain_Construct,
        EnbGhostPathChain_Destroy,
        0x28U,
        0xFFU);

    EnbDrawZOrderTable_Construct(sys->zorder_tail);

    sub->vtable_00 = &kEnbDebugMenuItem_Vtable;
    sub->vtable_04 = kEnbDrawBase_Vtable;
    sub->vtable_00 = kEnbGhostLightUnitA_Vtable;
    sub->vtable_04 = kEnbGhostLightUnitB_Vtable;
    sub->vtable_00 = kEnbGhostLightUnitG_Vtable;
    sub->vtable_04 = kEnbGhostLightUnitH_Vtable;
    sub->vtable_00 = kEnbGhostLightUnitC_Vtable;
    sub->vtable_04 = kEnbGhostLightUnitD_Vtable;
    sub->unit_a_data = 0U;
    sub->unit_a_capacity = 0U;
    sub->unit_a_owned = 0U;

    sub->vtable_18 = &kEnbDebugMenuItem_Vtable;
    sub->vtable_1c = kEnbDrawBase_Vtable;
    sub->vtable_18 = kEnbGhostLightUnitA_Vtable;
    sub->vtable_1c = kEnbGhostLightUnitB_Vtable;
    sub->vtable_18 = kEnbGhostLightUnitC_Vtable;
    sub->vtable_1c = kEnbGhostLightUnitD_Vtable;
    sub->vtable_20 = kEnbGhostLightUnitE_Vtable;
    sub->unit_b_state_a = 0U;
    sub->unit_b_state_b = 0U;
    sub->unit_b_state_c = 0U;
    sub->vtable_20 = kEnbGhostLightUnitF_Vtable;
    sub->unit_b_data = 0U;
    sub->unit_b_capacity = 0U;
    sub->unit_b_owned = 0U;

    EnbDrawLightRig_Construct(sub->light_rig_3c);
    return sys;
}

void *EnbGhostPathChain_Construct(void *chain_raw) {
    EnbGhostPathChain *chain = chain_raw;

    chain->vtable = kEnbDrawBase_Vtable;
    chain->vtable = kEnbGhostPathChain_Vtable;
    return chain;
}
