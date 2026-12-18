/* Echo Night - Beyond document script key-value map and fog/progress helpers. */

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
#include "game_protos.h"
#include "event/event_containers.h"
#include "save/doc_script_map.h"

#define ENB_DOC_GLOBAL_PROGRESS_ID  0x63U
#define ENB_DOC_FOG_KEY_HIGH        0x7530U
#define ENB_DOC_PROGRESS_KEY_HIGH   0x7100U
#define ENB_DOC_FOG_SET_FAIL_LINE   0x377

s32 EnbDocCore_SyncGlobalProgress(void *core_raw, const s32 *pair) {
    EnbDocCore *core = core_raw;
    EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(ENB_DOC_GLOBAL_PROGRESS_ID, 0U), pair[0]);
    EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(ENB_DOC_GLOBAL_PROGRESS_ID, 1U), pair[1]);
    EnbDocCore_CheckProgressThreshold(core, pair[0], 2, 0U);
    return 1;
}

s32 EnbDocCore_SetMapFogLevel(void *core_raw, s32 map_id, s32 level) {
    EnbDocCore *core = core_raw;
    s32 key = (s32)(((u32)ENB_DOC_FOG_KEY_HIGH << 16) | (map_id & 0xFFFFU));
    s32 level_val = level;
    EnbDocIntMapPair inserted;
    EnbDocIntMapPair end_pair;

    EnbDocIntMap_SetOrInsert(&inserted, &core->keys_a, &key, &level_val);
    EnbDocIntMap_EndIter(&end_pair, &core->keys_a);
    if (EnbDocMapPair_NotEqual(&inserted, &end_pair) != 0) {
        return 1;
    }

    if (gEnbDoc_FogWarnOnce != 0U) {
        s32 choice = EnbDebug_AssertPrompt(
            kEnbStr_EN3_Document_cpp,
            ENB_DOC_FOG_SET_FAIL_LINE,
            kEnbStr_DocFogLevelSetFail,
            (s32)map_id,
            level);
        gEnbDoc_FogWarnOnce = (choice == 1) ? 1U : 0U;
    }
    return 0;
}

s32 EnbDocMapPair_NotEqual(const EnbDocIntMapPair *lhs, const EnbDocIntMapPair *rhs) {
    return (lhs->key_ptr != rhs->key_ptr) ? 1 : 0;
}

EnbDocIntMapPair *EnbDocIntMap_EndIter(EnbDocIntMapPair *out_pair, void *map_raw) {
    EnbDynArrayS32 *keys = map_raw;
    EnbDynArrayS32 *vals = keys + 1;

    out_pair->key_ptr = keys->items + keys->count;
    out_pair->val_ptr = vals->items + vals->count;
    return out_pair;
}

EnbDocIntMapPair *EnbDocIntMap_SetOrInsert(
    EnbDocIntMapPair *out_pair,
    void *map_raw,
    const s32 *key_ptr,
    const s32 *val_ptr) {
    EnbDynArrayS32 *keys = map_raw;
    EnbDynArrayS32 *vals = keys + 1;
    s32 *begin = keys->items;
    s32 *end = begin + keys->count;
    s32 *pos = EnbAlgo_LowerBoundS32(begin, end, key_ptr);
    s32 idx = (s32)(pos - begin);
    s32 val_copy = *val_ptr;

    if (pos != (keys->items + keys->count) && *pos == *key_ptr) {
        vals->items[idx] = val_copy;
    } else {
        s32 i;

        for (i = keys->count; i > idx; i--) {
            keys->items[i] = keys->items[i - 1];
        }
        keys->items[idx] = *key_ptr;
        keys->count += 1;

        for (i = vals->count; i > idx; i--) {
            vals->items[i] = vals->items[i - 1];
        }
        vals->items[idx] = val_copy;
        vals->count += 1;
    }

    out_pair->key_ptr = pos;
    out_pair->val_ptr = vals->items + idx;
    return out_pair;
}

s32 EnbDocCore_GetKeyValueFlagAlt(void *core_raw, u32 key, s32 default_val) {
    EnbDocCore *core = core_raw;
    void *items_raw = core->keys_a.items;
    u32 *begin = items_raw;
    u32 *end = begin + core->keys_a.count;
    u32 *pos = EnbAlgo_LowerBoundU32(begin, end, &key);
    s32 idx = (s32)(pos - begin);

    if (pos == end || *pos != key) {
        return default_val;
    }
    return core->vals_a.items[idx];
}

u32 EnbDoc_PackProgressKey(u32 id) {
    return ((u32)ENB_DOC_PROGRESS_KEY_HIGH << 16) | (id & 0xFFFFU);
}

void EnbDocCore_ResetKeyValMap(void *core_raw) {
    EnbDocCore *core = core_raw;
    EnbDynArrayS32_ReinitWithCapacity(&core->keys_a, 0);
    EnbDynArrayS32_InitWithCapacity(&core->vals_a, 0);
}

void EnbDocCore_ClearAll(void *core_raw) {
    EnbDocCore *core = core_raw;
    s32 i;

    for (i = 0; i < core->keys_a.count; i++) {
        core->vals_a.items[i] = (s32)kEnbDoc_DefaultZeroTuple[0];
    }
    core->pose_keys.count = 0;
    core->pose_vals.count = 0;
    CRT__memset(core->flags_a, 0, sizeof(core->flags_a));
    CRT__memset(core->flags_b, 0, sizeof(core->flags_b));
}
