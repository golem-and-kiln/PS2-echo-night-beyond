#ifndef GAME_FIELD_GHOST_OBJ_GROUP_H
#define GAME_FIELD_GHOST_OBJ_GROUP_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"

#define ENB_GHOST_TARGET_DEBUG_RGBA ((0x80U << 24) | (0xFFU << 16) | 0xFFU)

void EnbGhostObjGroup_DebugDraw(void *obj_group_raw, void *scene_raw);
void EnbGhostTargetSpan_Bind(EnbGhostTargetSpan *span, EnbGhostTargetInfo *items, s32 capacity);
EnbGhostTargetInfo *EnbGhostTargetArray_At(EnbGhostTargetArray *arr, s32 index);
s32 EnbGhostTargetArray_Reset(EnbGhostTargetArray *arr, s32 capacity);
s32 EnbGhostTargetArray_Init(EnbGhostTargetArray *arr, s32 capacity, const char *fmt, ...);
EnbGhostTargetInfo *EnbGhostTargetInfo_Construct(EnbGhostTargetInfo *info);

#endif
