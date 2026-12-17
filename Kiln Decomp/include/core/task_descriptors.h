#ifndef CORE_TASK_DESCRIPTORS_H
#define CORE_TASK_DESCRIPTORS_H

#include "types/all_types.h"

EnbTaggedTaskDescriptor *EnbTaggedTaskDescriptor_Init(EnbTaggedTaskDescriptor *descriptor, u32 task_param, u32 active_flag);
s32 EnbTypeId_IsDefaultSentinel(const void *type_descriptor);

#endif /* CORE_TASK_DESCRIPTORS_H */
