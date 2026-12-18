#ifndef ACTOR_SFX_TYPES_H
#define ACTOR_SFX_TYPES_H

#include "common.h"
#include "types/all_types.h"

#ifndef ENB_SWG_C4_SFX_TYPES_DEFINED
#define ENB_SWG_C4_SFX_TYPES_DEFINED

typedef f32 (*EnbSfxCurveFn)(f32 t);

typedef union EnbSfxFieldRef {
    u32 rel_offset;
    void *ptr;
    const char *str;
} EnbSfxFieldRef;

typedef struct EnbSfxTrackHeader {
    u32 key_count;       /* +0x00 */
    u32 key_stride;      /* +0x04 */
    u32 reserved_08[2];  /* +0x08 */
} EnbSfxTrackHeader;

typedef struct EnbSfxTrackEvalVtable {
    u32 reserved_00[2];                         /* +0x00 */
    s32 (*sample)(void *self, s32 frame);       /* +0x08 */
} EnbSfxTrackEvalVtable;

typedef struct EnbSfxTrackEval {
    const EnbSfxTrackEvalVtable *vtable; /* +0x00 */
    void *target_ptr;                    /* +0x04 */
    const EnbSfxTrackHeader *track;      /* +0x08 */
} EnbSfxTrackEval;

typedef struct EnbSfxTrackArrayHead {
    const void *vtable;              /* +0x00 */
    EnbSfxTrackEval **items;         /* +0x04 */
    s32 count;                       /* +0x08 */
    s32 capacity;                    /* +0x0C */
    EnbSfxTrackEval *inline_items[5];/* +0x10 */
} EnbSfxTrackArrayHead;

typedef struct EnbSfxTrackList {
    f32 time;                    /* +0x00 */
    EnbSfxTrackArrayHead array;  /* +0x04 */
} EnbSfxTrackList;

typedef struct EnbSfxSubData0C {
    u32 emit_op_mode;        /* +0x00 */
    EnbSfxFieldRef ref_04;   /* +0x04 */
    u32 pos_offset_mode;     /* +0x08 */
    EnbSfxFieldRef ref_0c;   /* +0x0C */
    u32 rot_offset_mode;     /* +0x10 */
    EnbSfxFieldRef ref_14;   /* +0x14 */
} EnbSfxSubData0C;

typedef struct EnbSfxDescTrackArray {
    u32 desc_type;           /* +0x00 */
    EnbSfxFieldRef ref_04;   /* +0x04 */
    s32 count;               /* +0x08 */
    EnbSfxFieldRef items;    /* +0x0C */
} EnbSfxDescTrackArray;

typedef struct EnbSfxHeaderDesc {
    s32 life_frames;         /* +0x00 */
} EnbSfxHeaderDesc;

typedef struct EnbSfxEffectDesc {
    u32 effect_flags;        /* +0x00 */
    EnbSfxFieldRef name;     /* +0x04 */
    EnbSfxFieldRef header;   /* +0x08 */
    EnbSfxFieldRef sub_0c;   /* +0x0C */
    EnbSfxFieldRef render_desc;   /* +0x10 */
    EnbSfxFieldRef behavior_desc; /* +0x14 */
    EnbSfxFieldRef ref_18;   /* +0x18 */
    EnbSfxFieldRef ref_1c;   /* +0x1C */
    EnbSfxFieldRef ref_20;   /* +0x20 */
} EnbSfxEffectDesc;

typedef struct EnbSfxBank {
    u32 relocated_flag;      /* +0x00 */
    u32 reserved_04[2];      /* +0x04 */
    EnbSfxFieldRef name;     /* +0x0C */
    s32 entry_count;         /* +0x10 */
    EnbSfxFieldRef entries;  /* +0x14 */
} EnbSfxBank;

typedef struct EnbSfxRendererDesc {
    s32 type;                           /* +0x00 */
    u32 param_04;                       /* +0x04 */
    u32 reserved_08;                    /* +0x08 */
    const EnbSfxTrackHeader **tracks;   /* +0x0C */
} EnbSfxRendererDesc;

typedef struct EnbSfxEffectBindArg {
    EnbVec4f pos;                       /* +0x00 */
    EnbVec4f scale;                     /* +0x10 */
    EnbVec4f rot;                       /* +0x20 */
    u32 reserved_30;                    /* +0x30 */
    const EnbSfxEffectDesc *effect_desc;/* +0x34 */
    struct EnbSfxObject *parent;        /* +0x38 */
} EnbSfxEffectBindArg;

typedef struct EnbSfxRenderVtable {
    u32 reserved_00[2];                                                   /* +0x00 */
    void *(*destroy)(void *self, s16 delete_flag);                        /* +0x08 */
    u32 reserved_0c[4];                                                   /* +0x0C */
    s32 (*bind_desc)(void *self, const void *arg);                        /* +0x1C */
    void (*update)(void *self, const void *pos_or_mat, f32 dt);           /* +0x20 */
    void (*draw)(void *self, void *render_ctx);                           /* +0x24 */
    void (*init_track_targets)(void *self, void *target);                 /* +0x28 */
} EnbSfxRenderVtable;

typedef struct EnbSfxRenderBase {
    const EnbSfxRenderVtable *vtable; /* +0x00 */
    const void *sub_vtable;           /* +0x04 */
} EnbSfxRenderBase;

typedef struct EnbSfxSpriteRender {
    const EnbSfxRenderVtable *vtable; /* +0x00 */
    const void *sub_vtable;           /* +0x04 */
    f32 scale_x;                      /* +0x08 */
    f32 scale_y;                      /* +0x0C */
    f32 rot_z;                        /* +0x10 */
    f32 rot_vel;                      /* +0x14 */
    u8 rgba[4];                       /* +0x18 */
    u32 pad_1c;                       /* +0x1C */
    EnbVec4f pos;                     /* +0x20 */
    EnbSceneResourceDatabase *tex_res;/* +0x30 */
    const EnbSfxRendererDesc *desc_34;/* +0x34 */
    EnbSfxTrackList track_list;       /* +0x38 */
    EnbSfxTrackEval track_rot_vel;    /* +0x60 */
    EnbSfxTrackEval track_scale;      /* +0x6C */
    EnbSfxTrackEval track_rgb;        /* +0x78 */
    EnbSfxTrackEval track_alpha;      /* +0x84 */
} EnbSfxSpriteRender;

typedef struct EnbSfxVmdVtable {
    u32 reserved_00[18];                                                        /* +0x00 */
    void (*prepare_dma)(void *self, EnbRenderContext *ctx, EnbGifStreamCursor *cursor); /* +0x48 */
    u32 reserved_4c[10];                                                        /* +0x4C */
    void (*render_tinted)(void *self, EnbRenderContext *ctx, void *model_pos, s32 mat_count, const void *rgba); /* +0x74 */
} EnbSfxVmdVtable;

typedef struct EnbSfxVmdLightEntry {
    u8 reserved_00[0x10]; /* +0x00 */
    EnbVec3f dir;         /* +0x10 */
    u32 pad_1c;           /* +0x1C */
    EnbVec3f diffuse;     /* +0x20 */
    u32 pad_2c;           /* +0x2C */
    EnbVec3f specular;    /* +0x30 */
    u32 pad_3c;           /* +0x3C */
} EnbSfxVmdLightEntry;

typedef struct EnbSfxVmdObj {
    const EnbSfxVmdVtable *vtable; /* +0x00 */
    EnbVmdData *vmd_data;          /* +0x04 */
    u8 reserved_08[0x14];          /* +0x08 */
    u32 dma_prog_addr;             /* +0x1C */
    u32 tex_group_addr;            /* +0x20 */
    u8 reserved_24[0x90];          /* +0x24 */
    u32 vu1_light_addr;            /* +0xB4 */
} EnbSfxVmdObj;

typedef struct EnbSfxModelUnitView {
    u8 reserved_000[0x78];         /* +0x000 */
    u8 render_opts_78[0x40];       /* +0x078 */
    EnbVmdData *vmd_data_b8;       /* +0x0B8 */
    u8 reserved_0bc[0x8B4];        /* +0x0BC */
    EnbSfxVmdObj vmd_slot_970;     /* +0x970 */
} EnbSfxModelUnitView;

typedef struct EnbSfxModelSlotVtable {
    u32 reserved_00[2];                                               /* +0x00 */
    void *(*destroy)(void *self, s16 delete_flag);                    /* +0x08 */
    s32 (*bind_model)(void *self, void *model_entry);                 /* +0x0C */
    void (*cleanup)(void *self);                                      /* +0x10 */
    void (*set_matrix)(void *self, const EnbMat44 *mat);             /* +0x14 */
    u32 reserved_18[2];                                               /* +0x18 */
    void (*render_tinted)(void *self, void *ctx, const void *rgba);   /* +0x20 */
} EnbSfxModelSlotVtable;

typedef struct EnbSfxModelSlot {
    const EnbSfxModelSlotVtable *vtable; /* +0x00 */
    EnbSfxModelUnitView *unit;           /* +0x04 */
    s32 mat_count;                       /* +0x08 */
    EnbMat44 *mats;                      /* +0x0C */
    s32 alt_count;                       /* +0x10 */
    EnbMat44 *alt_mats;                  /* +0x14 */
} EnbSfxModelSlot;

typedef struct EnbSfxModelRender {
    const EnbSfxRenderVtable *vtable; /* +0x00 */
    const void *sub_vtable;           /* +0x04 */
    EnbVec3f scale;                   /* +0x08 */
    EnbVec3f rot;                     /* +0x14 */
    EnbVec3f rot_vel;                 /* +0x20 */
    u8 rgba[4];                       /* +0x2C */
    EnbSfxModelSlot model_slot;       /* +0x30 */
    const EnbSfxRendererDesc *desc_48;/* +0x48 */
    EnbSfxTrackList track_list;       /* +0x4C */
    EnbSfxTrackEval track_rot_vel;    /* +0x74 */
    EnbSfxTrackEval track_scale;      /* +0x80 */
    EnbSfxTrackEval track_rgb;        /* +0x8C */
    EnbSfxTrackEval track_alpha;      /* +0x98 */
} EnbSfxModelRender;

typedef struct EnbSfxBehaviorVtable {
    u32 reserved_00[2];                                                   /* +0x00 */
    void *(*destroy)(void *self, s16 delete_flag);                        /* +0x08 */
    s32 (*bind_spawn)(void *self, void *sfx_obj, const void *spawn_arg);  /* +0x0C */
    void (*update)(void *self, void *sfx_obj, f32 dt);                    /* +0x10 */
    u32 reserved_14[4];                                                   /* +0x14 */
    void (*on_render_prep)(void *self, void *render_ctx);                 /* +0x24 */
} EnbSfxBehaviorVtable;

typedef struct EnbSfxBehaviorObj {
    const EnbSfxBehaviorVtable *vtable; /* +0x00 */
} EnbSfxBehaviorObj;

typedef struct EnbSfxObjectVtable {
    u32 reserved_00[2];                            /* +0x00 */
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
} EnbSfxObjectVtable;

typedef struct EnbSfxObject {
    const EnbSfxObjectVtable *vtable;     /* +0x00 */
    const EnbSfxEffectDesc *desc_04;      /* +0x04 */
    u32 reserved_08[2];                   /* +0x08 */
    EnbVec4f pos;                         /* +0x10 */
    EnbVec4f scale;                       /* +0x20 */
    EnbVec4f rot;                         /* +0x30 */
    EnbSfxBehaviorObj *behavior_40;       /* +0x40 */
    EnbSfxRenderBase *renderer_44;        /* +0x44 */
    f32 life_48;                          /* +0x48 */
    u8 active_4c;                         /* +0x4C */
    u8 flags_4d;                          /* +0x4D */
    u8 pad_4e[2];                         /* +0x4E */
    struct EnbSfxObject *parent_50;       /* +0x50 */
    struct EnbSfxObject *first_child_54;  /* +0x54 */
    struct EnbSfxObject *next_sibling_58; /* +0x58 */
    s32 child_count_5c;                   /* +0x5C */
} EnbSfxObject;

typedef struct EnbSfxTrackTargetVtable {
    u32 reserved_00[2];                                                   /* +0x00 */
    void (*init_targets)(void *self, u32 param, void *a, void *b);        /* +0x08 */
} EnbSfxTrackTargetVtable;

typedef struct EnbSfxTrackTargetObj {
    const EnbSfxTrackTargetVtable *vtable; /* +0x00 */
} EnbSfxTrackTargetObj;

#endif /* ENB_SWG_C4_SFX_TYPES_DEFINED */

#endif /* ACTOR_SFX_TYPES_H */
