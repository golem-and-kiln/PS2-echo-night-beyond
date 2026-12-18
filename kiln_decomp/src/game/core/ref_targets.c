/* Intrusive reference-counted target handle release. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/ref_targets.h"

void EnbRefCountedTarget_Release(EnbRefCountedTarget **target_handle) {
    EnbRefCountedTarget *target = *target_handle;

    if (target != NULL) {
        target->ref_count--;
        *target_handle = NULL;
    }
}
