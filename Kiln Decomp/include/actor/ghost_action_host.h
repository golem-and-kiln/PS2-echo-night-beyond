#ifndef ENB_ACTOR_GHOST_ACTION_HOST_H
#define ENB_ACTOR_GHOST_ACTION_HOST_H

#include "common.h"
#include "types/all_types.h"

/* Ghost action host, controller, and aim-track structs (0x002300A0..0x00230980). */

typedef struct EnbGhostActionSubVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self_raw, s16 delete_flag);
    u32 reserved_0c;
    s32 (*on_msg)(void *self_raw, s32 a1, s32 a2, s32 a3, s32 a4);
    void (*step)(void *self_raw, f32 dt);
    void (*init_req)(void *self_raw, void *owner_raw, const void *req_raw);
    void (*update)(void *self_raw, f32 dt);
    const void *(*get_name)(void *self_raw);
    s32 (*can_walk)(void *self_raw, const void *req_raw);
    s32 (*can_fly)(void *self_raw, const void *req_raw);
    s32 (*can_attack)(void *self_raw, const void *req_raw);
} EnbGhostActionSubVtable;

typedef union EnbGhostActionReq {
    struct {
        s32 clip_id;
        EnbVec3f target_pos;
        s32 reserved_10;
    } target;
    struct {
        EnbVec3f target_pos;
        s32 down_clip_id;
        s32 up_clip_id;
    } fly;
    u32 raw_words[5];
} EnbGhostActionReq;

typedef struct EnbGhostLookSubVtable {
    u32 reserved_00[3];
    void (*apply_aim)(void *sub_raw, void *target_raw);
} EnbGhostLookSubVtable;

typedef struct EnbGhostLookSub {
    const EnbGhostLookSubVtable *vtable;
    void *target_obj;
    f32 blend_rate;
} EnbGhostLookSub;

typedef struct EnbGhostLookHost {
    const void *vtable;              /* +0x000 */
    const void *event_vtable_04;     /* +0x004 */
    const void *event_vtable_08;     /* +0x008 */
    void **listener_items;           /* +0x00C */
    s32 listener_count;              /* +0x010 */
    s32 listener_cap;                /* +0x014 */
    void *inline_listeners[4];       /* +0x018 */
    void *owner_actor;               /* +0x028 */
    void *active_action;             /* +0x02C */
    u8 action_storage[0x100];        /* +0x030 */
    s32 cur_action_id;               /* +0x130 */
    s32 next_action_id;              /* +0x134 */
    u8 dirty_flag;                   /* +0x138 */
    u8 pad_139[3];                   /* +0x139 */
    u8 init_block[0x64];             /* +0x13C */
} EnbGhostLookHost;

typedef struct EnbGhostAimDriver {
    const void *vtable;              /* +0x00 */
    void *actor_owner;               /* +0x04 */
    f32 yaw_offset;                  /* +0x08 */
    u8 reserved_0c[0x14];            /* +0x0C */
    EnbVec3f target_pos;             /* +0x20 */
    f32 target_w;                    /* +0x2C */
    void *pos_ref;                   /* +0x30 */
    f32 blend_duration;              /* +0x34 */
    u8 reserved_38[0x28];            /* +0x38 */
    u8 ik_active;                    /* +0x60 */
    u8 pad_61[3];                    /* +0x61 */
    u8 aim_ik[0x18];                 /* +0x64 */
    const void *default_mat;         /* +0x7C */
    void *look_sub_ptr;              /* +0x80 */
    u8 reserved_84[0x0C];            /* +0x84 */
    EnbGhostLookSub look_sub;        /* +0x90 */
    u8 reserved_9c[0x04];            /* +0x9C */
    u8 ik_active_flag;               /* +0xA0 */
    u8 pad_a1[3];                    /* +0xA1 */
    u8 host_aim_ik[0x18];            /* +0xA4 */
    void *host_look_ptr;             /* +0xBC */
    EnbGhostLookSub host_look_sub;   /* +0xC0 */
    u8 reserved_cc[0x04];            /* +0xCC */
    EnbGhostMatrixNode *matrix_node; /* +0xD0 */
} EnbGhostAimDriver;

typedef struct EnbGhostActionHostCtrl {
    const void *vtable;              /* +0x000 */
    void *actor_owner;               /* +0x004 */
    void *vmd_ctrl;                  /* +0x008 */
    EnbMi2TrackPlayer track_player;  /* +0x00C */
    u8 reserved_34[0x0C];            /* +0x034 */
    EnbGhostAimDriver aim_driver;    /* +0x040 */
    s32 cur_clip_id;                 /* +0x114 */
    void *active_action;             /* +0x118 */
    u8 pad_11c[4];                   /* +0x11C */
    u8 action_storage[0x100];        /* +0x120 */
    s32 cur_action_type;             /* +0x220 */
    s32 next_action_type;            /* +0x224 */
    EnbGhostActionReq next_req;      /* +0x228 */
    const void *event_vtable_23c;    /* +0x23C */
    const void *event_vtable_240;    /* +0x240 */
    void **listener_items;           /* +0x244 */
    s32 listener_count;              /* +0x248 */
    s32 listener_cap;                /* +0x24C */
    void *inline_listeners[4];       /* +0x250 */
} EnbGhostActionHostCtrl;

typedef struct EnbGhostActorOwnerView {
    u8 reserved_00[0x10];
    void *scene_ref;                 /* +0x10 */
    u8 reserved_14[0xDC];
    void *hud_msg_slot;              /* +0xF0 */
    u8 reserved_f4[0x1C];
    EnbGhostMatrixNode *matrix_node; /* +0x110 */
} EnbGhostActorOwnerView;

typedef struct EnbGhostVmdCtrlFadeView {
    u8 reserved_00[0x04];
    EnbAnimCtrl anim_ctrl;           /* +0x004 */
    u8 reserved_after_anim[0x08];
    const EnbMi2AniFile *ani_file;   /* +0x02C */
    u8 reserved_30[0x424];
    f32 fade_end;                    /* +0x454 */
    f32 fade_start;                  /* +0x458 */
    f32 fade_duration;               /* +0x45C */
    u32 fade_elapsed;                /* +0x460 */
    f32 fade_current;                /* +0x464 */
} EnbGhostVmdCtrlFadeView;

typedef struct EnbGhostHostEnvCamSlot {
    u8 reserved_00[0x44];
    f32 blend_rate;
    u32 reserved_48[2];
    f32 yaw_offset;
} EnbGhostHostEnvCamSlot;

typedef struct EnbGhostHostEnvView {
    u8 reserved_00[0x24];
    const EnbGhostHostEnvCamSlot *cam_24;
    u8 reserved_28[0x4C];
    const EnbGhostHostEnvCamSlot *timer_74;
} EnbGhostHostEnvView;

typedef struct EnbGhostHostEnvRootView {
    u32 header_word;
    const EnbGhostHostEnvView *env_view;
} EnbGhostHostEnvRootView;

typedef struct EnbGhostHostSceneRefView {
    u8 reserved_00[0x4D74];
    f32 fade_val;
} EnbGhostHostSceneRefView;

typedef struct EnbGhostHostWorldView {
    u8 reserved_00[0x20];
    void *player_scene;
    u8 reserved_24[0x155C];
    EnbVec3f player_pos;
} EnbGhostHostWorldView;

typedef struct EnbGhostHostVmdAnimView {
    u32 reserved_00;
    EnbAnimCtrl anim_ctrl;
} EnbGhostHostVmdAnimView;

typedef struct EnbGhostHostVmdAniPtrView {
    u8 reserved_00[0x2C];
    const EnbMi2AniFile *ani_file;
} EnbGhostHostVmdAniPtrView;

void *EnbGhostLookHost_Cleanup(void *host_raw);
void *EnbGhostLookHost_Construct(void *host_raw, void *actor_raw);
void *EnbGhostActionHostCtrl_GetSceneRef(const void *ctrl_raw);
s32 EnbGhostActionHostCtrl_IsClipFinished(const void *ctrl_raw, s32 clip_id);
s32 EnbGhostActionHostCtrl_PlayClip(void *ctrl_raw, s32 clip_id, s32 notify_slot);
void EnbGhostActionHostCtrl_ForcePlayClip(void *ctrl_raw, s32 clip_id, s32 notify_slot);
void EnbGhostActionHostCtrl_RequestAttack(void *ctrl_raw, s32 clip_id, const void *pos_raw);
s32 EnbGhostActionHostCtrl_CanSelectNone(void *ctrl_raw);
void EnbGhostActionHostCtrl_RequestFly(void *ctrl_raw, s32 down_clip_id, s32 up_clip_id, const void *pos_raw);
s32 EnbGhostActionHostCtrl_CanSelectFly(void *ctrl_raw);
void EnbGhostActionHostCtrl_RequestAnimMove(void *ctrl_raw, s32 clip_id);
void EnbGhostActionHostCtrl_RequestWalk(void *ctrl_raw, s32 clip_id, const void *pos_raw);
s32 EnbGhostActionHostCtrl_CanSelectWalk(void *ctrl_raw);
void EnbGhostAimDriver_Disable(void *driver_raw);
void *EnbGhostLookSub_Construct(void *sub_raw);
s32 EnbGhostAimDriver_Enable(void *driver_raw);
void EnbGhostActionHostCtrl_SetVmdFade(void *ctrl_raw, s32 enable_flag, f32 duration);
void EnbGhostActionHostCtrl_RequestWait(void *ctrl_raw, s32 clip_id);
void EnbGhostActionHostCtrl_RequestBlank(void *ctrl_raw);
s32 EnbGhostActionHostCtrl_BuildTrackPlayer(void *player_out_raw, const void *ctrl_raw, s32 clip_id);
void EnbGhostActionHostCtrl_StartTrackClip(void *player_raw, const void *motion_ref_raw, s32 node_index, u8 loop_flag);
s32 EnbGhostActionHostCtrl_BuildTrackPlayerWithLoop(void *player_out_raw, const void *ctrl_raw, s32 clip_id, u8 loop_flag);

#endif /* ENB_ACTOR_GHOST_ACTION_HOST_H */
