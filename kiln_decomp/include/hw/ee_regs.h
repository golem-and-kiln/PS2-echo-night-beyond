#ifndef HW_EE_REGS_H
#define HW_EE_REGS_H

#include "common.h"

/* PS2 Emotion Engine (EE) Timer Registers */
#define ENB_EE_T0_COUNT_REG  ((volatile const u32 *)(uptr)0x10000000U)
#define EE_T0_COUNT          (*(volatile u32 *)(uptr)0x10000000U)
#define EE_T0_MODE           (*(volatile u32 *)(uptr)0x10000010U)
#define EE_T0_COMP           (*(volatile u32 *)(uptr)0x10000020U)
#define EE_T1_COUNT          (*(volatile u32 *)(uptr)0x10000800U)
#define EE_T1_MODE           (*(volatile u32 *)(uptr)0x10000810U)

/* PS2 Image Processing Unit (IPU) Registers */
#define EE_IPU_CMD           (*(volatile u64 *)(uptr)0x10002000U)
#define EE_IPU_CTRL          (*(volatile u32 *)(uptr)0x10002010U)
#define EE_IPU_BP            (*(volatile u32 *)(uptr)0x10002020U)

/* PS2 GIF & VIF1 Registers */
#define EE_GIF_CTRL          (*(volatile u32 *)(uptr)0x10003000U)
#define EE_GIF_STAT          (*(volatile u32 *)(uptr)0x10003020U)
#define EE_VIF0_STAT         (*(volatile u32 *)(uptr)0x10003800U)
#define EE_VIF1_STAT         (*(volatile u32 *)(uptr)0x10003C00U)

/* PS2 DMAC Channel Registers */
#define EE_D0_CHCR           (*(volatile u32 *)(uptr)0x10008000U)
#define EE_D0_MADR           (*(volatile u32 *)(uptr)0x10008010U)
#define EE_D0_QWC            (*(volatile u32 *)(uptr)0x10008020U)
#define EE_D0_TADR           (*(volatile u32 *)(uptr)0x10008030U)

#define EE_D1_CHCR           (*(volatile u32 *)(uptr)0x10009000U)
#define EE_D1_MADR           (*(volatile u32 *)(uptr)0x10009010U)
#define EE_D1_QWC            (*(volatile u32 *)(uptr)0x10009020U)
#define EE_D1_TADR           (*(volatile u32 *)(uptr)0x10009030U)

#define EE_D2_CHCR           (*(volatile u32 *)(uptr)0x1000A000U)
#define EE_D2_MADR           (*(volatile u32 *)(uptr)0x1000A010U)
#define EE_D2_QWC            (*(volatile u32 *)(uptr)0x1000A020U)
#define EE_D2_TADR           (*(volatile u32 *)(uptr)0x1000A030U)

#define EE_D3_CHCR           (*(volatile u32 *)(uptr)0x1000B000U)
#define EE_D3_MADR           (*(volatile u32 *)(uptr)0x1000B010U)
#define EE_D3_QWC            (*(volatile u32 *)(uptr)0x1000B020U)

#define EE_D4_CHCR           (*(volatile u32 *)(uptr)0x1000B400U)
#define EE_D4_MADR           (*(volatile u32 *)(uptr)0x1000B410U)
#define EE_D4_QWC            (*(volatile u32 *)(uptr)0x1000B420U)
#define EE_D4_TADR           (*(volatile u32 *)(uptr)0x1000B430U)

#define EE_D8_CHCR           (*(volatile u32 *)(uptr)0x1000D000U)
#define EE_D8_MADR           (*(volatile u32 *)(uptr)0x1000D010U)
#define EE_D8_QWC            (*(volatile u32 *)(uptr)0x1000D020U)
#define EE_D8_SADR           (*(volatile u32 *)(uptr)0x1000D080U)

#define EE_D9_CHCR           (*(volatile u32 *)(uptr)0x1000D400U)
#define EE_D9_MADR           (*(volatile u32 *)(uptr)0x1000D410U)
#define EE_D9_QWC            (*(volatile u32 *)(uptr)0x1000D420U)
#define EE_D9_SADR           (*(volatile u32 *)(uptr)0x1000D480U)

#define EE_D_CTRL            (*(volatile u32 *)(uptr)0x1000E000U)
#define EE_D_STAT            (*(volatile u32 *)(uptr)0x1000E010U)
#define EE_D_ENABLER         (*(volatile u32 *)(uptr)0x1000F520U)
#define EE_D_ENABLEW         (*(volatile u32 *)(uptr)0x1000F590U)

/* PS2 VU1 & Scratchpad Base Windows */
#define EE_VU1_MICRO_MEM     ((volatile u8 *)(uptr)0x11004000U)
#define EE_VU1_DATA_MEM      ((volatile u8 *)(uptr)0x11008000U)
#define EE_SPR_BASE          ((volatile u8 *)(uptr)0x70000000U)
#define EE_SPR_BUFFER        ((void *)(uptr)0x70000000U)
#define EE_SPR_SIZE_BYTES    0x4000U
#define ENB_EE_KSEG1_OR_MASK 0x20000000U

static inline void *enb_ee_uncached_ptr(void *ptr) {
#if defined(__SIZEOF_POINTER__) && (__SIZEOF_POINTER__ == 4)
    return (void *)((uptr)ptr | (uptr)ENB_EE_KSEG1_OR_MASK);
#else
    uptr addr = (uptr)ptr;
    if ((addr >> 32) == 0U) {
        return (void *)(addr | (uptr)ENB_EE_KSEG1_OR_MASK);
    }
    return ptr;
#endif
}

/* PS2 GS Privileged Registers */
#define GS_PRIV_PMODE        (*(volatile u64 *)(uptr)0x12000000U)
#define GS_PRIV_BGCOLOR      (*(volatile u64 *)(uptr)0x120000E0U)
#define GS_PRIV_CSR          (*(volatile u64 *)(uptr)0x12001000U)

/* PS2 GS Internal Register Addresses (for GIF A+D Mode) */
#define ENB_GS_REG_RGBAQ     0x01ULL
#define ENB_GS_REG_TEX0_1    0x06ULL
#define ENB_GS_REG_CLAMP_1   0x08ULL
#define ENB_GS_REG_TEX1_1    0x14ULL
#define ENB_GS_REG_TEXFLUSH  0x3FULL
#define ENB_GS_REG_SCISSOR_1 0x40ULL
#define ENB_GS_REG_ALPHA_1   0x42ULL
#define ENB_GS_REG_TEST_1    0x47ULL
#define ENB_GS_REG_FBA_1     0x4AULL
#define ENB_GS_REG_FRAME_1   0x4CULL
#define ENB_GS_REG_ZBUF_1    0x4EULL

/* PS2 GIF / DMA / VIF Packet Constants */
#define ENB_GIF_REG_AD              0x0EULL
#define ENB_GIF_TAG_NREG1_LO        0x1000000000000000ULL
#define ENB_GIF_TAG_AD_SINGLE_EOP   0x1000000000008001ULL
#define ENB_GIF_TAG_NREG3_PRE_LO    0x3000400000000000ULL
#define ENB_DMA_CNT_QWC2            0x10000002ULL
#define ENB_VIF_DIRECT_QWC2         0x50000002U

#endif /* HW_EE_REGS_H */
