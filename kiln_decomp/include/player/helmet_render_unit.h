#ifndef ENB_PLAYER_HELMET_RENDER_UNIT_H
#define ENB_PLAYER_HELMET_RENDER_UNIT_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbHelmetAlertMapEntry {
    s32 input_level;
    s32 mapped_mode;
} EnbHelmetAlertMapEntry;

typedef struct EnbSuitVisorObjVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self_raw, s16 delete_flag);
} EnbSuitVisorObjVtable;

typedef struct EnbSuitVisorObj {
    const EnbSuitVisorObjVtable *vtable; /* +0x000 */
    u8 reserved_04[0x554];               /* +0x004 */
    s32 alert_timer_558;                 /* +0x558 */
    s32 alert_active_55C;                /* +0x55C */
    u8 reserved_560[0x20];               /* +0x560 */
    f32 visor_range_580;                 /* +0x580 */
} EnbSuitVisorObj;

typedef struct EnbHelmetMeshObjVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self_raw, s16 delete_flag);
} EnbHelmetMeshObjVtable;

typedef struct EnbHelmetMeshObj {
    const EnbHelmetMeshObjVtable *vtable;
} EnbHelmetMeshObj;

typedef struct EnbHelmetSubNodeVtable {
    u32 reserved_00[3];
    void (*bind_or_load)(void *self_raw, const void *arg);
    void (*cleanup)(void *self_raw);
    void (*submit_mat)(void *self_raw, const EnbMat44 *mat);
} EnbHelmetSubNodeVtable;

typedef struct EnbHelmetSubNode {
    const EnbHelmetSubNodeVtable *vtable;
} EnbHelmetSubNode;

typedef struct EnbHelmetRenderUnitVtable {
    u32 reserved_00[7];
    void (*submit_render_pass)(void *unit_raw, void *viewport_raw, const EnbMat44 *mat);
} EnbHelmetRenderUnitVtable;

typedef struct EnbHelmetPlayerOwner {
    u8 reserved_00[0xAF0];  /* +0x0000 */
    u8 look_pose_af0[0x10]; /* +0x0AF0 */
    u8 reserved_b00[0xAD4]; /* +0x0B00 */
    f32 init_alert_15d4;    /* +0x15D4 */
    u8 reserved_15d8[0x54]; /* +0x15D8 */
    f32 look_yaw_162c;      /* +0x162C */
    f32 look_pitch_1630;    /* +0x1630 */
} EnbHelmetPlayerOwner;

typedef struct EnbHelmetRenderUnit {
    const EnbHelmetRenderUnitVtable *vtable; /* +0x000 */
    EnbHelmetSubNode model_sub_04;           /* +0x004 */
    u8 reserved_08[0x968];                   /* +0x008 */
    EnbSuitVisorObj *visor_obj_970;          /* +0x970 */
    EnbHelmetMeshObj *mesh_obj_974;          /* +0x974 */
    f32 look_yaw_978;                        /* +0x978 */
    f32 look_pitch_97c;                      /* +0x97C */
    f32 head_bob_980;                        /* +0x980 */
    EnbHelmetSubNode sub_node_984;           /* +0x984 */
    u8 reserved_988[0x14];                   /* +0x988 */
    EnbHelmetPlayerOwner *player_owner_99c;  /* +0x99C */
    s32 alarm_sound_handle_9a0;              /* +0x9A0 */
    u8 audio_pool_9a4[0x0C];                 /* +0x9A4 */
    EnbDrawZOrderTable zorder_table_9b0;     /* +0x9B0 */
    u8 reserved_9f4[0x0C];                   /* +0x9F4 */
    const void *unused_a00;
} EnbHelmetRenderUnit;

typedef struct EnbHelmetZOrderSubmitter {
    EnbHelmetRenderUnit unit_base;
} EnbHelmetZOrderSubmitter;

typedef struct EnbHelmetZOrderVtable {
    u32 reserved_00[3];
    void (*draw)(void *table_raw, void *viewport_raw);
} EnbHelmetZOrderVtable;

typedef struct EnbHelmetEnvFadeCfg {
    u8 reserved_00[0x50];
    f32 interp_rate_50;   /* +0x50 */
    f32 max_pitch_step_54;/* +0x54 */
    f32 max_yaw_step_58;  /* +0x58 */
} EnbHelmetEnvFadeCfg;

typedef struct EnbHelmetEnvCamSub {
    u8 reserved_00[0x60];
    f32 cam_offset_y_60;  /* +0x60 */
    f32 cam_offset_z_64;  /* +0x64 */
    f32 cam_scale_68;     /* +0x68 */
} EnbHelmetEnvCamSub;

typedef struct EnbHelmetEnvCamCfg {
    f32 fov_rad;
} EnbHelmetEnvCamCfg;

typedef struct EnbHelmetEnvView {
    u8 reserved_00[0x24];
    const EnbHelmetEnvCamSub *cam_sub_24;   /* +0x24 */
    u8 reserved_28[0x4C];
    const EnbHelmetEnvFadeCfg *fade_cfg_74; /* +0x74 */
    u8 reserved_78[0x3C];
    const EnbHelmetEnvCamCfg *cam_cfg_b4;   /* +0xB4 */
} EnbHelmetEnvView;

typedef struct EnbHelmetAudioTagPair {
    const void *vtable_ptr;
    void *zorder_table;
} EnbHelmetAudioTagPair;

typedef struct EnbHelmetViewportAccess {
    EnbDrawCamera camera;          /* +0x000 */
    EnbMat44 light_mat_a0;         /* +0x0A0 */
    u8 reserved_e0[0x30];          /* +0x0E0 */
    EnbGifStreamCursor *gif_110;   /* +0x110 */
    u8 reserved_114[0x0C];         /* +0x114 */
    EnbMat44 work_mat_120;         /* +0x120 */
    EnbMat44 work_mat_160;         /* +0x160 */
    EnbMat44 work_mat_1a0;         /* +0x1A0 */
    s32 gs_offset_x_1e0;           /* +0x1E0 */
    s32 gs_offset_y_1e4;           /* +0x1E4 */
    u8 reserved_1e8[0x18];         /* +0x1E8 */
    EnbScreenTexDesc *tex_top_200; /* +0x200 */
} EnbHelmetViewportAccess;

typedef struct EnbHelmetUnitWithFlag {
    u8 reserved_00[0x9D8];
    u8 *active_flag_9d8;           /* +0x9D8 */
} EnbHelmetUnitWithFlag;

typedef struct EnbHelmetSpriteNode {
    const void *vtable;
    const void *owner_handle_04;
    EnbVec3f pos_08;
    u8 reserved_14[0x0C];
    EnbVec3f color_20;
    f32 w_2c;
} EnbHelmetSpriteNode;

typedef struct EnbHelmetSpriteCullCfg {
    u8 reserved_00[0x10];
    EnbVec3f color_10;
    u8 reserved_1c[4];
    u8 enabled_20;
    u8 reserved_21[3];
} EnbHelmetSpriteCullCfg;

typedef struct EnbHelmetZOrderHost {
    u8 reserved_00[0x190];
    u8 zorder_190[0x2890];
    u8 zorder_2a20[0x44];
} EnbHelmetZOrderHost;

void EnbHelmetRenderUnit_ResetMesh(void *unit_raw, s32 mode);
void EnbHelmetRenderUnit_SetAlertLevel(void *unit_raw, s32 alert_level);
void EnbHelmetRenderUnit_ResetVisor(void *unit_raw);
void EnbHelmetRenderUnit_TriggerAlarm(void *unit_raw);
void EnbHelmetRenderUnit_SetAlertTimer(void *unit_raw, s32 timer_ticks);
s32 EnbHelmetRenderUnit_SetHudHidden(void *unit_raw, s32 hidden);
void EnbHelmetRenderUnit_RenderVisorOverlay(void *unit_raw, void *viewport_raw);
void EnbHelmetGif_PushClampReg(void *cursor_raw, const u64 *reg_val);
void EnbHelmetGif_PushAlphaReg(void *cursor_raw, const u64 *reg_val);
void EnbHelmetGif_PushTestReg(void *cursor_raw, const u64 *reg_val);
void EnbHelmetRenderUnit_SubmitRenderPass(void *unit_raw, void *viewport_raw, const void *mat_raw);
void EnbHelmetRenderUnit_UpdateRenderPose(void *unit_raw, void *viewport_raw);
void EnbHelmetRenderUnit_ResetHeadAngles(void *unit_raw);
void EnbHelmetRenderUnit_StepHeadBob(void *unit_raw, f32 dt);
void EnbGhostRenderUnit_Cleanup(void *unit);
void EnbHelmetRenderUnit_LoadAssets(void *unit_raw, void *player_raw);
const void *EnbHelmetRenderUnit_GetTypeName(void);
void *EnbVisorGaugeBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbVisorGauge_Destroy(void *self_raw, s16 delete_flag);
s32 EnbHelmetModelSub_GetPriority(const void *self_raw);
const void *EnbHelmetModelSub_GetModelTag(void);
void EnbHelmetModelSub_ForwardSubmit(void *sub_raw, void *target_raw);
void EnbHelmetSprite_SubmitProjected(void *out_raw, void *host_raw, s32 bucket_id, const void *draw_param, const void *owner_raw, const void *pos_raw, const void *cfg_raw);
void *EnbHelmetModelSub_DestroyThunk(void *sub_raw, s16 delete_flag);
void *EnbHelmetTrackSub_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* ENB_PLAYER_HELMET_RENDER_UNIT_H */
