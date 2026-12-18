/* Dynamic CLUT palette contrast/gamma ramp adjustment for the scene font/HUD table. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "render/clut_gamma.h"

static u8 *enb_clut_get_palette_bytes(void) {
    EnbSceneSlotRecord *slot_rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 4);
    void *slot_raw = slot_rec;
    EnbSceneResourceEntry *entry = slot_raw;
    u8 *base_ptr;

    if (entry->tex_meta_words[2] == 0U) {
        return NULL;
    }
    base_ptr = entry->raw_data_ptr;
    return base_ptr + 0x20U + entry->tex_meta_words[2];
}

static u8 enb_clut_scale_channel(u8 src_val, f32 contrast_scale) {
    f32 scaled = 32.0f + (contrast_scale * (f32)((s32)src_val - 32));
    s32 word_val;

    if (scaled >= 2147483648.0f) {
        word_val = (s32)(scaled - 2147483648.0f);
        word_val = (s32)((u32)word_val | 0x80000000U);
    } else {
        word_val = (s32)scaled;
    }
    return (u8)word_val;
}

void EnbClutGamma_UpdatePalette(const void *env_ctrl_raw, s32 reset_flag) {
    const EnbSpanFrustumState *env_ctrl = env_ctrl_raw;
    const void *root_raw = gEnbScene_DefaultEnvRootPtr;
    const EnbCoreEnvClutRoot *clut_root = root_raw;
    u8 *clut_bytes;
    const u8 *src_bytes;
    f32 contrast;
    s32 i;

    if (reset_flag != 0) {
        clut_bytes = enb_clut_get_palette_bytes();
        for (i = 0; i < 0x100; i += 2) {
            clut_bytes[0] = 0x80U;
            clut_bytes[1] = 0x80U;
            clut_bytes[2] = 0x80U;
            clut_bytes[4] = 0x80U;
            clut_bytes[5] = 0x80U;
            clut_bytes[6] = 0x80U;
            clut_bytes += 8;
        }
        gEnbClut_CachedContrast = -2.0f;
        return;
    }

    contrast = 0.0f;
    if ((env_ctrl->flags_1c8 & 2U) != 0U && env_ctrl->is_active != 0U) {
        contrast = env_ctrl->active_scalar;
    }

    if (gEnbClut_CachedContrast == contrast) {
        return;
    }

    gEnbClut_CachedContrast = contrast;
    clut_bytes = enb_clut_get_palette_bytes();
    src_bytes = clut_root->clut_base_table;

    for (i = 0; i < 0x100; i += 2) {
        clut_bytes[0] = enb_clut_scale_channel(src_bytes[0], contrast);
        clut_bytes[1] = enb_clut_scale_channel(src_bytes[1], contrast);
        clut_bytes[2] = enb_clut_scale_channel(src_bytes[2], contrast);
        clut_bytes[4] = enb_clut_scale_channel(src_bytes[4], contrast);
        clut_bytes[5] = enb_clut_scale_channel(src_bytes[5], contrast);
        clut_bytes[6] = enb_clut_scale_channel(src_bytes[6], contrast);
        src_bytes += 8;
        clut_bytes += 8;
    }
}
