#ifndef ENB_FIELD_SCENE_RESOURCE_LOADER_H
#define ENB_FIELD_SCENE_RESOURCE_LOADER_H

/* Scene resource.txt and property.txt loaders, fog profile init, and standpos lookup. */

#include "common.h"
#include "types/all_types.h"

#define ENB_FOG_DEFAULT_AMBIENT_RGBA ((0x80U << 24) | (0x64U << 16) | (0x64U << 8) | 0x64U)
#define ENB_FOG_DEFAULT_CLEAR_RGBA   ((0x80U << 24) | 0x32U)
#define ENB_FOG_DEFAULT_BACK_RGBA    ((0x80U << 24) | (0xC0U << 16) | (0xC0U << 8) | 0xC0U)
#define ENB_FOG_DEFAULT_CONTRAST_LO  30
#define ENB_FOG_DEFAULT_CONTRAST_HI  120
#define ENB_FOG_DEFAULT_CONTRAST_MAX 255
#define ENB_FOG_FALLBACK_X0_OFFSET   2.0f
#define ENB_FOG_FALLBACK_Z_SCALE     4.0f
#define ENB_FOG_FALLBACK_Z_BIAS      5.0f

void EnbMapEnvLayer_Cleanup(void *layer);
s32 EnbMapEnvLayer_LoadResourceTxt(void *layer_raw, const char *scene_name);
s32 EnbMapEnvLayer_AllocCharaEntries(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
void *EnbMapEnvGroupEntry_Construct(void *entry_raw);
void EnbGhostFogWrap_Construct(void *fog_wrap);
s32 EnbGhostFogWrap_LoadPropertyTxt(void *fog_wrap_raw, const char *path);
void *EnbSceneLayout_FindStandPosById(void *layout_raw, s32 pos_id);

#endif /* ENB_FIELD_SCENE_RESOURCE_LOADER_H */
