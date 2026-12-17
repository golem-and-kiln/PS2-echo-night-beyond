#ifndef FIELD_MAP_OBJ_VTABLE_OPS_H
#define FIELD_MAP_OBJ_VTABLE_OPS_H

#include "common.h"
#include "types/all_types.h"
#include "field/map_obj_script_ops.h"

typedef struct EnbMapObjAnimOwner {
    u32 pad_00;                         /* +0x00 */
    u8 *actor_bytes;                    /* +0x04 */
} EnbMapObjAnimOwner;

typedef struct EnbMapObjScriptHost {
    u32 pad_00[2];                      /* +0x00 */
    EnbMapObjAnimOwner *owner;          /* +0x08 */
} EnbMapObjScriptHost;

typedef struct EnbMapObjNodeVtable {
    u32 reserved_00[5];                                  /* +0x00..+0x13 */
    void (*update_world)(void *node_raw, const EnbMat44 *parent_mtx); /* +0x14 */
} EnbMapObjNodeVtable;

typedef struct EnbMapObjCtrlHost {
    const void *vtable;                 /* +0x00 */
    EnbMapObjActorCore *actor_04;       /* +0x04 */
    u8 pad_08[0x24];                    /* +0x08 */
    const EnbMapObjNodeVtable *node_vt_2c; /* +0x2C */
    u8 pad_30[0x24];                    /* +0x30 */
    u8 pose_owner_54[0x18];             /* +0x54 */
    void *pose_child_6c;                /* +0x6C */
    u8 pad_70[0x60];                    /* +0x70 */
    EnbMat44 mat_d0;                    /* +0xD0 */
    u8 pad_110[0x18];                   /* +0x110..+0xD7? wait: e8 is at +0xE8 inside 0xD0.. */
} EnbMapObjCtrlHost;

typedef struct EnbMapObjCtrlNode {
    const void *vtable;                 /* +0x00 */
    EnbMapObjActorCore *actor_04;       /* +0x04 */
    u8 pad_08[0x24];                    /* +0x08 */
    const EnbMapObjNodeVtable *node_vt_2c; /* +0x2C */
    u8 pad_30[0x24];                    /* +0x30 */
    u8 pose_owner_54[0x18];             /* +0x54 */
    void *pose_child_6c;                /* +0x6C */
    u8 pad_70[0x60];                    /* +0x70 */
    u8 mat_d0_pad[0x18];                /* +0xD0..+0xE7 */
    void *audio_adapter_e8;             /* +0xE8 */
} EnbMapObjCtrlNode;

typedef struct EnbMapObjSceneVtable {
    u32 reserved_00[0x11];                               /* +0x00..+0x43 */
    const char *(*get_debug_name)(void *obj_raw);        /* +0x44 */
} EnbMapObjSceneVtable;

typedef struct EnbMapObjSceneObj {
    const EnbMapObjSceneVtable *vtable; /* +0x00 */
    void *actor_04;                     /* +0x04 */
    u8 filter_obj_08[0xD0];             /* +0x08 */
    u8 link_cursor_d8[0x28];            /* +0xD8 */
    EnbVec3f debug_pos_100;             /* +0x100 */
} EnbMapObjSceneObj;

s32 EnbMapObjScript_IsClipFinished(void *script_raw, s32 clip_id);
void EnbMapObjScript_UpdateDoorVis(void *script_raw, void *view_obj, s32 hide_flag);
s32 EnbMapObjScript_PlayClipBlend(void *script_raw, s32 clip_id, f32 blend_ratio, f32 speed_scale);
s32 EnbMapObjScript_PlayDefaultClip(void *script_raw, s32 clip_id);
void EnbMapObjCtrl_DispatchMsg(void *ctrl_raw, const u32 *cmd_word_ptr);
void EnbMapObjOwner_CopyMatrices(void *owner_raw, const EnbMat44 *src_matrices, s32 max_count);
s32 EnbMapObjOwner_IsClipFinished(void *owner_raw, s32 clip_id);
s32 EnbMapObjOwner_PlayDefaultClip(void *owner_raw, s32 clip_id);
s32 EnbMapObjOwner_IsAnimGroupFinished(void *owner_raw, s32 part_id);
void EnbMapObjOwner_PlayAnimGroupClip(void *owner_raw, s32 part_id, f32 blend_ratio, f32 speed_scale);
void EnbMapObjOwner_PlayAnimGroupDelayed(void *owner_raw, s32 part_id, s32 delay_frames);
void *EnbMapObjOwner_GetAnimData(void *owner_raw);
void EnbMapObjOwner_AttachMatrixParent(void *owner_raw, void *parent_raw);
void *EnbMapObjOwner_FindAttachedTarget(void *owner_raw, s32 bit_index);
void *EnbMapObjOwner_GetPartMatrix(void *owner_raw, u32 part_index);
void *EnbMapObjOwner_GetWorldMatrix(void *owner_raw);
void EnbMapObjSceneObj_UpdateFilter(void *obj_raw, f32 dt);
void EnbMapObjCtrl_AttachEntranceScript(void *ctrl_raw);
void *EnbMapObjSceneObj_Construct(void *obj_raw, void *actor_raw);
void EnbMapObjSceneObj_DrawDebugText(void *obj_raw, s32 col_x, s32 row_y);
void EnbMapObjCtrl_UpdateWorldPose(void *ctrl_raw);

#endif /* FIELD_MAP_OBJ_VTABLE_OPS_H */
