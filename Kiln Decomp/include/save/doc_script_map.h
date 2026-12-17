#ifndef SAVE_DOC_SCRIPT_MAP_H
#define SAVE_DOC_SCRIPT_MAP_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 EnbDocCore_SyncGlobalProgress(void *core_raw, const s32 *pair);
s32 EnbDocCore_SetMapFogLevel(void *core_raw, s32 map_id, s32 level);
s32 EnbDocMapPair_NotEqual(const EnbDocIntMapPair *lhs, const EnbDocIntMapPair *rhs);
EnbDocIntMapPair *EnbDocIntMap_EndIter(EnbDocIntMapPair *out_pair, void *map_raw);
EnbDocIntMapPair *EnbDocIntMap_SetOrInsert(
    EnbDocIntMapPair *out_pair,
    void *map_raw,
    const s32 *key_ptr,
    const s32 *val_ptr);
s32 EnbDocCore_GetKeyValueFlagAlt(void *core_raw, u32 key, s32 default_val);
u32 EnbDoc_PackProgressKey(u32 id);
void EnbDocCore_ResetKeyValMap(void *core_raw);
void EnbDocCore_ClearAll(void *core_raw);

#ifdef __cplusplus
}
#endif

#endif /* SAVE_DOC_SCRIPT_MAP_H */
