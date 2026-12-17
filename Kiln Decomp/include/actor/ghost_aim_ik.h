#ifndef ACTOR_GHOST_AIM_IK_H
#define ACTOR_GHOST_AIM_IK_H

#include "common.h"
#include "types/all_types.h"


typedef struct EnbGhostAimIkLimits {
    f32 min_deg_a;
    f32 max_deg_a;
    f32 scale_a;
    u32 reserved_0c;
    f32 min_deg_b;
    f32 max_deg_b;
    f32 scale_b;
} EnbGhostAimIkLimits;

typedef struct EnbGhostAimIkBoneDesc {
    s16 node_idx;
    u16 pad_02;
    u32 solver_mode;
    u32 reserved_08;
    const EnbGhostAimIkLimits *limits;
} EnbGhostAimIkBoneDesc;

typedef struct EnbGhostAimIkPreset {
    s32 bone_count;
    const EnbGhostAimIkBoneDesc *bones;
} EnbGhostAimIkPreset;

typedef struct EnbGhostAimIkPresetTable {
    u32 count;
    const EnbGhostAimIkPreset *const *presets;
} EnbGhostAimIkPresetTable;

typedef struct EnbGhostAimIkSlot {
    const EnbGhostAimIkBoneDesc *bone_desc;
    f32 fade_frames;
} EnbGhostAimIkSlot;

typedef struct EnbGhostAimIkSlotArray {
    EnbGhostAimIkSlot *slots;
    s32 slot_count;
    u8 owned;
    u8 pad_09[3];
} EnbGhostAimIkSlotArray;

typedef struct EnbGhostAimIkState {
    EnbMi3Player *player;
    const EnbGhostAimIkPresetTable *preset_table;
    EnbGhostAimIkSlotArray slot_arr;
    u32 active_mask;
} EnbGhostAimIkState;

/* Ghost skeletal aim IK solver and bone blend controller (0x002443C0..0x00245A40). */

/* 0x002443C0 */
void EnbGhostAimIk_EvalPitch(
    EnbVec3f *out_angles,
    void *ik_raw,
    void *node_raw,
    void *slot_raw,
    const EnbVec3f *target_pos,
    const void *bone_desc_raw);
/* 0x002445D0 */
void EnbGhostAimIk_EvalYaw(
    EnbVec3f *out_angles,
    void *ik_raw,
    void *node_raw,
    void *slot_raw,
    const EnbVec3f *target_pos,
    const void *bone_desc_raw);
/* 0x002447D0 */
void EnbGhostAimIk_EvalYawPitch(
    EnbVec3f *out_angles,
    void *ik_raw,
    void *node_raw,
    void *slot_raw,
    const EnbVec3f *target_pos,
    const void *bone_desc_raw);
/* 0x00244AF0 */
void EnbGhostAimIk_PropagateWorldMatrices(void *ik_raw, void *node_raw, const void *parent_mtx_raw);
/* 0x00244EB0 */
void *EnbMi3Obj_GetBindTarget(const void *obj_raw);
/* 0x00244EC0 */
void *EnbMi3Obj_GetNextSibling(const void *obj_raw);
/* 0x00244ED0 */
u32 EnbMi3Obj_GetFlags(const void *obj_raw);
/* 0x00244EE0 */
void *EnbMi3Obj_GetFirstChild(const void *obj_raw);
/* 0x00244EF0 */
void EnbGhostAimIk_Solve(void *ik_raw, s32 bone_idx, const EnbVec3f *target_pos, f32 weight);
/* 0x00245480 */
s32 EnbGhostAimIk_DisableBone(void *ik_raw, s32 bone_idx, f32 blend_rate);
/* 0x002455A0 */
s32 EnbGhostAimIk_EnableBone(void *ik_raw, s32 bone_idx, f32 blend_rate);
/* 0x00245710 */
void EnbGhostAimIk_Cleanup(void *ik_raw);
/* 0x00245760 */
s32 EnbGhostAimIk_InitBones(void *ik_raw, const void *bone_desc_raw, const void *skin_mats_raw);
/* 0x00245800 */
s32 EnbGhostAimIk_AllocSlots(void *arr_raw, s32 count, const char *fmt, ...);
/* 0x00245940 */
void *EnbGhostAimIk_Destroy(void *ik_raw, s16 delete_flag);
/* 0x00245A40 */
void *EnbGhostAimIk_Construct(void *ik_raw);

#endif /* ACTOR_GHOST_AIM_IK_H */
