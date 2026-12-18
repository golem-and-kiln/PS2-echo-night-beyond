#ifndef ENB_FIELD_MAP_OBJ_ARRAY_ALLOC_H
#define ENB_FIELD_MAP_OBJ_ARRAY_ALLOC_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x00182080 */
s32 EnbScene_AllocMonitorArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);

/* 0x001821F0 */
s32 EnbScene_AllocMonitorResNames(EnbArrayStorage *arr, s32 count, const char *fmt, ...);

/* 0x00182350 */
void *EnbSceneMonitorEntry_Construct(void *entry_raw);

/* 0x00182370 */
s32 EnbScene_AllocCamLayoutArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);

/* 0x001824E0 */
void *EnbCamLayoutRawEntry_Construct(void *entry_raw);

/* 0x00182550 */
s32 EnbScene_AllocCharaLayoutArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);

/* 0x001826C0 */
void *EnbCharaLayoutRawEntry_Construct(void *entry_raw);

/* 0x00182730 */
s32 EnbScene_AllocMapLayoutArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);

/* 0x001828A0 */
void *EnbMapLayoutRawEntry_Construct(void *entry_raw);

#ifdef __cplusplus
}
#endif

#endif /* ENB_FIELD_MAP_OBJ_ARRAY_ALLOC_H */
