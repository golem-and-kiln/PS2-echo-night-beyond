#ifndef MATH_VEC_OPS_H
#define MATH_VEC_OPS_H

#include "types/all_types.h"

EnbVec3f *EnbVec3_SetFromPtrs(EnbVec3f *out, const f32 *x, const f32 *y, const f32 *z);
f32 *EnbFloat_AssignPtr(f32 *dest, const f32 *src);
f32 EnbFloat_ScalePtrVal(const f32 *src, f32 scale);
f32 EnbFloat_ReadPtr(const f32 *src);
void EnbVec4_Set(EnbVec4f *out, f32 x, f32 y, f32 z, f32 w);
EnbVec4f *EnbVec4_CopyFromVec3(EnbVec4f *out, const EnbVec3f *src);
s32 EnbScalarPair_IsFirstAtOrAboveSecond(const EnbScalarPair *pair);
EnbMat44 *EnbMat44_SetTranslation(EnbMat44 *mat, const EnbVec3f *pos);
f32 EnbVec3_GetX(const EnbVec3f *vec);
void EnbMat44_CopyLowerRows(EnbMat44 *dst, const EnbVec4f *src_rows);
EnbVec4f *EnbVec4_InitWOne(EnbVec4f *vec);

#endif /* MATH_VEC_OPS_H */
