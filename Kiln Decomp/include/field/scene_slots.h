#ifndef FIELD_SCENE_SLOTS_H
#define FIELD_SCENE_SLOTS_H

#include "types/all_types.h"

EnbSceneSlotAccessor *EnbSceneSlotAccessor_Init(EnbSceneSlotAccessor *accessor, s32 slot_index);
EnbSceneSlotRecord *EnbSceneSlotContainer_GetRecord(const void *container_raw, s32 record_index);

#endif /* FIELD_SCENE_SLOTS_H */
