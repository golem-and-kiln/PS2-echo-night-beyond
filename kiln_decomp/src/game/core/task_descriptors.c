/* Tagged task descriptors and RTTI sentinel identity checks. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/task_descriptors.h"

EnbTaggedTaskDescriptor *EnbTaggedTaskDescriptor_Init(EnbTaggedTaskDescriptor *descriptor, u32 task_param, u32 active_flag) {
    descriptor->vtable_address = kEnbTaggedTaskDescriptor_Vtable;
    descriptor->task_param = task_param;
    descriptor->active_flag = (u8)active_flag;
    return descriptor;
}

s32 EnbTypeId_IsDefaultSentinel(const void *type_descriptor) {
    return type_descriptor == kEnbTypeId_DefaultSentinel;
}
