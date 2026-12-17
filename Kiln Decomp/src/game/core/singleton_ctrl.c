/* Global singleton controller instance binding. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/singleton_ctrl.h"

EnbSingletonController *EnbSingletonController_Init(EnbSingletonController *instance, u32 owner_param) {
    gEnbSingleton_ControllerPtr = instance;
    instance->vtable_address = kEnbSingletonController_Vtable;
    instance->owner_param = owner_param;
    return instance;
}
