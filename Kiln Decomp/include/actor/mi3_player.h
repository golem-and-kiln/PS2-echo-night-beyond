#ifndef ACTOR_MI3_PLAYER_H
#define ACTOR_MI3_PLAYER_H

#include "types/all_types.h"

void EnbMi3Player_Construct(EnbMi3Player *player);
void EnbMi3Player_SetGroupTimeScale(EnbMi3Player *player, u32 group_mask, f32 time_scale);
s32 EnbMi3Player_IsGroupFinished(const EnbMi3Player *player, u32 group_mask);
void EnbMi3Player_UpdateAll(EnbMi3Player *player, f32 dt);
s32 EnbMi3Player_StartMotion(EnbMi3Player *player, const EnbMi3PlayDesc *play_desc, f32 blend_override);
EnbMi2MotionRef *EnbMi2MotionSlot_GetMotion(EnbMi2MotionRef *out_ref, const EnbMi2MotionSlot *slot, u32 clip_index);
void EnbMi3Player_Release(EnbMi3Player *player);
void EnbMi3Obj_DeleteThunk(void *obj);
void *EnbMi3Obj_Destroy(void *self_raw, s16 delete_flag);
s32 EnbMi3Player_Init(EnbMi3Player *player, EnbMi2AniFile *ani_file, EnbMat44 *target_matrices, s32 obj_count);
EnbMi3Obj *EnbMi3Obj_Construct(EnbMi3Obj *obj);
void *EnbMi3Obj_BaseDestroy(void *self_raw, s16 delete_flag);
void EnbMi3Obj_Reset(EnbMi3Obj *obj);
f32 EnbMi3_CalcLinearBlendAlpha(f32 elapsed, f32 duration);
void EnbMi3Obj_UpdateLocalMatrix(EnbMi3Obj *obj);
void EnbMi3Obj_Update(EnbMi3Obj *obj, f32 dt);
void EnbMi3_SubVec3(EnbVec3f *out, const EnbVec3f *lhs, const EnbVec3f *rhs);
void EnbMi3Obj_ResetBase(EnbMi3Obj *obj);
s32 EnbMi3Obj_StartMotion(EnbMi3Obj *obj, const EnbMi2MotionRef *motion_ref, const EnbMi3PlayDesc *play_desc, f32 blend_override);
s32 EnbMi3Obj_AppendSibling(EnbMi3Obj *head, EnbMi3Obj *node);
s32 EnbMi3Obj_AddChild(EnbMi3Obj *parent, EnbMi3Obj *child);
s32 EnbMi3Obj_BindTrackAndTarget(EnbMi3Obj *obj, const EnbMi3BindDesc *desc);

#endif /* ACTOR_MI3_PLAYER_H */
