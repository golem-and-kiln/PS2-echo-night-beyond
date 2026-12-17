#ifndef MATH_DOC_KEY_ARRAY_H
#define MATH_DOC_KEY_ARRAY_H

#include "types/all_types.h"

s32 EnbDocCore_SetKeyValueFlag(EnbDocCore *core, u32 key, s32 val);
void *EnbDynArrayS32_MakePair(void *pair_out, s32 *key_ptr, s32 *val_ptr);
void EnbDynArrayS32_InsertAtIdx(EnbDynArrayS32 *arr, s32 index, const s32 *val_ptr);
s32 *EnbDynArrayS32_At(EnbDynArrayS32 *arr, s32 index);
s32 *EnbDynArrayS32_EndPtr(EnbDynArrayS32 *arr);
s32 *EnbDynArrayS32_BeginPtr(EnbDynArrayS32 *arr);

#endif /* MATH_DOC_KEY_ARRAY_H */
