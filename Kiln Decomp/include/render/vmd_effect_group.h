#ifndef ENB_RENDER_VMD_EFFECT_GROUP_H
#define ENB_RENDER_VMD_EFFECT_GROUP_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbVmdEffectPrefix {
    EnbVmdCtrlObject vmd_ctrl;
    EnbSceneResourceEntry res_entry;
} EnbVmdEffectPrefix;

typedef union EnbGhostEffectRoPtr {
    const void *ro;
    void *rw;
} EnbGhostEffectRoPtr;

typedef struct EnbGhostTweakerBoolDesc {
    const u32 *label_ro;
    const u32 *target_ro;
} EnbGhostTweakerBoolDesc;

typedef struct EnbGhostTweakerIntDesc {
    const u32 *label_ro;
    const u32 *target_ro;
    s32 min_val;
    s32 max_val;
    s32 step;
    s32 flags;
} EnbGhostTweakerIntDesc;

void EnbVmdEffectPrefix_Init(void *effect_raw);
s32 EnbGhostRenderGroup_CalcVramBaseBlock(void *group_raw);
void EnbGhostRenderGroup_DryRunPasses(void *group_raw);
void EnbGhostRenderGroup_Cleanup(void *group);
void EnbGhostVmdDebug_BuildTweakerMenu(void *unused_arg, s32 unused_flag);

#endif /* ENB_RENDER_VMD_EFFECT_GROUP_H */
