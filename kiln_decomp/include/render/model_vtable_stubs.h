#ifndef ENB_RENDER_MODEL_VTABLE_STUBS_H
#define ENB_RENDER_MODEL_VTABLE_STUBS_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 EnbModelVtableStub_ReturnZeroA(void);
s32 EnbModelVtableStub_ReturnZeroB(void);
s32 EnbModelVtableStub_ReturnZeroC(void);
s32 EnbModelVtableStub_DispatchSlot08(void *item_raw, void *target_raw);
void *EnbModelVtableStub_ReturnNull(void);
s32 EnbModelVtableStub_ReturnNegOne(void);
s32 EnbModelVtableStub_ReturnZeroD(void);
s32 EnbModelVtableStub_ReturnZeroE(void);
s32 EnbModelVtableStub_TestBit1Flag08(const void *obj_raw);
void EnbModelVtableStub_NoopA(void);
void EnbModelVtableStub_NoopB(void);
void EnbModelVtableStub_NoopC(void);

#ifdef __cplusplus
}
#endif

#endif /* ENB_RENDER_MODEL_VTABLE_STUBS_H */
