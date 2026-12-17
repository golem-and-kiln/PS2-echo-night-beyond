#ifndef FIELD_SCENE_RESOURCES_H
#define FIELD_SCENE_RESOURCES_H

#include "types/all_types.h"

s32 EnbStayDataEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
EnbStayDataEntry *EnbStayDataEntry_Construct(EnbStayDataEntry *entry);
s32 EnbSceneResourceEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
EnbSceneResourceEntry *EnbSceneResourceEntry_Construct(EnbSceneResourceEntry *entry);
void EnbSceneDataLoader_LoadStayData(EnbSceneDataLoader *loader);
void EnbSceneManifest_LoadFromFile(EnbSceneManifest *manifest, const char *path);
s32 EnbSceneManifestEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
EnbSceneManifestEntry *EnbSceneManifestEntry_Construct(EnbSceneManifestEntry *entry);
s32 EnbSceneIdTable_LoadFromFile(EnbArrayStorage *table, const char *path);
s32 EnbSceneIdEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
EnbSceneIdEntry *EnbSceneIdEntry_Construct(EnbSceneIdEntry *entry);
s32 EnbSceneIdEntry_LoadInfo(EnbSceneIdEntry *entry, const char *scene_id);
void *EnbSceneDataLoader_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneResourceDatabase_Destroy(void *self_raw, s16 delete_flag);
void EnbSceneManifest_ShutdownBuckets(EnbSceneManifest *manifest);
void EnbSceneManifest_InitBuckets(EnbSceneManifest *manifest);
s32 EnbSceneManifest_InsertBucket(EnbSceneManifest *manifest, s32 key, void *obj);
EnbSceneResourceEntry *EnbSceneResourceDatabase_GetEntry(EnbSceneResourceDatabase *db, u32 index);
EnbSceneResourceEntry *EnbSceneResourceDatabase_FindByStem(
    EnbSceneResourceDatabase *db,
    const char *filename,
    s32 *out_index);

#endif /* FIELD_SCENE_RESOURCES_H */
