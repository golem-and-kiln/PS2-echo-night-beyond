#ifndef ENB_FIELD_HIT_MODEL_LOAD_H
#define ENB_FIELD_HIT_MODEL_LOAD_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 EnbHitBsp_RelocateNodes(EnbHitBspNode *node, void *reloc_base);
void *EnbHitBspSlot_RelocateIfSet(void **slot_ptr, void *reloc_base);
void *EnbHitModel_RelocOffsetPtr(const void *offset_as_ptr, void *reloc_base);
s32 EnbHitModel_RelocateAndPrepare(EnbHitModelHeader *hit);

#ifdef __cplusplus
}
#endif

#endif /* ENB_FIELD_HIT_MODEL_LOAD_H */
