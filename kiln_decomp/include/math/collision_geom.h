#ifndef MATH_COLLISION_GEOM_H
#define MATH_COLLISION_GEOM_H

#include "types/all_types.h"

s32 EnbGeom_CylinderPushCylinder(
    const EnbVec3f *cyl_a_pos,
    const EnbVec3f *cyl_b_pos,
    EnbVec3f *out_push,
    f32 cyl_a_height,
    f32 cyl_a_radius,
    f32 cyl_b_height,
    f32 cyl_b_radius);
s32 EnbGeom_IntersectSegmentCylinder(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cyl_pos,
    f32 *out_t_enter,
    f32 *out_t_exit,
    f32 cyl_height,
    f32 cyl_radius);
s32 EnbGeom_CylinderOverlapsCylinder(
    const EnbVec3f *cyl_a_pos,
    const EnbVec3f *cyl_b_pos,
    f32 cyl_a_height,
    f32 cyl_a_radius,
    f32 cyl_b_height,
    f32 cyl_b_radius);
s32 EnbGeom_SegmentOverlapsCylinder(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cyl_pos,
    f32 cyl_height,
    f32 cyl_radius);
s32 EnbGeom_IntersectRayPlaneY(
    const EnbVec3f *origin,
    const EnbVec3f *dir,
    f32 plane_y,
    f32 *t_out);
s32 EnbGeom_SegmentOverlapsCylinderBounds(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cyl_pos,
    f32 cyl_height,
    f32 cyl_radius);
s32 EnbGeom_ResolveCylinderPair(
    const EnbCylCollider *cyl_a,
    const EnbCylCollider *cyl_b,
    EnbCylCollider *out_push);
s32 EnbGeom_IntersectSegmentCollider(
    const EnbCylCollider *cyl,
    const EnbSegment3f *seg,
    EnbVec2f *out_t_range);
void EnbGeom_DebugPrintStub(const char *fmt, ...);

#endif /* MATH_COLLISION_GEOM_H */
