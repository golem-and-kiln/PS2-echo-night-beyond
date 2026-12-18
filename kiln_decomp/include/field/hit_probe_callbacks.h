#ifndef FIELD_HIT_PROBE_CALLBACKS_H
#define FIELD_HIT_PROBE_CALLBACKS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbHitTriTable {
    u8 pad_00[0x0C];
    u32 entry_count;       /* +0x0C */
    u8 pad_10[0x10];
    u32 *entries;          /* +0x20 (pairs of u32 per face) */
} EnbHitTriTable;

typedef struct EnbHitTriInfoRef {
    u8 pad_00[0x04];
    EnbHitTriTable *const *table_ptr; /* +0x04 */
    u8 pad_08[0x1C];
    f32 plane_height;                 /* +0x24 */
} EnbHitTriInfoRef;

typedef struct EnbFloorHitCbState {
    u8 reserved_00[0x10];  /* +0x00 (vtable/header, pointer-free for 32/64 parity) */
    f32 pos_x;             /* +0x10 */
    f32 min_delta;         /* +0x14 */
    f32 pos_z;             /* +0x18 */
    u32 pad_1c;            /* +0x1C */
    f32 max_x;             /* +0x20 */
    f32 max_delta;         /* +0x24 */
    f32 max_z;             /* +0x28 */
    u32 pad_2c;            /* +0x2C */
    u32 hit_attr_a;        /* +0x30 */
    s32 hit_attr_b;        /* +0x34 */
} EnbFloorHitCbState;

typedef struct EnbWallHitCbState {
    u8 reserved_00[0x10];  /* +0x00 (vtable/header, pointer-free for 32/64 parity) */
    EnbVec3f min_push;     /* +0x10 */
    u32 pad_1c;            /* +0x1C */
    EnbVec3f max_push;     /* +0x20 */
} EnbWallHitCbState;

typedef struct EnbWallProbeParams {
    u8 pad_00[0x0C];
    u32 probe_tag;         /* +0x0C */
    u8 pad_10[0x24];
    f32 height_bias;       /* +0x34 */
} EnbWallProbeParams;

typedef struct EnbSphereHitRaySeg {
    EnbVec3f start;        /* +0x00 */
    f32 start_w;           /* +0x0C */
    EnbVec3f delta;        /* +0x10 */
    f32 delta_w;           /* +0x1C */
} EnbSphereHitRaySeg;

typedef struct EnbSphereHitCbState {
    u8 reserved_00[0x10];  /* +0x00 */
    EnbVec3f hit_pos;      /* +0x10 */
    f32 hit_w;             /* +0x1C */
    u8 has_hit;            /* +0x20 */
    u8 pad_21[3];          /* +0x21 */
    u32 hit_attr;          /* +0x24 */
} EnbSphereHitCbState;

EnbVec3f *EnbFloorHitCb_ComputeDelta(EnbVec3f *out_delta, const void *cb_buf);
s32 EnbFloorHitCb_OnTriangleHit(
    void *cb_buf,
    void *unused_ctx,
    const void *face_flags_raw,
    const void *hit_info_raw,
    f32 dist_val);
void EnbFloorHitCb_Reset(void *cb_buf);
s32 EnbWallHitCb_OnTriangleHit(
    void *cb_buf,
    const EnbVec3f *tri_pos,
    const EnbVec3f *tri_normal,
    s32 unused_arg,
    const void *face_flags_raw,
    s32 negate_normal,
    s32 copy_inputs,
    const void *probe_params_raw,
    f32 push_dist);
void EnbWallHitCb_Reset(void *cb_buf);
s32 EnbSphereHitCb_OnTriangleHit(
    void *cb_buf,
    const void *tri_table_slot_raw,
    void *ray_seg_raw,
    const EnbVec3f *hit_pos,
    const void *face_flags_raw);

#endif /* FIELD_HIT_PROBE_CALLBACKS_H */
