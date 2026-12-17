#ifndef PLAYER_SUIT_VISOR_H
#define PLAYER_SUIT_VISOR_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbVisorPoint2f {
    f32 x;
    f32 y;
} EnbVisorPoint2f;

typedef struct EnbVisorEdgeStripView {
    const void *vtable;
    EnbVisorPoint2f *points;
    s32 point_count;
    s32 capacity;
    EnbVisorPoint2f points_buf[128];
} EnbVisorEdgeStripView;

typedef struct EnbVisorTierTint {
    u32 rgba;
    f32 scale;
    s32 rate;
} EnbVisorTierTint;

typedef struct EnbVisorSceneBlock {
    u8 res_list_00[0x7C];
    u8 ptr_array_7c[0x22C];
    u8 inline_stream_2a8[0x118];
    u8 region_table_3c0[0x14C];
    u8 aux_rect_50c[0x44];
} EnbVisorSceneBlock;

typedef struct EnbVisorSlotNodeView {
    u8 pad_00[0x0C];
    s32 tex_w;
    s32 tex_half_h;
    u32 rgba_14;
    u8 pad_18[0x28];
    s32 pos_x;
    s32 pos_y;
    f32 disp_pos[3];
} EnbVisorSlotNodeView;

typedef struct EnbVisorResBufView {
    const void *vtable;
    u32 buf_data;
    u32 buf_size;
    u8 buf_owned;
    u8 pad_0d[3];
    u32 entry_data;
    u32 entry_count;
} EnbVisorResBufView;

typedef struct EnbVisorTweenVtable {
    u32 reserved_00[3];
    void (*get_rgba)(void *self, u32 *out_rgba);
    u32 reserved_10[6];
    void (*step_tween)(void *self, f32 dt);
} EnbVisorTweenVtable;

typedef struct EnbVisorTweenView {
    const EnbVisorTweenVtable *vtable;
    u8 loop_mode;
    u8 anim_active;
    u8 flags_06;
    u8 pad_07;
    u8 pad_08[0x10];
    f32 color_a;
    u8 pad_1c[0x10];
    f32 color_b;
    u8 pad_30[0x14];
    f32 tint_vec[3];
    void *slots_4c[2];
} EnbVisorTweenView;

typedef struct EnbSuitVisorState {
    const void *vtable;
    EnbVisorSceneBlock vp_block;
    u32 rng_seed;
    s32 alert_value;
    s32 scan_phase;
    s32 clip_edge_hit;
    f32 alert_norm;
    f32 viewport_w_f;
    f32 viewport_half_h_f;
    s32 tex_w;
    s32 tex_half_h;
    f32 cursor_x;
    f32 cursor_y;
    f32 vel_x;
    f32 vel_y;
    f32 max_amp;
    f32 min_amp;
    EnbVisorEdgeStripView edge_strip;
    u32 param_9a0;
    EnbVisorTierTint tier_tints[3];
    u32 tier3_rgba;
    f32 tier3_scale;
    s32 alert_tier;
    EnbVisorResBufView res_buf_9d4;
    EnbVisorTweenView tween_9ec;
    f32 fade_duration_a40;
} EnbSuitVisorState;

typedef struct EnbVisorRootFolderVtable {
    u32 reserved_00[3];
    void (*remove_item)(void *self, void *item);
} EnbVisorRootFolderVtable;

typedef struct EnbVisorRootFolderObj {
    const EnbVisorRootFolderVtable *vtable;
} EnbVisorRootFolderObj;

typedef struct EnbVisorRouteTableData {
    u8 pad_00[0x9A4];
    s32 *route_ids;
    s32 route_count;
    u8 pad_9ac[0x14];
    EnbGhostManipRouteTable *route_entries;
    s32 default_route_idx;
} EnbVisorRouteTableData;

typedef struct EnbVisorRouteTableVec {
    const void *vtable;
    EnbGhostManipRouteTable *items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbVisorRouteTableVec;

typedef struct EnbVisorRouteIter {
    void *id_ptr;
    void *entry_ptr;
} EnbVisorRouteIter;

typedef struct EnbVisorRouteCopyView {
    char name[32];
    s32 flags;
    s32 route_id;
    f32 vals[28];
} EnbVisorRouteCopyView;

/* 0x00238060 */
void EnbSuitVisor_SyncAlertTier(void *visor_raw);
/* 0x002380C0 */
void EnbSuitVisor_StepWaveform(void *visor, f32 dt);
/* 0x002387E0 */
void EnbSuitVisor_UpdateDigitWidgets(void *visor);
/* 0x002389D0 */
void *EnbSuitVisor_Construct(void *visor_raw);
/* 0x00238B60 */
void EnbSuitVisor_RegisterTweaker(void *visor, EnbTweakerFolder *folder);
/* 0x002398A0 */
void EnbSuitVisor_Render(void *visor_raw, void *viewport_raw);
/* 0x0023A140 */
void EnbSuitVisor_SetHudHidden(void *visor_raw, s32 hidden);
/* 0x0023A160 */
void EnbSuitVisor_ResetState(void *visor_raw);
/* 0x0023A200 */
void EnbSuitVisor_Step(void *visor_raw, f32 dt);
/* 0x0023A430 */
void EnbWorldGraphB_ReleaseNodes(void *graph_b);
/* 0x0023A460 */
void EnbSuitVisor_ClearScanTrace(void *visor);
/* 0x0023A4D0 */
void EnbSuitVisor_ResetCounters(void *visor);
/* 0x0023A500 */
void EnbSuitVisor_Init(void *visor_raw);
/* 0x0023A790 */
void EnbSuitVisor_ClearSlotRefs(void *visor);
/* 0x0023A850 */
const EnbGhostManipRouteTable *EnbGhostRouteTable_FindByName(void *data_loader, const char *name_str);
/* 0x0023A8E0 */
const EnbItemTableEntry *EnbItemTable_FindEntry(const void *item_table, s32 item_id);
/* 0x0023B6A0 */
void *EnbGhostRouteIter_Init(void *iter, void *id_ptr, void *entry_ptr);
/* 0x0023B6B0 */
EnbGhostManipRouteTable *EnbGhostRouteVec_Data(void *vec);
/* 0x0023B6C0 */
void EnbGhostRouteVec_InsertAt(void *vec, s32 idx, const EnbGhostManipRouteTable *entry);
/* 0x0023B780 */
EnbGhostManipRouteTable *EnbGhostRouteEntry_CopyAssign(EnbGhostManipRouteTable *dst, const EnbGhostManipRouteTable *src);
/* 0x0023B8B0 */
EnbGhostManipRouteTable *EnbGhostRouteVec_At(void *vec, s32 idx);
/* 0x0023B8D0 */
EnbGhostManipRouteTable *EnbGhostRouteEntry_CopyFields(EnbGhostManipRouteTable *dst, const EnbGhostManipRouteTable *src);
/* 0x0023BA00 */
void EnbGhostRouteVec_Init(void *vec, s32 capacity);
/* 0x0023BA60 */
s32 EnbGhostRouteVec_AllocStorage(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
/* 0x0023BBE0 */
EnbGhostManipRouteTable *EnbGhostRouteEntry_Construct(EnbGhostManipRouteTable *entry);
/* 0x0023BC40 */
void **EnbSuitVisor_GetSlotPtrAt(void **slots, s32 idx);

#endif /* PLAYER_SUIT_VISOR_H */
