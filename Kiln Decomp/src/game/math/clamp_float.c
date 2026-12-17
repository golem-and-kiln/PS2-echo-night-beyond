#include "math/clamp_float.h"

/* 0x00145FF0 */
const f32 *EnbMath_ClampF32Ptr(const f32 *min_value, const f32 *value, const f32 *max_value) {
    if (*value < *min_value) {
        return min_value;
    }
    if (*value <= *max_value) {
        return value;
    }
    return max_value;
}
