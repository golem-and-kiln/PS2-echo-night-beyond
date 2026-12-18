#ifndef ENB_FIELD_MONITOR_SCREEN_SCENE_H
#define ENB_FIELD_MONITOR_SCREEN_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbMonitorScreenWidgetView {
    const void *vtable;
    u8 pad_04[0x04];
    void *sub_08;
    s32 pos_x_0c;
    s32 pos_y_10;
    u8 pad_14[0x34];
    EnbVec3f tint_48;
    u8 pad_54[0x1C];
} EnbMonitorScreenWidgetView;

typedef struct EnbMonitorScreenSceneState {
    const void *vtable_00;
    const void *vtable_04;
    u8 pad_08[0x08];
    const void *vtable_10;
    void *entry_list_items;
    s32 state_18;
    u8 pad_1c[0x44];
    const void *vtable_60;
    void *node_list_items;
    s32 node_list_count;
    s32 node_list_capacity;
    u8 pad_70[0x140];
    u8 vm_pushed_1b0;
    u8 pad_1b1[0x03];
    u8 file_handle_1b4[0x14];
    u8 task_tag_1c8[0x0C];
    f32 elapsed_1d4;
    s32 step_1d8;
    u8 cam_1dc[0xF4];
    u8 region_2d0[0x100];
    u8 zone_3d0[0x624];
    u8 ready_9f4;
    u8 pad_9f5[0x42F];
    u8 panel_e24[0x7C];
    u8 ptr_arr_ea0[0x348];
    u8 fade_11e8[0x14C];
    u8 pad_input_1334[0x4C];
    u8 sub_1380[0x1390];
    EnbVec3f pos_2710;
    f32 scale_271c;
    u8 *alloc_buf_2720;
    u32 alloc_word_2724;
    u8 alloc_owned_2728;
    u8 pad_2729[0x07];
    u8 view_target_active;
    u8 pad_2731[0x03];
    f32 sfx_timer_2734;
    s32 sfx_id_2738;
    u8 sfx_pending_273c;
    u8 pad_273d[0x03];
    u8 heap_guard_2740[0x10];
    EnbVec4f target_pos_2750;
} EnbMonitorScreenSceneState;

typedef struct EnbMonitorGhostKeyNodeHeader {
    u8 pad_00;
    u8 mode_01;
    u16 stride_02;
    u32 reserved_04;
    f32 timestamp_08;
} EnbMonitorGhostKeyNodeHeader;

typedef struct EnbMonitorPreviewSubVtable {
    u32 pad_00[6];
    s32 (*is_ready)(void *self);
} EnbMonitorPreviewSubVtable;

typedef struct EnbMonitorPreviewArgB {
    const EnbMonitorPreviewSubVtable *vtable;
    void *preview_data;
    s32 primary_offset;
    s32 secondary_offset;
} EnbMonitorPreviewArgB;

typedef struct EnbMonitorPreviewSubTarget {
    u8 pad_00[0x58];
    void *primary_widget;
    u8 pad_5c[0x74];
    void *secondary_widget;
} EnbMonitorPreviewSubTarget;

/* Monitor screen scene, FMG text bank, ghost sound query & preview scene dtors */
void EnbMonitorScreenScene_DrawDebugBox(void *scene_raw, void *viewport_raw);
void EnbMonitorScreenScene_ResetAndInit(void *scene_raw);
void EnbMonitorScreenScene_Draw(void *scene_raw, void *pad_input, f32 dt);
void EnbGameSceneMain_CleanupSub(void *scene_raw);
void EnbMonitorScreenScene_Cleanup(void *scene_raw);
void EnbMonitorScreenScene_StepUpdate(void *scene_raw);
void *EnbMonitorScreenScene_Construct(void *scene_raw);
void *EnbMonitorScreenScene_Destroy(void *scene_raw, s16 delete_flag);
const void *EnbMonitorScreenScene_GetTypeName(void);
void EnbMonitorScreenScene_DrawDebugBoxThunk(void *scene_sub_raw, void *viewport_raw);
void *EnbMonitorScreenScene_DestroyThunk(void *scene_sub_raw, s16 delete_flag);
void EnbFmgTextBank_Construct(void *bank_raw);
s32 EnbFmgTextBank_Load(void *res_dir_or_bank, const char *path, void *aux);
void EnbGhostSound_QueryKeyframes(EnbGhostSoundEvalCursor *out_cursor, EnbGhostSoundSlot *slot, u8 mode, f32 dt_frames);
void EnbGameSubSys_Cleanup(void *sub_raw);
void EnbPreviewSceneDebug_DrawBoxThunk(void *scene_raw);
void EnbPreviewSceneMain_Destroy(void *scene_raw, void *arg_b);

#endif
