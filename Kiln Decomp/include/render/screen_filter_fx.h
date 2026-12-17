#ifndef ENB_RENDER_SCREEN_FILTER_FX_H
#define ENB_RENDER_SCREEN_FILTER_FX_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ENB_FILTER_FX_DEFAULT_BGR 0x808080U
#define ENB_FILTER_FX_PRNG_MUL 0x41C64E6DU
#define ENB_FILTER_FX_PRNG_ADD 0x3039U
#define ENB_FILTER_FX_PRNG_SCALE (1.0f / 32768.0f)

#define ENB_FILTER_FX_FLAG_SCAN_NOISE 0x20U
#define ENB_FILTER_FX_FLAG_OVERLAY_01 0x01U
#define ENB_FILTER_FX_FLAG_BLUR_LAYERS 0x04U
#define ENB_FILTER_FX_FLAG_TEX_LAYERS 0x02U
#define ENB_FILTER_FX_FLAG_CLEAR_PASS 0x10U
#define ENB_FILTER_FX_FLAG_OVERLAY_40 0x40U

#define ENB_FILTER_FX_SCAN_ROWS 224
#define ENB_FILTER_FX_SCAN_W 320
#define ENB_FILTER_FX_SCAN_FIXED_MAX 0xE00000
#define ENB_FILTER_FX_SCAN_FIXED_WRAP 0xFF208000U
#define ENB_FILTER_FX_NOISE_ALPHA_CAP 2147483648.0f
#define ENB_FILTER_FX_NOISE_ALPHA_SIGN 0x80000000U
#define ENB_FILTER_FX_LINE_ASSERT 0xEBE

#define ENB_FILTER_FX_SCAN_PRIM_TAG_LO 0x400B4000000080E0ULL
#define ENB_FILTER_FX_SCAN_PRIM_TAG_HI 0x5252ULL
#define ENB_FILTER_FX_TEX0_EXTRA_TAG 0x3000000000000044ULL

void EnbScreenFilter_DrawScanlineNoisePass(
    EnbScreenFilterState *filter,
    EnbDrawViewport *viewport,
    const EnbRect4i *rect,
    u8 mono_flag,
    u64 color_reg);
void EnbScreenFilter_Render(EnbScreenFilterState *filter, EnbDrawViewport *viewport);
s32 EnbScreenFilter_HasActiveLayer(const EnbScreenFilterState *filter);
void EnbScreenFilter_Step(void *filter_raw, f32 dt_sec);
void EnbScreenFilter_SyncEnvParams(void *filter_raw);
void EnbScreenFilter_Init(void *filter_raw, void *noise_param);
void *EnbScreenFilter_Construct(void *filter_raw);
void EnbScreenNoiseLayer_SetFadeMode2(void *layer_raw, f32 fade_val);
void EnbScreenNoiseLayer_SetFadeMode1(void *layer_raw, f32 fade_val);
void EnbScreenNoiseLayer_Draw(void *layer_raw, void *viewport_raw, const void *rect_raw);

#ifdef __cplusplus
}
#endif

#endif /* ENB_RENDER_SCREEN_FILTER_FX_H */
