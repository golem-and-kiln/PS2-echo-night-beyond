/* Scalar integer pointer clamp, min/max, packing, and assignment helpers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "math/scalar_utils.h"

const s32 *EnbMath_MinS32Ptr(const s32 *left_value, const s32 *right_value) {
    return (*right_value < *left_value) ? right_value : left_value;
}

u32 EnbMath_PackU16Pair(u32 high_half, u32 low_half) {
    return ((high_half & 0xFFFFu) << 16) | (low_half & 0xFFFFu);
}

const s32 *EnbMath_ClampS32Ptr(const s32 *min_value, const s32 *value, const s32 *max_value) {
    if (*value < *min_value) {
        return min_value;
    }
    if (*max_value < *value) {
        return max_value;
    }
    return value;
}

const s32 *EnbMath_MaxS32Ptr(const s32 *left_value, const s32 *right_value) {
    return (*left_value < *right_value) ? right_value : left_value;
}

u32 *EnbWordValue_Assign(u32 *dest_word, const u32 *src_word) {
    *dest_word = *src_word;
    return dest_word;
}
