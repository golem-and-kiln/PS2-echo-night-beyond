/* World scene slot accessor initialization and slot container lookup. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "field/scene_slots.h"

EnbSceneSlotAccessor *EnbSceneSlotAccessor_Init(EnbSceneSlotAccessor *accessor, s32 slot_index) {
    accessor->vtable_address = kEnbSceneSlotAccessor_Vtable;
    if (slot_index < 0) {
        accessor->slot_record = NULL;
    } else {
        accessor->slot_record = &gEnbWorld_ManagerPtr->slot_bank.slot_array[slot_index];
    }
    return accessor;
}

EnbSceneSlotRecord *EnbSceneSlotContainer_GetRecord(const void *container_raw, s32 record_index) {
    const EnbSceneSlotContainer *container = container_raw;
    return &container->slot_records[record_index];
}
