#ifndef MATH_VU0_MATRIX_OPS_H
#define MATH_VU0_MATRIX_OPS_H

#include "common.h"
#include "types/all_types.h"

void *EnbVu0_CopyMat3x3Rows(EnbMat44 *dst, const EnbMat44 *src);
EnbVec4f *EnbVu0_NormalizeVec3(EnbVec4f *vec);
EnbVec4f *EnbVu0_GetMatRow(EnbMat44 *mat, s32 row_index);
EnbMat44 *EnbVu0_ApplyTransformToMat(EnbMat44 *out, const EnbMat44 *in_mat);
void EnbVu0_LoadWorkMatrix(const EnbMat44 *mat);
void *EnbVu0_IdentityMatPtr(void *mat);
EnbMat44 *EnbVu0_MulMatrices(EnbMat44 *out, const EnbMat44 *lhs, const EnbMat44 *rhs);
EnbMat44 *EnbDrawViewport_GetWorkMatrixPtr(void *viewport_raw);
EnbMat44 *EnbVu0_CopyMat44(EnbMat44 *dst, const EnbMat44 *src);

#endif /* MATH_VU0_MATRIX_OPS_H */
