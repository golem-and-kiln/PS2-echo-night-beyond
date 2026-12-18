#ifndef FIELD_SCENE_ENTRY_CLEANUP_H
#define FIELD_SCENE_ENTRY_CLEANUP_H

#include "common.h"
#include "types/all_types.h"

void *EnbSpriteDrawConfig_Destroy(void *self_raw, s16 delete_flag);
void *EnbPadManager_Destroy(void *self_raw, s16 delete_flag);
void *EnbOwnedMemBufArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneResourceArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneResourceEntry_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneIdArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneIdEntry_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneManifestArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneManifestEntry_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayDataEntry_Destroy(void *self_raw, s16 delete_flag);

#endif /* FIELD_SCENE_ENTRY_CLEANUP_H */
