/* Particle pool slot state and bucket head initialization. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/particle_pool.h"

EnbParticlePoolController *EnbParticlePoolController_Init(
    EnbParticlePoolController *controller,
    u32 primary_param,
    u32 enabled_flag,
    u32 secondary_param) {
    s32 i;

    controller->vtable_address = kEnbParticlePoolController_Vtable;
    controller->secondary_param = secondary_param;
    for (i = 0; i < 1000; i++) {
        gEnbParticlePool_SlotStates[i] = 0;
    }
    for (i = 0; i < 16; i++) {
        gEnbParticlePool_BucketHeads[i] = 0;
    }
    controller->primary_param = primary_param;
    controller->enabled_flag = (u8)enabled_flag;
    controller->dirty_flag = 0;
    return controller;
}
