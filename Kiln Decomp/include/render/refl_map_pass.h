#ifndef ENB_RENDER_REFL_MAP_PASS_H
#define ENB_RENDER_REFL_MAP_PASS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbReflGsPassConfig {
    s32 clamp_max_u;
    s32 clamp_max_v;
    s32 alpha_b;
    s32 alpha_c;
    s32 alpha_fix;
    s32 test_ate;
    s32 test_atst;
    s32 test_aref;
    s32 test_afail;
    s32 test_date;
    s32 test_datm;
    s32 tex0_tbp_pages;
    s32 tex0_tbw;
    s32 tex0_psm;
    s32 tex0_tw;
    s32 tex0_th;
    s32 tex1_mmag;
    s32 tex1_mmin;
    s32 has_frame;
    s32 frame_fbp;
    s32 frame_fbw;
    s32 frame_psm;
    u32 frame_fbmsk;
    s32 has_zbuf;
    s32 ad_nloop;
} EnbReflGsPassConfig;

void EnbReflMapPass_Execute(void *node_raw, EnbDrawViewport *viewport);

#endif
