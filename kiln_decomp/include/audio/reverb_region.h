#ifndef AUDIO_REVERB_REGION_H
#define AUDIO_REVERB_REGION_H

#include "types/all_types.h"

s32 EnbReverbRegionTable_LoadIni(EnbReverbRegionTable *table, const char *ini_path);
s32 EnbReverbRegionTable_AllocRegions(
    EnbReverbRegionArray *storage,
    s32 region_count,
    const char *tag_fmt,
    ...);
EnbReverbRegion *EnbReverbRegion_InitDefaults(EnbReverbRegion *region);
void EnbReverbController_ClearSceneSfx(EnbReverbController *reverb_ctrl);
void EnbReverbController_PlaySfx(EnbReverbController *reverb_ctrl, s32 mode);

#endif /* AUDIO_REVERB_REGION_H */
