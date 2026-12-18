#ifndef ENB_FIELD_SCENE_AUDIO_POOL_H
#define ENB_FIELD_SCENE_AUDIO_POOL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbSceneSfxEmitterSlot {
    u32 vtable_tag; /* +0x00 */
    s32 ref_count;  /* +0x04 */
    u8 body[0xB20]; /* +0x08..+0xB27 */
} EnbSceneSfxEmitterSlot;

typedef struct EnbSceneSfxManagerView {
    u8 header_00[0x08];                /* +0x00..+0x07 */
    EnbSceneSfxEmitterSlot *emitters; /* +0x08 */
    s32 emitter_count;                /* +0x0C */
} EnbSceneSfxManagerView;

typedef struct EnbSceneSfxRefHandle {
    EnbSceneSfxEmitterSlot *target; /* +0x00 */
} EnbSceneSfxRefHandle;

typedef struct EnbSceneVmdSlotView {
    u8 base_loader[0x970];       /* +0x000 */
    EnbVmdCtrlObject vmd_ctrl;   /* +0x970 */
} EnbSceneVmdSlotView;

typedef struct EnbSceneTweakerRootVtable {
    u32 reserved_00[3];
    void (*remove_item)(void *self, void *item); /* +0x0C */
} EnbSceneTweakerRootVtable;

typedef struct EnbSceneTweakerRoot {
    const EnbSceneTweakerRootVtable *vtable; /* +0x00 */
} EnbSceneTweakerRoot;

typedef struct EnbWorldSceneRefView {
    const void *vtable;   /* +0x00 */
    u8 reserved_04[0x0C]; /* +0x04..+0x0F */
    u32 ref_state;        /* +0x10 */
    u8 reserved_14[0x44]; /* +0x14..+0x57 */
    u32 active_token;     /* +0x58 */
    void *debug_item;     /* +0x5C */
} EnbWorldSceneRefView;

typedef struct EnbGhostModelSysAttachView {
    u8 reserved_00[0x14]; /* +0x00..+0x13 */
    void *scene;          /* +0x14 */
} EnbGhostModelSysAttachView;

typedef struct EnbSceneDestructibleVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
} EnbSceneDestructibleVtable;

typedef struct EnbSceneDestructibleObj {
    const EnbSceneDestructibleVtable *vtable; /* +0x00 */
} EnbSceneDestructibleObj;

typedef struct EnbStartCheckSceneView {
    u8 reserved_00[0x2C];           /* +0x00..+0x2B */
    u8 vm_pushed;                   /* +0x2C */
    u8 align_2d[3];                 /* +0x2D..+0x2F */
    u8 bind_handle[0x20];           /* +0x30..+0x4F */
    EnbSceneDestructibleObj *sub_a; /* +0x50 */
    EnbSceneDestructibleObj *sub_b; /* +0x54 */
} EnbStartCheckSceneView;

typedef struct EnbFromLogoSceneView {
    u8 reserved_00[0x30];                   /* +0x000..+0x02F */
    EnbSceneDestructibleObj *world;         /* +0x030 */
    u8 stay_sub[0xCB4];                     /* +0x034..+0xCE7 */
    EnbSceneDestructibleObj *monitor_scene; /* +0xCE8 */
    EnbSceneDestructibleObj *sub_game;      /* +0xCEC */
    EnbSceneDestructibleObj *drama_scene;   /* +0xCF0 */
    EnbSceneDestructibleObj *obj_vision;    /* +0xCF4 */
    EnbSceneDestructibleObj *event_mgr;     /* +0xCF8 */
    EnbSceneDestructibleObj *game_over;     /* +0xCFC */
    EnbSceneDestructibleObj *ending;        /* +0xD00 */
    u8 pause_flags;                         /* +0xD04 */
    u8 step_ready;                          /* +0xD05 */
    u8 align_d06[2];                        /* +0xD06..+0xD07 */
} EnbFromLogoSceneView;

typedef struct EnbMovieSceneView {
    const void *vtable;      /* +0x00 */
    const void *sub_vtable;  /* +0x04 */
    u8 binding_body[0x24];   /* +0x08..+0x2B */
    s32 mode;                /* +0x2C */
    u32 reserved_30;         /* +0x30 */
    u32 state_a;             /* +0x34 */
    u32 state_b;             /* +0x38 */
    u32 state_c;             /* +0x3C */
    u32 state_d;             /* +0x40 */
} EnbMovieSceneView;

typedef struct EnbMapObjHitResView {
    u8 reserved_00[0x10]; /* +0x00..+0x0F */
    void *hit_model;      /* +0x10 */
} EnbMapObjHitResView;

typedef struct EnbMapObjSlotDataView {
    u8 header_00[0x38];             /* +0x00..+0x37 */
    void *vmd_bind_arg;             /* +0x38 */
    u32 reserved_3c;                /* +0x3C */
    u32 reserved_40;                /* +0x40 */
    EnbMapObjHitResView *hit_res;   /* +0x44 */
    EnbMi2AniFile ani_file;         /* +0x48 */
    u8 anim_pad[0x40];              /* +0x78..+0xB7 */
    u8 anim_group_res[0x40];        /* +0xB8 */
} EnbMapObjSlotDataView;

typedef struct EnbMapObjMatrixSlotVtable {
    u32 reserved_00[3];
    s32 (*load_slot)(void *self, const void *slot_data); /* +0x0C */
} EnbMapObjMatrixSlotVtable;

typedef struct EnbMapObjMatrixSlotObj {
    const EnbMapObjMatrixSlotVtable *vtable; /* +0x00 (obj+0x2C) */
    void *parent;                            /* +0x04 (obj+0x30) */
    s32 matrix_count;                        /* +0x08 (obj+0x34) */
    EnbMat44 *matrices;                      /* +0x0C (obj+0x38) */
    u32 reserved_10[2];                      /* +0x10..+0x17 */
} EnbMapObjMatrixSlotObj;

typedef struct EnbMapObjTailSubVtable {
    u32 reserved_00[4];
    void (*attach)(void *self, void *arg); /* +0x10 */
} EnbMapObjTailSubVtable;

typedef struct EnbMapObjTailSubObj {
    const EnbMapObjTailSubVtable *vtable; /* +0x00 */
    u32 reserved_04[22];                  /* +0x04..+0x5B */
} EnbMapObjTailSubObj;

typedef struct EnbMapObjManipVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
    u32 reserved_0c[23];
    void (*init_state)(void *self); /* +0x68 */
} EnbMapObjManipVtable;

typedef struct EnbMapObjManipObj {
    const EnbMapObjManipVtable *vtable; /* +0x00 */
} EnbMapObjManipObj;

typedef struct EnbGhostWorldPlayScaleView {
    u8 reserved_00[0x4D74]; /* +0x0000..+0x4D73 */
    f32 play_scale;         /* +0x4D74 */
} EnbGhostWorldPlayScaleView;

typedef struct EnbGhostModelLayoutEntry {
    s32 slot_idx;          /* +0x00 */
    s32 elem_idx;          /* +0x04 */
    char name[0x38];       /* +0x08..+0x3F */
    EnbVec3f pos;          /* +0x40..+0x4B */
    u32 reserved_4c;       /* +0x4C */
    EnbVec3f rot;          /* +0x50..+0x5B */
} EnbGhostModelLayoutEntry;

typedef struct EnbGhostSceneObjView {
    u8 reserved_00[0x10];                  /* +0x000..+0x00F */
    EnbGhostWorldPlayScaleView *world_play; /* +0x010 */
    u32 reserved_14;                       /* +0x014 */
    const void *layout;                    /* +0x018 */
    EnbMapObjManipObj *manip;              /* +0x01C */
    u8 reserved_20[0x0C];                  /* +0x020..+0x02B */
    EnbMapObjMatrixSlotObj matrix_slot;    /* +0x02C */
    u8 anim_ctrl[0x2C];                    /* +0x044 */
    EnbSceneDestructibleObj *tex_ctrl;     /* +0x070 */
    EnbMapObjTailSubObj vmd_binder;        /* +0x074 */
    EnbMat44 model_mtx;                    /* +0x0D0 */
    u32 state_token;                       /* +0x110 */
    u32 reserved_114[3];                   /* +0x114..+0x11F */
    EnbSceneDestructibleObj *hit_model;    /* +0x120 */
    u32 reserved_124[4];                   /* +0x124..+0x133 */
    EnbVmdCtrlObject *vmd_slot;            /* +0x134 */
    void *matrices_copy;                   /* +0x138 */
    s32 matrix_count_copy;                 /* +0x13C */
    u32 reserved_140[2];                   /* +0x140..+0x147 */
    EnbMapObjTailSubObj tail_sub;          /* +0x148 */
} EnbGhostSceneObjView;

typedef struct EnbTitleRenderCtxView {
    u8 reserved_00[0x110];     /* +0x000..+0x10F */
    EnbGifStreamCursor *cursor; /* +0x110 */
} EnbTitleRenderCtxView;

typedef struct EnbOverlaySysTexView {
    u8 reserved_00[0x160]; /* +0x000..+0x15F */
    u8 tex_desc[0x134];    /* +0x160 */
} EnbOverlaySysTexView;

typedef struct EnbPlayerStressView {
    u8 reserved_00[0x14]; /* +0x00..+0x13 */
    f32 stress_val;       /* +0x14 */
} EnbPlayerStressView;

typedef struct EnbAfxMsgMapEntry {
    u32 msg;           /* +0x00 */
    u32 code;          /* +0x04 */
    u32 id_min;        /* +0x08 */
    u32 id_max;        /* +0x0C */
    u32 sig_type;      /* +0x10 */
    u32 ptmf_words[3]; /* +0x14..+0x1F */
} EnbAfxMsgMapEntry;

typedef struct EnbAfxMsgMap {
    const struct EnbAfxMsgMap *base_map; /* +0x00 */
    const EnbAfxMsgMapEntry *entries;    /* +0x04 */
} EnbAfxMsgMap;

typedef struct EnbAfxCmdTargetVtable {
    u32 reserved_00[5];
    const EnbAfxMsgMap *(*get_msg_map)(void *self); /* +0x14 */
} EnbAfxCmdTargetVtable;

typedef struct EnbAfxCmdTargetObj {
    const EnbAfxCmdTargetVtable *vtable; /* +0x00 */
} EnbAfxCmdTargetObj;

typedef struct EnbSceneCamTimerView {
    const void *vtable;  /* +0x00 */
    u8 active;           /* +0x04 */
    u8 align_05[3];      /* +0x05..+0x07 */
    u8 quad_node[0x20];  /* +0x08 */
} EnbSceneCamTimerView;

typedef struct EnbSceneCamFileView {
    const void *vtable;   /* +0x000 */
    u8 loaded;            /* +0x004 */
    u8 align_05[3];       /* +0x005..+0x007 */
    u8 res_list[0x3C4];   /* +0x008..+0x3CB */
    u8 fade_panel[0x40];  /* +0x3CC */
} EnbSceneCamFileView;

void EnbSceneRefHandle_FromSoundMgr(void *ref_handle, void *sfx_mgr);
void EnbSceneAudioPool_Bind(void *emitter_handle, const void *ref_handle);
void EnbSceneAudioPool_Clear(void *audio_pool);
void EnbSceneAudioPool_SubmitTag(void *emitter_handle, const void *tag_node);
void EnbSceneAudioPool_Step(void *emitter_handle, f32 dt);
void EnbSceneVmdModelSlot_Cleanup(void *slot);
void EnbWorldSceneRef_Init(void *scene_ref);
void EnbWorldSceneRef_Cleanup(void *scene_ref);
void EnbGhostModelSys_AttachScene(void *cam_obj, void *scene_raw);
void *EnbStartCheckScene_Construct(void *scene_raw);
void *EnbFromLogoScene_Construct(void *scene_raw);
void *EnbMovieScene_Construct(void *scene_raw, s32 mode, s32 flag);
void EnbGhostSceneObj_InitTail(void *obj);
void EnbGhostSceneObj_CleanupTail(void *obj);
void EnbGhostSceneObj_InitFromLayout(void *obj, const void *layout_entry, void *env_layer);
void EnbSceneArchive_LoadStayDataTables(void *stay_res);
void EnbTitleSceneMgr_SubmitOverlay(void *render_ctx);
void EnbSceneTable7cSub_Cleanup(void *sub_raw);
void EnbOverlayFont_SetSpacing(f32 sx, f32 sy);
void EnbOverlayFont_SetScreenOffset(s32 ox, s32 oy);
void EnbPlayerStress_AddDirect(void *stress_raw, f32 delta);
s32 Crt_PureVirtualCallTrap(void *obj, s32 a1, s32 a2, s32 a3, s32 a4);
void EnbSceneCamTimer_Tick(void *timer_raw, void *viewport_raw);
void EnbSceneCamFile_Update(void *file_raw, f32 dt);
void EnbSceneCamFile_Clear(void *file_raw);
s32 EnbSceneCamFile_Load(void *file_raw, const char *path);

#endif
