#include "render/draw_target_pool.h"
#include <stdarg.h>

/* Upstream ee_sdk.h declares SDK/CRT helpers with empty () parameter lists. */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void rebuild_active_slots(EnbDrawTargetPool *pool) {
    s32 active_idx = 0;
    s32 i;
    for (i = 0; i < 128; i++) {
        if (pool->slots[i] != NULL) {
            pool->active_slots[active_idx] = pool->slots[i];
            active_idx += 1;
        }
    }
    pool->active_count = active_idx;
}

static void update_door_rig_nodes(
    EnbDrawTargetPool *pool,
    const EnbDrawTargetNodeSlot *slot,
    s32 door_id,
    u8 match_a,
    u8 match_b,
    u8 next_mode) {
    s32 i;
    if (slot->count == 0) {
        return;
    }

    for (i = 0; i < 128; i++) {
        if (pool->slots[i] == slot->nodes && pool->slots[i] != NULL) {
            s32 k;
            for (k = 0; k < slot->count; k++) {
                EnbGhostTargetNode *node = pool->slots[i + k];
                if (door_id != -1) {
                    const EnbGhostTargetNodeConfig *cfg = node->desc->cfg;
                    if (cfg == NULL || cfg->door_id != door_id) {
                        continue;
                    }
                }
                if (node->state_mode == match_a || node->state_mode == match_b) {
                    node->state_mode = next_mode;
                    node->timer_38 = node->desc->cfg->door_fade_time;
                }
            }
            rebuild_active_slots(pool);
            return;
        }
    }
}

static void spawn_nodes_into_pool(
    EnbDrawTargetPool *pool,
    EnbDrawTargetNodeSlot *slot,
    const EnbGhostTargetLightDesc *lights,
    s32 count,
    const EnbMat44 *mat) {
    s32 i;
    for (i = 0; i < count; i++) {
        const EnbGhostTargetLightDesc *desc = &lights[i];
        EnbVec4f world_pos;
        s32 slot_idx;
        s32 inserted = 0;

        world_pos.x = mat->m[0][0] * desc->pos.x + mat->m[1][0] * desc->pos.y + mat->m[2][0] * desc->pos.z + mat->m[3][0];
        world_pos.y = mat->m[0][1] * desc->pos.x + mat->m[1][1] * desc->pos.y + mat->m[2][1] * desc->pos.z + mat->m[3][1];
        world_pos.z = mat->m[0][2] * desc->pos.x + mat->m[1][2] * desc->pos.y + mat->m[2][2] * desc->pos.z + mat->m[3][2];
        world_pos.w = mat->m[0][3] * desc->pos.x + mat->m[1][3] * desc->pos.y + mat->m[2][3] * desc->pos.z + mat->m[3][3];

        for (slot_idx = 0; slot_idx < 128; slot_idx++) {
            if (pool->slots[slot_idx] == NULL) {
                EnbGhostTargetNode *node = &slot->nodes[i];
                EnbGhostTargetNode_InitFromLight(node, &world_pos, desc);
                pool->slots[slot_idx] = node;
                inserted = 1;
                break;
            }
        }
        if (!inserted) {
            break;
        }
    }
    rebuild_active_slots(pool);
}

static void ensure_memory_arena_ready(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_169);
        gEnbMemoryArena_Initialized = 1U;
    }
}

/* 0x001B3750 */
void EnbDrawTargetPool_AddDoorRig(void *pool_obj, void *slot_obj, void *door_obj) {
    EnbDrawTargetPool *pool = pool_obj;
    const EnbDrawTargetNodeSlot *slot = slot_obj;
    s32 door_id = -1;
    CRT__memcpy(&door_id, &door_obj, sizeof(door_id));
    update_door_rig_nodes(pool, slot, door_id, 2U, 0U, 3U);
}

/* 0x001B38A0 */
void EnbDrawTargetPool_RemoveDoorRig(void *pool_obj, void *slot_obj, void *door_obj) {
    EnbDrawTargetPool *pool = pool_obj;
    const EnbDrawTargetNodeSlot *slot = slot_obj;
    s32 door_id = -1;
    CRT__memcpy(&door_id, &door_obj, sizeof(door_id));
    update_door_rig_nodes(pool, slot, door_id, 3U, 1U, 2U);
}

/* 0x001B4240 */
void EnbDrawTargetPool_DestroySlotArray(EnbDrawTargetPool *pool, EnbDrawTargetNodeSlot *slot) {
    s32 i;
    if (slot->count == 0) {
        return;
    }

    for (i = 0; i < 128; i++) {
        if (pool->slots[i] == slot->nodes && pool->slots[i] != NULL) {
            s32 k;
            for (k = 0; k < slot->count && (i + k) < 128; k++) {
                pool->slots[i + k] = NULL;
            }
            if (slot->owned != 0U) {
                CRT____destroy_new_array3(slot->nodes, EnbMi3Obj_ConstructThunk, EnbMi3Obj_DeleteThunk, 0);
                slot->owned = 0U;
            }
            slot->nodes = NULL;
            slot->count = 0;
            rebuild_active_slots(pool);
            return;
        }
    }
}

/* 0x001B4420 */
void EnbDrawTargetPool_SpawnTransformedNodes(
    EnbDrawTargetPool *pool,
    EnbDrawTargetNodeSlot *slot,
    const EnbGhostTargetLightDesc *lights,
    s32 count,
    const EnbMat44 *mat) {
    EnbDrawTargetPool_AllocNodeArray(slot, count, kEnbStr_TMemory_d_23, count);
    if (count > 0) {
        spawn_nodes_into_pool(pool, slot, lights, count, mat);
    } else {
        rebuild_active_slots(pool);
    }
}

/* 0x001B45D0 */
EnbGhostTargetNode *EnbDrawTargetPool_AllocNodeArray(EnbDrawTargetNodeSlot *slot, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    if (slot->owned != 0U) {
        CRT____destroy_new_array3(slot->nodes, EnbMi3Obj_ConstructThunk, EnbMi3Obj_DeleteThunk, 0);
        slot->owned = 0U;
    }
    slot->nodes = NULL;
    slot->count = 0;

    if (count > 0) {
        void *mem;
        CRT__strncpy(tag_buf, kEnbStr_Empty, 31);
        tag_buf[31] = '\0';
        va_start(args, fmt);
        SCE__vsnprintf(tag_buf, 31, fmt, args);
        va_end(args);
        tag_buf[31] = '\0';

        ensure_memory_arena_ready();
        mem = EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena,
            0U,
            (s32)(count * sizeof(EnbGhostTargetNode) + 0x10U),
            tag_buf);
        slot->nodes = CRT____construct_new_array(
            mem,
            EnbGhostTargetNode_Construct,
            EnbMi3Obj_ConstructThunk,
            (s32)sizeof(EnbGhostTargetNode),
            count);
        slot->count = count;
        slot->owned = 1U;
    }

    return slot->nodes;
}

/* 0x001B47B0 */
void EnbDrawTargetPool_RenderScene(void *pool_obj, void *render_ctx, void *render_flags, void *render_param) {
    EnbDrawTargetPool *pool = pool_obj;
    EnbDrawTargetNodeSlot *slot = render_ctx;
    const EnbGhostVmdLightHeader *const *hdr_ptr = render_flags;
    const EnbMat44 *mat = render_param;
    const EnbGhostVmdLightHeader *hdr;

    if (EnbVmd_IsValidModelMagic(*hdr_ptr) == 0) {
        return;
    }
    hdr = *hdr_ptr;
    if (hdr->light_count == 0) {
        return;
    }

    EnbDrawTargetPool_AllocNodeArray(slot, hdr->light_count, kEnbStr_TMemory_d_23, (s32)hdr->light_count);
    if (hdr->light_count > 0) {
        spawn_nodes_into_pool(pool, slot, hdr->lights, hdr->light_count, mat);
    } else {
        rebuild_active_slots(pool);
    }
}

/* 0x001B4980 */
void EnbDrawTargetPool_ClearFlags(EnbDrawTargetPool *pool) {
    pool->secondary_frustum_active = 0U;
    pool->primary_frustum_override = 0U;
}

/* 0x001B4990 */
void EnbGhostTargetPool_StepFixed(void *pool_head, f32 dt) {
    EnbDrawTargetPool *pool = pool_head;
    s32 i;
    (void)dt;
    for (i = 0; i < 128; i++) {
        EnbGhostTargetNode *node = pool->slots[i];
        if (node != NULL && node->desc->far_end > 0.0f) {
            EnbGhostTargetNode_Step(node);
        }
    }
}

/* 0x001B4A10 */
void EnbGhostTargetPool_StepFrame(void *pool_head) {
    EnbDrawTargetPool *pool = pool_head;
    EnbGhostTargetPool_StepFixed(pool, 0.0f);
    pool->secondary_frustum_active = 0U;
    pool->primary_frustum_override = 0U;
}

/* 0x001B4AA0 */
void EnbGhostTargetPool_Reset(void *pool_head) {
    EnbDrawTargetPool *pool = pool_head;
    s32 i;
    for (i = 0; i < 128; i++) {
        pool->slots[i] = NULL;
        pool->active_slots[i] = NULL;
    }
    rebuild_active_slots(pool);
    pool->frustums[0].active_scalar = 1.0f;
    pool->frustums[1].active_scalar = 1.0f;
}

/* 0x001B4B50 */
void *EnbDrawTargetPool_Cleanup(void *self_raw, s16 delete_flag) {
    EnbDrawTargetPool *pool = self_raw;
    if (pool != NULL) {
        pool->vtable = gEnbData_Table_277;
        if (pool->alloc_list_800 != NULL) {
            EnbDebugAllocHost *dbg = gEnbMenu_VmdDebugRootPtr;
            dbg->vtable->free_block(dbg, pool->alloc_list_800);
        }
        CRT____destroy_arr(&pool->frustums[0], EnbVisionFrustum_Destroy, (s32)sizeof(EnbSpanFrustumState), 2);
        pool->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            ensure_memory_arena_ready();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, pool);
        }
    }
    return pool;
}

/* 0x001B4C40 */
void *EnbDrawTargetPool_Construct(void *pool_raw) {
    EnbDrawTargetPool *pool = pool_raw;
    pool->vtable = &kEnbMiBase_Vtable;
    pool->vtable = gEnbData_Table_277;
    CRT____construct_array(
        &pool->frustums[0],
        EnbDrawTargetFrustum_DefaultInit,
        EnbVisionFrustum_Destroy,
        (s32)sizeof(EnbSpanFrustumState),
        2);
    pool->primary_frustum_enabled = 1U;
    pool->secondary_frustum_active = 0U;
    EnbGhostTargetPool_Reset(pool);
    pool->alloc_list_800 = NULL;
    return pool;
}

/* 0x001B4D50 */
void EnbDrawTargetFrustum_DefaultInit(EnbSpanFrustumState *frustum) {
    EnbVisionFrustum_Construct(frustum, 1.0f);
}
