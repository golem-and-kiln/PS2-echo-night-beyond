#include "math/doc_key_array.h"
#include "game_protos.h"

s32 EnbDocCore_SetKeyValueFlag(EnbDocCore *core, u32 key, s32 val) {
    s32 key_s32 = (s32)key;
    s32 val_copy = val;
    s32 *old_end = core->keys_a.items + core->keys_a.count;
    s32 *begin = EnbDynArrayS32_BeginPtr(&core->keys_a);
    s32 *end = EnbDynArrayS32_EndPtr(&core->keys_a);
    s32 *pos = EnbAlgo_LowerBoundS32(begin, end, &key_s32);
    s32 index = (s32)(pos - EnbDynArrayS32_BeginPtr(&core->keys_a));
    EnbPtrPair result_pair;

    if (pos != EnbDynArrayS32_EndPtr(&core->keys_a) && *pos == key_s32) {
        s32 *slot = EnbDynArrayS32_At(&core->vals_a, index);
        *slot = val_copy;
    } else {
        EnbDynArrayS32_InsertAtIdx(&core->keys_a, index, &key_s32);
        EnbDynArrayS32_InsertAt(&core->vals_a, index, &val_copy);
    }

    EnbDynArrayS32_MakePair(
        &result_pair,
        pos,
        EnbDynArrayS32_GetData(&core->vals_a) + index);

    return (result_pair.first != old_end) ? 1 : 0;
}

void *EnbDynArrayS32_MakePair(void *pair_out, s32 *key_ptr, s32 *val_ptr) {
    EnbPtrPair *out = pair_out;

    out->first = key_ptr;
    out->second = val_ptr;
    return out;
}

void EnbDynArrayS32_InsertAtIdx(EnbDynArrayS32 *arr, s32 index, const s32 *val_ptr) {
    s32 count = arr->count;
    s32 i;

    for (i = count; i > index; i--) {
        arr->items[i] = arr->items[i - 1];
    }
    arr->items[index] = *val_ptr;
    arr->count = count + 1;
}

s32 *EnbDynArrayS32_At(EnbDynArrayS32 *arr, s32 index) {
    return arr->items + index;
}

s32 *EnbDynArrayS32_EndPtr(EnbDynArrayS32 *arr) {
    return arr->items + arr->count;
}

s32 *EnbDynArrayS32_BeginPtr(EnbDynArrayS32 *arr) {
    return arr->items;
}
