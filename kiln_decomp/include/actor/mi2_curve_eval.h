#ifndef ENB_ACTOR_MI2_CURVE_EVAL_H
#define ENB_ACTOR_MI2_CURVE_EVAL_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x001855E0 */
void EnbMi2MotionBank_BindAndRelocate(EnbMi2MotionSlot *slot, void *raw_bank);

/* 0x00185720 */
s32 EnbMi2Node_FindParentIndex(const EnbMi2NodeDesc *node);

/* 0x00185900 */
void EnbMi2_EvalHermiteVec3f(
    f32 t,
    EnbVec3f *out_vec,
    const EnbVec3f *p0,
    const EnbVec3f *p1,
    const EnbVec3f *m0,
    const EnbVec3f *m1);

/* 0x00185A70 */
f32 EnbMi2TrackPlayer_EvalScalarChannel(EnbMi2TrackPlayer *player, f32 *out_val, s32 channel_a, s32 channel_b);

/* 0x00185B20 */
void EnbMi2TrackPlayer_EvalPose(const EnbMi2TrackPlayer *player, EnbVec3f *out_pos, EnbVec3f *out_rot, EnbVec3f *out_scale);

/* 0x00185DD0 */
void EnbMi2TrackPlayer_EvalPoseDirect(const EnbMi2TrackPlayer *player, EnbVec3f *out_pos, EnbVec3f *out_rot, EnbVec3f *out_scale);

/* 0x00186060 */
s32 EnbMi2TrackPlayer_StepNextKey(EnbMi2TrackPlayer *player, s32 forward_dir);

/* 0x00186180 */
s32 EnbMi2TrackPlayer_Advance(EnbMi2TrackPlayer *player, f32 dt);

/* 0x00186270 */
void EnbMi2TrackPlayer_Seek(EnbMi2TrackPlayer *player, f32 frame);

/* 0x00186320 */
void EnbMi2TrackPlayer_StartClip(EnbMi2TrackPlayer *player, const EnbMi2MotionRef *motion_ref, f32 start_frame, f32 end_frame, u8 loop_flag);

/* 0x00186390 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_Init(EnbMi2TrackPlayer *player, s32 node_index);

/* 0x001863C0 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_Copy(EnbMi2TrackPlayer *dst, const EnbMi2TrackPlayer *src);

/* 0x00186420 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_StartClipFromZero(EnbMi2TrackPlayer *player, const EnbMi2MotionRef *motion_ref, s32 node_index, u8 loop_flag);

/* 0x001864B0 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_StartClipWithNode(
    EnbMi2TrackPlayer *player,
    const EnbMi2MotionRef *motion_ref,
    s32 node_index,
    f32 start_frame,
    f32 end_frame,
    u8 loop_flag);

#ifdef __cplusplus
}
#endif

#endif /* ENB_ACTOR_MI2_CURVE_EVAL_H */
