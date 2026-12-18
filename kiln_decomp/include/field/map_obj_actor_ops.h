#ifndef ENB_FIELD_MAP_OBJ_ACTOR_OPS_H
#define ENB_FIELD_MAP_OBJ_ACTOR_OPS_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local actor/vtable layouts (internal to map_obj_actor_ops.c). */

typedef s32 (*EnbMapObjSlot5cFn)(void *self);
typedef s32 (*EnbMapObjDispatchFn)(void *self, void *query_arg, void *query_out);
typedef s32 (*EnbMapObjRaycastFn)(void *self, void *out_hit, const void *ray_or_seg);

typedef struct EnbMapObjOpsVtable {
    u32 reserved_00[7];
    EnbMapObjRaycastFn raycast_slot1c;
    EnbMapObjDispatchFn dispatch_slot20;
    EnbMapObjDispatchFn dispatch_slot24;
    u32 reserved_28[13];
    EnbMapObjSlot5cFn can_dispatch_slot5c;
} EnbMapObjOpsVtable;

typedef struct EnbMapObjOpsCtrlData {
    s32 active_flag;
    u8 reserved_04[0x5C];
    s32 query_state;
    u32 slot_mask;
    u8 reserved_68[0x08];
    f32 min_angle;
    f32 max_angle;
    f32 max_range;
    f32 max_ratio;
    f32 radius;
    f32 half_height;
    u8 reserved_88[0x08];
    EnbVec4f offset;
} EnbMapObjOpsCtrlData;

typedef struct EnbMapObjUnitSlot {
    u32 reserved_2c;
    u8 *unit_obj_30;
} EnbMapObjUnitSlot;

typedef struct EnbMapObjActor {
    const EnbMapObjOpsVtable *vtable;
    u8 payload_04[4];
    u8 state_flags_08;
    u8 reserved_09[0x0F];
    EnbMapObjOpsCtrlData *ctrl;
    s32 slot_state_1c;
    u8 light_pool_slot_20[0x0C];
    union {
        EnbModelMatrixRenderSlot mat_slot;
        EnbMapObjUnitSlot unit_view;
    };
    u8 reserved_48[0x28];
    void *light_list_70;
    u8 reserved_74[0x1C];
    EnbMat44 local_mat_90;
    EnbMat44 world_mat_d0;
    u32 dirty_110;
    u8 reserved_114[0x0C];
    struct EnbMapObjActor *sub_120;
    u8 payload_124[0x24];
    u8 payload_148[0x04];
} EnbMapObjActor;

typedef struct EnbMapObjRenderUnitView {
    u8 reserved_00[0xB8];
    u8 render_flags_b8[4];
} EnbMapObjRenderUnitView;

typedef struct EnbGhostSubNodeC {
    const void *vtable;
    EnbMapObjActor *actor;
} EnbGhostSubNodeC;

typedef struct EnbGhostSubNodeCPoseInput {
    EnbVec3f pos;
    f32 pos_w;
    EnbVec3f rot;
    f32 rot_w;
} EnbGhostSubNodeCPoseInput;

typedef struct EnbMapObjRenderTargetView {
    u8 reserved_00[0x5D8];
    u32 flags_5d8;
} EnbMapObjRenderTargetView;

typedef struct EnbMapObjRenderCtxView {
    u8 reserved_00[0x60];
    EnbMat44 screen_proj_60;
    EnbMat44 cam_mat_a0;
    u8 reserved_e0[0x40];
    EnbMat44 work_mat_120;
    EnbMat44 work_mat_160;
    u8 zorder_table_190[0x10];
    EnbMat44 work_mat_1a0;
    u8 reserved_1e0[0x08];
    EnbMapObjRenderTargetView *render_target;
    void *light_array;
    void *light_list;
} EnbMapObjRenderCtxView;

typedef struct EnbMapObjVmdBounds {
    u32 reserved_00;
    u32 cull_flag_04;
    f32 min_proj_z_08;
} EnbMapObjVmdBounds;

typedef struct EnbMapObjVmdHeader {
    u8 reserved_00[0x38];
    const EnbMapObjVmdBounds *bounds_38;
} EnbMapObjVmdHeader;

typedef struct EnbMapObjVmdRoot {
    const EnbMapObjVmdHeader *header_00;
} EnbMapObjVmdRoot;

/* Exported functions (using scalar, void *, or include/types headers only). */
s32 EnbMapObjActor_GetStateFlagSlot14(const void *actor_raw);
s32 EnbMapObjActor_GetStateFlagSlot13(const void *actor_raw);
void EnbMapObjActor_ApplyTransform(void *actor_raw, const EnbMat44 *mat);
void EnbMapObjActor_DestroyRenderTargets(void *actor_raw, void *render_ctx);
void EnbMapObjActor_StepRenderTargets(void *actor_raw, void *render_ctx);
s32 EnbMapObjActor_QuerySlotBitState(const void *actor_raw, s32 bit_index);
s32 EnbMapObjActor_DispatchSubSlot24(void *actor_raw, void *query_arg, void *query_out);
s32 EnbMapObjActor_DispatchSubSlot20(void *actor_raw, void *query_arg, void *query_out);
s32 EnbWorld_RaycastSubRegion(void *actor, f32 *out_t, const void *ray_origin, f32 inv_dist);
void *EnbMapObjVec3_Normalize(void *vec_raw);
void *EnbMapObjMat44_GetRow2Ptr(void *mat_raw);
s32 EnbMapObjActor_SweepSubRegion(void *actor_raw, void *out_hit_raw, const void *seg_raw);
s32 EnbMapObjActor_ForwardSubRaycast(void *actor_raw, void *out_hit_raw, const void *seg_raw);
void EnbMapObjActor_ApplyPosRotTransform(void *actor_raw, const void *pose_raw);
void EnbMapObjActor_SubmitModel(void *actor_raw, void *render_ctx);
void EnbMapObjActor_SubmitDrawQueue(void *actor_raw, void *render_ctx);
void EnbGhostSubNodeC_NoOp(void *node_raw);
void EnbGhostSubNodeC_SubmitReflModel(void *node_raw, void *render_ctx);

#endif
