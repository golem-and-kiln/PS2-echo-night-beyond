#include "actor/sfx_track_eval.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_sfx_track_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_319);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static const u8 *enb_sfx_track_keys_base(const EnbSfxTrackHeader *hdr) {
    const void *next = hdr + 1;
    return next;
}

static const u8 *enb_sfx_find_key_bracket(const EnbSfxTrackHeader *hdr, s32 frame,
                                          const u8 **out_prev, u16 *out_prev_frame,
                                          u16 *out_next_frame, s32 *out_clamped) {
    const u8 *keys = enb_sfx_track_keys_base(hdr);
    u32 stride = hdr->key_stride;
    const u8 *last = keys + (hdr->key_count * stride) - stride;
    const u8 *cur = keys;
    u16 last_frame = 0U;

    CRT__memcpy(&last_frame, last, sizeof(last_frame));
    if (frame >= (s32)last_frame) {
        *out_clamped = 1;
        return last;
    }

    while (cur != last) {
        u16 cur_frame = 0U;
        CRT__memcpy(&cur_frame, cur, sizeof(cur_frame));
        if (frame < (s32)cur_frame) {
            break;
        }
        cur += stride;
    }

    *out_prev = cur - stride;
    CRT__memcpy(out_prev_frame, *out_prev, sizeof(*out_prev_frame));
    CRT__memcpy(out_next_frame, cur, sizeof(*out_next_frame));
    *out_clamped = 0;
    return cur;
}

static u8 enb_sfx_float_to_u8(f32 val) {
    u32 raw;
    if (val >= 2147483648.0f) {
        raw = (u32)(s32)(val - 2147483648.0f) | (1U << 31);
    } else {
        raw = (u32)(s32)val;
    }
    return (u8)raw;
}

static u8 enb_sfx_lerp_u8(u8 a, u8 b, f32 weight) {
    f32 delta = (f32)((s32)b - (s32)a);
    f32 blended = (f32)a + (weight * delta);
    return enb_sfx_float_to_u8(blended);
}

/* 0x001D0190 */
void *EnbSfxTrackData_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxTrackEval *eval = self_raw;

    if (eval != NULL) {
        const void *vt_data = gEnbData_Table_319;
        const void *vt_base = gEnbData_Table_318;
        eval->vtable = vt_data;
        eval->vtable = vt_base;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(eval);
        }
    }
    return eval;
}

/* 0x001D01F0 */
void *EnbSfxTrackBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxTrackEval *eval = self_raw;

    if (eval != NULL) {
        const void *vt_base = gEnbData_Table_318;
        eval->vtable = vt_base;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(eval);
        }
    }
    return eval;
}

/* 0x001D0240 */
void *EnbSfxTrackEvalBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxTrackEval *eval = self_raw;

    if (eval != NULL) {
        const void *vt_eval = gEnbData_Table_317;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;
        eval->vtable = vt_eval;
        eval->vtable = vt_root;
        if (delete_flag > 0) {
            enb_sfx_track_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, eval);
        }
    }
    return eval;
}

/* 0x001D02F0 */
void *EnbSfxTrackEvalScalar_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxTrackEval *eval = self_raw;

    if (eval != NULL) {
        const void *vt_scalar = gEnbData_Table_320;
        const void *vt_eval = gEnbData_Table_317;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;
        eval->vtable = vt_scalar;
        eval->vtable = vt_eval;
        eval->vtable = vt_root;
        if (delete_flag > 0) {
            enb_sfx_track_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, eval);
        }
    }
    return eval;
}

/* 0x001D03B0 */
void *EnbSfxTrackEvalVec_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxTrackEval *eval = self_raw;

    if (eval != NULL) {
        const void *vt_vec = gEnbData_Table_321;
        const void *vt_eval = gEnbData_Table_317;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;
        eval->vtable = vt_vec;
        eval->vtable = vt_eval;
        eval->vtable = vt_root;
        if (delete_flag > 0) {
            enb_sfx_track_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, eval);
        }
    }
    return eval;
}

/* 0x001D0470 */
f32 EnbSfxCurve_ConstZeroFloat(f32 t) {
    (void)t;
    return 0.0f;
}

/* 0x001D0480 */
f32 EnbSfxCurve_LinearFloat(f32 t) {
    return t;
}

/* 0x001D0490 */
f32 EnbSfxCurve_EaseOutQuadFloat(f32 t) {
    return t * (2.0f - t);
}

/* 0x001D04B0 */
f32 EnbSfxCurve_EaseInQuadFloat(f32 t) {
    return t * t;
}

/* 0x001D04C0 */
f32 EnbSfxCurve_EaseOutCubicFloat(f32 t) {
    return t * (3.0f + (t * (t - 3.0f)));
}

/* 0x001D04E0 */
f32 EnbSfxCurve_EaseInCubicFloat(f32 t) {
    return t * (t * t);
}

/* 0x001D04F0 */
s32 EnbSfxTrackFloat_Sample(EnbSfxTrackEval *eval, s32 frame) {
    static const EnbSfxCurveFn kCurveFns[6] = {
        EnbSfxCurve_ConstZeroFloat,
        EnbSfxCurve_LinearFloat,
        EnbSfxCurve_EaseOutQuadFloat,
        EnbSfxCurve_EaseInQuadFloat,
        EnbSfxCurve_EaseOutCubicFloat,
        EnbSfxCurve_EaseInCubicFloat
    };
    const u8 *prev = NULL;
    const u8 *next;
    u16 prev_frame = 0U;
    u16 next_frame = 0U;
    s32 clamped = 0;
    f32 *out_val = eval->target_ptr;
    u32 curve_idx;
    f32 t;
    f32 weight;
    f32 v0 = 0.0f;
    f32 v1 = 0.0f;

    next = enb_sfx_find_key_bracket(eval->track, frame, &prev, &prev_frame, &next_frame, &clamped);
    if (clamped != 0) {
        CRT__memcpy(out_val, next + 4U, sizeof(*out_val));
        return 0;
    }

    curve_idx = (u32)prev[3] & 7U;
    t = (f32)(frame - (s32)prev_frame) / (f32)((s32)next_frame - (s32)prev_frame);
    weight = (curve_idx < 6U) ? kCurveFns[curve_idx](t) : 0.0f;

    CRT__memcpy(&v0, prev + 4U, sizeof(v0));
    CRT__memcpy(&v1, next + 4U, sizeof(v1));
    *out_val = v0 + (weight * (v1 - v0));
    return 1;
}

/* 0x001D2960 */
void *EnbSfxTrackVec2Slot_Init(void *self_raw) {
    EnbSfxTrackEval *eval = self_raw;
    const void *vt_base = gEnbData_Table_316;
    const void *vt_vec2 = gEnbData_Table_327;

    eval->vtable = vt_base;
    eval->vtable = vt_vec2;
    return eval;
}

/* 0x001D2980 */
void *EnbSfxTrackFloatSlot_Init(void *self_raw) {
    EnbSfxTrackEval *eval = self_raw;
    const void *vt_base = gEnbData_Table_316;
    const void *vt_flt = gEnbData_Table_315;

    eval->vtable = vt_base;
    eval->vtable = vt_flt;
    return eval;
}

/* 0x001D29A0 */
void *EnbSfxFloatPair_Init(void *pair_raw) {
    return pair_raw;
}

/* 0x001D29B0 */
void *EnbSfxVec2f_Init(void *vec_raw) {
    return vec_raw;
}

/* 0x001D29C0 */
void *EnbSfxTrackU8Slot_Init(void *self_raw) {
    EnbSfxTrackEval *eval = self_raw;
    const void *vt_base = gEnbData_Table_316;
    const void *vt_u8 = gEnbData_Table_326;

    eval->vtable = vt_base;
    eval->vtable = vt_u8;
    return eval;
}

/* 0x001D29E0 */
void *EnbSfxTrackRgb8Slot_Init(void *self_raw) {
    EnbSfxTrackEval *eval = self_raw;
    const void *vt_base = gEnbData_Table_316;
    const void *vt_rgb = gEnbData_Table_325;

    eval->vtable = vt_base;
    eval->vtable = vt_rgb;
    return eval;
}

/* 0x001D2A00 */
void *EnbSfxTrackVec3Slot_Init(void *self_raw) {
    EnbSfxTrackEval *eval = self_raw;
    const void *vt_base = gEnbData_Table_316;
    const void *vt_vec3 = gEnbData_Table_324;

    eval->vtable = vt_base;
    eval->vtable = vt_vec3;
    return eval;
}

/* 0x001D2A20 */
EnbSfxTrackList *EnbSfxTrackList_Init(EnbSfxTrackList *list) {
    const void *vt_base = gEnbData_Table_318;
    const void *vt_list = gEnbData_Table_332;

    list->array.vtable = vt_base;
    list->array.items = list->array.inline_items;
    list->array.count = 0;
    list->array.capacity = 5;
    list->array.vtable = vt_list;
    return list;
}

/* 0x001D2A60 */
void *EnbSfxTrackList_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxTrackArrayHead *arr = self_raw;

    if (arr != NULL) {
        const void *vt_list = gEnbData_Table_332;
        const void *vt_base = gEnbData_Table_318;
        arr->vtable = vt_list;
        arr->vtable = vt_base;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x001D2B10 */
void *EnbSfxRotVec3_Init(void *vec_raw) {
    return vec_raw;
}

/* 0x001D2B20 */
void *EnbSfxVec3f_Init(void *vec_raw) {
    return vec_raw;
}

/* 0x001D2C60 */
s32 EnbSfxTrackEval_AlwaysActive(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x001D2C70 */
void EnbSfxTrackEval_NoopA(void) {
}

/* 0x001D2C80 */
void EnbSfxTrackEval_NoopB(void) {
}

/* 0x001D2C90 */
void EnbSfxTrackEval_InitTargetsNoop(void *self_raw, u32 param, void *a, void *b) {
    (void)self_raw;
    (void)param;
    (void)a;
    (void)b;
}

/* 0x001D3800 */
void EnbSfxTrackEval_InitTargetsThunk(void *sub_self_raw, u32 param, void *a, void *b) {
    u8 *bytes = sub_self_raw;
    EnbSfxTrackEval_InitTargetsNoop(bytes - 4, param, a, b);
}

/* 0x001D2EA0 */
f32 EnbSfxCurve_ConstZeroU8(f32 t) {
    (void)t;
    return 0.0f;
}

/* 0x001D2EB0 */
f32 EnbSfxCurve_LinearU8(f32 t) {
    return t;
}

/* 0x001D2EC0 */
f32 EnbSfxCurve_EaseOutQuadU8(f32 t) {
    return t * (2.0f - t);
}

/* 0x001D2EE0 */
f32 EnbSfxCurve_EaseInQuadU8(f32 t) {
    return t * t;
}

/* 0x001D2EF0 */
f32 EnbSfxCurve_EaseOutCubicU8(f32 t) {
    return t * (3.0f + (t * (t - 3.0f)));
}

/* 0x001D2F10 */
f32 EnbSfxCurve_EaseInCubicU8(f32 t) {
    return t * (t * t);
}

/* 0x001D2F20 */
f32 EnbSfxCurve_ConstZeroRgb8(f32 t) {
    (void)t;
    return 0.0f;
}

/* 0x001D2F30 */
f32 EnbSfxCurve_LinearRgb8(f32 t) {
    return t;
}

/* 0x001D2F40 */
f32 EnbSfxCurve_EaseOutQuadRgb8(f32 t) {
    return t * (2.0f - t);
}

/* 0x001D2F60 */
f32 EnbSfxCurve_EaseInQuadRgb8(f32 t) {
    return t * t;
}

/* 0x001D2F70 */
f32 EnbSfxCurve_EaseOutCubicRgb8(f32 t) {
    return t * (3.0f + (t * (t - 3.0f)));
}

/* 0x001D2F90 */
f32 EnbSfxCurve_EaseInCubicRgb8(f32 t) {
    return t * (t * t);
}

/* 0x001D2FA0 */
f32 EnbSfxCurve_ConstZeroVec2(f32 t) {
    (void)t;
    return 0.0f;
}

/* 0x001D2FB0 */
f32 EnbSfxCurve_LinearVec2(f32 t) {
    return t;
}

/* 0x001D2FC0 */
f32 EnbSfxCurve_EaseOutQuadVec2(f32 t) {
    return t * (2.0f - t);
}

/* 0x001D2FE0 */
f32 EnbSfxCurve_EaseInQuadVec2(f32 t) {
    return t * t;
}

/* 0x001D2FF0 */
f32 EnbSfxCurve_EaseOutCubicVec2(f32 t) {
    return t * (3.0f + (t * (t - 3.0f)));
}

/* 0x001D3010 */
f32 EnbSfxCurve_EaseInCubicVec2(f32 t) {
    return t * (t * t);
}

/* 0x001D3020 */
f32 EnbSfxCurve_ConstZeroVec3(f32 t) {
    (void)t;
    return 0.0f;
}

/* 0x001D3030 */
f32 EnbSfxCurve_LinearVec3(f32 t) {
    return t;
}

/* 0x001D3040 */
f32 EnbSfxCurve_EaseOutQuadVec3(f32 t) {
    return t * (2.0f - t);
}

/* 0x001D3060 */
f32 EnbSfxCurve_EaseInQuadVec3(f32 t) {
    return t * t;
}

/* 0x001D3070 */
f32 EnbSfxCurve_EaseOutCubicVec3(f32 t) {
    return t * (3.0f + (t * (t - 3.0f)));
}

/* 0x001D3090 */
f32 EnbSfxCurve_EaseInCubicVec3(f32 t) {
    return t * (t * t);
}

/* 0x001D30A0 */
s32 EnbSfxTrackVec3_Sample(EnbSfxTrackEval *eval, s32 frame) {
    static const EnbSfxCurveFn kCurveFns[6] = {
        EnbSfxCurve_ConstZeroVec3,
        EnbSfxCurve_LinearVec3,
        EnbSfxCurve_EaseOutQuadVec3,
        EnbSfxCurve_EaseInQuadVec3,
        EnbSfxCurve_EaseOutCubicVec3,
        EnbSfxCurve_EaseInCubicVec3
    };
    const u8 *prev = NULL;
    const u8 *next;
    u16 prev_frame = 0U;
    u16 next_frame = 0U;
    s32 clamped = 0;
    f32 *out_vec = eval->target_ptr;
    u32 curve_idx;
    f32 t;
    f32 weight;
    s32 i;

    next = enb_sfx_find_key_bracket(eval->track, frame, &prev, &prev_frame, &next_frame, &clamped);
    if (clamped != 0) {
        CRT__memcpy(out_vec, next + 4U, sizeof(f32) * 3U);
        return 0;
    }

    curve_idx = (u32)prev[3] & 7U;
    t = (f32)(frame - (s32)prev_frame) / (f32)((s32)next_frame - (s32)prev_frame);
    weight = (curve_idx < 6U) ? kCurveFns[curve_idx](t) : 0.0f;

    for (i = 0; i < 3; i++) {
        f32 v0 = 0.0f;
        f32 v1 = 0.0f;
        CRT__memcpy(&v0, prev + 4U + ((u32)i * 4U), sizeof(v0));
        CRT__memcpy(&v1, next + 4U + ((u32)i * 4U), sizeof(v1));
        out_vec[i] = v0 + (weight * (v1 - v0));
    }
    return 1;
}

/* 0x001D3210 */
s32 EnbSfxTrackVec2_Sample(EnbSfxTrackEval *eval, s32 frame) {
    static const EnbSfxCurveFn kCurveFns[6] = {
        EnbSfxCurve_ConstZeroVec2,
        EnbSfxCurve_LinearVec2,
        EnbSfxCurve_EaseOutQuadVec2,
        EnbSfxCurve_EaseInQuadVec2,
        EnbSfxCurve_EaseOutCubicVec2,
        EnbSfxCurve_EaseInCubicVec2
    };
    const u8 *prev = NULL;
    const u8 *next;
    u16 prev_frame = 0U;
    u16 next_frame = 0U;
    s32 clamped = 0;
    f32 *out_vec = eval->target_ptr;
    u32 curve_idx;
    f32 t;
    f32 weight;
    s32 i;

    next = enb_sfx_find_key_bracket(eval->track, frame, &prev, &prev_frame, &next_frame, &clamped);
    if (clamped != 0) {
        CRT__memcpy(out_vec, next + 4U, sizeof(f32) * 2U);
        return 0;
    }

    curve_idx = (u32)prev[3] & 7U;
    t = (f32)(frame - (s32)prev_frame) / (f32)((s32)next_frame - (s32)prev_frame);
    weight = (curve_idx < 6U) ? kCurveFns[curve_idx](t) : 0.0f;

    for (i = 0; i < 2; i++) {
        f32 v0 = 0.0f;
        f32 v1 = 0.0f;
        CRT__memcpy(&v0, prev + 4U + ((u32)i * 4U), sizeof(v0));
        CRT__memcpy(&v1, next + 4U + ((u32)i * 4U), sizeof(v1));
        out_vec[i] = v0 + (weight * (v1 - v0));
    }
    return 1;
}

/* 0x001D3350 */
s32 EnbSfxTrackRgb8_Sample(EnbSfxTrackEval *eval, s32 frame) {
    static const EnbSfxCurveFn kCurveFns[6] = {
        EnbSfxCurve_ConstZeroRgb8,
        EnbSfxCurve_LinearRgb8,
        EnbSfxCurve_EaseOutQuadRgb8,
        EnbSfxCurve_EaseInQuadRgb8,
        EnbSfxCurve_EaseOutCubicRgb8,
        EnbSfxCurve_EaseInCubicRgb8
    };
    const u8 *prev = NULL;
    const u8 *next;
    u16 prev_frame = 0U;
    u16 next_frame = 0U;
    s32 clamped = 0;
    u8 *out_rgb = eval->target_ptr;
    u32 curve_idx;
    f32 t;
    f32 weight;
    s32 i;

    next = enb_sfx_find_key_bracket(eval->track, frame, &prev, &prev_frame, &next_frame, &clamped);
    if (clamped != 0) {
        out_rgb[0] = next[4];
        out_rgb[1] = next[5];
        out_rgb[2] = next[6];
        return 0;
    }

    curve_idx = (u32)prev[3] & 7U;
    t = (f32)(frame - (s32)prev_frame) / (f32)((s32)next_frame - (s32)prev_frame);
    weight = (curve_idx < 6U) ? kCurveFns[curve_idx](t) : 0.0f;

    for (i = 0; i < 3; i++) {
        out_rgb[i] = enb_sfx_lerp_u8(prev[4 + i], next[4 + i], weight);
    }
    return 1;
}

/* 0x001D3630 */
s32 EnbSfxTrackU8_Sample(EnbSfxTrackEval *eval, s32 frame) {
    static const EnbSfxCurveFn kCurveFns[6] = {
        EnbSfxCurve_ConstZeroU8,
        EnbSfxCurve_LinearU8,
        EnbSfxCurve_EaseOutQuadU8,
        EnbSfxCurve_EaseInQuadU8,
        EnbSfxCurve_EaseOutCubicU8,
        EnbSfxCurve_EaseInCubicU8
    };
    const u8 *prev = NULL;
    const u8 *next;
    u16 prev_frame = 0U;
    u16 next_frame = 0U;
    s32 clamped = 0;
    u8 *out_u8 = eval->target_ptr;
    u32 curve_idx;
    f32 t;
    f32 weight;

    next = enb_sfx_find_key_bracket(eval->track, frame, &prev, &prev_frame, &next_frame, &clamped);
    if (clamped != 0) {
        *out_u8 = next[4];
        return 0;
    }

    curve_idx = (u32)prev[3] & 7U;
    t = (f32)(frame - (s32)prev_frame) / (f32)((s32)next_frame - (s32)prev_frame);
    weight = (curve_idx < 6U) ? kCurveFns[curve_idx](t) : 0.0f;

    *out_u8 = enb_sfx_lerp_u8(prev[4], next[4], weight);
    return 1;
}
