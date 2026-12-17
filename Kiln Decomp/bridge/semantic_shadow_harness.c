/* Auto-generated Stage 4 differential shadow verification runner (`semantic_bridge_gen.py --emit-harness`). */
#include "semantic_bridge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HARNESS_RDRAM_BYTES (32u * 1024u * 1024u)
#define HARNESS_SCRATCH_BASE 0x00200000u
#define HARNESS_SCRATCH_STRIDE 0x1000u
#define HARNESS_SP_DEFAULT 0x01FFF000u

static uint32_t harness_prng(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static void harness_seed_buffer(uint8_t *rdram, uint32_t guest_addr, uint32_t size, uint32_t *rng) {
    uint32_t off;
    for (off = 0u; off + 4u <= size; off += 4u) {
        uint32_t v = harness_prng(rng);
        memcpy(rdram + ((guest_addr + off) & SEMANTIC_RDRAM_MASK), &v, sizeof(v));
    }
}

int main(int argc, char **argv) {
    const char *report_path = (argc > 1 && argv[1] && argv[1][0]) ? argv[1] : "build/semantic_verify_report.json";
    static const int32_t kIntVectors[8] = {0, 1, -1, 2, -5, 16, 255, 0x00010000};
    static const float kFloatVectors[8] = {0.0f, -0.0f, 1.0f, -1.0f, 0.5f, -0.25f, 3.1415927f, 100.0f};
    uint32_t rng = 0x2468ACE1u;
    uint8_t *rdram = (uint8_t *)calloc(1u, HARNESS_RDRAM_BYTES);
    if (rdram == NULL) {
        fprintf(stderr, "[stage4_shadow] failed to allocate guest RDRAM\n");
        return 2;
    }

    g_semantic_verify_enabled = 1;
    g_semantic_verify_calls = 0u;
    g_semantic_verify_mismatches = 0u;
    (void)kIntVectors;
    (void)kFloatVectors;

    /* Test 8 vectors for DmaPacket_WriteRetTag (0x0013F870) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_DmaPacket_WriteRetTag(rdram, &ctx);
        }
    }

    /* Test 8 vectors for DmaPacket_WriteCntTag (0x0013F850) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_DmaPacket_WriteCntTag(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbChannelDescriptor_Init (0x00156A30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbChannelDescriptor_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_MinS32Ptr (0x00130360) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMath_MinS32Ptr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_PackU16Pair (0x0017AA50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbMath_PackU16Pair(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbByteQueueStorage_Reset (0x001872B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 272u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbByteQueueStorage_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_ClampS32Ptr (0x00130D90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMath_ClampS32Ptr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_MaxS32Ptr (0x0013AF20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMath_MaxS32Ptr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbWordValue_Assign (0x00139BF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbWordValue_Assign(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTextStreamStorage_Reset (0x001869C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 272u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTextStreamStorage_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGs_CalcColorBufferSize (0x00187E10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            (void)rng;
            bridge_EnbGs_CalcColorBufferSize(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGs_CalcDepthBufferSize (0x00187D60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            (void)rng;
            bridge_EnbGs_CalcDepthBufferSize(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbQuadWordBlock_Copy (0x00141C50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbQuadWordBlock_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec3_SetFromPtrs (0x0012F460) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (3u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[7].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (3u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec3_SetFromPtrs(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFloat_AssignPtr (0x0012F480) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbFloat_AssignPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFloat_ScalePtrVal (0x0012F490) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbFloat_ScalePtrVal(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFloat_ReadPtr (0x0012F4B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbFloat_ReadPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4_Set (0x0013D330) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            ctx.f[14] = kFloatVectors[(vec + 14u) & 7u];
            ctx.f[15] = kFloatVectors[(vec + 15u) & 7u];
            bridge_EnbVec4_Set(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4_CopyFromVec3 (0x0013E5F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec4_CopyFromVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScalarPair_IsFirstAtOrAboveSecond (0x001414D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScalarPair_IsFirstAtOrAboveSecond(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMat44_SetTranslation (0x00149A60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMat44_SetTranslation(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMat44_CopyLowerRows (0x0014FC20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMat44_CopyLowerRows(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSpanCtrl_IsClassTagMatch (0x001516E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 448u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSpanCtrl_IsClassTagMatch(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSpanCtrl_GetSecondRatioStartToRange (0x00151720) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 448u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSpanCtrl_GetSecondRatioStartToRange(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSpanCtrl_ClampedAxisDot (0x00151780) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 448u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSpanCtrl_ClampedAxisDot(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSpanCtrl_GetActiveScalar (0x00151850) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 448u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSpanCtrl_GetActiveScalar(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneRenderTint_InitDefaults (0x001368E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneRenderTint_InitDefaults(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneLinkSlot_Reset0 (0x00136D50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneLinkSlot_Reset0(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsAlphaReg_Copy (0x0013F680) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsAlphaReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsClampReg_Copy (0x0013F6C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsClampReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTestReg_Copy (0x0013F700) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsTestReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTex0Reg_Copy (0x0013F740) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsTex0Reg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTex1Reg_Copy (0x0013F780) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsTex1Reg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTexFlushReg_Copy (0x0013F7C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsTexFlushReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsZbufReg_Copy (0x00141B60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsZbufReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4_InitWOne (0x0013F890) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec4_InitWOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsScissorReg_Pack (0x00141C00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            bridge_EnbGsScissorReg_Pack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGifTag_Pack3RegPrim (0x00141D20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            ctx.r[9].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 9u) & 7u];
            ctx.r[10].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 10u) & 7u];
            bridge_EnbGifTag_Pack3RegPrim(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsRgbaqReg_Pack (0x00141E10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            ctx.r[9].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 9u) & 7u];
            bridge_EnbGsRgbaqReg_Pack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGs_PixelToSubpixel (0x00141E70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbGs_PixelToSubpixel(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsFrameReg_Copy (0x001EF600) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsFrameReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRect2i_CombinePairs (0x001EF640) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbRect2i_CombinePairs(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRgba32_PackReturn (0x001EF680) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            bridge_EnbRgba32_PackReturn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRgba32_Pack (0x001EF6C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            bridge_EnbRgba32_Pack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsIdentityPtr_PassThrough (0x001EF670) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsIdentityPtr_PassThrough(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsFrameReg_Pack (0x001EF840) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            bridge_EnbGsFrameReg_Pack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTex1Reg_Pack (0x001EF890) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            ctx.r[9].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 9u) & 7u];
            ctx.r[10].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 10u) & 7u];
            ctx.r[11].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 11u) & 7u];
            bridge_EnbGsTex1Reg_Pack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTex0Reg_Pack (0x001EF910) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            ctx.r[9].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 9u) & 7u];
            ctx.r[10].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 10u) & 7u];
            ctx.r[11].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 11u) & 7u];
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 0u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 0u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 8u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 8u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 16u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 16u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 24u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 24u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 32u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 32u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            bridge_EnbGsTex0Reg_Pack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMemCard_Update (0x0018C3E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbMemCard_Update(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPad_UpdateRepeatState (0x00191AA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 448u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPad_UpdateRepeatState(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbName32_Self (0x001021C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbName32_Self(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbName32_InitEmpty (0x00102230) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbName32_InitEmpty(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMemoryHeap_AlignSize (0x001886E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            bridge_EnbMemoryHeap_AlignSize(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudio_FixedCos (0x00194760) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbAudio_FixedCos(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudio_FixedSin (0x001949B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbAudio_FixedSin(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudio_CalcSignedStereoPan (0x00192B70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            bridge_EnbAudio_CalcSignedStereoPan(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudio_CalcStereoPanVolumes (0x00193040) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            bridge_EnbAudio_CalcStereoPanVolumes(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudio_WriteMidiEventPacket (0x001934A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            ctx.r[9].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 9u) & 7u];
            ctx.r[10].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 10u) & 7u];
            bridge_EnbAudio_WriteMidiEventPacket(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudio_CalcStereoPanDefault (0x00192B30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            bridge_EnbAudio_CalcStereoPanDefault(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec3_NormalizeXZ (0x00195580) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec3_NormalizeXZ(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec3_Normalize (0x001955F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec3_Normalize(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec3_Scale (0x00195680) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbVec3_Scale(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec3_Sub (0x001956B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec3_Sub(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec3_Add (0x001956F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec3_Add(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec3_LengthSqXZ (0x00195730) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec3_LengthSqXZ(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4_InitXYZW (0x00195750) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            ctx.f[14] = kFloatVectors[(vec + 14u) & 7u];
            ctx.f[15] = kFloatVectors[(vec + 15u) & 7u];
            bridge_EnbVec4_InitXYZW(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_CylinderPushCylinder (0x00194C10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            ctx.f[14] = kFloatVectors[(vec + 14u) & 7u];
            ctx.f[15] = kFloatVectors[(vec + 15u) & 7u];
            bridge_EnbGeom_CylinderPushCylinder(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_IntersectSegmentCylinder (0x00194DC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (3u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[7].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (3u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (4u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[8].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (4u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            bridge_EnbGeom_IntersectSegmentCylinder(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_CylinderOverlapsCylinder (0x001951E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            ctx.f[14] = kFloatVectors[(vec + 14u) & 7u];
            ctx.f[15] = kFloatVectors[(vec + 15u) & 7u];
            bridge_EnbGeom_CylinderOverlapsCylinder(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_SegmentOverlapsCylinder (0x001952B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            bridge_EnbGeom_SegmentOverlapsCylinder(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_IntersectRayPlaneY (0x00195770) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGeom_IntersectRayPlaneY(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_SegmentOverlapsCylinderBounds (0x00195800) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            bridge_EnbGeom_SegmentOverlapsCylinderBounds(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_ResolveCylinderPair (0x001959A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGeom_ResolveCylinderPair(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGeom_IntersectSegmentCollider (0x00195A40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGeom_IntersectSegmentCollider(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDocPoseSample_Copy (0x00197480) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDocPoseSample_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDocPoseSample_Reset (0x00197690) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDocPoseSample_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDoc_PackMemoKey (0x001979F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbDoc_PackMemoKey(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPad_NormalizeAxis (0x00189560) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbPad_NormalizeAxis(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudioListener_Update (0x001897F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbAudioListener_Update(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudioListener_CopyConfig (0x00189800) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 320u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbAudioListener_CopyConfig(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudioListener_Shutdown (0x00189810) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbAudioListener_Shutdown(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAudioListener_Init (0x00189820) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 320u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbAudioListener_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMi3_CalcLinearBlendAlpha (0x0012EEC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            (void)rng;
            bridge_EnbMi3_CalcLinearBlendAlpha(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMi3_SubVec3 (0x0012F4C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMi3_SubVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTextureVramAlloc_FillTbpWords (0x00161D50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbTextureVramAlloc_FillTbpWords(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVmdObject_NoOpSlot (0x001628F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbVmdObject_NoOpSlot(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVmd_HudSlotNoop (0x001689F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbVmd_HudSlotNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVmd_EndDrawNoop (0x0016B6C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbVmd_EndDrawNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVmd_InitDefaultRenderOpts (0x0016F560) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 172u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVmd_InitDefaultRenderOpts(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGifTag_Pack6RegPrim (0x00171630) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            ctx.r[9].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 9u) & 7u];
            ctx.r[10].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 10u) & 7u];
            ctx.r[11].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 11u) & 7u];
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 0u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 0u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 8u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 8u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            bridge_EnbGifTag_Pack6RegPrim(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGifTag_Pack5RegPrim (0x00171720) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            ctx.r[9].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 9u) & 7u];
            ctx.r[10].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 10u) & 7u];
            ctx.r[11].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 11u) & 7u];
            {
                uint32_t iv = (uint32_t)kIntVectors[(vec + 0u) & 7u];
                memcpy(rdram + ((HARNESS_SP_DEFAULT + 0u) & SEMANTIC_RDRAM_MASK), &iv, sizeof(iv));
            }
            bridge_EnbGifTag_Pack5RegPrim(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMi2Chunk_NoopRelocate (0x00130230) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMi2Chunk_NoopRelocate(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMat44_ConstructSelf (0x00130D80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMat44_ConstructSelf(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbEcho3App_NoopStep (0x00130DE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 6716u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbEcho3App_NoopStep(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfSpan_Init (0x00132D10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfSpan_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfCounter_Init (0x00132D30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfCounter_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScreenFadeParams_Reset (0x00140F10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScreenFadeParams_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScreenFadeParams_SetImmediate (0x00141590) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScreenFadeParams_SetImmediate(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScreenTexDesc_GetViewportRect (0x00141C80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScreenTexDesc_GetViewportRect(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRect4i_GetY1 (0x00141E80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbRect4i_GetY1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRect4i_GetY0 (0x00141E90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbRect4i_GetY0(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRect4i_GetX1 (0x00141EA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbRect4i_GetX1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRect4i_GetX0 (0x00141EB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbRect4i_GetX0(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsScissorReg_Copy (0x001423E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsScissorReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsRgbaqReg_Copy (0x00142420) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsRgbaqReg_Copy(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDrawMat_Copy3x3ZeroRow3 (0x00143C40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDrawMat_Copy3x3ZeroRow3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneHandleSlot_Clear (0x00136940) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneHandleSlot_Clear(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneLinkSlot_Reset1 (0x00136D70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneLinkSlot_Reset1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneLinkSlot_Reset2 (0x00136D90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneLinkSlot_Reset2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneLinkSlot_Reset3 (0x00136E10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneLinkSlot_Reset3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneLinkSlot_Reset4 (0x00136E30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneLinkSlot_Reset4(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneLinkSlot_Reset5 (0x00136E50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneLinkSlot_Reset5(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneLinkSlot_Reset6 (0x00136E70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneLinkSlot_Reset6(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTaskHook_NoopUpdate0 (0x001373B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTaskHook_NoopUpdate0(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTaskHook_NoopUpdate1 (0x001373C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTaskHook_NoopUpdate1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTaskHook_NoopUpdate2 (0x001373D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTaskHook_NoopUpdate2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfTaskNode_Noop0 (0x001373E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfTaskNode_Noop0(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfTaskNode_Noop1 (0x001373F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfTaskNode_Noop1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfTaskNode_Noop2 (0x00137400) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfTaskNode_Noop2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTweakerItem_NoopActivate (0x00137410) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTweakerItem_NoopActivate(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTweakerItem_ReturnZero (0x00137460) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTweakerItem_ReturnZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfCounter_Noop1 (0x00137520) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfCounter_Noop1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfCounter_Noop2 (0x00137530) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfCounter_Noop2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfCounter_Noop3 (0x00137540) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfCounter_Noop3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDrawSlot_ReturnOne (0x00137940) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDrawSlot_ReturnOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDrawSlot_Noop (0x00137950) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDrawSlot_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDebugCommandLabel_ReturnZero (0x00137B10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDebugCommandLabel_ReturnZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTweakerToggle_Noop (0x00137B20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTweakerToggle_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbStr_AdvanceBytes (0x00137E70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbStr_AdvanceBytes(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbStr_Advance8 (0x00137E80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbStr_Advance8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbStr_Advance128 (0x00137E90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbStr_Advance128(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbStr_OffsetPtr (0x00137EA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbStr_OffsetPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbStr_AdvancePtr (0x00137EB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbStr_AdvancePtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDebugNode_Identity (0x00139BC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDebugNode_Identity(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDebugNode_IdentityAlt (0x00139BD0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDebugNode_IdentityAlt(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbStr_OffsetPtr256 (0x0013BA20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbStr_OffsetPtr256(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPtr_AdvanceBytes (0x00139280) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbPtr_AdvanceBytes(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPtr_AdvanceBytesAlt (0x00139290) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbPtr_AdvanceBytesAlt(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbBootConfig_GetDataPath (0x00139270) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbBootConfig_GetDataPath(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_ClampF32Ptr (0x00145FF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMath_ClampF32Ptr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostSub_IdentityPtr (0x001477D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostSub_IdentityPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbString_CStr (0x00147E10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbString_CStr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhost_Noop (0x001484E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhost_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostHandle4D6C_Construct (0x001772E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostHandle4D6C_Construct(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostExtra4CE0_Construct (0x00177310) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 116u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostExtra4CE0_Construct(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbWorldAudioBankGroup_InitSlot (0x00179A40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbWorldAudioBankGroup_InitSlot(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVu0_NormalizeVec3 (0x0013D350) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVu0_NormalizeVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVu0_GetMatRow (0x0013D390) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbVu0_GetMatRow(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVu0_IdentityMatPtr (0x0013D3F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVu0_IdentityMatPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScreenTexDesc_GetOriginPtr (0x0013E620) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScreenTexDesc_GetOriginPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScreenColor_Construct (0x0013F8A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScreenColor_Construct(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbRect4i_Construct (0x0013F8B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbRect4i_Construct(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_ReturnZeroSlot09 (0x001498B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_ReturnZeroSlot09(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostManip_ReadFloatPtr (0x00149B20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostManip_ReadFloatPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_HookSlot02Zero (0x00149E20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_HookSlot02Zero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_HookSlot05Zero (0x00149E30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_HookSlot05Zero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_Slot07Zero (0x0014A890) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_Slot07Zero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_Slot12One (0x0014A8C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_Slot12One(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_Slot04Zero (0x0014A8D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_Slot04Zero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_Slot10Zero (0x0014A8E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_Slot10Zero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbChar_IsShiftJisLead (0x0014C280) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbChar_IsShiftJisLead(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFile_AdvanceStr128 (0x0014C990) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbFile_AdvanceStr128(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFile_AdvanceStr (0x0014C9A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbFile_AdvanceStr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_ClampU32Ptr (0x0014C9B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMath_ClampU32Ptr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4i_Set (0x00150CE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            ctx.r[8].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 8u) & 7u];
            bridge_EnbVec4i_Set(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4f_IndexF32Mut (0x00150D00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbVec4f_IndexF32Mut(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4f_IndexF32 (0x00150D10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbVec4f_IndexF32(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDrawViewport_GetLightColorBase (0x00150D20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDrawViewport_GetLightColorBase(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4f_IdentityPtr (0x00150DF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec4f_IdentityPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4f_IdentityMutPtr (0x00150E00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVec4f_IdentityMutPtr(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSpanCtrl_GetUnitScale (0x00151770) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSpanCtrl_GetUnitScale(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_ReturnZeroA (0x00153EA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_ReturnZeroA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_ReturnZeroB (0x00153EB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_ReturnZeroB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_ReturnZeroC (0x00153EC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_ReturnZeroC(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_ReturnNull (0x00153EF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_ReturnNull(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_ReturnNegOne (0x00153F00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_ReturnNegOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_ReturnZeroD (0x00153F10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_ReturnZeroD(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_ReturnZeroE (0x00153F20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_ReturnZeroE(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_TestBit1Flag08 (0x00153F30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbModelVtableStub_TestBit1Flag08(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_NoopA (0x00153F50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_NoopB (0x00153F60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbModelVtableStub_NoopC (0x00153F70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbModelVtableStub_NoopC(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostCamCtrl_Noop (0x00155390) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostCamCtrl_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsZbufReg_CopyWord (0x0017DB20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsZbufReg_CopyWord(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScreenTexDesc_CopyZbufWord (0x0017DB50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScreenTexDesc_CopyZbufWord(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsFrameReg_CopyWord (0x0017E020) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsFrameReg_CopyWord(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsFogColReg_CopyWord (0x0017E1F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsFogColReg_CopyWord(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFogWrap_Construct (0x0017F9A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostFogWrap_Construct(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMonitorTexSlot_GetUvMax (0x00158CB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMonitorTexSlot_GetUvMax(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMonitorTexSlot_GetUvMin (0x00158CC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMonitorTexSlot_GetUvMin(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMonitorRect_GetMaxCorner (0x00159340) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMonitorRect_GetMaxCorner(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMonitorRect_GetMinCorner (0x00159350) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMonitorRect_GetMinCorner(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostVisionBase_ReturnZero03 (0x001594D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostVisionBase_ReturnZero03(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostVisionBase_ReturnOne01 (0x001594E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostVisionBase_ReturnOne01(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostVisionBase_ReturnZero04 (0x001594F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostVisionBase_ReturnZero04(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostVisionSub_ReturnOne04 (0x00159510) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostVisionSub_ReturnOne04(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostCamCtrl_CanActivate (0x001597D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostCamCtrl_CanActivate(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbByteOffset_Add (0x00159A30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbByteOffset_Add(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_ClampF32PtrAlt (0x00159A40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMath_ClampF32PtrAlt(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDebugTextWriter_NoOpSlot2 (0x0015B380) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDebugTextWriter_NoOpSlot2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDebugTextWriter_NoOpSlot1 (0x0015B390) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDebugTextWriter_NoOpSlot1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMapProbe_IsEnabled (0x00182950) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbMapProbe_IsEnabled(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostEffectSlot_UpdateNoop (0x00182C10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostEffectSlot_UpdateNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostEffectSlot_ResetNoop (0x00182C20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostEffectSlot_ResetNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostEffectSlot_DrawNoop (0x00182C30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostEffectSlot_DrawNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostRayQuery_BaseCleanupNoop (0x00182ED0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostRayQuery_BaseCleanupNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostRayQuery_PrepareNoop (0x00182EE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostRayQuery_PrepareNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostRayQuery_ExecuteNoop (0x00182EF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostRayQuery_ExecuteNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAlgo_LowerBoundS32 (0x00183330) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbAlgo_LowerBoundS32(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTextStreamStorage_Clear (0x001872C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTextStreamStorage_Clear(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTex_CalcClutBytes (0x00187B70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbGsTex_CalcClutBytes(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTex_CalcImageBytes (0x00187C60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            (void)rng;
            bridge_EnbGsTex_CalcImageBytes(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDoc_PackProgressKey (0x00198620) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbDoc_PackProgressKey(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDocSaveWork60_At (0x0019BF30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbDocSaveWork60_At(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAlgo_ClampF32PtrConst (0x0019BF50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbAlgo_ClampF32PtrConst(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbAlgo_LowerBoundU32 (0x0019BFA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbAlgo_LowerBoundU32(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDocFlags_FillTail256Words (0x0019C1A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDocFlags_FillTail256Words(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDocFlags_FillTail256Bytes (0x0019C1E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDocFlags_FillTail256Bytes(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFilterRectF32_GetY1 (0x0019CE80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbFilterRectF32_GetY1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFilterRectF32_GetX1 (0x0019CE90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbFilterRectF32_GetX1(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFilterRectF32_GetY0 (0x0019CED0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbFilterRectF32_GetY0(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFilterRectF32_GetX0 (0x0019CEE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbFilterRectF32_GetX0(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostCamObj_Stub02 (0x001A22E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostCamObj_Stub02(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFilter_StubNoOpA (0x001AA800) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostFilter_StubNoOpA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFilter_StubNoOpB (0x001AA810) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostFilter_StubNoOpB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMemTracker_FlushPending (0x001AC260) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMemTracker_FlushPending(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMemTracker_OnStepNoop (0x001ACE20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMemTracker_OnStepNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMemTrackerEntry_OnDrawNoop (0x001ACEB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMemTrackerEntry_OnDrawNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMemTrackerEntry_OnSelectNoop (0x001ACEC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMemTrackerEntry_OnSelectNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjCmd_Slot16Noop (0x001AD980) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjCmd_Slot16Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjCmd_Slot12Noop (0x001ADD90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjCmd_Slot12Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjCmd_Slot11Noop (0x001ADE20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjCmd_Slot11Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjState_Slot11Noop (0x001AEA50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjState_Slot11Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjState_Slot10Noop (0x001AF030) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjState_Slot10Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjState_Slot09Noop (0x001AF080) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjState_Slot09Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjState_Slot13Noop (0x001AF150) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjState_Slot13Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjNode_Slot15Noop (0x001AF360) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjNode_Slot15Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjNode_Slot13Noop (0x001AF630) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjNode_Slot13Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjNode_Slot10Noop (0x001AF8F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjNode_Slot10Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjNode_GetSubSlot22 (0x001AFED0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjNode_GetSubSlot22(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObjCtrl_RegisterNoop (0x001B02C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObjCtrl_RegisterNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObj_JudgeSlot0Noop (0x001B1A50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObj_JudgeSlot0Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObj_JudgeSlot2Noop (0x001B1B00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObj_JudgeSlot2Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneObj_Slot08Noop (0x001B1F00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneObj_Slot08Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_NoOpSlot (0x001B2600) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_NoOpSlot(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_NoOpA (0x001B3170) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_NoOpA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_ReturnZero (0x001B3180) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_ReturnZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_NoOpB (0x001B3190) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_NoOpB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActor_NoOpC (0x001B31A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostActor_NoOpC(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFileMgrSub_Init (0x001B3240) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbFileMgrSub_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbShadow_EvalDualBandAttenuation (0x001B39F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            ctx.f[14] = kFloatVectors[(vec + 14u) & 7u];
            ctx.f[15] = kFloatVectors[(vec + 15u) & 7u];
            ctx.f[16] = kFloatVectors[(vec + 16u) & 7u];
            (void)rng;
            bridge_EnbShadow_EvalDualBandAttenuation(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVmdHitRender_Noop (0x001C0A30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVmdHitRender_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScriptVm_IsNotHalted (0x001C27A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScriptVm_IsNotHalted(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbScriptVm_InitContext (0x001C27B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbScriptVm_InitContext(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbParticlePass_GetDrawBucket (0x001C2A50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbParticlePass_GetDrawBucket(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbParticleSpritePass_GetDrawBucket (0x001C79D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbParticleSpritePass_GetDrawBucket(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbParticleBeamPass_Noop (0x001C79F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbParticleBeamPass_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbParticleBeamPass_GetDrawBucket (0x001C7A00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbParticleBeamPass_GetDrawBucket(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostRenderGroup_CalcVramBaseBlock (0x001BE6C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostRenderGroup_CalcVramBaseBlock(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostVmdCtrlAlt_NoopSlot03 (0x001CAF00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostVmdCtrlAlt_NoopSlot03(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostVmdCtrlAlt_NoopSlot01 (0x001CAF10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostVmdCtrlAlt_NoopSlot01(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVmd_IsValidModelMagic (0x001CBEF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVmd_IsValidModelMagic(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfFrameStats_ClearFlags (0x001CBF40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfFrameStats_ClearFlags(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfFrameStats_Reset (0x001CBF50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPerfFrameStats_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbProfileStats_Reset (0x001CBF60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 92u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbProfileStats_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPerfCounterTask_SetupHooks (0x001CC4D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbPerfCounterTask_SetupHooks(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneMgrExt_NoOpSlot05 (0x001CCD00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSceneMgrExt_NoOpSlot05(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneMgrSub_NoOpSlot02 (0x001CCEA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSceneMgrSub_NoOpSlot02(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneMgrExt_NoOpSlot08 (0x001CD2C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSceneMgrExt_NoOpSlot08(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneMgrSub_NoOpSlot03 (0x001CD4A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSceneMgrSub_NoOpSlot03(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneMgrA_ExtNoOp02 (0x001CDED0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSceneMgrA_ExtNoOp02(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneMgrA_ExtNoOp03 (0x001CDEE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSceneMgrA_ExtNoOp03(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSceneMgrA_ExtNoOp04 (0x001CDEF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSceneMgrA_ExtNoOp04(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxManager_InitHook (0x001CE020) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxManager_InitHook(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxManager_StepHook (0x001CE0E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            bridge_EnbSfxManager_StepHook(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxActiveSlot_InitHook (0x001CE4B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxActiveSlot_InitHook(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxNoMoveBehavior_NoOp (0x001CFE70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSfxNoMoveBehavior_NoOp(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_ConstZeroFloat (0x001D0470) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_ConstZeroFloat(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_LinearFloat (0x001D0480) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_LinearFloat(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutQuadFloat (0x001D0490) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutQuadFloat(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInQuadFloat (0x001D04B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInQuadFloat(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutCubicFloat (0x001D04C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutCubicFloat(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInCubicFloat (0x001D04E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInCubicFloat(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxFloatPair_Init (0x001D29A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxFloatPair_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxVec2f_Init (0x001D29B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxVec2f_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxRotVec3_Init (0x001D2B10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxRotVec3_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxVec3f_Init (0x001D2B20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxVec3f_Init(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxTrackEval_AlwaysActive (0x001D2C60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxTrackEval_AlwaysActive(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxTrackEval_NoopA (0x001D2C70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSfxTrackEval_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxTrackEval_NoopB (0x001D2C80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbSfxTrackEval_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxTrackEval_InitTargetsNoop (0x001D2C90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[7].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxTrackEval_InitTargetsNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_ConstZeroU8 (0x001D2EA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_ConstZeroU8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_LinearU8 (0x001D2EB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_LinearU8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutQuadU8 (0x001D2EC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutQuadU8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInQuadU8 (0x001D2EE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInQuadU8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutCubicU8 (0x001D2EF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutCubicU8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInCubicU8 (0x001D2F10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInCubicU8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_ConstZeroRgb8 (0x001D2F20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_ConstZeroRgb8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_LinearRgb8 (0x001D2F30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_LinearRgb8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutQuadRgb8 (0x001D2F40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutQuadRgb8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInQuadRgb8 (0x001D2F60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInQuadRgb8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutCubicRgb8 (0x001D2F70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutCubicRgb8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInCubicRgb8 (0x001D2F90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInCubicRgb8(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_ConstZeroVec2 (0x001D2FA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_ConstZeroVec2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_LinearVec2 (0x001D2FB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_LinearVec2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutQuadVec2 (0x001D2FC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutQuadVec2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInQuadVec2 (0x001D2FE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInQuadVec2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutCubicVec2 (0x001D2FF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutCubicVec2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInCubicVec2 (0x001D3010) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInCubicVec2(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_ConstZeroVec3 (0x001D3020) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_ConstZeroVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_LinearVec3 (0x001D3030) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_LinearVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutQuadVec3 (0x001D3040) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutQuadVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInQuadVec3 (0x001D3060) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInQuadVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseOutCubicVec3 (0x001D3070) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseOutCubicVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxCurve_EaseInCubicVec3 (0x001D3090) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbSfxCurve_EaseInCubicVec3(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxTrackEval_InitTargetsThunk (0x001D3800) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[7].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxTrackEval_InitTargetsThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxBind_NoopRot (0x001D5670) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxBind_NoopRot(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbSfxBind_NoopPos (0x001D59E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbSfxBind_NoopPos(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbObjVisionScene_NoOp (0x001E27C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbObjVisionScene_NoOp(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMainGameTimer_ClearBounds (0x001E3E20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMainGameTimer_ClearBounds(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMainGameState_IsBusyOrClosing (0x001E3E50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 192u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMainGameState_IsBusyOrClosing(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMainGameState_GetInvalidSlot (0x001E3E80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMainGameState_GetInvalidSlot(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_NoopA (0x001E4040) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnOneA (0x001E4050) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnOneA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnOneB (0x001E4060) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnOneB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnZeroA (0x001E4070) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnZeroA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnZeroB (0x001E4080) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnZeroB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_NoopB (0x001E4090) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_NoopA (0x001E40A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_ReturnZeroA (0x001E40B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_ReturnZeroA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_ReturnZeroB (0x001E40C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_ReturnZeroB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_ReturnOne (0x001E40D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_ReturnOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_NoopB (0x001E40E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_NoopAThunk (0x001E4110) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_NoopAThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_ReturnZeroAThunk (0x001E4120) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_ReturnZeroAThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_ReturnZeroBThunk (0x001E4130) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_ReturnZeroBThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_ReturnOneThunk (0x001E4140) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_ReturnOneThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleMenuSlot_NoopBThunk (0x001E4150) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleMenuSlot_NoopBThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_NoopAThunk (0x001E4180) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_NoopAThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnOneAThunk (0x001E4190) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnOneAThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnOneBThunk (0x001E41A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnOneBThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnZeroAThunk (0x001E41B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnZeroAThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_ReturnZeroBThunk (0x001E41C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_ReturnZeroBThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSubSlot_NoopBThunk (0x001E41D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbTitleSubSlot_NoopBThunk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMath_ClampS32Range (0x001E4CE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            (void)rng;
            bridge_EnbMath_ClampS32Range(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSceneSlot_IsReady (0x001E69B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbTitleSceneSlot_IsReady(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbTitleSceneSlot_IsActive (0x001E69C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbTitleSceneSlot_IsActive(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbFloorHitCb_Reset (0x001E6BE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbFloorHitCb_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbWallHitCb_Reset (0x001E6D40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbWallHitCb_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostSubNodeC_NoOp (0x001E9720) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostSubNodeC_NoOp(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemViewBase_NoOpSlot00 (0x001F09E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemViewBase_NoOpSlot00(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemViewBase_NoOpSlot01 (0x001F09F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemViewBase_NoOpSlot01(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemViewBase_NoOpSlot02 (0x001F0A00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemViewBase_NoOpSlot02(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemViewBase_ReturnZeroSlot03 (0x001F0A10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemViewBase_ReturnZeroSlot03(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemViewBase_NoOpSlot05 (0x001F0A20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemViewBase_NoOpSlot05(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemViewBase_NoOpSlot06 (0x001F0A30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemViewBase_NoOpSlot06(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemViewBase_NoOpSlot07 (0x001F0A40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemViewBase_NoOpSlot07(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemModel_GetFlagByte (0x001F3040) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemModel_GetFlagByte(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemGrid_CalcCellBounds (0x001F46B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 304u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemGrid_CalcCellBounds(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenuBox_NoOp (0x001F4DF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMenuBox_NoOp(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemMsgView_ReturnOneSlot04 (0x001F4FE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemMsgView_ReturnOneSlot04(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemModelScene_NoOpSlot01 (0x001F5010) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemModelScene_NoOpSlot01(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenu_WrapFloatRange (0x001F5340) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMenu_WrapFloatRange(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbItemMenuGrid_NoOpSlot00 (0x001F5400) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbItemMenuGrid_NoOpSlot00(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbCursorGrid_Reset (0x001FE850) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbCursorGrid_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbCursorGrid_WrapIndex (0x001FE8A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbCursorGrid_WrapIndex(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbCursorGrid_ClampIndex (0x001FE8F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbCursorGrid_ClampIndex(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbCursorGrid_GetWrappedSlot (0x001FE950) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbCursorGrid_GetWrappedSlot(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbCursorGrid_StepOffset (0x001FE980) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            bridge_EnbCursorGrid_StepOffset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostWorldNodeBase_Clear (0x00200AC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostWorldNodeBase_Clear(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDrawViewport_Noop (0x00200CF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbDrawViewport_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenu_EaseOutQuad (0x00202430) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbMenu_EaseOutQuad(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenu_EaseInvLinear (0x00202450) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbMenu_EaseInvLinear(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenu_EaseQuadIn (0x00202460) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbMenu_EaseQuadIn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenu_EaseLinear (0x00202470) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbMenu_EaseLinear(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenu_EaseOne (0x00202480) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbMenu_EaseOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenu_EaseZero (0x00202490) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            (void)rng;
            bridge_EnbMenu_EaseZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenuPage_GetSlot5Active (0x00203360) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMenuPage_GetSlot5Active(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenuPage_GetSlot6Active (0x00203370) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMenuPage_GetSlot6Active(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenuWidget_NoopDrawA (0x002051C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMenuWidget_NoopDrawA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMenuWidget_NoopDrawB (0x002051D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMenuWidget_NoopDrawB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVec4f_SetXYZW (0x0020A0C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            ctx.f[13] = kFloatVectors[(vec + 13u) & 7u];
            ctx.f[14] = kFloatVectors[(vec + 14u) & 7u];
            ctx.f[15] = kFloatVectors[(vec + 15u) & 7u];
            bridge_EnbVec4f_SetXYZW(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbWorldVoiceTrack_GetZero (0x0020CAF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbWorldVoiceTrack_GetZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbHelmetModelSub_GetPriority (0x0020F1D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbHelmetModelSub_GetPriority(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterA_GetMaskBits (0x0020F390) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterA_GetMaskBits(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterA_GetActionButtonMask (0x0020F3A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterA_GetActionButtonMask(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterA_HasCancelOrLook (0x0020F400) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterA_HasCancelOrLook(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterA_HasZoomOrBack (0x0020F420) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterA_HasZoomOrBack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterA_HasPrevStep (0x0020F440) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterA_HasPrevStep(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterA_HasSprintOrRun (0x0020F460) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterA_HasSprintOrRun(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterB_GetActionButtonMask (0x0020F480) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterB_GetActionButtonMask(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterB_GetMaskBits (0x0020F490) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterB_GetMaskBits(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterB_HasPrevStep (0x0020F4F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterB_HasPrevStep(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterB_HasSprintOrRun (0x0020F510) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterB_HasSprintOrRun(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterC_GetMaskBits (0x0020F530) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterC_GetMaskBits(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterC_GetActionButtonMask (0x0020F540) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterC_GetActionButtonMask(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterC_HasPrevStep (0x0020F5A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterC_HasPrevStep(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterC_HasSprintOrRun (0x0020F5C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterC_HasSprintOrRun(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterB_HasCancelOrLook (0x0020F5E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterB_HasCancelOrLook(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadAdapterB_HasZoomOrBack (0x0020F600) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadAdapterB_HasZoomOrBack(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadSample_GetEdgeButtons (0x0020FB20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadSample_GetEdgeButtons(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadMask_TestDigitalAxis (0x0020FB50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            bridge_EnbPadMask_TestDigitalAxis(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadMask_EvalSignedAxis (0x0020FB80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            ctx.r[7].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 7u) & 7u];
            bridge_EnbPadMask_EvalSignedAxis(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPadSample_GetHeldButtons (0x0020FBC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPadSample_GetHeldButtons(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_GetStateId (0x0020FC20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_GetStateId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot14 (0x0020FC60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot14(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot15 (0x0020FC70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot15(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot16 (0x0020FC80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot16(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot17 (0x0020FC90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot17(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot20 (0x0020FCA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot21 (0x0020FCB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot21(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot04 (0x0020FCC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot04(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot05 (0x0020FCD0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot05(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStateBase_OnSlot19 (0x0020FD10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStateBase_OnSlot19(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostPounce_NoOpSlotA (0x00210630) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbGhostPounce_NoOpSlotA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostPounce_NoOpSlotB (0x00210640) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbGhostPounce_NoOpSlotB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostEval_NoOpSlot05 (0x00210F10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostEval_NoOpSlot05(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostChase_NoOpSlot19 (0x002123B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostChase_NoOpSlot19(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_GetModeId (0x00212CD0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_IsActive (0x00212CF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_IsActive(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_GetBlendWeight (0x00212D00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_GetBlendWeight(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_OnSteerZero (0x00212D10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_OnSteerZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_OnSteerTurn (0x00212D20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_OnSteerTurn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_OnSteerStop (0x00212D30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_OnSteerStop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_OnSteerMove (0x00212D40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_OnSteerMove(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_OnEvent18 (0x00212D50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_OnEvent18(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_OnEvent19 (0x00212D60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_OnEvent19(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiPatrol_OnEvent20 (0x00212D70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiPatrol_OnEvent20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_GetModeId (0x00212DD0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_IsActive (0x00212DF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_IsActive(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_GetBlendWeight (0x00212E00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_GetBlendWeight(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_OnSteerZero (0x00212E10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_OnSteerZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_OnSteerTurn (0x00212E20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_OnSteerTurn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_OnSteerStop (0x00212E30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_OnSteerStop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_OnSteerMove (0x00212E40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_OnSteerMove(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_OnEvent18 (0x00212E50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_OnEvent18(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_OnEvent19 (0x00212E60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_OnEvent19(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStop_OnEvent20 (0x00212E70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStop_OnEvent20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_GetModeId (0x00212ED0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_IsActive (0x00212EF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_IsActive(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_GetBlendWeight (0x00212F00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_GetBlendWeight(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_OnSteerZero (0x00212F10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_OnSteerZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_OnSteerTurn (0x00212F20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_OnSteerTurn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_OnSteerStop (0x00212F30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_OnSteerStop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_OnSteerMove (0x00212F40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_OnSteerMove(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_OnEvent18 (0x00212F50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_OnEvent18(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_OnEvent19 (0x00212F60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_OnEvent19(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiStandby_OnEvent20 (0x00212F70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiStandby_OnEvent20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiNone_GetModeId (0x00212FD0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiNone_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiNone_OnSteerZero (0x00213010) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiNone_OnSteerZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiNone_OnSteerTurn (0x00213020) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiNone_OnSteerTurn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiNone_OnSteerStop (0x00213030) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiNone_OnSteerStop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiNone_OnSteerMove (0x00213040) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiNone_OnSteerMove(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiAlert_GetModeId (0x002130A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiAlert_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeA_NoOp12 (0x002130E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeA_NoOp12(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeA_NoOp13 (0x002130F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeA_NoOp13(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeA_NoOp14 (0x00213100) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeA_NoOp14(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeA_NoOp15 (0x00213110) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeA_NoOp15(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeA_NoOp20 (0x00213120) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeA_NoOp20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeB_GetPriority (0x00213180) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeB_GetPriority(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeB_NoOp12 (0x002131C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeB_NoOp12(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeB_NoOp13 (0x002131D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeB_NoOp13(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeB_NoOp14 (0x002131E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeB_NoOp14(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeB_NoOp15 (0x002131F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeB_NoOp15(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeB_NoOp18 (0x00213200) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeB_NoOp18(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeB_NoOp20 (0x00213210) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeB_NoOp20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeC_GetPriority (0x00213270) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeC_GetPriority(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeC_NoOp15 (0x002132B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeC_NoOp15(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeD_GetPriority (0x00213310) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeD_GetPriority(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeD_NoOp14 (0x00213350) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeD_NoOp14(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeE_GetPriority (0x002133B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeE_GetPriority(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeE_NoOp13 (0x002133F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeE_NoOp13(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeF_GetPriority (0x00213450) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeF_GetPriority(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerActModeF_NoOp12 (0x00213490) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerActModeF_NoOp12(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStressState_ClearFlags (0x002170C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStressState_ClearFlags(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostBlurSub_Reset (0x002170D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostBlurSub_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerStress_Reset (0x00217280) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerStress_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPlayerHeartState_Reset (0x00217880) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPlayerHeartState_Reset(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGsTexCache_EndFrame (0x0021B260) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGsTexCache_EndFrame(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPolygTrail_SetBlendWeight (0x00225150) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 104u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbPolygTrail_SetBlendWeight(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPolygTrail_ConfigureSliceRange (0x00225160) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 84u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            ctx.r[6].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 6u) & 7u];
            bridge_EnbPolygTrail_ConfigureSliceRange(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPolygTrail_ClearTrackKeys (0x002251B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 80u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPolygTrail_ClearTrackKeys(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPolygEmitter_NoopSlot01 (0x002265D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPolygEmitter_NoopSlot01(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPolygEmitter_NoopSlot00 (0x002265E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPolygEmitter_NoopSlot00(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVisionPolygScene_CanActivate (0x00227DA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVisionPolygScene_CanActivate(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVisionPolygScene_CheckTrigger (0x00227DB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVisionPolygScene_CheckTrigger(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVisionPolygScene_IsReady (0x00227DC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVisionPolygScene_IsReady(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVisionPolygScene_GetModeFlag (0x00227DD0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVisionPolygScene_GetModeFlag(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbVisionPolygScene_HasPendingEvent (0x00227DE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbVisionPolygScene_HasPendingEvent(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDramaView_OnVtableSlot13Noop (0x002284C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbDramaView_OnVtableSlot13Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbDramaView_OnVtableSlot12Noop (0x002284D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbDramaView_OnVtableSlot12Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPolygSceneWork_Noop (0x00229E00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbPolygSceneWork_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPolygSceneWork_VoiceNoop (0x00229FE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbPolygSceneWork_VoiceNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbStayGhostSync_Noop (0x0022DB30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbStayGhostSync_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActionHostCtrl_CanSelectNone (0x002304C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostActionHostCtrl_CanSelectNone(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActionHostCtrl_CanSelectFly (0x00230560) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostActionHostCtrl_CanSelectFly(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActionHostCtrl_CanSelectWalk (0x00230650) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostActionHostCtrl_CanSelectWalk(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostLookSub_Noop (0x00231230) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostLookSub_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAimTarget_Noop (0x00231AE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAimTarget_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActionTurn_NoopStep (0x00232AA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbGhostActionTurn_NoopStep(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActionWait_NoopStep (0x00232AC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbGhostActionWait_NoopStep(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActionBlank_NoopInit (0x00233220) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostActionBlank_NoopInit(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostActionBlank_NoopStep (0x00233230) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbGhostActionBlank_NoopStep(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostManipSlot_Noop00 (0x00234360) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostManipSlot_Noop00(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostManipSlot_Noop01 (0x00234370) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostManipSlot_Noop01(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostManipSlot_Noop03 (0x00234410) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostManipSlot_Noop03(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostManipSlot_Noop04 (0x00234420) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostManipSlot_Noop04(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostManipSlot_Noop05 (0x00234430) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostManipSlot_Noop05(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostGoalFollow_NoopA (0x002344A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostGoalFollow_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostGoalFollow_NoopB (0x002344B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostGoalFollow_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostGoalFollow_StepNoop (0x00234780) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostGoalFollow_StepNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostStrategyVec4_AddWithWOne (0x00235510) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostStrategyVec4_AddWithWOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostStrategyVec4_ScaleXYZWithWOne (0x00235550) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 64u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            ctx.f[12] = kFloatVectors[(vec + 12u) & 7u];
            bridge_EnbGhostStrategyVec4_ScaleXYZWithWOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostStrategy_StepSeekNoop (0x00235A50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostStrategy_StepSeekNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostScrCmd_CmpEq (0x00236E00) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbGhostScrCmd_CmpEq(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostScrCmd_CmpNe (0x00236E10) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbGhostScrCmd_CmpNe(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostScrCmd_CmpGt (0x00236E20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbGhostScrCmd_CmpGt(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostScrCmd_CmpLt (0x00236E30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbGhostScrCmd_CmpLt(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostScrCmd_CmpGe (0x00236E40) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbGhostScrCmd_CmpGe(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostScrCmd_CmpLe (0x00236E50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            ctx.r[5].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 5u) & 7u];
            (void)rng;
            bridge_EnbGhostScrCmd_CmpLe(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostScrCmd_Slot08Noop (0x002375D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostScrCmd_Slot08Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostLandState_GetId (0x00249D50) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostLandState_GetId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostLandState_NoOpSlot20 (0x00249D90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostLandState_NoOpSlot20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostLandState_NoOpSlot12 (0x00249DA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostLandState_NoOpSlot12(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostLandState_NoOpSlot13 (0x00249DB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostLandState_NoOpSlot13(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostLandState_NoOpSlot14 (0x00249DC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostLandState_NoOpSlot14(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostLandState_NoOpSlot15 (0x00249DD0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostLandState_NoOpSlot15(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFallState_GetId (0x00249E30) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostFallState_GetId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode04_OnSteerZero (0x00249E70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode04_OnSteerZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode04_OnSteerTurn (0x00249E80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode04_OnSteerTurn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode04_OnSteerStop (0x00249E90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode04_OnSteerStop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode04_OnSteerMove (0x00249EA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode04_OnSteerMove(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode04_OnEvent18 (0x00249EB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode04_OnEvent18(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode04_OnEvent20 (0x00249EC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode04_OnEvent20(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode03_GetModeId (0x00249F20) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode03_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode03_OnSteerZero (0x00249F60) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode03_OnSteerZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode03_OnSteerTurn (0x00249F70) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode03_OnSteerTurn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode03_OnSteerStop (0x00249F80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode03_OnSteerStop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode03_OnSteerMove (0x00249F90) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode03_OnSteerMove(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode02_GetModeId (0x00249FF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode02_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode02_OnSteerStop (0x0024A030) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode02_OnSteerStop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode01_GetModeId (0x0024A090) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode01_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode01_OnSteerTurn (0x0024A0D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode01_OnSteerTurn(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode00_GetModeId (0x0024A130) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode00_GetModeId(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostAiMode00_OnSteerZero (0x0024A170) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostAiMode00_OnSteerZero(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostTransitionCtrl_Noop (0x0024AAF0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostTransitionCtrl_Noop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostDrawHook_NoopA (0x00250DA0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostDrawHook_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostDrawHook_NoopB (0x00250DB0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbGhostDrawHook_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFilterStub_NoopA (0x002532B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostFilterStub_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFilterStub_ReturnOne (0x002532C0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostFilterStub_ReturnOne(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFilterStub_ReturnZeroA (0x002532D0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostFilterStub_ReturnZeroA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFilterStub_ReturnZeroB (0x002532E0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostFilterStub_ReturnZeroB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbGhostFilterStub_NoopB (0x002532F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbGhostFilterStub_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMcHelper_NoopA (0x0025B6A0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbMcHelper_NoopA(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMcHelper_NoopB (0x0025B6B0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbMcHelper_NoopB(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbShaderBScene_NoopCallback (0x0025F660) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbShaderBScene_NoopCallback(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPssMovieSub_VideoCallbackNoop (0x00267410) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            (void)rng;
            bridge_EnbPssMovieSub_VideoCallbackNoop(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPssMovie_GetRequiredWorkSize (0x00269E80) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbPssMovie_GetRequiredWorkSize(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPssMovie_CalcWorkSizeByMode (0x0026ACC0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            ctx.r[4].u64 = (uint64_t)(int64_t)kIntVectors[(vec + 4u) & 7u];
            (void)rng;
            bridge_EnbPssMovie_CalcWorkSizeByMode(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMpegStr_OnNopCb (0x0026CAE0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[6].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (2u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMpegStr_OnNopCb(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbMpegVoBuf_Delete (0x0026D480) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbMpegVoBuf_Delete(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbPauseScene_OnRenderOverlay (0x0026E0F0) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[5].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (1u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbPauseScene_OnRenderOverlay(rdram, &ctx);
        }
    }

    /* Test 8 vectors for EnbWorldSceneMgr_ConstructTail (0x001CA080) */
    {
        size_t vec;
        for (vec = 0u; vec < 8u; ++vec) {
            RecompCtx ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.r[29].u32[0] = HARNESS_SP_DEFAULT;
            harness_seed_buffer(rdram, (HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE)), 256u, &rng);
            ctx.r[4].u64 = (uint64_t)(HARNESS_SCRATCH_BASE + (0u * HARNESS_SCRATCH_STRIDE));
            bridge_EnbWorldSceneMgr_ConstructTail(rdram, &ctx);
        }
    }

    if (SemanticVerify_WriteReport(report_path) != 0) {
        fprintf(stderr, "[stage4_shadow] warning: could not write report to %s\n", report_path);
    }
    printf("[stage4_shadow] calls=%llu mismatches=%llu report=%s\n",
           (unsigned long long)g_semantic_verify_calls,
           (unsigned long long)g_semantic_verify_mismatches,
           report_path);
    free(rdram);
    return (g_semantic_verify_calls > 0u && g_semantic_verify_mismatches == 0u) ? 0 : 1;
}
