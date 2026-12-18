#ifndef ACTOR_MI2_ANIM_CTRL_H
#define ACTOR_MI2_ANIM_CTRL_H

#include "common.h"
#include "types/all_types.h"

s32 EnbMi2AniFile_BindChunks(EnbMi2AniFile *ani_file, EnbMi2ChunkContainer *container);
s32 EnbMi2Chunk_NoopRelocate(const EnbMi2ChunkIter *iter);
void EnbMi2MotionChunk_Relocate(EnbMi2CimChunkData *cim_data);
const EnbMi2ClipEntry *EnbMi2ClipTable_GetAt(EnbMi2ClipEntry *const *table_ptr, s32 index);
f32 EnbAnimCtrl_EvalKeyFrameOrDuration(const EnbAnimCtrl *ctrl, const EnbMi2MotionRef *motion_ref, const void *key_spec_raw);
void *EnbAnimCtrl_FindAttachedTarget(const EnbAnimCtrl *ctrl, s32 bit_index);
s32 EnbAnimCtrl_IsClipFinished(const EnbAnimCtrl *ctrl, s32 clip_id);
s32 EnbAnimCtrl_IsAllFinished(const EnbAnimCtrl *ctrl);
s32 EnbAnimCtrl_BuildPlayDesc(const EnbAnimCtrl *ctrl, EnbMi3PlayDesc *out_desc, s32 clip_id);
void EnbAnimCtrl_ResolveMotionRef(EnbMi2MotionRef *out_ref, const EnbMi3Player *player, s32 motion_index);
s32 EnbAnimCtrl_PlayClipBlend(EnbAnimCtrl *ctrl, s32 clip_id, f32 blend_ratio, f32 speed_scale);
s32 EnbAnimCtrl_PlayClipScaled(EnbAnimCtrl *ctrl, s32 clip_id, f32 speed_scale);
s32 EnbAnimCtrl_PlayClip(EnbAnimCtrl *ctrl, s32 clip_id, f32 blend_override);
void EnbAnimCtrl_CopyMatrices(EnbAnimCtrl *ctrl, const EnbMat44 *src_matrices, s32 max_count);
void EnbAnimCtrl_Release(EnbAnimCtrl *ctrl);
s32 EnbAnimCtrl_InitWithMatrices(EnbAnimCtrl *ctrl, EnbMi2AniFile *ani_file, EnbMat44 *matrices, s32 matrix_count);
s32 EnbAnimCtrl_InitOwned(EnbAnimCtrl *ctrl, EnbMi2AniFile *ani_file);
s32 EnbMatrixArray_Alloc(EnbMatrixArray *arr, s32 count, const char *tag_fmt, ...);
void *EnbMat44_ConstructSelf(void *mtx_raw);

#endif /* ACTOR_MI2_ANIM_CTRL_H */
