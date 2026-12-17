/* Echo Night - Beyond 3D cylinder, ray-plane, and segment collision geometry helpers. */

#include <math.h>
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "math/vu0_vec_math.h"
#include "math/collision_geom.h"

#define ENB_RAY_PLANE_DIR_Y_EPS 0.0010000000474974513f

static s32 enb_geom_check_cap_hit(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cap_center,
    f32 cyl_radius,
    f32 t_hit) {
    EnbVec3f hit_offset;

    if (t_hit < 0.0f || !(t_hit <= 1.0f)) {
        return 0;
    }

    EnbVec3_Scale(&hit_offset, seg_delta, t_hit);
    EnbVec3_Add(&hit_offset, seg_start, &hit_offset);
    EnbVec3_Sub(&hit_offset, &hit_offset, cap_center);
    return (EnbVec3_LengthSqXZ(&hit_offset) <= cyl_radius * cyl_radius) ? 1 : 0;
}

static s32 enb_geom_segment_cylinder_enter(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cyl_pos,
    f32 cyl_height,
    f32 cyl_radius,
    EnbVec3f *out_rel_start,
    f32 *out_t_enter,
    f32 *out_t_exit) {
    EnbVec3f rel_start;
    f32 a_len_sq;
    f32 b_half;
    f32 c_rad_sq;
    f32 disc;
    f32 sqrt_disc;
    f32 t_enter;
    f32 t_exit;
    f32 y_enter;

    EnbVec3_Sub(&rel_start, seg_start, cyl_pos);
    a_len_sq = EnbVec3_LengthSqXZ(seg_delta);
    b_half = rel_start.x * seg_delta->x + rel_start.z * seg_delta->z;
    c_rad_sq = EnbVec3_LengthSqXZ(&rel_start) - cyl_radius * cyl_radius;
    disc = b_half * b_half - a_len_sq * c_rad_sq;
    if (disc < 0.0f) {
        return 0;
    }

    sqrt_disc = sqrtf(disc);
    t_enter = (-b_half - sqrt_disc) / a_len_sq;
    t_exit = (-b_half + sqrt_disc) / a_len_sq;
    if (!(t_enter <= 1.0f) || t_exit < 0.0f) {
        return 0;
    }

    if (t_enter < 0.0f) {
        t_enter = 0.0f;
    }
    if (!(t_exit <= 1.0f)) {
        t_exit = 1.0f;
    }

    y_enter = rel_start.y + seg_delta->y * t_enter;
    if (y_enter < -cyl_height) {
        EnbVec4f bot_plane;
        EnbVec3f bot_center;

        if (seg_delta->y <= 0.0f) {
            return 0;
        }
        EnbVec4_InitXYZW(&bot_plane, cyl_pos->x, cyl_pos->y - cyl_height, cyl_pos->z, 1.0f);
        EnbGeom_IntersectRayPlaneY(seg_start, seg_delta, bot_plane.y, &t_enter);
        bot_center.x = bot_plane.x;
        bot_center.y = bot_plane.y;
        bot_center.z = bot_plane.z;
        if (!enb_geom_check_cap_hit(seg_start, seg_delta, &bot_center, cyl_radius, t_enter)) {
            return 0;
        }
    } else if (!(y_enter <= 0.0f)) {
        if (!(seg_delta->y < 0.0f)) {
            return 0;
        }
        EnbGeom_IntersectRayPlaneY(seg_start, seg_delta, cyl_pos->y, &t_enter);
        if (!enb_geom_check_cap_hit(seg_start, seg_delta, cyl_pos, cyl_radius, t_enter)) {
            return 0;
        }
    }

    *out_rel_start = rel_start;
    *out_t_enter = t_enter;
    *out_t_exit = t_exit;
    return 1;
}

s32 EnbGeom_CylinderPushCylinder(
    const EnbVec3f *cyl_a_pos,
    const EnbVec3f *cyl_b_pos,
    EnbVec3f *out_push,
    f32 cyl_a_height,
    f32 cyl_a_radius,
    f32 cyl_b_height,
    f32 cyl_b_radius) {
    EnbVec3f diff;
    EnbVec3f dir_xz = {0.0f, 0.0f, 0.0f};
    f32 sum_radius;
    f32 dist_xz;
    f32 horiz_overlap;
    f32 a_top;
    f32 b_top;
    f32 a_bot;
    f32 b_bot;

    EnbVec3_Sub(&diff, cyl_a_pos, cyl_b_pos);
    sum_radius = cyl_a_radius + cyl_b_radius;
    if (!(EnbVec3_LengthSqXZ(&diff) <= sum_radius * sum_radius)) {
        return 0;
    }

    b_top = cyl_b_pos->y;
    a_top = cyl_a_pos->y;
    b_bot = b_top - cyl_b_height;
    a_bot = a_top - cyl_a_height;
    if (a_top < b_bot || !(a_bot <= b_top)) {
        return 0;
    }

    dist_xz = EnbVec3_NormalizeXZ(&dir_xz, &diff);
    horiz_overlap = sum_radius - dist_xz;
    out_push->x = dir_xz.x * horiz_overlap;
    out_push->z = dir_xz.z * horiz_overlap;

    if (a_bot < b_bot) {
        if (a_top < b_top) {
            out_push->y = b_bot - a_top;
        } else {
            f32 push_up = a_top - b_bot;
            f32 push_down = b_top - a_bot;

            out_push->y = (push_down <= push_up) ? (a_bot - b_top) : push_up;
        }
    } else {
        if (!(a_top <= b_top)) {
            out_push->y = b_top - a_bot;
        } else {
            f32 push_up = b_top - a_bot;
            f32 push_down = a_top - b_bot;

            out_push->y = (push_down <= push_up) ? (b_bot - a_top) : push_up;
        }
    }

    return 1;
}

s32 EnbGeom_IntersectSegmentCylinder(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cyl_pos,
    f32 *out_t_enter,
    f32 *out_t_exit,
    f32 cyl_height,
    f32 cyl_radius) {
    EnbVec3f rel_start;
    f32 t_enter = 0.0f;
    f32 t_exit = 0.0f;
    f32 y_exit;

    if (!enb_geom_segment_cylinder_enter(
            seg_start,
            seg_delta,
            cyl_pos,
            cyl_height,
            cyl_radius,
            &rel_start,
            &t_enter,
            &t_exit)) {
        return 0;
    }

    *out_t_enter = t_enter;
    y_exit = rel_start.y + seg_delta->y * t_exit;
    if (y_exit < -cyl_height) {
        EnbVec4f bot_plane;

        EnbVec4_InitXYZW(&bot_plane, cyl_pos->x, cyl_pos->y - cyl_height, cyl_pos->z, 1.0f);
        EnbGeom_IntersectRayPlaneY(seg_start, seg_delta, bot_plane.y, &t_exit);
        if (t_exit < 0.0f || !(t_exit <= 1.0f)) {
            t_exit = 1.0f;
        }
    } else if (!(y_exit <= 0.0f)) {
        EnbGeom_IntersectRayPlaneY(seg_start, seg_delta, cyl_pos->y, &t_exit);
        if (t_exit < 0.0f || !(t_exit <= 1.0f)) {
            t_exit = 1.0f;
        }
    }

    *out_t_exit = t_exit;
    return 1;
}

s32 EnbGeom_CylinderOverlapsCylinder(
    const EnbVec3f *cyl_a_pos,
    const EnbVec3f *cyl_b_pos,
    f32 cyl_a_height,
    f32 cyl_a_radius,
    f32 cyl_b_height,
    f32 cyl_b_radius) {
    EnbVec3f diff;
    f32 sum_radius;
    f32 b_top;
    f32 a_top;

    EnbVec3_Sub(&diff, cyl_a_pos, cyl_b_pos);
    sum_radius = cyl_a_radius + cyl_b_radius;
    if (!(EnbVec3_LengthSqXZ(&diff) <= sum_radius * sum_radius)) {
        return 0;
    }

    b_top = cyl_b_pos->y;
    a_top = cyl_a_pos->y;
    if (a_top < b_top - cyl_b_height) {
        return 0;
    }
    if (!(a_top - cyl_a_height <= b_top)) {
        return 0;
    }

    return 1;
}

s32 EnbGeom_SegmentOverlapsCylinder(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cyl_pos,
    f32 cyl_height,
    f32 cyl_radius) {
    EnbVec3f rel_start;
    f32 t_enter = 0.0f;
    f32 t_exit = 0.0f;

    return enb_geom_segment_cylinder_enter(
        seg_start,
        seg_delta,
        cyl_pos,
        cyl_height,
        cyl_radius,
        &rel_start,
        &t_enter,
        &t_exit);
}

s32 EnbGeom_IntersectRayPlaneY(
    const EnbVec3f *origin,
    const EnbVec3f *dir,
    f32 plane_y,
    f32 *t_out) {
    if (fabsf(dir->y) < ENB_RAY_PLANE_DIR_Y_EPS) {
        return 0;
    }

    *t_out = (plane_y - origin->y) / dir->y;
    return 1;
}

s32 EnbGeom_SegmentOverlapsCylinderBounds(
    const EnbVec3f *seg_start,
    const EnbVec3f *seg_delta,
    const EnbVec3f *cyl_pos,
    f32 cyl_height,
    f32 cyl_radius) {
    EnbVec3f seg_end;
    f32 min_x;
    f32 min_y;
    f32 min_z;
    f32 max_x;
    f32 max_y;
    f32 max_z;

    EnbVec3_Add(&seg_end, seg_start, seg_delta);

    min_x = (seg_start->x < seg_end.x) ? seg_start->x : seg_end.x;
    min_y = (seg_start->y < seg_end.y) ? seg_start->y : seg_end.y;
    min_z = (seg_start->z < seg_end.z) ? seg_start->z : seg_end.z;
    max_x = (seg_start->x <= seg_end.x) ? seg_end.x : seg_start->x;
    max_y = (seg_start->y <= seg_end.y) ? seg_end.y : seg_start->y;
    max_z = (seg_start->z <= seg_end.z) ? seg_end.z : seg_start->z;

    if (!(min_x <= cyl_pos->x + cyl_radius)) {
        return 0;
    }
    if (!(min_y <= cyl_pos->y + cyl_height)) {
        return 0;
    }
    if (!(min_z <= cyl_pos->z + cyl_radius)) {
        return 0;
    }
    if (max_x < cyl_pos->x - cyl_radius) {
        return 0;
    }
    if (max_y < cyl_pos->y - cyl_height) {
        return 0;
    }
    if (max_z < cyl_pos->z - cyl_radius) {
        return 0;
    }

    return 1;
}

s32 EnbGeom_ResolveCylinderPair(
    const EnbCylCollider *cyl_a,
    const EnbCylCollider *cyl_b,
    EnbCylCollider *out_push) {
    EnbVec3f push_vec;

    if (!EnbGeom_CylinderOverlapsCylinder(
            &cyl_a->pos,
            &cyl_b->pos,
            cyl_a->height,
            cyl_a->radius,
            cyl_b->height,
            cyl_b->radius)) {
        return 0;
    }

    if (out_push != NULL) {
        EnbGeom_CylinderPushCylinder(
            &cyl_b->pos,
            &cyl_a->pos,
            &push_vec,
            cyl_b->height,
            cyl_b->radius,
            cyl_a->height,
            cyl_a->radius);
        out_push->height = EnbVec3_Normalize(&out_push->pos, &push_vec);
    }

    return 1;
}

s32 EnbGeom_IntersectSegmentCollider(
    const EnbCylCollider *cyl,
    const EnbSegment3f *seg,
    EnbVec2f *out_t_range) {
    f32 t_enter = 0.0f;
    f32 t_exit = 0.0f;

    if (!EnbGeom_SegmentOverlapsCylinderBounds(
            &seg->start,
            &seg->delta,
            &cyl->pos,
            cyl->height,
            cyl->radius)) {
        return 0;
    }

    if (out_t_range == NULL) {
        return EnbGeom_SegmentOverlapsCylinder(
            &seg->start,
            &seg->delta,
            &cyl->pos,
            cyl->height,
            cyl->radius);
    }

    if (EnbGeom_IntersectSegmentCylinder(
            &seg->start,
            &seg->delta,
            &cyl->pos,
            &t_enter,
            &t_exit,
            cyl->height,
            cyl->radius)) {
        out_t_range->x = t_enter;
        out_t_range->y = t_exit;
        return 1;
    }

    return 0;
}

void EnbGeom_DebugPrintStub(const char *fmt, ...) {
    (void)fmt;
}
