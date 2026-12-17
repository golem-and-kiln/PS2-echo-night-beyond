#ifndef ENB_FIELD_SCENE_LAYOUT_LOADER_H
#define ENB_FIELD_SCENE_LAYOUT_LOADER_H

/* Scene layout INI loader and standpos/entrance array builders. */

#include "common.h"
#include "types/all_types.h"

#define ENB_LAYOUT_MIN_ANGLE_DEFAULT_DEG    (-180.0f)
#define ENB_LAYOUT_MAX_ANGLE_DEFAULT_DEG    180.0f
#define ENB_LAYOUT_ACCEPT_DIST_DEFAULT_F32  2.0f
#define ENB_LAYOUT_EVENT_RADIUS_DEFAULT_F32 1.5f
#define ENB_LAYOUT_EVENT_HEIGHT_DEFAULT_F32 2.0f
#define ENB_LAYOUT_CAM_ANGLE_WRAP_DEG       360.0f
#define ENB_LAYOUT_ENTRY_SIZE_BYTES         0x50
#define ENB_LAYOUT_INDEXED_NAME_LEN         0x40

s32 EnbSceneLayout_LoadLayoutIni(void *layout_raw, const char *ini_path);
s32 EnbScene_AllocStandPosArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
void *EnbSceneStandPos_Construct(void *pos_raw);
char *EnbSceneEntry_FormatIndexedName(char *dst, const char *fmt, ...);
s32 EnbScene_AllocEntranceArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
void *EnbSceneEntrance_Construct(void *entry_raw);

#endif /* ENB_FIELD_SCENE_LAYOUT_LOADER_H */
