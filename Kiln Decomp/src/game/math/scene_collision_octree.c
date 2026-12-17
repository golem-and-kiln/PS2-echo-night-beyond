#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "math/scene_collision.h"

static void enb_col_transform_bounds_pt(EnbVec4f *out, const EnbMat44 *mtx, const EnbVec4f *pt) {
    out->x = mtx->m[0][0] * pt->x + mtx->m[1][0] * pt->y + mtx->m[2][0] * pt->z + mtx->m[3][0];
    out->y = mtx->m[0][1] * pt->x + mtx->m[1][1] * pt->y + mtx->m[2][1] * pt->z + mtx->m[3][1];
    out->z = mtx->m[0][2] * pt->x + mtx->m[1][2] * pt->y + mtx->m[2][2] * pt->z + mtx->m[3][2];
    out->w = 1.0f;
}

static s32 enb_col_radius_cull_xz(const EnbCollisionProbeCtx *probe, const void *node_raw, s32 check_y) {
    const EnbSceneNodeWrap *node_wrap = node_raw;
    const EnbColNodeBounds *desc = node_wrap->desc;
    const EnbMat44 *mtx = &probe->mtx_array[probe->group_idx];
    f32 px = probe->pos.x;
    f32 py = probe->pos.y;
    f32 pz = probe->pos.z;
    f32 pr = probe->dir_or_size.y;

    if (probe->is_aabb_mode == 0U) {
        EnbVec4f center;
        f32 sr = desc->sphere_radius;
        enb_col_transform_bounds_pt(&center, mtx, &desc->sphere_center);
        if ((center.x - sr) > (px + pr) || (center.x + sr) < (px - pr)) {
            return 1;
        }
        if ((center.z - sr) > (pz + pr) || (center.z + sr) < (pz - pr)) {
            return 1;
        }
        if (check_y != 0) {
            if ((center.y - sr) > (py + pr) || (center.y + sr) < (py - pr)) {
                return 1;
            }
        }
        return 0;
    }

    {
        EnbVec4f bmin;
        EnbVec4f bmax;
        enb_col_transform_bounds_pt(&bmin, mtx, &desc->aabb_min);
        enb_col_transform_bounds_pt(&bmax, mtx, &desc->aabb_max);
        if (bmin.x > (px + pr) || bmax.x < (px - pr)) {
            return 1;
        }
        if (bmin.z > (pz + pr) || bmax.z < (pz - pr)) {
            return 1;
        }
        if (check_y != 0) {
            f32 height = probe->dir_or_size.x;
            if (bmin.y > py || bmax.y < (py - height)) {
                return 1;
            }
        }
        return 0;
    }
}

static s32 enb_col_range_misses_seg(f32 box_min, f32 box_max, f32 p0, f32 p1) {
    if (box_min > p0 && box_min > p1) {
        return 1;
    }
    if (box_max < p0 && box_max < p1) {
        return 1;
    }
    return 0;
}

static void enb_col_init_static_probe(EnbCollisionProbeCtx *probe, u8 *inited_flag, const EnbCollisionProbeVtable *vtable,
                                      const EnbCollisionProbeInit *params) {
    if (*inited_flag == 0) {
        probe->scene_data = NULL;
        probe->vtable = vtable;
        probe->pos.w = 1.0f;
        *inited_flag = 1;
        probe->mtx_array = NULL;
        probe->group_idx = 0;
        probe->cb = NULL;
    }
    probe->pos.x = params->pos.x;
    probe->pos.y = params->pos.y;
    probe->pos.z = params->pos.z;
    probe->pos.w = params->pos.w;
    probe->dir_or_size.x = params->height;
    probe->dir_or_size.y = params->radius;
}

static s32 enb_col_run_enabled_probe(u32 enabled, EnbCollisionProbeCtx *probe, void *callback,
                                     const void *root_cursor, const void *mesh_ctx) {
    if (enabled != 0U) {
        probe->cb = callback;
        EnbHitModel_DrawVisibleMeshes(probe, root_cursor, mesh_ctx);
    }
    return 0;
}

/** Tests whether an octree node AABB/sphere overlaps the floor probe XZ radius. Returns 1 if culled. */
s32 EnbCollision_FloorProbe_TestBounds(const EnbCollisionProbeCtx *probe, const void *node_raw) {
    return enb_col_radius_cull_xz(probe, node_raw, 0);
}

/** Runs the floor probe against a scene octree root when floor collision is enabled. */
s32 EnbCollision_RunFloorProbe(EnbCollisionProbeCtx *probe, void *callback, const void *root_cursor, const void *mesh_ctx) {
    return enb_col_run_enabled_probe(gEnbCollision_FloorEnabled, probe, callback, root_cursor, mesh_ctx);
}

/** Lazily initializes and configures the singleton floor collision probe context. */
EnbCollisionProbeCtx *EnbCollision_InitFloorProbe(const EnbCollisionProbeInit *params) {
    enb_col_init_static_probe(&gEnbCol_StaticFloorProbe, &gEnbCol_StaticFloorProbeInited,
                              &kEnbCollisionFloorProbe_Vtable, params);
    return &gEnbCol_StaticFloorProbe;
}

/** Tests whether an octree node AABB/sphere overlaps the wall cylinder bounds. Returns 1 if culled. */
s32 EnbCollision_WallProbe_TestBounds(const EnbCollisionProbeCtx *probe, const void *node_raw) {
    return enb_col_radius_cull_xz(probe, node_raw, 1);
}

/** Runs the wall probe against a scene octree root when wall collision is enabled. */
s32 EnbCollision_RunWallProbe(EnbCollisionProbeCtx *probe, void *callback, const void *root_cursor, const void *mesh_ctx) {
    return enb_col_run_enabled_probe(gEnbCollision_WallEnabled, probe, callback, root_cursor, mesh_ctx);
}

/** Lazily initializes and configures the singleton wall collision probe context. */
EnbCollisionProbeCtx *EnbCollision_InitWallProbe(const EnbCollisionProbeInit *params) {
    enb_col_init_static_probe(&gEnbCol_StaticWallProbe, &gEnbCol_StaticWallProbeInited,
                              &kEnbCollisionWallProbe_Vtable, params);
    return &gEnbCol_StaticWallProbe;
}

/** Tests whether an octree node AABB/sphere overlaps the sphere/ray probe segment. Returns 1 if culled. */
s32 EnbCollision_SphereProbe_TestBounds(const EnbCollisionProbeCtx *probe, const void *node_raw) {
    const EnbSceneNodeWrap *node_wrap = node_raw;
    const EnbColNodeBounds *desc = node_wrap->desc;
    const EnbMat44 *mtx = &probe->mtx_array[probe->group_idx];

    if (probe->is_aabb_mode == 0U) {
        EnbVec4f center;
        f32 sr = desc->sphere_radius;
        enb_col_transform_bounds_pt(&center, mtx, &desc->sphere_center);
        if (enb_col_range_misses_seg(center.x - sr, center.x + sr, probe->pos.x, probe->pos.x + probe->dir_or_size.x) != 0) {
            return 1;
        }
        if (enb_col_range_misses_seg(center.z - sr, center.z + sr, probe->pos.z, probe->pos.z + probe->dir_or_size.z) != 0) {
            return 1;
        }
        if (enb_col_range_misses_seg(center.y - sr, center.y + sr, probe->pos.y, probe->pos.y + probe->dir_or_size.y) != 0) {
            return 1;
        }
        return 0;
    }

    {
        EnbVec4f bmin;
        EnbVec4f bmax;
        enb_col_transform_bounds_pt(&bmin, mtx, &desc->aabb_min);
        enb_col_transform_bounds_pt(&bmax, mtx, &desc->aabb_max);
        if (enb_col_range_misses_seg(bmin.x, bmax.x, probe->pos.x, probe->pos.x + probe->dir_or_size.x) != 0) {
            return 1;
        }
        if (enb_col_range_misses_seg(bmin.z, bmax.z, probe->pos.z, probe->pos.z + probe->dir_or_size.z) != 0) {
            return 1;
        }
        if (enb_col_range_misses_seg(bmin.y, bmax.y, probe->pos.y, probe->pos.y + probe->dir_or_size.y) != 0) {
            return 1;
        }
        return 0;
    }
}

/** Runs the sphere/ray probe against a scene octree root when sphere collision is enabled. */
s32 EnbCollision_RunSphereProbe(EnbCollisionProbeCtx *probe, void *callback, const void *root_cursor, const void *mesh_ctx) {
    return enb_col_run_enabled_probe(gEnbCollision_SphereEnabled, probe, callback, root_cursor, mesh_ctx);
}

/** Resets a caller-allocated collision probe context to the sphere probe vtable. */
EnbCollisionProbeCtx *EnbCollision_ResetProbeBase(EnbCollisionProbeCtx *probe) {
    probe->scene_data = NULL;
    probe->vtable = &kEnbCollisionSphereProbe_Vtable;
    probe->pos.w = 1.0f;
    probe->dir_or_size.w = 1.0f;
    probe->mtx_array = NULL;
    probe->group_idx = 0;
    probe->cb = NULL;
    return probe;
}

static void enb_col_visit_octree_grandchild(EnbCollisionProbeCtx *probe, const EnbColOctreeNode *grandchild) {
    if (EnbHitBspRef_IsNull(&grandchild) != 0) {
        return;
    }
    if (EnbHitBspRef_HasExtra(&grandchild) != 0) {
        const EnbColOctreeNode *sub = NULL;
        EnbHitBspRef_SetExtra(&sub, &grandchild);
        EnbCollision_TraverseOctree(probe, &sub);
    }
    if ((u8)probe->vtable->test_bounds(probe, &grandchild) == 1U) {
        return;
    }
    if (EnbHitBspRef_HasRight(&grandchild) != 0) {
        const EnbColOctreeNode *sub = NULL;
        EnbHitBspRef_SetRight(&sub, &grandchild);
        EnbCollision_TraverseOctree(probe, &sub);
    }
    probe->vtable->test_mesh(probe, &grandchild);
}

static void enb_col_visit_octree_child(EnbCollisionProbeCtx *probe, const EnbColOctreeNode *child) {
    if (child == NULL) {
        return;
    }
    if (child->right != NULL) {
        const EnbColOctreeNode *right_gc = NULL;
        EnbHitBspRef_SetExtra(&right_gc, &child);
        enb_col_visit_octree_grandchild(probe, right_gc);
    }
    if ((u8)probe->vtable->test_bounds(probe, &child) == 1U) {
        return;
    }
    if (child->left != NULL) {
        const EnbColOctreeNode *left_gc = NULL;
        EnbHitBspRef_SetRight(&left_gc, &child);
        enb_col_visit_octree_grandchild(probe, left_gc);
    }
    probe->vtable->test_mesh(probe, &child);
}

/** Recursively traverses binary spatial/octree collision nodes matching probe bounds. */
void EnbCollision_TraverseOctree(void *probe_raw, const void *cursor_raw) {
    EnbCollisionProbeCtx *probe = probe_raw;
    const EnbColOctreeNode *const *cursor = cursor_raw;
    const EnbColOctreeNode *node = *cursor;
    if (node == NULL) {
        return;
    }
    enb_col_visit_octree_child(probe, node->right);
    if ((u8)probe->vtable->test_bounds(probe, cursor) == 1U) {
        return;
    }
    enb_col_visit_octree_child(probe, node->left);
    probe->vtable->test_mesh(probe, cursor);
}
