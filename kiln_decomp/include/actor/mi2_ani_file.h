#ifndef ACTOR_MI2_ANI_FILE_H
#define ACTOR_MI2_ANI_FILE_H

#include "types/all_types.h"

void EnbMi2AniFile_ResetChunkRefs(EnbMi2AniFile *ani_file);
s32 EnbMi2AniFile_BindPlpmChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter);
s32 EnbMi2AniFile_BindCimChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter);
s32 EnbMi2AniFile_BindOgprChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter);
s32 EnbMi2AniFile_BindManaChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter);
s32 EnbMi2AniFile_BindJconChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter);
s32 EnbMi2Chunk_RelocateOffsetTable(const EnbMi2ChunkIter *iter);
const EnbMi2ClipEntry *EnbMi2AniFile_FindClipEntry(const EnbMi2AniFile *ani_file, s32 clip_id);
void EnbMi2AniFile_ClearChunkRefs(EnbMi2AniFile *ani_file);
void EnbMi2ChunkContainer_Relocate(EnbMi2ChunkContainer *container);

#endif /* ACTOR_MI2_ANI_FILE_H */
