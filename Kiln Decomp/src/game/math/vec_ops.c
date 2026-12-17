/* Echo Night - Beyond vector and matrix leaf helper implementations. */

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
#include "math/vec_ops.h"

EnbVec3f *EnbVec3_SetFromPtrs(EnbVec3f *out, const f32 *x, const f32 *y, const f32 *z)
{
    out->x = *x;
    out->y = *y;
    out->z = *z;
    return out;
}

f32 *EnbFloat_AssignPtr(f32 *dest, const f32 *src)
{
    *dest = *src;
    return dest;
}

f32 EnbFloat_ScalePtrVal(const f32 *src, f32 scale)
{
    return (*src) * scale;
}

f32 EnbFloat_ReadPtr(const f32 *src)
{
    return *src;
}

void EnbVec4_Set(EnbVec4f *out, f32 x, f32 y, f32 z, f32 w)
{
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}

EnbVec4f *EnbVec4_CopyFromVec3(EnbVec4f *out, const EnbVec3f *src)
{
    out->x = src->x;
    out->y = src->y;
    out->z = src->z;
    out->w = 1.0f;
    return out;
}

s32 EnbScalarPair_IsFirstAtOrAboveSecond(const EnbScalarPair *pair)
{
    return !(pair->first < pair->second) ? 1 : 0;
}

EnbMat44 *EnbMat44_SetTranslation(EnbMat44 *mat, const EnbVec3f *pos)
{
    mat->m[3][0] = pos->x;
    mat->m[3][1] = pos->y;
    mat->m[3][2] = pos->z;
    mat->m[3][3] = 1.0f;
    return mat;
}

f32 EnbVec3_GetX(const EnbVec3f *vec)
{
    return vec->x;
}

void EnbMat44_CopyLowerRows(EnbMat44 *dst, const EnbVec4f *src_rows)
{
    dst->m[2][0] = src_rows[0].x;
    dst->m[2][1] = src_rows[0].y;
    dst->m[2][2] = src_rows[0].z;
    dst->m[2][3] = src_rows[0].w;
    dst->m[3][0] = src_rows[1].x;
    dst->m[3][1] = src_rows[1].y;
    dst->m[3][2] = src_rows[1].z;
    dst->m[3][3] = src_rows[1].w;
}

EnbVec4f *EnbVec4_InitWOne(EnbVec4f *vec)
{
    vec->w = 1.0f;
    return vec;
}
