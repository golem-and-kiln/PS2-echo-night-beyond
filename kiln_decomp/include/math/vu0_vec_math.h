#ifndef MATH_VU0_VEC_MATH_H
#define MATH_VU0_VEC_MATH_H

#include "types/all_types.h"

void EnbVu0_LoadMatrix(const EnbMat44 *mat);
f32 EnbVec3_NormalizeXZ(EnbVec3f *out, const EnbVec3f *vec);
f32 EnbVec3_Normalize(EnbVec3f *out, const EnbVec3f *vec);
void EnbVec3_Scale(EnbVec3f *out, const EnbVec3f *vec, f32 scale);
void EnbVec3_Sub(EnbVec3f *out, const EnbVec3f *lhs, const EnbVec3f *rhs);
void EnbVec3_Add(EnbVec3f *out, const EnbVec3f *lhs, const EnbVec3f *rhs);
f32 EnbVec3_LengthSqXZ(const EnbVec3f *vec);
void EnbVec4_InitXYZW(EnbVec4f *out, f32 x, f32 y, f32 z, f32 w);

#endif /* MATH_VU0_VEC_MATH_H */
