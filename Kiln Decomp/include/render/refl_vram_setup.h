#ifndef ENB_RENDER_REFL_VRAM_SETUP_H
#define ENB_RENDER_REFL_VRAM_SETUP_H

#include "common.h"
#include "types/all_types.h"

u64 *EnbGsTestReg_Pack(
    u64 *out,
    s32 ate,
    s32 atst,
    s32 aref,
    s32 afail,
    s32 date,
    s32 datm,
    s32 zte,
    s32 ztst);
u64 *EnbGsAlphaReg_Pack(u64 *out, s32 a, s32 b, s32 c, s32 d, s32 fix);
u64 *EnbGsClampReg_Pack(u64 *out, s32 wms, s32 wmt, s32 minu, s32 maxu, s32 minv, s32 maxv);
void EnbScreenTexDesc_PushCopy(EnbScreenTexDesc **top_ptr, const EnbScreenTexDesc *src);
void EnbReflVram_SetupAndClearPass(void *node_raw, EnbDrawViewport *viewport);

#endif
