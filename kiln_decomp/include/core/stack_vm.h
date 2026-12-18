#ifndef CORE_STACK_VM_H
#define CORE_STACK_VM_H

#include "types/all_types.h"

void EnbStackVm_PopWord(EnbStackVmContext *vm_context);
void EnbStackVm_PushWord(EnbStackVmContext *vm_context, u32 word_value);

#endif /* CORE_STACK_VM_H */
