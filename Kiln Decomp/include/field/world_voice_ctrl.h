#ifndef ENB_FIELD_WORLD_VOICE_CTRL_H
#define ENB_FIELD_WORLD_VOICE_CTRL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbWorldVoiceActorVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);           /* +0x08 */
    s32 (*load_arg)(void *self, void *arg);                  /* +0x0C */
    s32 (*send_msg)(void *self, s32 target, u32 msg_id, s32 arg_a, s32 arg_b); /* +0x10 */
} EnbWorldVoiceActorVtable;

typedef struct EnbWorldVoiceUnitVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);           /* +0x08 */
    void (*bind_arg)(void *self, void *arg);                 /* +0x0C */
    void (*reset)(void *self);                               /* +0x10 */
} EnbWorldVoiceUnitVtable;

typedef struct EnbWorldVoiceUnitHost {
    const EnbWorldVoiceUnitVtable *vtable;
} EnbWorldVoiceUnitHost;

typedef struct EnbWorldVoiceActorHost {
    const EnbWorldVoiceActorVtable *vtable;
} EnbWorldVoiceActorHost;

typedef struct EnbWorldVoiceRelayVtable {
    u32 reserved_00[4];
    s32 (*dispatch_check)(void *self);                       /* +0x10 */
    u32 reserved_14[21];
    void (*step_frame)(void *self, f32 dt);                  /* +0x68 */
} EnbWorldVoiceRelayVtable;

typedef struct EnbWorldVoiceRelayHost {
    const EnbWorldVoiceRelayVtable *vtable;
} EnbWorldVoiceRelayHost;

typedef struct EnbWorldVoiceCameraVtable {
    u32 reserved_00[3];
    void *(*query_target)(void *self, void *voice_sub);      /* +0x0C */
} EnbWorldVoiceCameraVtable;

typedef struct EnbWorldVoiceCameraHost {
    const EnbWorldVoiceCameraVtable *vtable;
} EnbWorldVoiceCameraHost;

typedef struct EnbWorldVoiceModeVtable {
    u32 reserved_00[9];
    s32 (*get_mode_id)(void *self);                          /* +0x24 */
    u32 reserved_28[2];
    s32 (*is_mode_blocked)(void *self);                      /* +0x30 */
} EnbWorldVoiceModeVtable;

typedef struct EnbWorldVoiceModeHost {
    const EnbWorldVoiceModeVtable *vtable;
} EnbWorldVoiceModeHost;

typedef struct EnbWorldVoiceFilterNode {
    const void *vtable;                                      /* +0x00 */
    void *owner_node;                                        /* +0x04 */
    u8 filter_state[0xD0];                                   /* +0x08 */
    u8 link_cursor[0x10];                                    /* +0xD8 */
    void *node_owner;                                        /* +0xE8 */
    void *actor_proxy;                                       /* +0xEC */
} EnbWorldVoiceFilterNode;

typedef struct EnbWorldVoiceEnvParams24 {
    u8 reserved_00[0x30];                                    /* +0x00 */
    f32 ray_dist;                                            /* +0x30 */
    u8 reserved_34[0x1C];                                    /* +0x34 */
    f32 cam_eye_drop;                                        /* +0x50 */
    f32 view_dist;                                           /* +0x54 */
    u32 reserved_58;                                         /* +0x58 */
    f32 forward_scale;                                       /* +0x5C */
} EnbWorldVoiceEnvParams24;

typedef struct EnbWorldVoiceEnvParams64 {
    u8 reserved_00[0x0C];                                    /* +0x00 */
    f32 yaw_sync_param;                                      /* +0x0C */
} EnbWorldVoiceEnvParams64;

typedef struct EnbWorldVoiceEnvParams74 {
    u8 reserved_00[0x18];                                    /* +0x00 */
    f32 blend_weight;                                        /* +0x18 */
    u8 reserved_1c[0x18];                                    /* +0x1C */
    f32 env_scale;                                           /* +0x34 */
} EnbWorldVoiceEnvParams74;

typedef struct EnbWorldVoiceEnvView {
    u8 reserved_00[0x24];                                    /* +0x00 */
    const EnbWorldVoiceEnvParams24 *params_cam;              /* +0x24 */
    u8 reserved_28[0x3C];                                    /* +0x28 */
    const EnbWorldVoiceEnvParams64 *params_yaw;              /* +0x64 */
    u8 reserved_68[0x0C];                                    /* +0x68 */
    const EnbWorldVoiceEnvParams74 *params_blend;            /* +0x74 */
} EnbWorldVoiceEnvView;

typedef struct EnbWorldVoiceRenderBody {
    const void *vtable;                                      /* +0x00 (+0x80) */
    const void *draw_sub_vtable;                             /* +0x04 (+0x84) */
    const EnbWorldVoiceUnitVtable *archive_vtable;           /* +0x08 (+0x88) */
    u8 archive_body[0x34];                                   /* +0x0C (+0x8C) */
    void *sound_cfg;                                         /* +0x40 (+0xC0) */
    u8 model_slots[0x930];                                   /* +0x44 (+0xC4) */
    const EnbWorldVoiceUnitVtable *item_vtable;              /* +0x974 (+0x9F4) */
    void *model_res;                                         /* +0x978 (+0x9F8) */
    s32 mat_count;                                           /* +0x97C (+0x9FC) */
    EnbMat44 *mat_buf;                                       /* +0x980 (+0xA00) */
    u8 tail_984[0x08];                                       /* +0x984 (+0xA04) */
} EnbWorldVoiceRenderBody;

typedef struct EnbWorldVoiceModelBind {
    const void *vtable;                                      /* +0x00 (+0xA80) */
    u8 reserved_04[0x54];                                    /* +0x04 (+0xA84) */
    const void *sub_vtable;                                  /* +0x58 (+0xAD8) */
    f32 bind_scale;                                          /* +0x5C (+0xADC) */
    u8 tail_60[0x10];                                        /* +0x60 (+0xAE0) */
} EnbWorldVoiceModelBind;

typedef struct EnbWorldVoiceActorCore {
    const EnbWorldVoiceActorVtable *vtable;                  /* +0x00 (+0xAF0) */
    u8 state_04[0x9F0];                                      /* +0x04 (+0xAF4) */
    void *mode_ctrl;                                         /* +0x9F4 (+0x14E4) */
    u8 tail_9f8[0x18];                                       /* +0x9F8 (+0x14E8) */
} EnbWorldVoiceActorCore;

typedef struct EnbWorldVoicePoseState {
    u8 reserved_00[0x60];                                    /* +0x00 (+0x1500) */
    EnbVec3f spawn_dir;                                      /* +0x60 (+0x1560) */
    u32 pad_6c;                                              /* +0x6C (+0x156C) */
    EnbVec3f eye_base;                                       /* +0x70 (+0x1570) */
    u32 pad_7c;                                              /* +0x7C (+0x157C) */
    u8 reserved_80[0x20];                                    /* +0x80 (+0x1580) */
    EnbVec4f light_bounds;                                   /* +0xA0 (+0x15A0) */
    f32 light_scale_xz;                                      /* +0xB0 (+0x15B0) */
    f32 light_scale_y;                                       /* +0xB4 (+0x15B4) */
    u8 reserved_b8[0x34];                                    /* +0xB8 (+0x15B8) */
    u8 state_flags;                                          /* +0xEC (+0x15EC) */
    u8 pad_ed[0x17];                                         /* +0xED (+0x15ED) */
    u8 pose_slot[0x28];                                      /* +0x104 (+0x1604) */
    f32 view_pitch;                                          /* +0x12C (+0x162C) */
    f32 view_yaw;                                            /* +0x130 (+0x1630) */
    u8 tail_134[0x5C];                                       /* +0x134 (+0x1634) */
} EnbWorldVoicePoseState;

typedef struct EnbWorldVoiceExtraUnit {
    const void *vtable;                                      /* +0x00 (+0x1690) */
    const EnbWorldVoiceUnitVtable *archive_vtable;           /* +0x04 (+0x1694) */
    u8 archive_body[0x96C];                                  /* +0x08 (+0x1698) */
    void *sub_obj_a;                                         /* +0x970 (+0x2000) */
    void *sub_obj_b;                                         /* +0x974 (+0x2004) */
    f32 cam_pitch;                                           /* +0x978 (+0x2008) */
    f32 cam_yaw;                                             /* +0x97C (+0x200C) */
    u32 reserved_980;                                        /* +0x980 (+0x2010) */
    const EnbWorldVoiceUnitVtable *shader_vtable;            /* +0x984 (+0x2014) */
    u8 shader_body[0x14];                                    /* +0x988 (+0x2018) */
    s32 emitter_flag;                                        /* +0x99C (+0x202C) */
    s32 emitter_handle;                                      /* +0x9A0 (+0x2030) */
    EnbGhostSoundRefHandle ref_handle;                       /* +0x9A4 (+0x2034) */
    u8 tail_9b4[0x9C];                                       /* +0x9B4 (+0x2044) */
} EnbWorldVoiceExtraUnit;

typedef struct EnbWorldVoiceModelPos {
    u8 reserved_00[0x20];                                    /* +0x00 */
    EnbVec3f forward_dir;                                    /* +0x20 */
    u32 pad_2c;                                              /* +0x2C */
    EnbVec3f model_pos;                                      /* +0x30 */
    u8 reserved_3c[0x484];                                   /* +0x3C */
    EnbMat44 cam_mtx_4c0;                                    /* +0x4C0 */
    EnbVec4f cam_target_4f0;                                 /* +0x4F0 */
} EnbWorldVoiceModelPos;

typedef struct EnbWorldVoiceCamCtrl {
    const void *vtable;                                      /* +0x00 */
    s32 cam_state_04;                                        /* +0x04 */
    u32 reserved_08;                                         /* +0x08 */
    f32 cam_blend_0c;                                        /* +0x0C */
    u8 reserved_10[0x20];                                    /* +0x10 */
    EnbSpanFrustumState frustum_30;                          /* +0x30 */
    u8 tail_200[0x30];                                       /* +0x200 */
} EnbWorldVoiceCamCtrl;

typedef struct EnbWorldVoiceCamInputState {
    u32 cam_state;                                           /* +0x00 */
    f32 cam_blend;                                           /* +0x04 */
} EnbWorldVoiceCamInputState;

typedef struct EnbWorldVoicePadSample {
    f32 stick_lx;                                            /* +0x00 */
    f32 stick_ly;                                            /* +0x04 */
    f32 stick_rx;                                            /* +0x08 */
    f32 stick_ry;                                            /* +0x0C */
    f32 trigger_a;                                           /* +0x10 */
    f32 trigger_b;                                           /* +0x14 */
    u8 button_bits;                                          /* +0x18 */
    u8 pad_19[7];                                            /* +0x19 */
} EnbWorldVoicePadSample;

typedef struct EnbWorldVoiceCtrlObj {
    const void *vtable;                                      /* +0x00 */
    u8 head_04[0x08];                                        /* +0x04 */
    void *type_desc;                                         /* +0x0C */
    EnbGhostSceneState *bound_scene;                         /* +0x10 */
    u8 link_14[0x08];                                        /* +0x14 */
    u8 cb_iter_active;                                       /* +0x1C */
    u8 pad_1d[3];                                            /* +0x1D */
    const void *cb_vtable;                                   /* +0x20 */
    void **cb_array;                                         /* +0x24 */
    s32 cb_count;                                            /* +0x28 */
    s32 cb_cap;                                              /* +0x2C */
    u8 head_30[0x40];                                        /* +0x30 */
    void *relay_obj;                                         /* +0x70 */
    u8 pad_74[0x0C];                                         /* +0x74 */
    EnbWorldVoiceRenderBody render_body;                     /* +0x80 */
    void *tex_ctrl;                                          /* +0xA0C */
    s32 anim_active;                                         /* +0xA10 */
    EnbAnimCtrl anim_ctrl;                                   /* +0xA14 */
    f32 anim_speed;                                          /* +0xA40 */
    u32 shadow_caster[3];                                    /* +0xA44 */
    u8 render_unit[0x30];                                    /* +0xA50 */
    EnbWorldVoiceModelBind model_bind;                       /* +0xA80 */
    EnbWorldVoiceActorCore actor_core;                       /* +0xAF0 */
    EnbWorldVoicePoseState pose_state;                       /* +0x1500 */
    EnbWorldVoiceExtraUnit extra_unit;                       /* +0x1690 */
    EnbGhostSoundSlot *sound_slots;                          /* +0x20E0 */
    s32 sound_slot_count;                                    /* +0x20E4 */
    u8 sound_owned;                                          /* +0x20E8 */
    u8 pad_20e9[7];                                          /* +0x20E9 */
    EnbVec4f voice_cue_pos;                                  /* +0x20F0 */
    u8 voice_cue_id;                                         /* +0x2100 */
    u8 pad_2101[3];                                          /* +0x2101 */
    f32 voice_cue_timer;                                     /* +0x2104 */
    f32 voice_cue_weight;                                    /* +0x2108 */
    f32 voice_cue_limit;                                     /* +0x210C */
    EnbWorldVoicePoseState *pose_owner;                      /* +0x2110 */
    s32 voice_state;                                         /* +0x2114 */
    u8 pad_2118[0x08];                                       /* +0x2118 */
    EnbVec4f los_hit_pos;                                    /* +0x2120 */
    void *los_hit_obj;                                       /* +0x2130 */
    u8 los_hit_flag;                                         /* +0x2134 */
    u8 ctrl_lock;                                            /* +0x2135 */
    u8 pad_2136[2];                                          /* +0x2136 */
    EnbWorldVoiceCamCtrl *cam_ctrl_obj;                      /* +0x2138 */
    u8 cam_input[0x0C];                                      /* +0x213C */
    EnbWorldVoiceCamInputState *spawn_state;                 /* +0x2148 */
    u32 tail_pad_214c;                                       /* +0x214C */
} EnbWorldVoiceCtrlObj;

/* 0x0020B1D0 */
void *EnbWorldVoiceSub_ConstructNode(void *self_raw, void *owner_raw);
/* 0x0020B240 */
const char *EnbWorldVoiceNode_GetTypeName(void);
/* 0x0020B250 */
s32 EnbWorldVoiceSub_StepControl(void *sub_raw);
/* 0x0020B270 */
s32 EnbWorldVoiceSub_SyncYawFromEnv(void *sub_raw);
/* 0x0020B2B0 */
s32 EnbWorldVoiceSub_UpdateWeight(void *sub_raw, s32 flag);
/* 0x0020B300 */
s32 EnbWorldVoiceSub_NotifyEnter(void *sub_raw);
/* 0x0020B340 */
s32 EnbWorldVoiceSub_NotifyMsg(void *sub_raw, s32 msg_arg);
/* 0x0020B380 */
void EnbWorld_SamplePadInput(void *out_input, void *world_sub);
/* 0x0020B4A0 */
s32 EnbFieldEntity_IsActiveReady(void *entity);
/* 0x0020B4B0 */
void EnbWorldVoiceSub_UpdateWorldPose(void *sub_raw);
/* 0x0020B4C0 */
void EnbWorldVoiceSub_ResetState(void *sub_raw, void *pos_arg, const f32 *angle_ptr);
/* 0x0020B520 */
void EnbWorldVoiceSub_ComputeViewRay(EnbVec4f *out_vecs2, void *sub_raw, f32 eye_drop);
/* 0x0020B7E0 */
void EnbWorldVoiceSub_EnterScene(void *sub_raw, void *scene_raw);
/* 0x0020B860 */
void EnbWorldVoiceSub_SpawnAtFacing(void *sub_raw, void *scene_raw);
/* 0x0020B970 */
s32 EnbWorldVoiceSub_DispatchRelay(void *sub_raw, s32 a1, s32 a2, s32 a3, s32 a4);
/* 0x0020BA00 */
void *EnbWorldVoiceSub_GetRelay70(void *sub_raw);
/* 0x0020BA10 */
void EnbWorldVoiceSub_TriggerCue(void *voice_sub, s32 cue_id, f32 param);
/* 0x0020BA70 */
void EnbWorldVoiceSub_ApplyEnv(void *voice_sub, void *env_args);
/* 0x0020BAA0 */
void EnbWorldVoiceSub_PushEchoPos(void *voice_sub, const void *pos_vec);
/* 0x0020BAB0 */
void EnbWorld_SetControlLock(void *world_sub, s32 lock_flag);
/* 0x0020BAC0 */
void EnbWorldVoiceSub_InvokeCallbacks(void *sub_raw, f32 dt);
/* 0x0020BC00 */
void EnbWorldVoiceSub_GetEntranceRay(EnbVec4f *out_vecs2, void *sub_raw, f32 scale);
/* 0x0020BD20 */
void EnbMapObj_GetEntranceTransform(EnbMat44 *out_mat, void *world_sub);
/* 0x0020BFA0 */
void EnbWorldVoiceSub_RenderStep(void *sub_raw, void *draw_target, void *camera_obj);

#endif /* ENB_FIELD_WORLD_VOICE_CTRL_H */
