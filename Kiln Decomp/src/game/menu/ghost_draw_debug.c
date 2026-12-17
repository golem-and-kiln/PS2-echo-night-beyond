/* Scene draw-order debug menu initialization, raycast queries, and env layer accessors. */

#include "menu/ghost_draw_debug.h"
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

static void enb_draw_debug_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1;
    }
}

void EnbGhostModelSys_InitDrawOrderMenu(void *model_sys_raw, void *scene_raw) {
    EnbGhostModelSysView *model_sys = model_sys_raw;
    void *zorder_raw = &model_sys->zorder_main;
    char labels[ENB_DRAW_ORDER_BUCKET_COUNT][36];
    EnbTweakerFolder *folder;
    s32 i;

    EnbDrawZOrderTable_InitBuckets(zorder_raw, 14, 1000, -100.0f, 100.0f);
    model_sys->zorder_main.flags_28->bucket_2_enabled = 1U;
    model_sys->zorder_main.flags_28->bucket_3_enabled = 1U;
    model_sys->zorder_main.flags_28->bucket_7_enabled = 1U;
    EnbGhostModelSys_AttachScene(&model_sys->cam_extra, scene_raw);
    EnbDrawZOrderAux_Reset(&model_sys->zorder_aux);

    if (gEnbWorld_DrawOrderMenuInitialized == 1U) {
        return;
    }

    for (i = 0; i < ENB_DRAW_ORDER_BUCKET_COUNT; i++) {
        CRT__memcpy(labels[i], kEnbWorld_DrawOrderLabels[i], 36U);
    }

    folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, kEnbStr_DrawOrder);
    for (i = 0; i < ENB_DRAW_ORDER_BUCKET_COUNT; i++) {
        char formatted_label[256];
        EnbTweakerComboBox *combo;

        gEnbWorld_DrawOrderEnabled[i] = 1U;
        Sce_InternalHelper_960(formatted_label, kEnbStr_s_s_3, labels[i]);
        enb_draw_debug_ensure_arena();
        combo = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, sizeof(EnbTweakerComboBox), kEnbStr_ComboBox);
        if (combo != NULL) {
            s32 opt_idx = 0;

            EnbTweakerIntItem_Init(combo, formatted_label, &combo->selected_idx, 0, 1, 1, 1);
            combo->base.vtable = &kEnbDebugComboBox_Vtable;
            combo->target_ptr = &gEnbWorld_DrawOrderEnabled[i];
            combo->options = kEnbDebug_OnOffOptions;

            if (combo->base.max_val >= 0) {
                while (opt_idx <= combo->base.max_val) {
                    if ((u8)combo->options[opt_idx].value == gEnbWorld_DrawOrderEnabled[i]) {
                        break;
                    }
                    opt_idx++;
                }
                if (opt_idx > combo->base.max_val) {
                    opt_idx = -1;
                }
            } else {
                opt_idx = -1;
            }
            combo->selected_idx = opt_idx;
        }
        folder->vtable->add_item(folder, combo, 1);
    }

    gEnbWorld_DrawOrderMenuInitialized = 1U;
}

void EnbGhostDraw_RaycastMeshPool(void *query_raw, void *ray_pos, void *pool_storage) {
    EnbGhostRayQueryView *query = query_raw;
    EnbGhostRaySegPos *seg_pos = ray_pos;
    EnbGhostColliderStorage *pool = pool_storage;
    EnbGhostColliderObj **it = pool->items;
    EnbGhostColliderObj **end = pool->items + pool->count;
    void *hit_unused = NULL;

    for (; it != end; it++) {
        EnbGhostColliderObj *col = *it;
        EnbGhostRayStepHit step_hit;
        f32 scaled_x;

        if (col->vtable->raycast_mesh(col, &step_hit, seg_pos) == 0) {
            continue;
        }

        scaled_x = step_hit.nx * step_hit.scale;
        if (scaled_x == 0.0f) {
            continue;
        }

        query->hit_flag = 1U;
        query->hit_obj = col;
        query->hit_sub_obj = hit_unused;
        seg_pos->pos.x += step_hit.t * step_hit.scale;
        seg_pos->pos.y += step_hit.nx * step_hit.scale;
        seg_pos->pos.z += step_hit.ny * step_hit.scale;
    }
}

void EnbGhostDraw_RaycastQuery(void *query_obj, const EnbVec4f *origin, const EnbVec4f *dir) {
    EnbGhostRayQueryView *query = query_obj;
    EnbGhostSceneView *scene = query->scene;
    EnbGhostRaySegPos seg_pos;
    void **it;
    void **end;

    seg_pos.pos = dir[0];
    seg_pos.dir = dir[1];
    seg_pos.pos.x += origin->x;
    seg_pos.pos.z += origin->z;

    it = scene->dispatch_cursor.items;
    end = it + scene->dispatch_cursor.count;
    for (; it != end; it++) {
        EnbGhostColliderObj *col = *it;
        EnbGhostRayStepHit step_hit;

        if (col->vtable->raycast_obj(col, &step_hit, &seg_pos) != 0) {
            seg_pos.pos.x += step_hit.t * step_hit.scale;
            seg_pos.pos.y += step_hit.nx * step_hit.scale;
            seg_pos.pos.z += step_hit.ny * step_hit.scale;
        }
    }

    it = scene->dispatch_cursor.items;
    end = it + scene->dispatch_cursor.count;
    for (; it != end; it++) {
        EnbGhostColliderObj *col = *it;
        EnbGhostRayStepHit step_hit;

        if (col->vtable->raycast_obj(col, &step_hit, &seg_pos) != 0) {
            seg_pos.pos.x += step_hit.t * step_hit.scale;
            seg_pos.pos.y += step_hit.nx * step_hit.scale;
            seg_pos.pos.z += step_hit.ny * step_hit.scale;
        }
    }

    seg_pos.pos.y += origin->y;
    EnbGhostDraw_RaycastMeshPool(query, &seg_pos, &scene->dispatch_cursor);
    EnbGhostDraw_RaycastMeshPool(query, &seg_pos, &scene->dispatch_cursor);

    query->out_delta.x = seg_pos.pos.x - origin->x;
    query->out_delta.y = seg_pos.pos.y - origin->y;
    query->out_delta.z = seg_pos.pos.z - origin->z;
    query->out_delta.w = 1.0f;
}

void EnbGhostRayQuery_UpdateFromSlotB(void *query_raw, void *collider_raw) {
    EnbGhostRayQueryView *query = query_raw;
    EnbGhostColliderObj *col = collider_raw;
    f32 hit_dist;

    if ((col->flags_08 & 4U) == 0U) {
        return;
    }
    if (col->vtable->get_slot_id(col, 0) == -1) {
        return;
    }
    if (col->vtable->test_segment_b(col, &hit_dist, &query->seg_start) == 0U) {
        return;
    }

    query->hit_flag = 1U;
    query->hit_slot_id = col->vtable->get_slot_id(col, 0);
    query->hit_sub_obj = col;
    query->seg_dir.x *= hit_dist;
    query->seg_dir.y *= hit_dist;
    query->seg_dir.z *= hit_dist;
}

void EnbGhostRayQuery_SetHitObj(void *query_raw, void *hit_obj) {
    EnbGhostRayQueryView *query = query_raw;

    query->hit_extra = hit_obj;
}

void EnbGhostRayQuery_UpdateFromSlotA(void *query_raw, void *collider_raw) {
    EnbGhostRayQueryView *query = query_raw;
    EnbGhostColliderObj *col = collider_raw;
    f32 hit_dist;

    if ((col->flags_08 & 4U) == 0U) {
        return;
    }
    if (col->vtable->get_slot_id(col, 0) == -1) {
        return;
    }
    if (col->vtable->test_segment_b(col, &hit_dist, &query->seg_start) == 0U) {
        return;
    }

    query->hit_flag = 1U;
    query->hit_slot_id = col->vtable->get_slot_id(col, 0);
    query->hit_sub_obj = col;
    query->seg_dir.x *= hit_dist;
    query->seg_dir.y *= hit_dist;
    query->seg_dir.z *= hit_dist;
}

u8 EnbGhostRayQuery_EvalSegment(void *query_raw, const void *seg_raw) {
    EnbGhostRayQueryView *query = query_raw;
    const EnbGhostRaySegPos *seg = seg_raw;
    EnbGhostSceneView *scene = query->scene;
    void **it;
    void **end;
    EnbGhostColliderObj *sub_obj;

    query->hit_flag = 0U;
    query->hit_sub_obj = NULL;
    query->hit_slot_id = 1;
    query->hit_extra = NULL;
    query->seg_start = seg->pos;
    query->seg_dir = seg->dir;

    it = scene->dispatch_cursor.items;
    end = it + scene->dispatch_cursor.count;
    for (; it != end; it++) {
        EnbGhostColliderObj *col = *it;

        col->vtable->eval_ray_hit(col, query);
    }

    if (query->hit_sub_obj != NULL) {
        EnbGhostColliderObj *hit_col = query->hit_sub_obj;

        if (hit_col->vtable->get_slot_id(hit_col, 0) != 2) {
            sub_obj = query->hit_extra;
            if (sub_obj != NULL && ((sub_obj->flags_08 & 4U) != 0U)) {
                if (sub_obj->vtable->get_slot_id(sub_obj, 0) != -1) {
                    f32 hit_dist;

                    if (sub_obj->vtable->test_segment_b(sub_obj, &hit_dist, &query->seg_start) != 0U) {
                        query->hit_flag = 1U;
                        query->hit_slot_id = sub_obj->vtable->get_slot_id(sub_obj, 0);
                        query->hit_sub_obj = sub_obj;
                        query->seg_dir.x *= hit_dist;
                        query->seg_dir.y *= hit_dist;
                        query->seg_dir.z *= hit_dist;
                    }
                }
            }
        }
    }

    query->out_delta.x = query->seg_start.x + query->seg_dir.x;
    query->out_delta.y = query->seg_start.y + query->seg_dir.y;
    query->out_delta.z = query->seg_start.z + query->seg_dir.z;
    query->out_delta.w = 1.0f;
    return query->hit_flag;
}

void *EnbGhostRayQuery_Construct(void *query_raw, void *scene_raw) {
    EnbGhostRayQueryView *query = query_raw;

    query->vtable = kEnbGhostRayQueryBase_Vtable;
    query->vtable = kEnbGhostRayQuery_Vtable;
    query->scene = scene_raw;
    query->seg_dir.w = 1.0f;
    query->seg_start.w = 1.0f;
    query->out_delta.w = 1.0f;
    query->hit_flag = 0U;
    query->hit_sub_obj = NULL;
    query->hit_slot_id = 1;
    query->hit_extra = NULL;
    return query;
}

void *EnbMapEnvLayerA_FindTextureById(void *layer_raw, s32 tex_id) {
    EnbMapEnvLayerView *layer = layer_raw;
    union {
        const void *cptr;
        void *ptr;
    } entry;

    if (layer->mem_buf_count <= 0) {
        return NULL;
    }
    entry.cptr = NULL;
    EnbResourceDirectory_Lookup(&entry.cptr, layer->res_dir, tex_id);
    return entry.ptr;
}

void *EnbMapEnvLayerA_GetEnvGroup(void *layer_raw, s32 group_idx) {
    EnbMapEnvLayerA *layer = layer_raw;

    if ((u32)group_idx < (u32)layer->env_groups.capacity) {
        EnbMapEnvGroup *groups = layer->env_groups.data;

        return &groups[group_idx];
    }
    return NULL;
}

void *EnbMapEnvLayerA_GetLinkSlotElem(void *layer_raw, s32 slot_idx, s32 elem_idx) {
    EnbMapEnvLayerA *layer = layer_raw;
    EnbArrayStorage *slot = &layer->link_slots[slot_idx];

    if ((u32)elem_idx < (u32)slot->capacity) {
        EnbMapEnvLinkNode *nodes = slot->data;

        return &nodes[elem_idx];
    }
    return NULL;
}
