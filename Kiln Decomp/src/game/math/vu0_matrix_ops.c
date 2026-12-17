/* VU0 matrix and vector core operations. */

#include <math.h>
#include "common.h"
#include "types/all_types.h"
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
#include "math/vu0_matrix_ops.h"

/* 0x0013D2D0 */
void *EnbVu0_CopyMat3x3Rows(EnbMat44 *dst, const EnbMat44 *src) {
    EnbMat44 tmp;
    s32 row;
    s32 col;

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 4; col++) {
            tmp.m[row][col] = src->m[row][col];
        }
    }
    tmp.m[3][0] = 0.0f;
    tmp.m[3][1] = 0.0f;
    tmp.m[3][2] = 0.0f;
    tmp.m[3][3] = 0.0f;
    sceVu0CopyMatrix(dst, &tmp);
    return dst;
}

/* 0x0013D350 */
EnbVec4f *EnbVu0_NormalizeVec3(EnbVec4f *vec) {
    f32 len_sq = ((vec->z * vec->z) + (vec->x * vec->x)) + (vec->y * vec->y);
    f32 len = sqrtf(len_sq);

    if (len > 0.0f) {
        f32 inv_len = 1.0f / len;
        vec->x *= inv_len;
        vec->y *= inv_len;
        vec->z *= inv_len;
    }
    return vec;
}

/* 0x0013D390 */
EnbVec4f *EnbVu0_GetMatRow(EnbMat44 *mat, s32 row_index) {
    void *row_ptr = mat->m[row_index];
    return row_ptr;
}

/* 0x0013D3A0 */
EnbMat44 *EnbVu0_ApplyTransformToMat(EnbMat44 *out, const EnbMat44 *in_mat) {
    sceVu0CopyMatrix(out, in_mat);
    return out;
}

/* 0x0013D3D0 */
void EnbVu0_LoadWorkMatrix(const EnbMat44 *mat) {
    /* Hardware loads mat->m[0..3] into VU0 registers vf1..vf4 for COP2 macro ops. */
    (void)mat;
}

/* 0x0013D3F0 */
void *EnbVu0_IdentityMatPtr(void *mat) {
    return mat;
}

/* 0x0013D400 */
EnbMat44 *EnbVu0_MulMatrices(EnbMat44 *out, const EnbMat44 *lhs, const EnbMat44 *rhs) {
    EnbMat44 tmp;
    s32 r;
    s32 c;

    for (r = 0; r < 4; r++) {
        f32 lx = lhs->m[r][0];
        f32 ly = lhs->m[r][1];
        f32 lz = lhs->m[r][2];
        f32 lw = lhs->m[r][3];

        for (c = 0; c < 4; c++) {
            tmp.m[r][c] = (rhs->m[0][c] * lx) + (rhs->m[1][c] * ly) +
                          (rhs->m[2][c] * lz) + (rhs->m[3][c] * lw);
        }
    }
    sceVu0CopyMatrix(out, &tmp);
    return out;
}

/* 0x0013D490 */
EnbMat44 *EnbDrawViewport_GetWorkMatrixPtr(void *viewport_raw) {
    EnbDrawViewport *viewport = viewport_raw;
    return &viewport->view_proj_mat;
}

/* 0x0013D4A0 */
EnbMat44 *EnbVu0_CopyMat44(EnbMat44 *dst, const EnbMat44 *src) {
    sceVu0CopyMatrix(dst, src);
    return dst;
}
