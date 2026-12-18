#ifndef TYPES_MATH_H
#define TYPES_MATH_H

#include "common.h"
#include "types/objects.h"

typedef struct EnbVec2f {
    f32 x;
    f32 y;
} EnbVec2f;

typedef struct EnbVec3f {
    f32 x;
    f32 y;
    f32 z;
} EnbVec3f;

typedef struct EnbVec4f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} EnbVec4f;

typedef struct EnbMat44 {
    f32 m[4][4];
} EnbMat44;

typedef struct EnbScalarPair {
    u32 header_word; /* +0x00: header/tag word */
    f32 first;       /* +0x04: first float scalar */
    f32 second;      /* +0x08: second float scalar */
} EnbScalarPair;

typedef struct EnbRectS32 {
    s32 x;
    s32 y;
    s32 width;
    s32 height;
} EnbRectS32;

typedef struct EnbMathState {
    const void *vtable_address;
    EnbVec4f origin;
    EnbVec4f basis;
    EnbMat44 matrix;
    s32 flags;
    f32 scalar_param;
    u32 work_words[32];
} EnbMathState;


/* Collision Geometry & Document State Types (Super-Wave A, Cluster C1) */

typedef struct EnbCylCollider {
    EnbVec3f pos;
    f32 reserved_w;
    f32 height;
    f32 radius;
} EnbCylCollider;

typedef struct EnbSegment3f {
    EnbVec3f start;
    f32 start_w;
    EnbVec3f delta;
    f32 delta_w;
} EnbSegment3f;


/* Super-Wave D Types (math.h) */

/* SwD c2 */
/* Super-Wave D Cluster C2: Scene Collision Probes & Spatial Octree Types */

typedef struct EnbColMatFlags {
    u8 wall_flag;
    u8 floor_flag;
    u8 alt_flag;
    u8 pad_03;
} EnbColMatFlags;

typedef struct EnbColTriCornerIdx {
    s16 v_idx;
    s16 edge_n_idx;
} EnbColTriCornerIdx;

typedef struct EnbColTriangle {
    EnbColTriCornerIdx corners[3];
    u32 pad_0c;
    s16 tri_normal_idx;
    u8 mat_idx;
    u8 pad_13;
} EnbColTriangle;

typedef struct EnbColMeshDesc {
    u16 tri_count;
    u8 pad_02[0x4E];
    EnbColTriangle tris[1];
} EnbColMeshDesc;

typedef struct EnbSceneMeshHitObj {
    const EnbColMeshDesc *desc;
} EnbSceneMeshHitObj;

typedef struct EnbColNodeBounds {
    u8 pad_00[0x10];
    EnbVec4f aabb_min;
    EnbVec4f aabb_max;
    EnbVec4f sphere_center;
    f32 sphere_radius;
} EnbColNodeBounds;

typedef struct EnbSceneNodeWrap {
    const EnbColNodeBounds *desc;
} EnbSceneNodeWrap;

typedef struct EnbColOctreeNode {
    const void *payload;
    struct EnbColOctreeNode *left;
    struct EnbColOctreeNode *right;
} EnbColOctreeNode;

typedef struct EnbColGroupData {
    u8 pad_00[0x4C];
    const EnbVec4f *verts;
    u32 pad_50;
    const EnbVec4f *normals;
    u32 pad_58;
    const EnbColMatFlags *mat_flags;
} EnbColGroupData;

typedef struct EnbColSceneRoot {
    u8 pad_00[0x24];
    const EnbColGroupData *groups;
} EnbColSceneRoot;

typedef struct EnbColSceneOwner {
    const EnbColSceneRoot *root;
} EnbColSceneOwner;

typedef struct EnbCollisionProbeCtx EnbCollisionProbeCtx;

typedef struct EnbCollisionProbeVtable {
    u32 reserved_00;
    u32 reserved_04;
    void (*test_mesh)(EnbCollisionProbeCtx *probe, const void *node_raw);
    s32 (*test_bounds)(const EnbCollisionProbeCtx *probe, const void *node_raw);
} EnbCollisionProbeVtable;

struct EnbCollisionProbeCtx {
    const EnbCollisionProbeVtable *vtable;
    const EnbColSceneOwner *scene_data;
    const EnbMat44 *mtx_array;
    s32 group_idx;
    u8 is_aabb_mode;
    u8 pad_11[0x0F];
    EnbVec4f pos;
    EnbVec4f dir_or_size;
    void *cb;
};

typedef struct EnbCollisionProbeInit {
    EnbVec4f pos;
    f32 height;
    f32 radius;
} EnbCollisionProbeInit;

typedef struct EnbColFloorCbVtable {
    u32 reserved_00[2];
    s32 (*on_hit)(void *self, const EnbVec4f *tri_n, const EnbColTriangle *tri, EnbCollisionProbeCtx *probe, f32 hit_y);
} EnbColFloorCbVtable;

typedef struct EnbColFloorCbObj {
    const EnbColFloorCbVtable *vtable;
} EnbColFloorCbObj;

typedef struct EnbColWallCbVtable {
    u32 reserved_00[2];
    s32 (*on_hit)(void *self, const EnbVec4f *hit_pos, const EnbVec4f *push_vec, const EnbVec4f *tri_n,
                  const EnbColTriangle *tri, s32 is_edge, s32 unused_flag, EnbCollisionProbeCtx *probe, f32 pen_depth);
} EnbColWallCbVtable;

typedef struct EnbColWallCbObj {
    const EnbColWallCbVtable *vtable;
} EnbColWallCbObj;

typedef struct EnbColSphereCbVtable {
    u32 reserved_00[2];
    s32 (*on_hit)(void *self, const void *scene_data, const EnbVec4f *ray_origin_dir,
                  const EnbVec4f *hit_pos, const EnbColTriangle *tri);
} EnbColSphereCbVtable;

typedef struct EnbColSphereCbObj {
    const EnbColSphereCbVtable *vtable;
} EnbColSphereCbObj;

/* SwD c3 */
/* Super-Wave D Cluster C3 Types (math.h) */

typedef struct EnbVec4i {
    s32 x;
    s32 y;
    s32 z;
    s32 w;
} EnbVec4i;

#endif /* TYPES_MATH_H */
