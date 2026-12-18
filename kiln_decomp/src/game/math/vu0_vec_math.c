/* Echo Night - Beyond VU0 matrix load and 3D/XZ vector leaf helpers. */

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

#define ENB_VEC_NORM_EPSILON 1.1920928955078125e-7f

void EnbVu0_LoadMatrix(const EnbMat44 *mat) {
    /* Hardware loads mat->m[0..3] into VU0 registers vf1..vf4 for subsequent COP2 macro ops. */
    (void)mat;
}

f32 EnbVec3_NormalizeXZ(EnbVec3f *out, const EnbVec3f *vec) {
    f32 vx = vec->x;
    f32 vz = vec->z;
    f32 len = sqrtf(vx * vx + vz * vz);
    f32 inv_len;

    if (len < ENB_VEC_NORM_EPSILON) {
        return 0.0f;
    }

    inv_len = 1.0f / len;
    out->x = vx * inv_len;
    out->y = 0.0f;
    out->z = vz * inv_len;
    return len;
}

f32 EnbVec3_Normalize(EnbVec3f *out, const EnbVec3f *vec) {
    f32 vx = vec->x;
    f32 vy = vec->y;
    f32 vz = vec->z;
    f32 len = sqrtf((vx * vx + vy * vy) + vz * vz);
    f32 inv_len;

    if (len < ENB_VEC_NORM_EPSILON) {
        return 0.0f;
    }

    inv_len = 1.0f / len;
    out->x = vx * inv_len;
    out->y = vy * inv_len;
    out->z = vz * inv_len;
    return len;
}

void EnbVec3_Scale(EnbVec3f *out, const EnbVec3f *vec, f32 scale) {
    out->x = vec->x * scale;
    out->y = vec->y * scale;
    out->z = vec->z * scale;
}

void EnbVec3_Sub(EnbVec3f *out, const EnbVec3f *lhs, const EnbVec3f *rhs) {
    out->x = lhs->x - rhs->x;
    out->y = lhs->y - rhs->y;
    out->z = lhs->z - rhs->z;
}

void EnbVec3_Add(EnbVec3f *out, const EnbVec3f *lhs, const EnbVec3f *rhs) {
    out->x = lhs->x + rhs->x;
    out->y = lhs->y + rhs->y;
    out->z = lhs->z + rhs->z;
}

f32 EnbVec3_LengthSqXZ(const EnbVec3f *vec) {
    return vec->x * vec->x + vec->z * vec->z;
}

void EnbVec4_InitXYZW(EnbVec4f *out, f32 x, f32 y, f32 z, f32 w) {
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}
