#ifndef RENDER_PARTICLE_POOL_H
#define RENDER_PARTICLE_POOL_H

#include "types/all_types.h"

EnbParticlePoolController *EnbParticlePoolController_Init(
    EnbParticlePoolController *controller,
    u32 primary_param,
    u32 enabled_flag,
    u32 secondary_param);

#endif /* RENDER_PARTICLE_POOL_H */
