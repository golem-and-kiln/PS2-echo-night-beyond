#ifndef ENB_MENU_PREVIEW_MODEL_MENU_H
#define ENB_MENU_PREVIEW_MODEL_MENU_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPreviewModelEntry {
    s32 stage_id;
    s32 slot_count;
    s32 start_idx;
    s32 end_idx;
    f32 cam_params[6];
    u8 bypass_flag;
    u8 pad_29[3];
    s32 area_count;
    f32 min_zoom;
    f32 max_zoom;
    u8 pad_38[8];
} EnbPreviewModelEntry;

typedef struct EnbPreviewModelEntryTable {
    EnbOwnedMemBuf buf_00;
    s32 *count_ptr;
    EnbPreviewModelEntry *entries;
    s32 *area_ids;
} EnbPreviewModelEntryTable;

typedef struct EnbPreviewModelSlotPair {
    s32 id;
    s32 state;
} EnbPreviewModelSlotPair;

typedef struct EnbPreviewCamTarget {
    u32 reserved_00;
    void *bounds_ptr;
    s32 count;
    s32 capacity;
} EnbPreviewCamTarget;

typedef struct EnbPreviewCamEntryArray {
    void *data;
    s32 count;
    u8 owned;
    u8 pad_09[3];
} EnbPreviewCamEntryArray;

typedef struct EnbPreviewModelSubVtable {
    void *reserved_00[3];
    void (*bind_loader)(void *self, void *loader_sub);
    void (*cleanup)(void *self);
    void (*init_pose)(void *self, const char *name);
} EnbPreviewModelSubVtable;

typedef struct EnbPreviewModelObj {
    void *loader_sub_00;
    const EnbPreviewModelSubVtable *sub_vtable_04;
    void *sub_slots_08[5];
    EnbPreviewModelEntryTable *entry_table_1c;
    s32 active_id_20;
    const EnbPreviewModelEntry *resolved_entry_24;
    u8 bypass_unlock_28;
    u8 pad_29[3];
} EnbPreviewModelObj;

typedef struct EnbPreviewModelMenu {
    EnbPreviewModelObj *obj_00;
    EnbPreviewModelEntryTable table_04;
    EnbPreviewModelEntry *entry_20;
    s32 cur_entry_id_24;
    u8 bypass_unlock_28;
    u8 pad_29[3];
    EnbPreviewCamTarget cam_target_2c;
    EnbPreviewCamEntryArray pair_arr_3c;
    f32 timer_48;
    f32 duration_4c;
    EnbVec4f start_pos_50;
    EnbVec4f target_pos_60;
    EnbVec3f pad_pos_70;
    u32 reserved_7c;
    char selected_name_80[0x80];
    s32 cur_id_100;
} EnbPreviewModelMenu;

void *EnbMenu_PreviewModel_ResolveEntry(void *table_raw, s32 map_id, s32 bypass_unlock);
void EnbMenu_PreviewModel_Select(void *preview_raw, s32 model_id);
void EnbMenu_PreviewModel_Draw(void *preview_raw, void *viewport_raw);
void EnbMenu_PreviewModel_Update(void *preview_raw, void *pad_input, f32 dt);
void EnbGhostNodeHolder_Cleanup(void *holder_raw);
void EnbPreviewCamTarget_SetBounds(void *target_raw, void *bounds_ptr, s32 count);
void *EnbPreviewCamEntry_GetSlot(void *arr_raw, s32 index);
s32 EnbPreviewCamEntry_Alloc(void *arr_raw, s32 count);
s32 EnbPreviewCamEntry_AllocTagged(void *arr_raw, s32 count, const char *tag_fmt, ...);
s32 EnbMenu_PreviewModel_FindId(void *preview_raw);
void *EnbMenu_PreviewModel_LookupTex(void *preview_raw, s32 slot_idx);
void *EnbMenu_PreviewModel_LookupSlotTex(void *preview_raw, s32 slot_idx);
u8 EnbMenu_PreviewModel_LoadResources(void *preview_raw, s32 mode);
void EnbMenu_PreviewModel_ResetState(void *preview_raw);

#endif
