#include <math.h>
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "math/scene_collision.h"

#define ENB_COL_NORMAL_EPS      0.01f
#define ENB_COL_SLOPE_COS_LIMIT 0.99f

static const u32 kEnbCol_NextVertIdx[3] = { 1U, 2U, 0U };

static void enb_col_transform_vec4(EnbVec4f *out, const EnbMat44 *mtx, const EnbVec4f *src, f32 w) {
    out->x = mtx->m[0][0] * src->x + mtx->m[1][0] * src->y + mtx->m[2][0] * src->z + mtx->m[3][0] * w;
    out->y = mtx->m[0][1] * src->x + mtx->m[1][1] * src->y + mtx->m[2][1] * src->z + mtx->m[3][1] * w;
    out->z = mtx->m[0][2] * src->x + mtx->m[1][2] * src->y + mtx->m[2][2] * src->z + mtx->m[3][2] * w;
    out->w = mtx->m[0][3] * src->x + mtx->m[1][3] * src->y + mtx->m[2][3] * src->z + mtx->m[3][3] * w;
}

static void enb_col_get_mesh_context(const EnbCollisionProbeCtx *probe, const void *mesh_raw,
                                     const EnbColGroupData **out_group, const EnbMat44 **out_mtx,
                                     const EnbColTriangle **out_tris, const EnbColTriangle **out_end) {
    const EnbColSceneOwner *owner = probe->scene_data;
    const EnbColSceneRoot *root = owner->root;
    const EnbSceneMeshHitObj *mesh_obj = mesh_raw;
    const EnbColMeshDesc *desc = mesh_obj->desc;
    *out_group = &root->groups[probe->group_idx];
    *out_mtx = &probe->mtx_array[probe->group_idx];
    *out_tris = desc->tris;
    *out_end = desc->tris + desc->tri_count;
}

static s32 enb_col_triangle_outside_slab(const EnbVec4f *verts, f32 min_x, f32 max_x, f32 min_z, f32 max_z) {
    if (verts[0].x > max_x && verts[1].x > max_x && verts[2].x > max_x) {
        return 1;
    }
    if (verts[0].x < min_x && verts[1].x < min_x && verts[2].x < min_x) {
        return 1;
    }
    if (verts[0].z > max_z && verts[1].z > max_z && verts[2].z > max_z) {
        return 1;
    }
    if (verts[0].z < min_z && verts[1].z < min_z && verts[2].z < min_z) {
        return 1;
    }
    return 0;
}

static void enb_col_load_tri_geom(const EnbColGroupData *group, const EnbMat44 *mtx, const EnbColTriangle *tri,
                                  EnbVec4f *out_verts, EnbVec4f *out_edges) {
    s32 i;
    for (i = 0; i < 3; i++) {
        enb_col_transform_vec4(&out_verts[i], mtx, &group->verts[tri->corners[i].v_idx], 1.0f);
        enb_col_transform_vec4(&out_edges[i], mtx, &group->normals[tri->corners[i].edge_n_idx], 0.0f);
    }
}

static void enb_col_normalize_xz(f32 x, f32 z, EnbVec4f *out) {
    f32 len = sqrtf(x * x + z * z);
    out->x = x;
    out->y = 0.0f;
    out->z = z;
    out->w = 1.0f;
    if (len > 0.0f) {
        out->x /= len;
        out->y /= len;
        out->z /= len;
    }
}

static s32 enb_col_point_in_tri_xz(const EnbVec4f *verts, const EnbVec4f *edges, f32 px, f32 pz, f32 ny) {
    s32 i;
    for (i = 2; i >= 0; i--) {
        f32 cross_xz = edges[i].z * (px - verts[i].x) - edges[i].x * (pz - verts[i].z);
        if (ny < 0.0f) {
            if (edges[i].z * (px - verts[i].x) <= edges[i].x * (pz - verts[i].z)) {
                return 0;
            }
        } else {
            if (cross_xz >= 0.0f) {
                continue;
            }
            return 0;
        }
    }
    return 1;
}

static f32 enb_col_floor_plane_y(const EnbVec4f *v0, const EnbVec4f *n, f32 px, f32 pz) {
    return (n->x * (v0->x - px) + n->z * (v0->z - pz) + n->y * v0->y) / n->y;
}

static s32 enb_col_wall_emit_hit(EnbCollisionProbeCtx *probe, const EnbColTriangle *tri, const EnbVec4f *n,
                                 const EnbVec3f *hit_pos, const EnbVec3f *query_pos, f32 dist_sq, f32 radius) {
    EnbColWallCbObj *cb = probe->cb;
    EnbVec4f hit4;
    EnbVec4f push4;
    f32 pen;

    hit4.x = hit_pos->x;
    hit4.y = hit_pos->y;
    hit4.z = hit_pos->z;
    hit4.w = 1.0f;

    push4.x = query_pos->x - hit_pos->x;
    push4.y = query_pos->y - hit_pos->y;
    push4.z = query_pos->z - hit_pos->z;
    push4.w = 1.0f;

    pen = radius - sqrtf(dist_sq);
    return cb->vtable->on_hit(cb, &hit4, &push4, n, tri, 0, 1, probe, pen);
}

/** Floor heightfield collision probe across all floor triangles in a mesh chunk. */
void EnbCollision_ProbeFloorTriMesh(EnbCollisionProbeCtx *probe, const void *mesh_raw) {
    const EnbColGroupData *group;
    const EnbMat44 *mtx;
    const EnbColTriangle *tri;
    const EnbColTriangle *tri_end;
    EnbColFloorCbObj *cb = probe->cb;
    f32 px = probe->pos.x;
    f32 pz = probe->pos.z;
    f32 radius = probe->dir_or_size.y;
    f32 radius_sq = radius * radius;
    f32 min_x = px - radius;
    f32 max_x = px + radius;
    f32 min_z = pz - radius;
    f32 max_z = pz + radius;

    enb_col_get_mesh_context(probe, mesh_raw, &group, &mtx, &tri, &tri_end);

    for (; tri < tri_end; tri++) {
        const EnbColMatFlags *mat = &group->mat_flags[tri->mat_idx];
        EnbVec4f verts[3];
        EnbVec4f edges[3];
        EnbVec4f tri_n;
        f32 test_x = px;
        f32 test_z = pz;
        s32 pushed = 0;
        s32 i;

        if (mat->floor_flag != 0xFFU) {
            continue;
        }
        if (gEnbCollision_FilterAltFlag != 0 && mat->alt_flag == 0U) {
            continue;
        }

        enb_col_transform_vec4(&tri_n, mtx, &group->normals[tri->tri_normal_idx], 0.0f);
        if (fabsf(tri_n.y) < ENB_COL_NORMAL_EPS) {
            continue;
        }

        enb_col_load_tri_geom(group, mtx, tri, verts, edges);
        if (enb_col_triangle_outside_slab(verts, min_x, max_x, min_z, max_z) != 0) {
            continue;
        }

        if (fabsf(tri_n.y) <= ENB_COL_SLOPE_COS_LIMIT) {
            f32 nxz_len = sqrtf(tri_n.x * tri_n.x + tri_n.z * tri_n.z);
            f32 ux = (nxz_len > 0.0f) ? (tri_n.x / nxz_len) : tri_n.x;
            f32 uz = (nxz_len > 0.0f) ? (tri_n.z / nxz_len) : tri_n.z;
            test_x -= ENB_COL_SLOPE_COS_LIMIT * radius * ux;
            test_z -= ENB_COL_SLOPE_COS_LIMIT * radius * uz;
            pushed = 1;
        }

        if (enb_col_point_in_tri_xz(verts, edges, test_x, test_z, tri_n.y) != 0) {
            f32 hit_y = enb_col_floor_plane_y(&verts[0], &tri_n, test_x, test_z);
            if (cb->vtable->on_hit(cb, &tri_n, tri, probe, hit_y) == 0) {
                return;
            }
            continue;
        }

        if (pushed != 0) {
            test_x = px;
            test_z = pz;
        }

        for (i = 2; i >= 0; i--) {
            f32 ex = edges[i].x;
            f32 ez = edges[i].z;
            f32 edge_len_sq;
            f32 proj_t;
            f32 cx;
            f32 cz;
            f32 dist_sq;
            f32 chord_half;
            EnbVec4f dirs[2];
            s32 d;

            if (ex == 0.0f && ez == 0.0f) {
                continue;
            }

            edge_len_sq = ex * ex + ez * ez;
            proj_t = -(ex * (verts[i].x - test_x) + ez * (verts[i].z - test_z)) / edge_len_sq;
            cx = verts[i].x + proj_t * ex;
            cz = verts[i].z + proj_t * ez;
            dist_sq = (cx - test_x) * (cx - test_x) + (cz - test_z) * (cz - test_z);
            if (dist_sq > radius_sq) {
                continue;
            }

            chord_half = sqrtf(radius_sq - dist_sq);
            if (chord_half < ENB_COL_NORMAL_EPS) {
                continue;
            }

            {
                f32 d0_sq = (verts[i].x - cx) * (verts[i].x - cx) + (verts[i].z - cz) * (verts[i].z - cz);
                const EnbVec4f *v_next = &verts[kEnbCol_NextVertIdx[i]];
                f32 d1_sq = (v_next->x - cx) * (v_next->x - cx) + (v_next->z - cz) * (v_next->z - cz);
                if (d0_sq > edge_len_sq || d1_sq > edge_len_sq) {
                    continue;
                }
            }

            enb_col_normalize_xz(cx - test_x, cz - test_z, &dirs[0]);
            enb_col_normalize_xz(-(cx - test_x), -(cz - test_z), &dirs[1]);

            for (d = 1; d >= 0; d--) {
                f32 sx = cx + chord_half * dirs[d].x;
                f32 sz = cz + chord_half * dirs[d].z;
                f32 hit_y;
                if (fabsf(ex) > fabsf(ez)) {
                    hit_y = verts[i].y + (-edges[i].y * (verts[i].x - sx)) / ex;
                } else {
                    hit_y = verts[i].y + (-edges[i].y * (verts[i].z - sz)) / ez;
                }
                if (cb->vtable->on_hit(cb, &tri_n, tri, probe, hit_y) == 0) {
                    return;
                }
                if (fabsf(tri_n.y) > ENB_COL_SLOPE_COS_LIMIT) {
                    break;
                }
            }
        }

        if (((test_x - verts[0].x) * (test_x - verts[0].x) + (test_z - verts[0].z) * (test_z - verts[0].z)) <= radius_sq) {
            if (cb->vtable->on_hit(cb, &tri_n, tri, probe, verts[0].y) == 0) {
                return;
            }
        }
    }
}

/** Cylinder wall collision probe testing vertical surfaces within height and radius. */
void EnbCollision_WallCylProbeTriMesh(EnbCollisionProbeCtx *probe, const void *mesh_raw) {
    const EnbColGroupData *group;
    const EnbMat44 *mtx;
    const EnbColTriangle *tri;
    const EnbColTriangle *tri_end;
    f32 px = probe->pos.x;
    f32 py = probe->pos.y;
    f32 pz = probe->pos.z;
    f32 height = probe->dir_or_size.x;
    f32 radius = probe->dir_or_size.y;
    f32 radius_sq = radius * radius;
    f32 min_x = px - radius;
    f32 max_x = px + radius;
    f32 min_y = py - height;
    f32 min_z = pz - radius;
    f32 max_z = pz + radius;

    enb_col_get_mesh_context(probe, mesh_raw, &group, &mtx, &tri, &tri_end);

    for (; tri < tri_end; tri++) {
        const EnbColMatFlags *mat = &group->mat_flags[tri->mat_idx];
        EnbVec4f verts[3];
        EnbVec4f edges[3];
        EnbVec4f tri_n;
        f32 dist_to_plane;
        f32 nxz_sq;
        f32 plane_t;
        EnbVec3f hit_pt;
        EnbVec3f query_pt;
        s32 vert_inside_y = 0;
        s32 c;
        s32 i;

        if (mat->wall_flag != 0xFFU) {
            continue;
        }
        if (gEnbCollision_FilterAltFlag != 0 && mat->alt_flag == 0U) {
            continue;
        }

        enb_col_transform_vec4(&tri_n, mtx, &group->normals[tri->tri_normal_idx], 0.0f);
        if (fabsf(tri_n.y) >= ENB_COL_SLOPE_COS_LIMIT) {
            continue;
        }

        enb_col_load_tri_geom(group, mtx, tri, verts, edges);
        if (enb_col_triangle_outside_slab(verts, min_x, max_x, min_z, max_z) != 0) {
            continue;
        }
        if (verts[0].y > py && verts[1].y > py && verts[2].y > py) {
            continue;
        }
        if (verts[0].y < min_y && verts[1].y < min_y && verts[2].y < min_y) {
            continue;
        }

        nxz_sq = tri_n.x * tri_n.x + tri_n.z * tri_n.z;
        if (nxz_sq <= 0.0f) {
            continue;
        }

        for (c = 1; c >= 0; c--) {
            f32 test_y = (c == 1) ? py : min_y;
            f32 dot_plane = tri_n.x * (verts[0].x - px) + tri_n.y * (verts[0].y - test_y) + tri_n.z * (verts[0].z - pz);
            f32 hx;
            f32 hz;
            f32 hz_dist_sq;
            s32 inside = 1;

            if (c == 1) {
                if (dot_plane > radius || (tri_n.x * (px - verts[0].x) + tri_n.z * (pz - verts[0].z)) < 0.0f) {
                    /* Still test bottom cap or edge projection when inside valid band */
                }
            }

            dist_to_plane = tri_n.x * (px - verts[0].x) + tri_n.y * (test_y - verts[0].y) + tri_n.z * (pz - verts[0].z);
            if (dist_to_plane < 0.0f || dist_to_plane > radius) {
                continue;
            }

            plane_t = -dist_to_plane / nxz_sq;
            hx = px + plane_t * tri_n.x;
            hz = pz + plane_t * tri_n.z;
            hit_pt.x = hx;
            hit_pt.y = test_y;
            hit_pt.z = hz;
            query_pt.x = px;
            query_pt.y = test_y;
            query_pt.z = pz;

            if (edges[0].w >= 0.0f) {
                /* Evaluate planar point-in-triangle across dominant normal plane */
                for (i = 2; i >= 0; i--) {
                    f32 cross_xy = edges[i].x * (test_y - verts[i].y) - edges[i].y * (hx - verts[i].x);
                    f32 cross_yz = edges[i].y * (hz - verts[i].z) - edges[i].z * (test_y - verts[i].y);
                    f32 cross_zx = edges[i].z * (hx - verts[i].x) - edges[i].x * (hz - verts[i].z);
                    if (fabsf(tri_n.z) >= fabsf(tri_n.x)) {
                        if (fabsf(tri_n.z) >= fabsf(tri_n.y)) {
                            if ((tri_n.z >= 0.0f && cross_xy < 0.0f) || (tri_n.z < 0.0f && cross_xy > 0.0f)) {
                                inside = 0;
                                break;
                            }
                        } else if ((tri_n.y >= 0.0f && cross_zx < 0.0f) || (tri_n.y < 0.0f && cross_zx > 0.0f)) {
                            inside = 0;
                            break;
                        }
                    } else if (fabsf(tri_n.x) >= fabsf(tri_n.y)) {
                        if ((tri_n.x >= 0.0f && cross_yz < 0.0f) || (tri_n.x < 0.0f && cross_yz > 0.0f)) {
                            inside = 0;
                            break;
                        }
                    } else if ((tri_n.y >= 0.0f && cross_zx < 0.0f) || (tri_n.y < 0.0f && cross_zx > 0.0f)) {
                        inside = 0;
                        break;
                    }
                }
            }

            if (inside != 0) {
                hz_dist_sq = (px - hx) * (px - hx) + (pz - hz) * (pz - hz);
                if (hz_dist_sq <= radius_sq) {
                    if (enb_col_wall_emit_hit(probe, tri, &tri_n, &hit_pt, &query_pt, hz_dist_sq, radius) == 0) {
                        return;
                    }
                    vert_inside_y = 1;
                    break;
                }
            }

            for (i = 2; i >= 0; i--) {
                f32 ex = edges[i].x;
                f32 ey = edges[i].y;
                f32 ez = edges[i].z;
                f32 edge_len_sq = ex * ex + ey * ey + ez * ez;
                f32 edge_t;
                EnbVec3f edge_hit;
                f32 d0_sq;
                f32 d1_sq;
                const EnbVec4f *v_next = &verts[kEnbCol_NextVertIdx[i]];

                if (edge_len_sq <= 0.0f) {
                    continue;
                }
                edge_t = -(ex * (verts[i].x - px) + ey * (verts[i].y - test_y) + ez * (verts[i].z - pz)) / edge_len_sq;
                edge_hit.x = verts[i].x + edge_t * ex;
                edge_hit.y = verts[i].y + edge_t * ey;
                edge_hit.z = verts[i].z + edge_t * ez;

                d0_sq = (verts[i].x - edge_hit.x) * (verts[i].x - edge_hit.x) +
                        (verts[i].y - edge_hit.y) * (verts[i].y - edge_hit.y) +
                        (verts[i].z - edge_hit.z) * (verts[i].z - edge_hit.z);
                d1_sq = (v_next->x - edge_hit.x) * (v_next->x - edge_hit.x) +
                        (v_next->y - edge_hit.y) * (v_next->y - edge_hit.y) +
                        (v_next->z - edge_hit.z) * (v_next->z - edge_hit.z);
                if (d0_sq <= edge_len_sq && d1_sq <= edge_len_sq) {
                    f32 xz_sq = (px - edge_hit.x) * (px - edge_hit.x) + (pz - edge_hit.z) * (pz - edge_hit.z);
                    if (xz_sq <= radius_sq && edge_hit.y <= py && edge_hit.y >= min_y) {
                        query_pt.y = edge_hit.y;
                        if (enb_col_wall_emit_hit(probe, tri, &tri_n, &edge_hit, &query_pt, xz_sq, radius) == 0) {
                            return;
                        }
                        vert_inside_y = 1;
                    }
                }
            }

            if (vert_inside_y != 0) {
                break;
            }
        }
    }
}

static void enb_col_pick_projection_axes(const EnbVec4f *n, u8 axes[3]) {
    f32 ax = fabsf(n->x);
    f32 ay = fabsf(n->y);
    f32 az = fabsf(n->z);
    if (ax >= ay) {
        if (ax >= az) {
            axes[0] = 1U;
            axes[1] = 2U;
            axes[2] = 0U;
        } else {
            axes[0] = 0U;
            axes[1] = 1U;
            axes[2] = 2U;
        }
    } else if (ay >= az) {
        axes[0] = 2U;
        axes[1] = 0U;
        axes[2] = 1U;
    } else {
        axes[0] = 0U;
        axes[1] = 1U;
        axes[2] = 2U;
    }
}

static f32 enb_col_vec4_comp(const EnbVec4f *v, u8 idx) {
    if (idx == 0U) {
        return v->x;
    }
    if (idx == 1U) {
        return v->y;
    }
    return v->z;
}

/** Ray/swept-sphere triangle intersection probe across an entire mesh chunk. */
void EnbCollision_SphereProbeTriMesh(EnbCollisionProbeCtx *probe, const void *mesh_raw) {
    const EnbColGroupData *group;
    const EnbMat44 *mtx;
    const EnbColTriangle *tri;
    const EnbColTriangle *tri_end;
    EnbColSphereCbObj *cb = probe->cb;
    f32 dir_len_sq;

    enb_col_get_mesh_context(probe, mesh_raw, &group, &mtx, &tri, &tri_end);
    dir_len_sq = probe->dir_or_size.x * probe->dir_or_size.x +
                 probe->dir_or_size.y * probe->dir_or_size.y +
                 probe->dir_or_size.z * probe->dir_or_size.z;

    for (; tri < tri_end; tri++) {
        EnbVec4f verts[3];
        EnbVec4f edges[3];
        EnbVec4f tri_n;
        u8 axes[3];
        f32 signed_dist;
        f32 denom;
        f32 hit_t;
        EnbVec4f hit_pos;
        s32 i;
        s32 inside = 1;
        f32 dom_n;
        f32 hit_a;
        f32 hit_b;
        f32 ray_dot;
        f32 hit_dist_sq;

        enb_col_transform_vec4(&tri_n, mtx, &group->normals[tri->tri_normal_idx], 0.0f);
        enb_col_load_tri_geom(group, mtx, tri, verts, edges);
        enb_col_pick_projection_axes(&tri_n, axes);

        signed_dist = tri_n.x * (probe->pos.x - verts[0].x) +
                      tri_n.y * (probe->pos.y - verts[0].y) +
                      tri_n.z * (probe->pos.z - verts[0].z);
        if (signed_dist < 0.0f) {
            continue;
        }

        denom = tri_n.x * probe->dir_or_size.x +
                tri_n.y * probe->dir_or_size.y +
                tri_n.z * probe->dir_or_size.z;
        if (denom == 0.0f) {
            continue;
        }

        hit_t = -signed_dist / denom;
        hit_pos.x = probe->pos.x + hit_t * probe->dir_or_size.x;
        hit_pos.y = probe->pos.y + hit_t * probe->dir_or_size.y;
        hit_pos.z = probe->pos.z + hit_t * probe->dir_or_size.z;
        hit_pos.w = 1.0f;

        dom_n = enb_col_vec4_comp(&tri_n, axes[2]);
        hit_a = enb_col_vec4_comp(&hit_pos, axes[0]);
        hit_b = enb_col_vec4_comp(&hit_pos, axes[1]);

        for (i = 2; i >= 0; i--) {
            f32 va = enb_col_vec4_comp(&verts[i], axes[0]);
            f32 vb = enb_col_vec4_comp(&verts[i], axes[1]);
            f32 ea = enb_col_vec4_comp(&edges[i], axes[0]);
            f32 eb = enb_col_vec4_comp(&edges[i], axes[1]);
            f32 cross_2d = eb * (hit_a - va) - ea * (hit_b - vb);
            if (cross_2d < 0.0f) {
                if (dom_n > 0.0f) {
                    inside = 0;
                    break;
                }
            } else if (cross_2d > 0.0f && dom_n < 0.0f) {
                inside = 0;
                break;
            }
        }
        if (inside == 0) {
            continue;
        }

        ray_dot = probe->dir_or_size.x * (hit_pos.x - probe->pos.x) +
                  probe->dir_or_size.y * (hit_pos.y - probe->pos.y) +
                  probe->dir_or_size.z * (hit_pos.z - probe->pos.z);
        if (ray_dot < 0.0f) {
            continue;
        }

        hit_dist_sq = (probe->pos.x - hit_pos.x) * (probe->pos.x - hit_pos.x) +
                      (probe->pos.y - hit_pos.y) * (probe->pos.y - hit_pos.y) +
                      (probe->pos.z - hit_pos.z) * (probe->pos.z - hit_pos.z);
        if (hit_dist_sq <= dir_len_sq) {
            cb->vtable->on_hit(cb, probe->scene_data, &probe->pos, &hit_pos, tri);
        }
    }
}
