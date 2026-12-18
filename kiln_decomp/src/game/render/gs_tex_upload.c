/* GS default texture upload patterns and texture/CLUT byte-size calculations. */

#include "render/gs_tex_upload.h"
#include "hw/ee_regs.h"
#include "game_protos.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define ENB_GS_PATTERN_DIM 128
#define ENB_GS_PATTERN_STRIDE_WORDS 128
#define ENB_GS_PATTERN_WORDS (ENB_GS_PATTERN_DIM * ENB_GS_PATTERN_STRIDE_WORDS)
#define ENB_GS_STRIPE_HEIGHT 32
#define ENB_GS_STRIPE_STEP 0x20
#define ENB_GS_DMA_STR_MASK 0x100U
#define ENB_GS_GIF_PATH_MASK 0xC00U

/* 0x00187970 */
void EnbGs_UploadSolidPatternImage(const u32 *word_a, const u32 *word_b) {
    u32 pattern_buf[ENB_GS_PATTERN_WORDS];
    u64 load_pkt[12];
    s32 row;
    s32 col;
    s32 tbp;

    for (row = 0; row < ENB_GS_PATTERN_DIM; row++) {
        u32 *row_ptr = &pattern_buf[row * ENB_GS_PATTERN_STRIDE_WORDS];
        for (col = 0; col < ENB_GS_PATTERN_DIM; col++) {
            row_ptr[col] = *word_a;
        }
    }

    for (col = 0; col < ENB_GS_PATTERN_DIM; col++) {
        pattern_buf[col] = *word_b;
    }

    for (col = 0; col < ENB_GS_PATTERN_DIM; col += 8) {
        s32 base_word = col * ENB_GS_PATTERN_STRIDE_WORDS;
        s32 k;
        for (k = 0; k < 8; k++) {
            pattern_buf[base_word + (k * ENB_GS_PATTERN_STRIDE_WORDS)] = *word_b;
        }
    }

    for (tbp = 0; tbp < 0x4000; tbp += ENB_GS_STRIPE_STEP) {
        sceGsSetDefLoadImage(load_pkt, tbp, 2, 0, 0, 0, ENB_GS_PATTERN_DIM, ENB_GS_STRIPE_HEIGHT);
        FlushCache(0);
        sceGsExecLoadImage(load_pkt, pattern_buf);
        while ((EE_D2_CHCR & ENB_GS_DMA_STR_MASK) != 0U || (EE_GIF_STAT & ENB_GS_GIF_PATH_MASK) != 0U) {
        }
    }
}

/* 0x00187B40 */
void EnbGs_InitDisplayDefaults(void) {
    u32 word_a = 0U;
    u32 word_b = 0U;
    EnbGs_UploadSolidPatternImage(&word_a, &word_b);
}

/* 0x00187B70 */
s32 EnbGsTex_CalcClutBytes(s32 tex_psm, s32 clut_psm) {
    s32 entry_bytes = 0;

    switch (clut_psm) {
    case 0:
        entry_bytes = 4;
        break;
    case 2:
    case 10:
        entry_bytes = 2;
        break;
    default:
        entry_bytes = 0;
        break;
    }

    switch (tex_psm) {
    case 0x13:
    case 0x1B:
        return entry_bytes << 8;
    case 0x14:
    case 0x24:
    case 0x2C:
        return entry_bytes << 4;
    default:
        return 0;
    }
}

/* 0x00187C60 */
s32 EnbGsTex_CalcImageBytes(s32 width, s32 height, s32 psm) {
    s32 pixels = width * height;

    switch (psm) {
    case 0x00:
    case 0x01:
    case 0x30:
    case 0x31:
        return pixels << 2;
    case 0x02:
    case 0x0A:
    case 0x32:
    case 0x3A:
        return pixels << 1;
    case 0x13:
    case 0x1B:
        return pixels;
    case 0x14:
    case 0x24:
    case 0x2C:
        return pixels / 2;
    default:
        return pixels;
    }
}
