#ifndef ENB_FIELD_SCENE_DESTRUCTORS_H
#define ENB_FIELD_SCENE_DESTRUCTORS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbSceneDtorVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c[10];
    void (*on_teardown_34)(void *self);
} EnbSceneDtorVtable;

typedef struct EnbSceneDtorChild {
    const EnbSceneDtorVtable *vtable;
} EnbSceneDtorChild;

typedef struct EnbSceneOwnedBufView {
    const void *vtable;                  /* +0x00 */
    void *data_04;                       /* +0x04 */
    s32 size_08;                         /* +0x08 */
    u8 owned_0c;                         /* +0x0C */
    u8 reserved_0d[3];                   /* +0x0D */
} EnbSceneOwnedBufView;

typedef struct EnbSceneSubBufHolderView {
    const void *vtable;                  /* +0x00 */
    void *reserved_04[3];                /* +0x04 */
    EnbNewArrayHeader *data_10;          /* +0x10 */
    s32 size_14;                         /* +0x14 */
    u8 owned_18;                         /* +0x18 */
    u8 reserved_19[3];                   /* +0x19 */
} EnbSceneSubBufHolderView;

typedef struct EnbSceneMgrABaseView {
    const void *vtable;                  /* +0x00 */
    const void *sub_vtable_04;           /* +0x04 */
    u8 reserved_08[0x08];                /* +0x08 */
    const void *sub_vt_10;               /* +0x10 */
    u8 reserved_14[0x4C];                /* +0x14 */
    const void *sub_vt_60;               /* +0x60 */
} EnbSceneMgrABaseView;

typedef struct EnbStayBindSlotView {
    u32 reserved_00;                     /* +0x00 */
    u8 stay_entry_04[0x14];              /* +0x04 */
    u8 fs_handle_18[0x14];               /* +0x18 */
} EnbStayBindSlotView;

typedef struct EnbGhostRegionBundleView {
    const void *vtable;                  /* +0x00 */
    u8 reserved_04[0x6C];                /* +0x04 */
    u8 entry_list_70[0x23C];             /* +0x70 */
    u8 stream_2ac[0x118];                /* +0x2AC */
    u8 table_3c4[0x100];                 /* +0x3C4 */
} EnbGhostRegionBundleView;

typedef struct EnbGhostSceneObjAView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x1A8];               /* +0x008 */
    u32 state_1b0;                       /* +0x1B0 */
    u32 state_1b4;                       /* +0x1B4 */
    EnbSceneDtorChild *child_1b8;        /* +0x1B8 */
    const void *inner_vt_1bc;            /* +0x1BC */
    const void *inner_sub_vt_1c0;        /* +0x1C0 */
    u8 reserved_1c4[0x1B0];              /* +0x1C4 */
    EnbSceneDtorChild *child_374;        /* +0x374 */
    EnbSceneDtorChild *child_378;        /* +0x378 */
    EnbSceneDtorChild *child_37c;        /* +0x37C */
    EnbSceneDtorChild *child_380;        /* +0x380 */
    s32 state_384;                       /* +0x384 */
    s32 state_388;                       /* +0x388 */
} EnbGhostSceneObjAView;

typedef struct EnbScreenQuadPassSceneView {
    const void *vtable;                  /* +0x00 */
    const void *sub_vtable_04;           /* +0x04 */
    u8 reserved_08[0x08];                /* +0x08 */
    const void *sub_vt_10;               /* +0x10 */
    u32 sub_items_ptr;                   /* +0x14 */
    u32 sub_item_count;                  /* +0x18 */
    u32 sub_item_capacity;               /* +0x1C */
    u8 pass_active;                      /* +0x20 */
    u8 reserved_21[0x07];                /* +0x21 */
    const void *quad_pass_vt_28;         /* +0x28 */
    u8 reserved_2c[0x10];                /* +0x2C */
    EnbSceneDtorChild *child_3c;         /* +0x3C */
    u32 child_flags;                     /* +0x40 */
    u32 quad_state_a;                    /* +0x44 */
    u32 quad_state_b;                    /* +0x48 */
    const void *target_vt_4c;            /* +0x4C */
    u8 reserved_50[0x10];                /* +0x50 */
    EnbOwnedMemBuf buf_60;               /* +0x60 */
    u32 tail_state;                      /* +0x70 */
    u32 tail_flags;                      /* +0x74 */
} EnbScreenQuadPassSceneView;

typedef struct EnbMonitorCamSceneFullView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x08];                /* +0x008 */
    const void *sub_vt_10;               /* +0x010 */
    u8 reserved_14[0x14];                /* +0x014 */
    EnbStayBindSlotView slot_28;         /* +0x028 */
    EnbGhostRegionBundleView region_4c;  /* +0x04C */
    u8 reserved_510[0x8C];               /* +0x510 */
    const void *region_node_59c;         /* +0x59C */
    u8 reserved_5a0[0x130];              /* +0x5A0 */
    const void *cam_sub_vt_6d0;          /* +0x6D0 */
    u8 reserved_6d4[0xF4];               /* +0x6D4 */
    const void *cam_sub_vt_7c8;          /* +0x7C8 */
} EnbMonitorCamSceneFullView;

typedef struct EnbGhostRegionNodeAltView {
    const void *vtable;                  /* +0x00 */
    u8 reserved_04[0xCC];                /* +0x04 */
    const void *sub_vt_d0;               /* +0xD0 */
} EnbGhostRegionNodeAltView;

typedef struct EnbStaySceneWrapView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x1A8];               /* +0x008 */
    const void *sub_vt_1b0;              /* +0x1B0 */
    u8 reserved_1b4[0x24];                /* +0x1B4 */
    EnbStayBindSlotView slot_1d8;        /* +0x1D8 */
    const void *arr_vt_1fc;              /* +0x1FC */
    u32 arr_pad_200;                     /* +0x200 */
    u8 arr_204[0xF8];                    /* +0x204 */
    EnbGhostRegionBundleView region_2fc; /* +0x2FC */
    u8 reserved_7c0[0x8C];               /* +0x7C0 */
    const void *node_84c;                /* +0x84C */
    u8 reserved_850[0x78];               /* +0x850 */
    u8 guard_8c8[0x20];                  /* +0x8C8 */
} EnbStaySceneWrapView;

typedef struct EnbTitleSceneSubInnerView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x0C];                /* +0x008 */
    u8 stay_14[0x100];                   /* +0x014 (at +0x1E4) */
    u8 region_114[0x550];                /* +0x114 (at +0x2E4) */
    u8 vmd_664[0x40];                    /* +0x664 (at +0x834) */
} EnbTitleSceneSubInnerView;

typedef struct EnbTitleSceneMgrFullView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x1A8];               /* +0x008 */
    EnbStayBindSlotView slot_1b0;        /* +0x1B0 */
    EnbTitleSceneSubInnerView title_1d4; /* +0x1D4 */
} EnbTitleSceneMgrFullView;

typedef struct EnbMainSceneStubView {
    const void *vtable;                  /* +0x00 */
    const void *sub_vtable_04;           /* +0x04 */
} EnbMainSceneStubView;

typedef struct EnbMainGameSubInnerView {
    const void *vtable;                  /* +0x0000 */
    const void *sub_vtable_04;           /* +0x0004 */
    u8 reserved_08[0x1A8];               /* +0x0008 */
    const void *sub_vt_1b0;              /* +0x01B0 */
    u8 reserved_1b4[0x0C];               /* +0x01B4 */
    u8 sub_buf_1c0[0x110];               /* +0x01C0 (+0x1540) */
    u8 stay_2d0[0x100];                  /* +0x02D0 (+0x1650) */
    u8 region_3d0[0x574];                /* +0x03D0 (+0x1750) */
    u8 trig_944[0x9C4];                  /* +0x0944 (+0x1CC4) */
    u8 vmd_1308[0x70];                   /* +0x1308 (+0x2688) */
    u8 render_sub_1378[0x18];            /* +0x1378 (+0x26F8) */
} EnbMainGameSubInnerView;

typedef struct EnbMainGameSceneMgrFullView {
    const void *vtable;                  /* +0x0000 */
    const void *sub_vtable_04;           /* +0x0004 */
    u8 reserved_08[0x1A8];               /* +0x0008 */
    EnbStayBindSlotView slot_1b0;        /* +0x01B0 */
    u8 reserved_1dc[0xC48];              /* +0x01DC */
    EnbGhostRegionBundleView region_e24; /* +0x0E24 */
    u8 reserved_12e8[0x98];              /* +0x12E8 */
    EnbMainGameSubInnerView sub_1380;    /* +0x1380 */
    u8 reserved_2710[0x00];              /* +0x2710 */
    EnbSceneSubBufHolderView mem_2710;   /* +0x2710 */
    u8 reserved_272c[0x14];              /* +0x272C */
    u8 guard_2740[0x20];                 /* +0x2740 */
} EnbMainGameSceneMgrFullView;

typedef struct EnbMainGameSubBufView {
    u32 reserved_00;                     /* +0x00 */
    EnbOwnedMemBuf buf_04;               /* +0x04 */
    u32 buf_cursor;                      /* +0x14 */
    u32 buf_length;                      /* +0x18 */
    u32 buf_flags;                       /* +0x1C */
    u8 reserved_20[0x0C];                /* +0x20 */
    const void *inner_vt_2c;             /* +0x2C */
    u8 reserved_30[0x0C];                /* +0x30 */
    void *inner_data;                    /* +0x3C */
    s32 size_40;                         /* +0x40 */
    u8 owned_44;                         /* +0x44 */
    u8 reserved_45[3];                   /* +0x45 */
} EnbMainGameSubBufView;

typedef struct EnbGhostTriggerGroupSceneView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x18];                /* +0x008 */
    EnbGhostRegionBundleView region_20;  /* +0x020 */
    u8 reserved_4e4[0x8C];               /* +0x4E4 */
    const void *node_570;                /* +0x570 */
    u8 reserved_574[0x6C];               /* +0x574 */
    const void *sub_vt_5e0;              /* +0x5E0 */
    u8 reserved_5e4[0x11C];              /* +0x5E4 */
    const void *trig_vt_700;             /* +0x700 */
    const void *trig_sub_vt_704;         /* +0x704 */
    u8 reserved_708[0x1AC];              /* +0x708 */
    u8 mon_slot_8b4[0x20];               /* +0x8B4 */
} EnbGhostTriggerGroupSceneView;

typedef struct EnbGhostSceneLinkSubView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x1B0];               /* +0x008 */
    u32 state_1b8;                       /* +0x1B8 */
    EnbSceneDtorChild *child_1bc;        /* +0x1BC */
} EnbGhostSceneLinkSubView;

typedef struct EnbTitleSceneWorkView {
    const void *vtable;                  /* +0x0000 */
    const void *sub_vtable_04;           /* +0x0004 */
    u8 reserved_08[0x08];                /* +0x0008 */
    const void *render_slot_10;          /* +0x0010 */
    u8 reserved_14[0x08];                /* +0x0014 */
    const void *sub_vt_1c;               /* +0x001C */
    u8 reserved_20[0xB0];                /* +0x0020 */
    const void *doc_vt_d0;               /* +0x00D0 */
    const void *doc_sub_vt_d4;           /* +0x00D4 */
    u8 reserved_d8[0xC48];               /* +0x00D8 */
    u8 audio_d20[0x78];                  /* +0x0D20 */
    u8 stream_d98[0x64];                 /* +0x0D98 */
    const void *snd_ref_vt_dfc;          /* +0x0DFC */
    u8 reserved_e00[0x10];               /* +0x0E00 */
    EnbOwnedMemBuf buf_e10;              /* +0x0E10 */
    u32 link_buf_state;                  /* +0x0E20 */
    const void *fx_table_vt_e24;         /* +0x0E24 */
    const void *voice_bank_vt_e28;       /* +0x0E28 */
    u32 reserved_e2c;                    /* +0x0E2C */
    u32 fx_table_state;                  /* +0x0E30 */
    u8 reserved_e34[0x08];               /* +0x0E34 */
    const void *cam_file_vt_e3c;         /* +0x0E3C */
    u32 cam_file_pad_e40;                /* +0x0E40 */
    u8 region_e44[0x550];                /* +0x0E44 */
    const void *voice_vt_1394;           /* +0x1394 */
    u32 voice_pad_1398;                  /* +0x1398 */
    u8 voice_sub_139c[0x24];             /* +0x139C */
    void *arr_ptr_13c0;                  /* +0x13C0 */
    s32 arr_count_13c4;                  /* +0x13C4 */
    u8 arr_owned_13c8;                   /* +0x13C8 */
    u8 reserved_13c9[3];                 /* +0x13C9 */
    EnbOwnedMemBuf voice_buf_13cc;       /* +0x13CC */
    void *wrap_ptr_13dc;                 /* +0x13DC */
    s32 wrap_count_13e0;                 /* +0x13E0 */
    u8 wrap_owned_13e4;                  /* +0x13E4 */
    u8 reserved_13e5[3];                 /* +0x13E5 */
    u8 sub_entry_13e8[0x1210];           /* +0x13E8 */
    EnbOwnedMemBuf buf_25f8;             /* +0x25F8 */
    EnbOwnedMemBuf buf_2608;             /* +0x2608 */
    u32 guard_word_261c;                 /* +0x261C */
    EnbOwnedMemBuf buf_2620;             /* +0x2620 */
} EnbTitleSceneWorkView;

typedef struct EnbBaseSceneWrapView {
    const void *vtable;                  /* +0x00 */
} EnbBaseSceneWrapView;

typedef struct EnbTitleAuxSubView {
    const void *vtable;                  /* +0x00 */
    const void *sub_vtable_04;           /* +0x04 */
    u8 reserved_08[0x08];                /* +0x08 */
    const void *sub_vt_10;               /* +0x10 */
} EnbTitleAuxSubView;

typedef struct EnbGameLoadSceneView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x08];                /* +0x008 */
    EnbStayBindSlotView slot_10;         /* +0x010 */
    EnbGhostRegionBundleView region_34;  /* +0x034 */
} EnbGameLoadSceneView;

void *EnbGhostSceneObjA_Destroy(void *self_raw, s16 delete_flag);
void *EnbScreenQuadPassScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbMonitorCamScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRegionNode_Destroy_Alt(void *self_raw, s16 delete_flag);
void *EnbStaySceneWrap_Destroy(void *self_raw, s16 delete_flag);
void *EnbTitleSceneMgr_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainSceneStub_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainGameSceneMgr_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainGameSubBuf_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostTriggerGroupScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSceneLinkSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbTitleSceneWork_Destroy(void *self_raw, s16 delete_flag);
void *EnbBaseSceneWrap_Destroy(void *self_raw, s16 delete_flag);
void *EnbTitleAuxSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbStaySceneMgr_Destroy(void *self_raw, s16 delete_flag);
void *EnbEndingSceneMgr_Destroy(void *self_raw, s16 delete_flag);
void *EnbGameLoadScene_Destroy(void *self_raw, s16 delete_flag);

#endif /* ENB_FIELD_SCENE_DESTRUCTORS_H */
