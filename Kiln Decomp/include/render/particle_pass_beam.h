#ifndef RENDER_PARTICLE_PASS_BEAM_H
#define RENDER_PARTICLE_PASS_BEAM_H

#include "common.h"
#include "types/all_types.h"
#include "hw/ee_regs.h"
#include "render/particle_mgr.h"
#include "render/particle_pass_quad.h"
#include "render/particle_pass_sprite.h"

void EnbParticleBeamPass_EmitDraw(EnbParticleBeamPass *pass, const EnbVec4f *center_vec);
void EnbParticleBeamPass_InitTweaker(EnbParticleBeamPass *pass, EnbDebugPanelView *parent);
void EnbParticleBeamPass_EnqueueItem(void *pass_raw, EnbParticleEmitter *emitter);
void EnbParticleBeamPass_FlushBatch(EnbParticleBeamPass *pass, void *unused_a, void *unused_b,
                                    EnbParticleBatchHeader *batch, EnbParticleEmitter *emitter);
void EnbParticleBeamPass_Destroy(EnbParticleBeamPass *pass);
void EnbParticleBeamPass_Noop(void *pass_raw);
s32 EnbParticleBeamPass_GetDrawBucket(void *pass_raw);
void *EnbParticleBeamPass_GetState(void *pass_raw);

#endif /* RENDER_PARTICLE_PASS_BEAM_H */
