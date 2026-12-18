/* Ghost camera region node constructors/destructors and world ray query helpers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "field/ghost_region_dtors.h"

static void enb_free_in_world_arena(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbWorldDtor_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_clear_owned_mem_buf(EnbOwnedMemBuf *buf) {
    if (buf != NULL) {
        const void *vt_raw = kEnbSceneLinkCursor_Vtable;
        buf->vtable = vt_raw;
        EnbOwnedMemBuf_Clear(buf);
    }
}

void *EnbGhostRegionEntryA_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRegionEntryBase *self = self_raw;

    if (self != NULL) {
        self->vtable = kEnbMonitorCamScene_Vtable;
        self->vtable = kEnbMonitorCamSceneBase_Vtable;
        self->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_world_arena(self);
        }
    }
    return self;
}

void *EnbGhostRegionEntryB_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRegionEntryBase *self = self_raw;

    if (self != NULL) {
        self->vtable = kEnbGhostRegionEntryB_Vtable;
        self->vtable = kEnbGhostRegionNode_Vtable;
        self->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_world_arena(self);
        }
    }
    return self;
}

void *EnbGhostCamAux_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostCamAuxObj *self = self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_148;
        EnbSceneCamFile_Clear(self);
        self->node_08.vtable = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(&self->node_08.sub_3c4, -1);
        EnbGhostRegionStream_Destroy(&self->node_08.stream_2ac, -1);
        EnbGhostRegionEntryAList_Destroy(&self->node_08.channel_70, -1);
        EnbGhostZoneNode_Destroy(&self->node_08, 0);
        self->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_world_arena(self);
        }
    }
    return self;
}

void *EnbGhostZoneNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostWorldRegionNode *node = self_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_143;
        enb_clear_owned_mem_buf(&node->table_30.mem_buf_30);
        if (node->table_30.entries_24.owned != 0U) {
            CRT____destroy_new_array3(node->table_30.entries_24.data, EnbSceneResourceEntry_Destroy, EnbMi3Obj_DeleteThunk, 0);
            node->table_30.entries_24.owned = 0U;
        }
        node->table_30.entries_24.data = NULL;
        node->table_30.entries_24.capacity = 0;

        node->vtable = gEnbData_Table_142;
        enb_clear_owned_mem_buf(&node->mem_buf_04);
        node->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_world_arena(node);
        }
    }
    return node;
}

void *EnbGhostRegionEntryAList_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *arr = self_raw;

    if (arr != NULL) {
        if (arr->owned != 0U) {
            CRT____destroy_new_array3(arr->data, EnbGhostRegionEntryA_Destroy, EnbMi3Obj_DeleteThunk, 0);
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

void *EnbGhostRegionStream_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRegionEntryBase *stream = self_raw;

    if (stream != NULL) {
        stream->vtable = kEnbInlineByteStream_Vtable;
        stream->vtable = gEnbData_Table_144;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(stream);
        }
    }
    return stream;
}

void *EnbGhostRegionTable7c_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostTable7cSub *sub = self_raw;

    if (sub != NULL) {
        sub->vtable = &gEnbData_Table_145[0x10];
        sub->vtable = gEnbData_Table_145;
        EnbSceneTable7cSub_Cleanup(sub);
        if (sub->entries_1c.owned != 0U) {
            CRT____destroy_new_array3(sub->entries_1c.data, EnbGhostRegionEntryB_Destroy, EnbMi3Obj_DeleteThunk, 0);
            sub->entries_1c.owned = 0U;
        }
        sub->entries_1c.data = NULL;
        sub->entries_1c.capacity = 0;
        enb_clear_owned_mem_buf(&sub->mem_buf_0c);
        sub->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_world_arena(sub);
        }
    }
    return sub;
}

void *EnbGhostRegionDrawObj_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostDrawSubObj *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = kEnbScreenFilter_MiVtable;
        obj->draw_base_vtable = kEnbScreenFilter_DrawVtable;
        obj->draw_base_vtable = kEnbDrawBase_Vtable;
        obj->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_world_arena(obj);
        }
    }
    return obj;
}

void *EnbGhostCamAux_Construct(void *aux_raw) {
    EnbGhostCamAuxObj *aux = aux_raw;
    EnbGhostCamAuxNode *node = &aux->node_08;

    aux->vtable = &kEnbMiBase_Vtable;
    aux->vtable = gEnbData_Table_148;
    EnbGhostWorldRegionNode_Construct(node);
    node->vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init(&node->channel_70);
    EnbInlineByteStream_Init(&node->stream_2ac);
    EnbGhostRegionTable7c_Construct(&node->sub_3c4);
    EnbGhostCamAuxRect_Init(&node->rect_510);
    EnbDrawViewport_Construct(node);
    EnbCamera_ResetFlag(aux);
    return aux;
}

void *EnbGhostCamAuxRect_Init(void *rect_raw) {
    EnbDebugRect_Reset(rect_raw);
    return rect_raw;
}

void *EnbGhostRegionTable7c_Construct(void *self_raw) {
    EnbGhostTable7cSub *sub = self_raw;

    sub->vtable = &kEnbMiBase_Vtable;
    sub->vtable = gEnbData_Table_145;
    {
        const void *vt_raw = kEnbSceneLinkCursor_Vtable;
        sub->mem_buf_0c.vtable = vt_raw;
    }
    sub->mem_buf_0c.data = NULL;
    sub->mem_buf_0c.size = 0U;
    sub->mem_buf_0c.owned = 0U;
    sub->entries_1c.data = NULL;
    sub->entries_1c.capacity = 0;
    sub->entries_1c.owned = 0U;
    sub->tail_state_a = 0U;
    sub->tail_state_b = 0U;
    sub->header_state_a = 0U;
    sub->header_state_b = 0U;
    sub->vtable = &gEnbData_Table_145[0x10];
    EnbDrawViewport_ProjInit(sub);
    return sub;
}

void *EnbGhostRegionTable7cSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostTable7cSub *sub = self_raw;

    if (sub != NULL) {
        sub->vtable = gEnbData_Table_145;
        EnbSceneTable7cSub_Cleanup(sub);
        if (sub->entries_1c.owned != 0U) {
            CRT____destroy_new_array3(sub->entries_1c.data, EnbGhostRegionEntryB_Destroy, EnbMi3Obj_DeleteThunk, 0);
            sub->entries_1c.owned = 0U;
        }
        sub->entries_1c.data = NULL;
        sub->entries_1c.capacity = 0;
        enb_clear_owned_mem_buf(&sub->mem_buf_0c);
        sub->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_world_arena(sub);
        }
    }
    return sub;
}

void *EnbGhostRegionStreamBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRegionEntryBase *stream = self_raw;

    if (stream != NULL) {
        stream->vtable = gEnbData_Table_144;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(stream);
        }
    }
    return stream;
}

void *EnbGhostWorldRegionNode_Construct(void *self_raw) {
    EnbGhostWorldRegionNodeExt *node = self_raw;

    node->vtable = &kEnbMiBase_Vtable;
    node->vtable = gEnbData_Table_142;
    {
        const void *vt_raw = kEnbSceneLinkCursor_Vtable;
        node->mem_buf_04.vtable = vt_raw;
    }
    node->mem_buf_04.data = NULL;
    node->mem_buf_04.size = 0U;
    node->mem_buf_04.owned = 0U;
    EnbGhostWorldNodeBase_Clear(node);
    node->vtable = gEnbData_Table_143;
    node->entries_54.data = NULL;
    node->entries_54.capacity = 0;
    node->entries_54.owned = 0U;
    {
        const void *vt_raw = kEnbSceneLinkCursor_Vtable;
        node->mem_buf_60.vtable = vt_raw;
    }
    node->mem_buf_60.data = NULL;
    node->mem_buf_60.size = 0U;
    node->mem_buf_60.owned = 0U;
    node->node_state_word = 0U;
    return node;
}

const void *EnbGhostCamAux_GetTypeDesc(void *self_raw) {
    (void)self_raw;
    return kEnbGhostCamAux_TypeDesc;
}

void EnbGhostCamQuery_SetActorArg(void *query_raw, void *actor_raw) {
    EnbGhostCamRayQueryExt *query = query_raw;

    query->actor_override = actor_raw;
}

void EnbGhostCamQuery_TestActor(void *query_raw, void *actor_raw) {
    EnbGhostCamRayQueryExt *query = query_raw;
    EnbGhostActorQueryObj *actor = actor_raw;
    f32 hit_t;
    s32 state_val;

    if ((actor->flags_08 & 0x04U) == 0U) {
        return;
    }
    if (actor->vtable->query_state(actor, 1) == -1) {
        return;
    }
    if ((EnbWorld_RaycastSubRegion(actor, &hit_t, &query->hit_origin, query->inv_dist) & 0xFF) != 0) {
        query->hit_flag = 1U;
        state_val = actor->vtable->query_state(actor, 1);
        query->hit_slot_id = (u32)state_val;
        query->hit_actor = actor_raw;
        query->hit_dir.x *= hit_t;
        query->hit_dir.y *= hit_t;
        query->hit_dir.z *= hit_t;
    }
}

s32 EnbGhostCam_RayQuery(void *query_raw, const void *cam_mat, f32 max_dist) {
    EnbGhostCamRayQueryExt *query = query_raw;
    const EnbMat44 *mat = cam_mat;
    const EnbGhostEnvViewRayLayout *env_view;
    f32 dir_scale;
    f32 inv_dist;
    f32 hit_t;
    EnbGhostActorQueryObj *override_actor;
    void *hit_actor_raw;
    EnbGhostActorQueryObj *hit_actor;

    if (max_dist <= 0.0f) {
        return 0;
    }

    inv_dist = 1.0f / max_dist;
    {
        const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
        env_view = env_raw;
    }
    dir_scale = env_view->cam_cfg_b4->ray_dir_scale;

    query->hit_origin.x = mat->m[3][0];
    query->hit_origin.y = mat->m[3][1];
    query->hit_origin.z = mat->m[3][2];
    query->hit_origin.w = 1.0f;

    query->hit_dir.x = (mat->m[2][0] * dir_scale) * max_dist;
    query->hit_dir.y = (mat->m[2][1] * dir_scale) * max_dist;
    query->hit_dir.z = (mat->m[2][2] * dir_scale) * max_dist;
    query->hit_dir.w = 1.0f;

    query->inv_dist = inv_dist;
    query->hit_flag = 0U;
    query->hit_actor = NULL;
    query->hit_slot_id = 1U;
    query->actor_override = NULL;

    EnbGhostScene_NotifyRenderPass(query->scene_obj, query);

    hit_actor_raw = query->hit_actor;
    hit_actor = hit_actor_raw;
    if (hit_actor != NULL && hit_actor->vtable->query_state(hit_actor, 1) != 2) {
        override_actor = query->actor_override;
        if (override_actor != NULL && (override_actor->flags_08 & 0x04U) != 0U &&
            override_actor->vtable->query_state(override_actor, 1) != -1 &&
            (EnbWorld_RaycastSubRegion(override_actor, &hit_t, &query->hit_origin, query->inv_dist) & 0xFF) != 0) {
            query->hit_flag = 1U;
            query->hit_slot_id = (u32)override_actor->vtable->query_state(override_actor, 1);
            query->hit_actor = override_actor;
            query->hit_dir.x *= hit_t;
            query->hit_dir.y *= hit_t;
            query->hit_dir.z *= hit_t;
        }
    }

    query->vec_40.x = query->hit_origin.x + query->hit_dir.x;
    query->vec_40.y = query->hit_origin.y + query->hit_dir.y;
    query->vec_40.z = query->hit_origin.z + query->hit_dir.z;
    query->vec_40.w = 1.0f;
    return (s32)query->hit_flag;
}
