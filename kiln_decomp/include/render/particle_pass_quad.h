#ifndef RENDER_PARTICLE_PASS_QUAD_H
#define RENDER_PARTICLE_PASS_QUAD_H

#include "common.h"
#include "types/all_types.h"
#include "hw/ee_regs.h"

#define ENB_DMA_CHAIN_KSEG0_MASK  0x80000000U
#define ENB_DMA_CHCR_STR          0x00000100U
#define ENB_DMA_CHCR_CHAIN_GO     0x00000144U
#define ENB_DMA_CHCR_NORM_GO      0x00000104U
#define ENB_VIF0_STAT_VPS_MASK    0x00000004U
#define ENB_VIF_CMD_DIRECT_MASK   0x50000000U
#define ENB_ALPHA_BLEND_STD       0x00000044ULL

static inline u64 enb_vif_pack_ref_addr(const void *ptr) {
    u32 addr = (u32)(uptr)ptr;
    return ((u64)addr << 32) | (u64)ENB_VIF_CMD_DIRECT_MASK;
}

static inline void enb_d0_kick_chain(const void *madr, u32 chcr_mode) {
    u32 addr = (u32)(uptr)madr;
    while ((EE_D0_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }
    EE_D0_QWC = 0U;
    EE_D0_MADR = addr;
    EE_D0_CHCR = chcr_mode;
}

static inline void enb_d0_kick_tadr_chain(const void *tadr, u32 chcr_mode) {
    u32 addr = (u32)(uptr)tadr | ENB_DMA_CHAIN_KSEG0_MASK;
    while ((EE_D0_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }
    EE_D0_QWC = 0U;
    EE_D0_MADR = 0U;
    EE_D0_TADR = addr;
    EE_D0_CHCR = chcr_mode;
}

static inline void enb_d0_kick_kseg0_chain(const void *madr) {
    u32 addr = (u32)(uptr)madr | ENB_DMA_CHAIN_KSEG0_MASK;
    while ((EE_D0_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }
    EE_D0_QWC = 0U;
    EE_D0_MADR = addr;
    EE_D0_CHCR = ENB_DMA_CHCR_NORM_GO;
}

static inline void enb_spr_vu1_transfer_offsets(void *spr_buf, u32 qwc_d9, const void *src_b, u32 tag_b,
                                                u32 sadr_b_off, const void *src_a, u32 tag_a, u32 sadr_a_off) {
    u32 spr_addr = (u32)(uptr)spr_buf;

    while ((EE_D0_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }
    while ((EE_VIF0_STAT & ENB_VIF0_STAT_VPS_MASK) != 0U) {
    }
    while ((EE_D9_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }

    EE_D9_QWC = qwc_d9;
    EE_D9_MADR = (u32)(uptr)EE_VU1_MICRO_MEM;
    EE_D9_SADR = spr_addr;
    EE_D9_CHCR = ENB_DMA_CHCR_STR;

    while ((EE_D9_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }
    while ((EE_D8_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }

    EE_D8_QWC = tag_b;
    EE_D8_MADR = (u32)(uptr)src_b & 0x0FFFFFFFU;
    EE_D8_SADR = spr_addr + sadr_b_off;
    EE_D8_CHCR = ENB_DMA_CHCR_STR;

    while ((EE_D8_CHCR & ENB_DMA_CHCR_STR) != 0U) {
    }

    EE_D8_QWC = tag_a;
    EE_D8_MADR = (u32)(uptr)src_a & 0x0FFFFFFFU;
    EE_D8_SADR = spr_addr + sadr_a_off;
    EE_D8_CHCR = ENB_DMA_CHCR_STR;
}

static inline void enb_spr_vu1_transfer(void *spr_buf, u32 qwc_d9, const void *src_b, u32 tag_b,
                                        const void *src_a, u32 tag_a) {
    enb_spr_vu1_transfer_offsets(spr_buf, qwc_d9, src_b, tag_b, 0x200U, src_a, tag_a, 0x9E0U);
}

void EnbParticleQuadPass_InitTweaker(EnbParticleQuadPass *pass, EnbDebugPanelView *parent);
void EnbParticleQuadPass_EnqueueItem(void *pass_raw, EnbParticleEmitter *emitter);
void EnbParticleQuadPass_EmitDraw(EnbParticleQuadPass *pass);
void EnbParticleQuadPass_BuildMatrix(EnbParticleQuadPass *pass, EnbDrawViewport *viewport,
                                     const EnbParticleTexHeaderArg *tex_arg);
void EnbParticleGif_PushTest1(EnbGifStreamCursor *cursor, const u64 *test_reg);
void EnbParticleGif_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *zbuf_reg);
void EnbParticleQuadPass_FlushBatch(EnbParticleQuadPass *pass, void *unused_a, void *unused_b,
                                    EnbParticleBatchHeader *batch, EnbParticleEmitter *emitter);
void EnbParticleQuadPass_Destroy(EnbParticleQuadPass *pass);

#endif /* RENDER_PARTICLE_PASS_QUAD_H */
