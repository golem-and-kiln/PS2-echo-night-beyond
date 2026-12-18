#ifndef ENB_MENU_LOGO_START_SCENES_H
#define ENB_MENU_LOGO_START_SCENES_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbLogoChildVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
} EnbLogoChildVtable;

typedef struct EnbLogoChildObj {
    const EnbLogoChildVtable *vtable;
} EnbLogoChildObj;

typedef struct EnbLogoScreenInfo {
    const char *path_00;
    const char *label_04;
} EnbLogoScreenInfo;

typedef struct EnbFromLogoFileMgrView {
    u32 bind_base_data;                  /* +0x00 */
    const void *link_vtable_04;          /* +0x04 */
    u32 buf_data;                        /* +0x08 */
    u32 buf_size;                        /* +0x0C */
    u8 active_10;                        /* +0x10 */
    u8 reserved_11[3];                   /* +0x11 */
} EnbFromLogoFileMgrView;

typedef struct EnbFromLogoSubView {
    const void *vtable;                  /* +0x00 */
    const void *sub_vtable_04;           /* +0x04 */
    u8 reserved_08[0x10];                /* +0x08 */
    const void *res_list_vt_18;          /* +0x18 */
    u8 reserved_1c[0x10];                /* +0x1C */
    u8 vm_pushed_2c;                     /* +0x2C */
    u8 reserved_2d[0x03];                /* +0x2D */
    EnbFromLogoFileMgrView file_mgr_30;  /* +0x30 */
    EnbTaggedTaskDescriptor task_desc_44;/* +0x44 */
    EnbLogoChildObj *agetec_logo_50;     /* +0x50 */
    EnbLogoChildObj *from_logo_54;       /* +0x54 */
    u8 reserved_58[0x30];                /* +0x58 */
    u8 entry_list_88[0x23C];             /* +0x88 */
    u8 stream_2c4[0x118];                /* +0x2C4 */
    u8 table_3dc[0x100];                 /* +0x3DC */
} EnbFromLogoSubView;

typedef struct EnbLogoScreenView {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x08];                /* +0x008 */
    const EnbLogoScreenInfo *info_10;    /* +0x010 */
    f32 elapsed_time_14;                 /* +0x014 */
    const void *res_list_vt_18;          /* +0x018 */
    u8 reserved_1c[0x6C];                /* +0x01C */
    u8 channel_desc_88[0x23C];           /* +0x088 */
    u8 byte_stream_2c4[0x118];           /* +0x2C4 */
    u8 table_3dc[0x14C];                 /* +0x3DC */
    EnbDebugPollPadBuf pad_528;          /* +0x528 */
} EnbLogoScreenView;

typedef struct EnbLogoDrawCoreView {
    u8 reserved_00[0x344];               /* +0x000 */
    u8 fade_ctrl_344[0x40];              /* +0x344 */
} EnbLogoDrawCoreView;

typedef struct EnbLogoRenderSlotView {
    const void *vtable;                  /* +0x00 */
    u32 node_04;                         /* +0x04 */
} EnbLogoRenderSlotView;

typedef struct EnbLogoThunkOffsetView {
    const void *sub_vtable;              /* +0x00 (+0x04 of parent) */
} EnbLogoThunkOffsetView;

void EnbFromLogoRenderSlot_Submit(void *slot_raw);
void *EnbFromLogoSub_Destroy(void *self_raw, s16 delete_flag);
s32 EnbFromLogoSub_OnDone(void *sub_raw);
void EnbFromLogoSub_BeginFade(void *sub_raw);
s32 EnbFromLogoSub_OnSkip(void *sub_raw);
void EnbFromLogoSub_Exit(void *sub_raw);
void EnbFromLogoSub_Enter(void *sub_raw);
void EnbStartCheckSub_Cleanup(void *sub_raw);
const void *EnbAgetecLogoScene_GetTypeName(void);
void EnbLogoScreenBase_ReleaseList(void *logo_raw);
void *EnbAgetecLogo_Create(void *owner_raw);
void *EnbFromLogo_Create(void *owner_raw);
void EnbLogoScreen_RenderOverlay(void *logo_raw, void *viewport_raw);
void EnbLogoScreen_StepInputAndTimer(void *logo_raw, f32 dt);
void EnbLogoScreen_Enter(void *logo_raw);
void *EnbLogoScreen_Construct(void *logo_raw, void *owner_raw, const void *info_raw);
void EnbLogoScreen_SubmitRender(void *slot_raw);
void EnbLogoScreen_RenderOverlayThunk(void *sub_raw, void *viewport_raw);
void *EnbFromLogoSub_DestroyThunk(void *sub_raw, s16 delete_flag);
void *EnbFromLogoScene_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* ENB_MENU_LOGO_START_SCENES_H */
