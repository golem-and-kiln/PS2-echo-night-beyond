#ifndef RENDER_GS_REGISTER_PACKERS_H
#define RENDER_GS_REGISTER_PACKERS_H

#include "types/all_types.h"

void EnbGifStream_PushFba1(EnbGifStreamCursor *cursor, const u64 *fba_reg);
void EnbGifStream_PushSceneZbuf1(EnbGifStreamCursor *cursor, const u64 *zbuf_reg);
void *EnbGsIdentityPtr_PassThrough(void *ptr);
void EnbGifStream_PushSceneClamp1(EnbGifStreamCursor *cursor, const u64 *clamp_reg);
void EnbGifStream_PushSceneAlpha1(EnbGifStreamCursor *cursor, const u64 *alpha_reg);
void EnbGifStream_PushSceneTest1(EnbGifStreamCursor *cursor, const u64 *test_reg);
void EnbGifStream_PushSceneTex0_1(EnbGifStreamCursor *cursor, const u64 *tex0_reg);
void EnbGifStream_PushSceneTex1_1(EnbGifStreamCursor *cursor, const u64 *tex1_reg);
void EnbGifStream_PushSceneTexFlush(EnbGifStreamCursor *cursor, const u64 *texflush_reg);
void EnbGifStream_PushFrame1(EnbGifStreamCursor *cursor, const u64 *frame_reg);
u64 *EnbGsFrameReg_Pack(u64 *out, s32 fbp, s32 fbw, s32 psm, s32 fbmsk);
u64 *EnbGsTex1Reg_Pack(u64 *out, s32 lcm, s32 mxl, s32 mmag, s32 mmin, s32 mtba, s32 l_param, s32 k_param);
u64 *EnbGsTex0Reg_Pack(
    u64 *out,
    s32 tbp0,
    s32 tbw,
    s32 psm,
    s32 tw,
    s32 th,
    s32 tcc,
    s32 tfx,
    s32 cbp,
    s32 cpsm,
    s32 csm,
    s32 csa,
    s32 cld);

#endif /* RENDER_GS_REGISTER_PACKERS_H */
