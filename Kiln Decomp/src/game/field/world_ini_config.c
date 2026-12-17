/* World pointer-array helpers, INI tuple parsers, and unsigned lower_bound. */

#include "field/world_ini_config.h"
#include "game_protos.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void *enb_ptr_array_erase_at(void *arr_raw, s32 index) {
    EnbPtrArrayView *arr = arr_raw;
    s32 i;

    if (arr->count <= 0) {
        return &arr->items[arr->count];
    }
    arr->count--;
    for (i = index; i < arr->count; i++) {
        arr->items[i] = arr->items[i + 1];
    }
    return &arr->items[index];
}

/* 0x00182F30 */
void *EnbTaskPtrArray_EraseAt(void *ptr_array, s32 index) {
    return enb_ptr_array_erase_at(ptr_array, index);
}

/* 0x00182FB0 */
void *EnbDispatchArray_EraseAt(void *arr_obj, s32 index) {
    return enb_ptr_array_erase_at(arr_obj, index);
}

/* 0x00183030 */
void *EnbDoorArray_GetByIndex(void *arr_obj, s32 index) {
    EnbGhostSceneObjArrayView *arr = arr_obj;

    return &arr->data[index];
}

/* 0x00183050 */
char *EnbStrBuf_OffsetPtr(char *base_str, s32 offset) {
    return &base_str[offset];
}

/* 0x00183060 */
void EnbIniParser_ReadF32Quad(
    void *ini_parser,
    const char *fmt,
    f32 *out_x,
    f32 *out_y,
    f32 *out_z,
    f32 *out_w,
    const char *key) {
    const char *val = EnbIniParser_GetString(ini_parser, NULL, key);
    f32 x;
    f32 y;
    f32 z;
    f32 w;

    if (val != NULL && SCE__sscanf(val, fmt, &x, &y, &z, &w) == 4) {
        *out_x = x;
        *out_y = y;
        *out_z = z;
        *out_w = w;
    }
}

/* 0x00183120 */
/* Note: pre-existing symbol_addrs/game_protos swapped RGB3 (0x00183120) and Vec3f (0x001831D0); body matches game_protos.h. */
void EnbIniParser_ReadRgb3(
    void *ini_parser,
    const char *fmt,
    u8 *out_r,
    u8 *out_g,
    u8 *out_b,
    const char *key) {
    const char *val = EnbIniParser_GetString(ini_parser, NULL, key);
    s32 r;
    s32 g;
    s32 b;

    if (val != NULL && SCE__sscanf(val, fmt, &r, &g, &b) == 3) {
        *out_r = (u8)r;
        *out_g = (u8)g;
        *out_b = (u8)b;
    }
}

/* 0x001831D0 */
void EnbIniParser_ReadVec3f(
    void *ini_parser,
    const char *fmt,
    f32 *out_x,
    f32 *out_y,
    f32 *out_z,
    const char *key) {
    const char *val = EnbIniParser_GetString(ini_parser, NULL, key);
    f32 x;
    f32 y;
    f32 z;

    if (val != NULL && SCE__sscanf(val, fmt, &x, &y, &z) == 3) {
        *out_x = x;
        *out_y = y;
        *out_z = z;
    }
}

/* 0x00183280 */
void EnbIniParser_ReadS32Pair(
    void *ini_parser,
    const char *fmt,
    s32 *out_a,
    s32 *out_b,
    const char *key) {
    const char *val = EnbIniParser_GetString(ini_parser, NULL, key);
    s32 a;
    s32 b;

    if (val != NULL) {
        CRT__printf(val);
        if (SCE__sscanf(val, fmt, &a, &b) == 2) {
            *out_a = a;
            *out_b = b;
        }
    }
}

/* 0x00183330 */
s32 *EnbAlgo_LowerBoundS32(s32 *begin, s32 *end, const s32 *key_ptr) {
    s32 count = (s32)(end - begin);

    while (count > 0) {
        s32 half = count / 2;
        s32 *mid = &begin[half];

        if ((u32)*mid < (u32)*key_ptr) {
            begin = &mid[1];
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return begin;
}
