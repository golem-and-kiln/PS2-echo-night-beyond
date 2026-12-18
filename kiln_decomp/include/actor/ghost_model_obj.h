#ifndef ENB_ACTOR_GHOST_MODEL_OBJ_H
#define ENB_ACTOR_GHOST_MODEL_OBJ_H

#include "common.h"
#include "types/all_types.h"

/* Ghost model object lifecycle, action dispatch, sight query, and transform submission (0x00233250, 0x00233350..0x00233FC0). */

typedef struct EnbGhostModelActorVtable {
    u32 reserved_00[16];
    const EnbMat44 *(*get_matrix_40)(void *actor_raw);
    const char *(*get_name_44)(void *actor_raw);
    u32 reserved_48;
    s32 (*get_slot_id_4c)(void *actor_raw);
} EnbGhostModelActorVtable;

typedef struct EnbGhostModelRadiusCfg {
    f32 body_radius;
    f32 half_height;
    u8 reserved_08[0x34];
    f32 fov_rad;
    f32 max_range;
} EnbGhostModelRadiusCfg;

typedef struct EnbGhostModelAnimCtrlObj {
    u32 vtable;
    EnbAnimCtrl ctrl;
    u32 reserved_after_ctrl[2];
    const EnbMi2AniFile *ani_file;
} EnbGhostModelAnimCtrlObj;

typedef struct EnbGhostModelAnimCtrlMatView {
    u32 reserved_00[2];
    EnbMat44 *matrices;
    u32 matrix_count;
} EnbGhostModelAnimCtrlMatView;

typedef struct EnbGhostModelActorObj {
    const EnbGhostModelActorVtable *vtable; /* +0x000 */
    u8 reserved_04[0x0C];                   /* +0x004 */
    void *scene_ref;                        /* +0x010 */
    u8 reserved_14[0x28];                   /* +0x014 */
    const EnbGhostModelRadiusCfg *sight_cfg;/* +0x03C */
    u32 reserved_40;                        /* +0x040 */
    const EnbGhostModelRadiusCfg *radius_44;/* +0x044 */
    u8 reserved_48[0x08];                   /* +0x048 */
    EnbGhostMatrixNode node_50;             /* +0x050 */
    u8 reserved_d8[0x14];                   /* +0x0D8 */
    EnbGhostModelAnimCtrlObj *anim_ctrl_obj;/* +0x0EC */
    void *hud_msg_slot;                     /* +0x0F0 */
    u8 reserved_f4[0x0C];                   /* +0x0F4 */
    EnbGhostMatrixNode matrix_node_100;     /* +0x100 */
    u8 reserved_188[0x20];                  /* +0x188 */
    u8 subsys_group_1a8[0x20];              /* +0x1A8 */
} EnbGhostModelActorObj;

typedef struct EnbGhostModelActorPosView {
    u8 reserved_00[0x170];
    EnbVec3f pos_170;
} EnbGhostModelActorPosView;

typedef struct EnbGhostModelSlotView {
    u8 reserved_00[0x10];
    u32 group_id;
} EnbGhostModelSlotView;

typedef struct EnbGhostModelObjVtable {
    u32 reserved_00[38];
    void (*on_post_step)(void *model_obj);
} EnbGhostModelObjVtable;

typedef struct EnbGhostAnimSyncDispatchVtable {
    u32 reserved_00[4];
    s32 (*dispatch_msg)(void *target_raw, s32 a1, s32 a2, s32 a3, s32 a4);
} EnbGhostAnimSyncDispatchVtable;

typedef struct EnbGhostAnimSyncObjView {
    u8 reserved_00[0x2C];
    void *dispatch_target;
} EnbGhostAnimSyncObjView;

typedef struct EnbGhostAnimSyncDispatchObj {
    const EnbGhostAnimSyncDispatchVtable *vtable;
} EnbGhostAnimSyncDispatchObj;

typedef struct EnbGhostModelObj {
    const EnbGhostModelObjVtable *vtable;   /* +0x000 */
    const EnbGhostModelSlotView *slot_04;   /* +0x004 */
    u8 reserved_08[0xE4];                   /* +0x008 */
    EnbGhostModelActorObj *actor_owner;     /* +0x0EC */
    u8 reserved_f0[0x54];                   /* +0x0F0 */
    void *action_host;                      /* +0x144 */
    EnbGhostAnimSyncObjView *anim_sync;     /* +0x148 */
    u32 reserved_14c;                       /* +0x14C */
    void *judge_disp;                       /* +0x150 */
} EnbGhostModelObj;

typedef struct EnbGhostModelActionMsg {
    u32 reserved_00[3];
    s32 action_id;
    s32 action_param;
} EnbGhostModelActionMsg;

typedef struct EnbGhostModelDocHolder {
    u32 reserved_00;
    EnbDocCore doc_core;
} EnbGhostModelDocHolder;

typedef struct EnbGhostWorldInstanceView {
    u8 reserved_00[0x10];
    u32 player_marker_10;
    u8 reserved_14[0x156C];
    EnbVec3f player_pos_1580;
    u8 reserved_158c[0xD64];
    EnbGhostModelDocHolder *doc_holder;
} EnbGhostWorldInstanceView;

typedef struct EnbGhostWorldPlayerView {
    u8 reserved_00[0x10];
    u32 group_id;
    u8 reserved_14[0x155C];
    EnbVec3f player_pos;
} EnbGhostWorldPlayerView;

typedef struct EnbGhostModelTableEntry {
    s32 key_00;
    s32 clip_id_04;
    u32 reserved_08;
    s32 cmp_0c;
    s32 cmp_10;
    u32 reserved_14[3];
} EnbGhostModelTableEntry;

typedef struct EnbGhostModelTableRange {
    const EnbGhostModelTableEntry *begin;
    const EnbGhostModelTableEntry *end;
} EnbGhostModelTableRange;

typedef struct EnbGhostRenderBoundsPacket {
    const void *vtable;
    void *scene_ref;
    u32 reserved_08[2];
    EnbVec4f vec_10;
    EnbVec4f vec_20;
} EnbGhostRenderBoundsPacket;

typedef struct EnbGhostEnvCamRadius {
    u8 reserved_00[0x28];
    f32 cam_radius;
} EnbGhostEnvCamRadius;

typedef struct EnbGhostEnvViewCam {
    u8 reserved_00[0x24];
    const EnbGhostEnvCamRadius *cam_slot;
} EnbGhostEnvViewCam;

typedef struct EnbGhostModelEnvRootView {
    u32 header_word;
    const EnbGhostEnvViewCam *env_view;
} EnbGhostModelEnvRootView;

void *EnbGhostModelObj_Destroy(void *model_obj, s16 delete_flag);
void EnbGhostModelObj_HandleActionMsg(void *model_obj, const void *msg_raw);
s32 EnbGhostModelObj_PlaySceneMotion(void *model_obj);
void *EnbGhostModelObj_StartTrackClipWithNode(
    void *player_raw,
    const void *motion_ref_raw,
    s32 node_index,
    f32 start_frame,
    f32 end_frame,
    u8 loop_flag);
void EnbGhostModelObj_TriggerActionPair(void *model_obj, s32 action_a, s32 action_b);
void EnbGhostModelObj_TriggerAction(void *model_obj);
void EnbGhostModelObj_OnEvent99(void *model_obj);
void EnbGhostModelObj_SetLookTarget(void *model_obj, const void *target_raw);
void EnbGhostModelObj_HandleActionTable(void *model_obj, const void *table_raw, const void *pos_raw);
void EnbGhostModelObj_StartWalk(void *model_obj, u32 word_a, u32 word_b, u32 word_c);
void EnbGhostModelObj_RequestAnimMove(void *model_obj, s32 clip_id);
void EnbGhostModelObj_RequestWait(void *model_obj, s32 clip_id);
void EnbGhostModelObj_SyncHostMatrixFromOwner(void *model_obj);
void EnbGhostModel_SubmitTransform(void *model_obj, const EnbGhostRenderMatrixPair *mat_pair);
void *EnbGhostModelObj_GetAnimCtrlObj(const void *model_obj);
void EnbGhostModelObj_AttachOwnerMatrixParent(void *model_obj, EnbGhostMatrixNode *parent);
void *EnbGhostModelObj_FindAttachedTarget(const void *model_obj, s32 bit_index);
void *EnbGhostModelObj_GetSkinMatrixAt(const void *model_obj, u32 index);
void *EnbGhostModelObj_GetSkinWorkAt140(void *model_obj);
s32 EnbGhostModelObj_IsPlayerInSightCone(void *model_obj);
void *EnbGhostModelObj_GetHudSlot(const void *model_obj);
s32 EnbGhostModelObj_IsActionClipFinished(const void *model_obj, s32 clip_id);
void EnbGhostModelObj_ForcePlayActionClip(void *model_obj, s32 clip_id);
void EnbGhostModelObj_NotifyRenderBounds(void *model_obj);
void EnbGhostModelObj_CopySkinMatrices(void *model_obj, const EnbMat44 *src_matrices, s32 max_count);
s32 EnbGhostModelObj_DispatchNodeDestroyOrMsg(void *model_obj, s32 a1, s32 a2, s32 a3, s32 a4);
void EnbGhostModelObj_Step(void *model_obj, f32 dt);

#endif /* ENB_ACTOR_GHOST_MODEL_OBJ_H */
