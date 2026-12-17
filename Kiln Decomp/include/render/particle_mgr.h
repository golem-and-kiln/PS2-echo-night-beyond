#ifndef RENDER_PARTICLE_MGR_H
#define RENDER_PARTICLE_MGR_H

#include "common.h"
#include "types/all_types.h"

#define ENB_DMA_CNT_QWC2_WORD     0x10000002U
#define ENB_DMA_CNT_TAG_HI_BASE   0x1000000000000000ULL
#define ENB_GIF_TAG_AD_EOP1       0x8001ULL

s32 EnbParticlePass_GetDrawBucket(void *pass_raw);
void *EnbParticlePass_GetQuadState(void *pass_raw);
void EnbParticleMgr_SwapBuffers(void *particle_mgr);
void *EnbDrawCoreBase_Destroy(void *self_raw);
s32 EnbParticleMgr_Init(void *particle_mgr);
void EnbParticleWorkSlot_Clear(EnbParticleWorkSlot *slot);
void *EnbParticleWorkSlot_Construct(EnbParticleWorkSlot *slot);
void *EnbParticleMgr_Construct(void *particle_mgr);
void EnbParticle_PackGsTexHeader(const EnbParticleTexHeaderArg *tex_arg, EnbDrawViewport *viewport);

#endif /* RENDER_PARTICLE_MGR_H */
