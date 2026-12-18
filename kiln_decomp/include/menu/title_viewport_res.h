#ifndef ENB_MENU_TITLE_VIEWPORT_RES_H
#define ENB_MENU_TITLE_VIEWPORT_RES_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local internal structures (not used in exported prototypes) */

typedef struct EnbResDirHeader {
    u32 magic;
    s32 entry_count;
    u32 reserved_08;
    s32 tex_count;
    u32 tex_table_offset;
    u32 meta_table_offset;
    u32 name_table_offset;
} EnbResDirHeader;

typedef struct EnbResDirItemDesc {
    u32 reserved_00[5];
    s32 tex_meta_idx;
    u32 reserved_18[10];
} EnbResDirItemDesc;

typedef struct EnbResEntryNode {
    const void *vtable;
    void *tex_entry;
    u8 reserved_08[0x60];
    void *owner_vp;
    u8 reserved_6c[0x0C];
} EnbResEntryNode;

typedef struct EnbResMetaInner {
    s32 slot_id;
} EnbResMetaInner;

typedef struct EnbResArray {
    EnbResEntryNode *items;
    s32 count;
    u8 owned;
    u8 pad_09[3];
} EnbResArray;

typedef struct EnbResPackedBuf {
    EnbOwnedMemBuf buf;
    void *data_ptr;
    u32 entry_count;
} EnbResPackedBuf;

typedef struct EnbMenuProjSub {
    const void *vtable;
    u32 reserved_04;
    u32 reserved_08;
    EnbOwnedMemBuf mem_buf;
    void *items;
    u32 item_count;
    u8 owned;
    u8 pad_25[3];
    u32 reserved_28;
    u32 reserved_2c;
    u8 state_block[0x100];
    f32 cur_time;
    f32 duration;
    void *target_obj;
    f32 vec_13c[3];
    s32 mode_148;
} EnbMenuProjSub;

typedef struct EnbTitleWidgetSlot {
    const EnbDebugWidgetVtable *vtable;
    u8 active_flag;
    u8 pad_05[3];
    u8 reserved_08[0x18];
    void *parent_panel;
} EnbTitleWidgetSlot;

typedef struct EnbSceneResList {
    const void *vtable;
    EnbOwnedMemBuf dir_buf;
    EnbResDirHeader *dir_hdr;
    void *meta_ptr;
    void *item_descs_ptr;
    u32 reserved_20;
    const char *tex_names_ptr;
    u8 reserved_28[0x08];
    EnbTextureBank tex_bank;
    EnbResArray res_array;
    void *res_slots[64];
    void *child_slots[8];
    u8 panel_data[0x100];
    void *widget_slots[4];
    u8 reserved_2ac[0x08];
    u32 state_2b4;
    u8 reserved_2b8[0x104];
    s32 active_panel_idx;
    s32 max_res_slot_idx;
    EnbMenuProjSub proj_sub;
    u32 pad_state_510[5];
    u8 pad_mid_524[0x24];
    s32 active_slot_548;
} EnbSceneResList;

typedef struct EnbGhostWorldNodeBase {
    u8 reserved_00[0x14];
    s32 dir_hdr_ptr;
    s32 meta_table_ptr;
    s32 item_descs_ptr;
    s32 res_table_word;
    s32 tex_names_ptr;
    s32 aux_state_a;
    s32 aux_state_b;
} EnbGhostWorldNodeBase;

typedef struct EnbTitleElemVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*step_res)(void *self, f32 dt);
} EnbTitleElemVtable;

typedef struct EnbTitlePanelStepVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*step_panel)(void *self, void *pad_input, s32 is_active, f32 dt);
} EnbTitlePanelStepVtable;

typedef struct EnbTitleElemHeader {
    const EnbTitleElemVtable *vtable;
} EnbTitleElemHeader;

typedef struct EnbTitlePanelHeader {
    const EnbTitlePanelStepVtable *vtable;
} EnbTitlePanelHeader;

/* Exported function prototypes */
void EnbTitleViewport_DispatchListPtmf(void *vp_raw, s32 ptmf_idx, void *arg);
void EnbTitleViewport_StepUpdate(void *vp_raw, void *pad_input, f32 dt);
void EnbTitleViewport_PollAndStep(void *vp_raw, f32 dt);
void *EnbDrawViewport_Construct(void *vp);
void EnbTitleViewport_AttachEntry(void *vp_raw, s32 slot_idx, void *entry_raw);
void EnbTitlePanel_RegisterWidget(void *panel_raw, s32 slot_idx, void *widget_raw);
void EnbTitlePanel_BindChild(void *panel_raw, s32 slot_idx, void *child_raw);
void EnbSceneResList_Cleanup(void *list_raw);
void EnbSceneResList_LoadFromPath(void *list_raw, const char *path, s32 mode);
s32 EnbSceneResList_AllocEntries(void *arr_raw, s32 count, const char *fmt, ...);
void EnbSceneResList_BindSlotTex(void *list_raw, void *vp_raw, u32 entry_idx);
void *EnbSceneResList_FindTexByStem(void *list_raw, const char *stem);
s32 EnbSceneResList_RegisterTexFile(void *list_raw, const char *path);
s32 EnbSceneResList_LoadFile(void *list_raw, const char *path, s32 vram_slots);
void EnbGhostWorldNodeBase_Clear(void *node);
void EnbSceneResHeader_ResetBuf(void *buf_raw);
void *EnbSceneResList_GetSubVecItem(void *obj_raw, s32 idx);
void EnbSceneResList_CopyVecItemZ(void *out_raw, void *obj_raw, s32 idx);
s32 EnbSceneResList_LoadPackedBuf(void *buf_raw, const char *path);
void EnbTitleViewport_SetActiveSlotPtr(void *vp_raw, const s32 *slot_ptr);
void *EnbTitleViewport_IndexVec4Entry(void *vec_hdr_raw, s32 idx);
void *EnbTitleViewport_IndexPtrSlot(void *slots_raw, s32 idx);
void EnbDrawViewport_ProjCleanup(void *sub_raw);
void EnbDrawViewport_ProjInit(void *sub);
void EnbDrawViewport_Noop(void *obj);

#endif
