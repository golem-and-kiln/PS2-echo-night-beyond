/* Lightweight model and ghost-scene vtable default stubs. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "render/model_vtable_stubs.h"

s32 EnbModelVtableStub_ReturnZeroA(void) {
    return 0;
}

s32 EnbModelVtableStub_ReturnZeroB(void) {
    return 0;
}

s32 EnbModelVtableStub_ReturnZeroC(void) {
    return 0;
}

s32 EnbModelVtableStub_DispatchSlot08(void *item_raw, void *target_raw) {
    EnbModelDispatchStubObj *target = target_raw;
    return target->vtable->slot_08(target, item_raw);
}

void *EnbModelVtableStub_ReturnNull(void) {
    return NULL;
}

s32 EnbModelVtableStub_ReturnNegOne(void) {
    return -1;
}

s32 EnbModelVtableStub_ReturnZeroD(void) {
    return 0;
}

s32 EnbModelVtableStub_ReturnZeroE(void) {
    return 0;
}

s32 EnbModelVtableStub_TestBit1Flag08(const void *obj_raw) {
    const EnbModelFlag08StubObj *obj = obj_raw;
    return ((obj->flags_08 & 2U) != 0U) ? 1 : 0;
}

void EnbModelVtableStub_NoopA(void) {
}

void EnbModelVtableStub_NoopB(void) {
}

void EnbModelVtableStub_NoopC(void) {
}
