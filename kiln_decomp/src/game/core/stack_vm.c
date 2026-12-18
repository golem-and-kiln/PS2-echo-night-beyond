/* Script and event stack-VM push/pop cursor operations. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/stack_vm.h"

void EnbStackVm_PopWord(EnbStackVmContext *vm_context) {
    vm_context->stack_cursor++;
}

void EnbStackVm_PushWord(EnbStackVmContext *vm_context, u32 word_value) {
    vm_context->stack_cursor--;
    *vm_context->stack_cursor = word_value;
}
