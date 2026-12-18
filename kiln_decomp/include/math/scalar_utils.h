#ifndef MATH_SCALAR_UTILS_H
#define MATH_SCALAR_UTILS_H

#include "types/all_types.h"

const s32 *EnbMath_MinS32Ptr(const s32 *left_value, const s32 *right_value);
u32 EnbMath_PackU16Pair(u32 high_half, u32 low_half);
const s32 *EnbMath_ClampS32Ptr(const s32 *min_value, const s32 *value, const s32 *max_value);
const s32 *EnbMath_MaxS32Ptr(const s32 *left_value, const s32 *right_value);
u32 *EnbWordValue_Assign(u32 *dest_word, const u32 *src_word);

#endif /* MATH_SCALAR_UTILS_H */
