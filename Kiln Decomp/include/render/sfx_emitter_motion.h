#ifndef RENDER_SFX_EMITTER_MOTION_H
#define RENDER_SFX_EMITTER_MOTION_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

#ifndef ENB_SWG_C3_RENDER_SFX_TYPES_DEFINED
#define ENB_SWG_C3_RENDER_SFX_TYPES_DEFINED

/* Child updater vtable inside EnbSfxEmitterKinematics (slot +0x08). */
typedef struct EnbSfxKinematicsChildVtable {
    u32 reserved_00[2];
    s32 (*step_active)(void *self, s32 frame_int);
} EnbSfxKinematicsChildVtable;

typedef struct EnbSfxKinematicsChild {
    const EnbSfxKinematicsChildVtable *vtable;
} EnbSfxKinematicsChild;

/* Sub-object holding active child target pointers inside SFX behavior (+0x34 of owner). */
typedef struct EnbSfxBehaviorOwnerSub {
    u8 reserved_00[0x14];
    void *sub_ptr_14;
} EnbSfxBehaviorOwnerSub;

/* Owner object passed to SFX behavior step/init callbacks (matrix at +0x30). */
typedef struct EnbSfxBehaviorOwner {
    u8 reserved_00[0x30];
    const EnbMat44 *mat_30;
    EnbSfxBehaviorOwnerSub *sub_34;
} EnbSfxBehaviorOwner;

/* SFX emitter target state updated by behavior & kinematics (0x3C bytes on PS2). */
typedef struct EnbSfxMotionState {
    u8 reserved_00[0x10];
    EnbVec4f pos_10;
    u8 reserved_20[0x10];
    f32 rot_x_30;
    f32 rot_y_34;
    f32 rot_z_38;
} EnbSfxMotionState;

/* SFX behavior & kinematics controller (0x60 bytes on PS2). */
typedef struct EnbSfxBehaviorState {
    const void *vtable;                /* +0x00 */
    f32 speed_scale_04;                /* +0x04 */
    f32 gravity_08;                    /* +0x08 */
    f32 vel_y_0c;                      /* +0x0C */
    EnbVec4f vel_or_pos_10;            /* +0x10..+0x1F */
    f32 timer_or_rot_x_20;             /* +0x20 */
    const void *sub_vt_24;             /* +0x24 */
    EnbSfxKinematicsChild **children_28; /* +0x28 */
    s32 child_count_2c;                /* +0x2C */
    s32 child_cap_30;                  /* +0x30 */
    u8 slot_34[0x08];                  /* +0x34..+0x3B */
    const void *node_a_vt_3c;          /* +0x3C */
    void *node_a_target_40;            /* +0x40 */
    u32 node_a_param_44;               /* +0x44 */
    const void *node_b_vt_48;          /* +0x48 */
    void *node_b_target_4c;            /* +0x4C */
    u32 node_b_param_50;               /* +0x50 */
    u8 reserved_54[0x0C];              /* +0x54..+0x5F */
} EnbSfxBehaviorState;

/* General/spin SFX behavior state (0x40..0x60 bytes on PS2). */
typedef struct EnbSfxSpinBehavior {
    const void *vtable;                /* +0x00 */
    u8 reserved_04[0x0C];              /* +0x04..+0x0F */
    EnbVec4f local_pos_10;             /* +0x10..+0x1F */
    f32 rot_x_or_rate_20;              /* +0x20 */
    f32 rot_y_24;                      /* +0x24 */
    const EnbMat44 *parent_mat_28;     /* +0x28 */
} EnbSfxSpinBehavior;

#endif /* ENB_SWG_C3_RENDER_SFX_TYPES_DEFINED */

void *EnbSfxBehavior_Construct(void *behavior_raw, s16 arena_reg);
void EnbSfxEmitter_StepKinematics(void *em_raw, void *target_raw, f32 dt);
void EnbSfxAttachParentBehavior_Step(void *beh_raw, void *state_raw, void *owner_raw);
f32 *EnbMath_AccumWrapAnglePi(f32 *angle_ptr, f32 delta);
EnbVec2f *EnbMath_StoreVec2fPtrs(EnbVec2f *out, const f32 *px, const f32 *py);
f32 EnbMath_MatrixYawWrapPi(const EnbMat44 *mat);
f32 EnbMath_MatrixPitchWrapPi(const EnbMat44 *mat);
void EnbMath_TransformPoint3(EnbVec4f *out, const EnbMat44 *mat, const EnbVec4f *vec);
void EnbSfxGeneralBehavior_Step(void *beh_raw, void *state_raw, f32 dt);
s32 EnbSfxGeneralBehavior_Init(void *beh_raw, void *state_raw, const void *owner_raw);
void EnbSfxNoMoveBehavior_NoOp(void);
s32 EnbSfxNoMoveBehavior_Step(void *unused_raw, void *state_raw, const void *owner_raw);
void *EnbSfxBehavior_CreateByType(const void *kind_obj_raw);

#endif /* RENDER_SFX_EMITTER_MOTION_H */
