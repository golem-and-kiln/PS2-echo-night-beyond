#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/noise_lut_gen.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

void EnbNoiseLut_Generate(void *unused_ctx) {
    u32 i;

    (void)unused_ctx;
    for (i = 0U; i < ENB_NOISE_LUT_ENTRIES; i++) {
        u32 b = i & 0xFFU;
        gEnbNoise_GrayLut[i] = (b << 24) | (b << 16) | (b << 8) | b;
    }
    FlushCache(0);
}
