#ifndef ENB_MENU_MENU_LAYOUT_INI_H
#define ENB_MENU_MENU_LAYOUT_INI_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local internal structures (not used in exported prototypes) */

typedef struct EnbMenuPtmfFloat {
    s32 delta;
    s32 vtable_offset;
    f32 (*fn)(const void *self);
} EnbMenuPtmfFloat;

typedef struct EnbMenuTweenVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*slot_0c)(void *self);
    u32 reserved_10[5];
    void (*on_wrap)(void *self, f32 overflow_dt);
    void (*step_update)(void *self, f32 dt);
} EnbMenuTweenVtable;

typedef struct EnbMenuTweenState {
    const EnbMenuTweenVtable *vtable;
    u8 loop_mode;
    u8 active;
    u8 track_mask;
    u8 pad_07;
    s32 start_x;
    s32 start_y;
    f32 pos_start_x;
    f32 pos_start_y;
    u32 start_rgba;
    s32 end_x;
    s32 end_y;
    f32 pos_end_x;
    f32 pos_end_y;
    u32 end_rgba;
    s32 cur_x;
    s32 cur_y;
    f32 cur_pos_x;
    f32 cur_pos_y;
    u32 cur_rgba;
    EnbMenuPtmfFloat eval_cb;
    f32 time;
    f32 duration;
} EnbMenuTweenState;

typedef struct EnbMenuLayoutFileHdr {
    u32 reserved_00[4];
    s32 entry_count;
} EnbMenuLayoutFileHdr;

typedef struct EnbMenuLayoutEntry {
    u8 reserved_00[0x14];
    u8 loop_mode;
    u8 pad_15[3];
    u8 flags_18;
    u8 pad_19[3];
    f32 duration;
    u32 track_offsets[6];
    u8 reserved_38[0x48];
} EnbMenuLayoutEntry;

typedef struct EnbMenuLayoutArray {
    void *items;
    s32 count;
    u8 owned;
    u8 pad_09[3];
} EnbMenuLayoutArray;

typedef struct EnbMenuLayoutMgr {
    const void *vtable;
    void *fade_slots;
    void *triggers;
    EnbOwnedMemBuf ini_buf;
    EnbMenuLayoutArray states_arr;
    EnbMenuLayoutFileHdr *hdr;
    void *entries_base;
} EnbMenuLayoutMgr;

/* Exported function prototypes */
void EnbMenuFade_StepAnimTracks(void *state_raw, f32 dt);
void EnbMenuFade_OnAnimWrap(void *state_raw, f32 overflow_dt);
void EnbMenuLayout_LoadIni(void *layout_raw, const char *path);
s32 EnbMenuLayout_AllocStates(void *arr_raw, s32 count, const char *fmt, ...);
void *EnbMenuAnimState_Construct(void *state_raw);
f32 EnbMenuTween_EvalSmoothstep(const void *tween_raw);
void EnbMenuTween_SetLoopMode(void *tween_raw, u8 mode);
void EnbMenuTween_StepUpdate(void *tween_raw, f32 dt);
s32 EnbMenuTween_StepDelta(void *tween_raw, f32 *cur_time_io);
void EnbMenuTween_ResetTime(void *tween_raw, f32 new_time);
f32 EnbMenuTween_EvalInvRatio(const void *tween_raw);
void EnbMenuTween_Init(void *tween_raw);
f32 EnbMenuTween_EvalRatio(const void *tween_raw);
void EnbMenuItem_DrawSlot(void *item_raw);
s32 EnbMenuPage_GetSlot5Active(const void *page_raw);
s32 EnbMenuPage_GetSlot6Active(const void *page_raw);
void *EnbMenuPanel_IndexSlot4(void *arr_raw, s32 idx);

#endif
