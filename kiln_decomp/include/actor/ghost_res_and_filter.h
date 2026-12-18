#ifndef ACTOR_GHOST_RES_AND_FILTER_H
#define ACTOR_GHOST_RES_AND_FILTER_H

#include "common.h"

typedef struct EnbGhostResEntryVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
} EnbGhostResEntryVtable;

typedef struct EnbGhostResGroupVtable {
    u32 reserved_00[3];
    void (*load_path)(void *self, const char *path);
    void (*cleanup_slot)(void *self);
} EnbGhostResGroupVtable;

typedef struct EnbGhostResEntryObj {
    const EnbGhostResEntryVtable *vtable;
    u32 reserved_04;
    const EnbGhostResGroupVtable *group_vtable_08;
    u8 group_body_0c[0x96C];
    u8 scene_vmd_978[0x188];
    u8 vmd_effect_b00[0x110];
    u8 scene_vmd_c10[0x188];
    u8 vmd_effect_d98[0x110];
    u32 stay_buf_tag_ea8;
    const void *stay_buf_vtable_eac;
    u8 stay_buf_body_eb0[0x0C];
    char name_ebc[0x20];
    s32 ref_count_edc;
} EnbGhostResEntryObj;

typedef struct EnbGhostResArrayView {
    const void *vtable;
    void **items_04;
    s32 count_08;
    s32 capacity_0c;
} EnbGhostResArrayView;

typedef struct EnbGhostResManagerView {
    const void *vtable;
    const void *list_vtable_04;
    EnbGhostResEntryObj **entries_08;
    s32 count_0c;
    s32 capacity_10;
} EnbGhostResManagerView;

typedef struct EnbGhostFilterTargetVtable {
    u32 reserved_00[2];
    s32 (*step)(void *self, u32 *word_ptr, f32 duration);
} EnbGhostFilterTargetVtable;

typedef struct EnbGhostFilterTargetObj {
    const EnbGhostFilterTargetVtable *vtable;
} EnbGhostFilterTargetObj;

typedef struct EnbGhostFilterTargetDesc {
    u32 table_word_00;
    u32 *stream_04;
} EnbGhostFilterTargetDesc;

typedef struct EnbGhostFilterSlotView {
    u8 state_00;
    u8 pad_01[3];
    u32 cur_word_04;
    u32 table_word_08;
    u32 *stream_ptr_0c;
    void *buf_begin_10;
    void *buf_end_14;
    void *buf_cur_18;
    u32 inline_buf_1c[8];
    s32 step_status_3c;
    f32 sub_timer_40;
    f32 total_timer_44;
} EnbGhostFilterSlotView;

void EnbGhostResManager_Init(void *res_mgr);
void EnbGhostResManager_UnloadByName(void *res_mgr, const char *res_name);
void *EnbGhostResManager_DestroyEntry(void *entry_raw, s16 delete_flag);
void *EnbGhostResManager_LoadByName(void *res_mgr, const char *res_name);
void EnbGhostResManager_Cleanup(void *res_mgr);
void EnbGhostResEntry_ResetNameAndRef(void *entry_raw);
void *EnbGhostRes_EraseSlotAt(void *list_raw, s32 index);
void EnbGhostFilterSlot_Release(void *slot_raw);
s32 EnbGhostFilterSlot_Apply(void *slot_raw, void *target, f32 duration);
void *EnbGhostFilterSlot_BindHandle(void *slot_raw);
void EnbGhostFilterSlot_SetTarget(void *slot_raw, void *target);
void EnbGhostFilterSlot_Reset(void *slot_raw);

#endif
