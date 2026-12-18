#ifndef RENDER_GS_TEX_UPLOAD_H
#define RENDER_GS_TEX_UPLOAD_H

#include "common.h"

void EnbGs_UploadSolidPatternImage(const u32 *word_a, const u32 *word_b);
void EnbGs_InitDisplayDefaults(void);
s32 EnbGsTex_CalcClutBytes(s32 tex_psm, s32 clut_psm);
s32 EnbGsTex_CalcImageBytes(s32 width, s32 height, s32 psm);

#endif /* RENDER_GS_TEX_UPLOAD_H */
