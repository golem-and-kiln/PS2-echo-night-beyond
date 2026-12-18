#ifndef RENDER_PARTICLE_PASS_SPRITE_H
#define RENDER_PARTICLE_PASS_SPRITE_H

#include "common.h"
#include "types/all_types.h"
#include "hw/ee_regs.h"
#include "render/particle_mgr.h"
#include "render/particle_pass_quad.h"

#define ENB_DMA_CHCR_CHAIN_MEM2DEV   0x00000145U
#define ENB_SPRITE_GS_TEXA_VAL       0x0000000000400000ULL
#define ENB_SPRITE_GS_ALPHA_VAL      0x0000000000000048ULL
#define ENB_SPRITE_GS_TEST_ZGE_VAL   0x0000000000070000ULL
#define ENB_GS_REG_TEXA              0x3BULL
#define ENB_GS_REG_PABE              0x49ULL

void EnbParticleSpritePass_InitTweaker(EnbParticleSpritePass *pass, EnbDebugPanelView *parent);
void EnbParticleSpritePass_EnqueueItem(void *pass_raw, EnbParticleEmitter *emitter);
void EnbParticleSpritePass_EmitHeader(EnbParticleSpritePass *pass);
void EnbParticleSpritePass_BuildMatrix(EnbParticleSpritePass *pass, EnbDrawViewport *viewport,
                                       const EnbParticleTexHeaderArg *tex_arg);
void EnbParticleSpritePass_FlushBatch(EnbParticleSpritePass *pass, void *unused_a, void *unused_b,
                                      EnbParticleBatchHeader *batch, EnbParticleEmitter *emitter);
void EnbParticleSpritePass_Destroy(EnbParticleSpritePass *pass);
s32 EnbParticleSpritePass_GetDrawBucket(void *pass_raw);
void *EnbParticleSpritePass_GetState(void *pass_raw);

#endif /* RENDER_PARTICLE_PASS_SPRITE_H */
