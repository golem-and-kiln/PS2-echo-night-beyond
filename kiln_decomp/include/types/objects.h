#ifndef TYPES_OBJECTS_H
#define TYPES_OBJECTS_H

#include "common.h"
#include <string.h>

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
typedef sptr (*EnbMethodFn)();
#ifdef __clang__
#pragma clang diagnostic pop
#endif

typedef struct EnbVtable {
    EnbMethodFn slots[320];
} EnbVtable;

/* Small 32-bit IEEE-754 / packed-subword / variant unions for reinterpreted hardware or engine slots. */
typedef union EnbBitCast32 {
    u32 u;
    s32 s;
    f32 f;
} EnbBitCast32;

typedef union EnbPackedWord32 {
    u32 u;
    s32 s;
    f32 f;
    s16 h[2];
    u16 uh[2];
    s8 b[4];
    u8 ub[4];
} EnbPackedWord32;

STATIC_ASSERT(sizeof(EnbPackedWord32) == 4, "EnbPackedWord32 size mismatch");

static inline f32 EnbBits_U32ToF32(u32 bits) {
    EnbBitCast32 conv;
    conv.u = bits;
    return conv.f;
}

static inline u32 EnbBits_F32ToU32(f32 val) {
    EnbBitCast32 conv;
    conv.f = val;
    return conv.u;
}

static inline s32 EnbBits_F32ToS32(f32 val) {
    EnbBitCast32 conv;
    conv.f = val;
    return conv.s;
}

static inline f32 EnbBits_S32ToF32(s32 val) {
    EnbBitCast32 conv;
    conv.s = val;
    return conv.f;
}

static inline s32 MULT_HI(s32 a, s32 b) {
    return (s32)(((s64)a * (s64)b) >> 32);
}

#endif /* TYPES_OBJECTS_H */
