#ifndef ENB_FIELD_WORLD_INI_CONFIG_H
#define ENB_FIELD_WORLD_INI_CONFIG_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x00182F30 */
void *EnbTaskPtrArray_EraseAt(void *ptr_array, s32 index);

/* 0x00182FB0 */
void *EnbDispatchArray_EraseAt(void *arr_obj, s32 index);

/* 0x00183030 */
void *EnbDoorArray_GetByIndex(void *arr_obj, s32 index);

/* 0x00183050 */
char *EnbStrBuf_OffsetPtr(char *base_str, s32 offset);

/* 0x00183060 */
void EnbIniParser_ReadF32Quad(void *ini_parser, const char *fmt, f32 *out_x, f32 *out_y, f32 *out_z, f32 *out_w, const char *key);

/* 0x00183120 */
void EnbIniParser_ReadRgb3(void *ini_parser, const char *fmt, u8 *out_r, u8 *out_g, u8 *out_b, const char *key);

/* 0x001831D0 */
void EnbIniParser_ReadVec3f(void *ini_parser, const char *fmt, f32 *out_x, f32 *out_y, f32 *out_z, const char *key);

/* 0x00183280 */
void EnbIniParser_ReadS32Pair(void *ini_parser, const char *fmt, s32 *out_a, s32 *out_b, const char *key);

/* 0x00183330 */
s32 *EnbAlgo_LowerBoundS32(s32 *begin, s32 *end, const s32 *key_ptr);

#ifdef __cplusplus
}
#endif

#endif /* ENB_FIELD_WORLD_INI_CONFIG_H */
