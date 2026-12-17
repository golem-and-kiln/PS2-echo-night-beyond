#ifndef ENB_MENU_DRAMA_VIEW_SCENE_H
#define ENB_MENU_DRAMA_VIEW_SCENE_H

#include "common.h"
#include "types/all_types.h"

/* Forward declarations for internal view helpers in drama_view_scene. */
typedef struct EnbDramaCmdParam {
    s32 scene_id; /* +0x00 */
    s32 param_04; /* +0x04 */
    u8 reserved_08[0x08];
    s32 param_10; /* +0x10 */
} EnbDramaCmdParam;

typedef struct EnbDramaCutsceneEntry {
    u8 cutscene_type; /* +0x00 */
    u8 reserved_01[0x11];
    char scene_name[0x20]; /* +0x12 */
} EnbDramaCutsceneEntry;

typedef struct EnbDramaBindEntry {
    s32 scene_id; /* +0x00 */
    u8 reserved_04[0x08];
    const char *obj_name; /* +0x0C */
} EnbDramaBindEntry;

typedef struct EnbDramaSlotEntryVtable {
    u32 reserved_00[0x15];
    void *(*get_wrap_obj)(void *obj); /* +0x54 */
    u32 reserved_58;
    void (*dispatch_cmd)(void *wrap_obj, s32 arg_a, s32 arg_b); /* +0x5C */
} EnbDramaSlotEntryVtable;

typedef struct EnbDramaSlotWrapObj {
    const EnbDramaSlotEntryVtable *vtable; /* +0x00 */
} EnbDramaSlotWrapObj;

typedef struct EnbDramaSlotEntry {
    const void *vtable; /* +0x00 */
    EnbDramaSlotWrapObj *wrap_obj; /* +0x04 */
    char name[0x20]; /* +0x08 */
    s32 scene_id; /* +0x28 */
} EnbDramaSlotEntry;

typedef struct EnbDramaSlotArray {
    EnbDramaSlotEntry *items; /* +0x00 */
    s32 count; /* +0x04 */
    u8 owned; /* +0x08 */
    u8 pad_09[3];
} EnbDramaSlotArray;

typedef struct EnbDramaScreenFilterVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
    u32 reserved_0c[4];
    void (*render)(void *self, void *viewport); /* +0x1C */
} EnbDramaScreenFilterVtable;

typedef struct EnbDramaScreenFilter {
    const EnbDramaScreenFilterVtable *vtable; /* +0x00 */
    u8 reserved_04[0x0C];
    f32 rect_x0; /* +0x10 */
    f32 rect_y0; /* +0x14 */
    f32 rect_x1; /* +0x18 */
    f32 rect_y1; /* +0x1C */
} EnbDramaScreenFilter;

typedef struct EnbDramaScreenFlareVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
    void (*render)(void *self, void *viewport); /* +0x0C */
} EnbDramaScreenFlareVtable;

typedef struct EnbDramaScreenFlare {
    const EnbDramaScreenFlareVtable *vtable; /* +0x00 */
    u8 reserved_04[0x10];
    const void *aux_vtable; /* +0x14 */
} EnbDramaScreenFlare;

typedef struct EnbDramaAudioCbVtable {
    u32 reserved_00[3];
    void (*load_cap)(void *self, void *data_ptr); /* +0x0C */
    void (*cleanup)(void *self); /* +0x10 */
    void (*reset)(void *self, s32 arg_a, s32 arg_b); /* +0x14 */
} EnbDramaAudioCbVtable;

typedef struct EnbDramaAudioSub {
    const EnbDramaAudioCbVtable *vtable; /* +0x00 */
    u8 reserved_04[0x10];
} EnbDramaAudioSub;

typedef struct EnbDramaViewVtable {
    u32 reserved_00[0x32];
    void (*on_trigger)(void *view); /* +0xC8 */
} EnbDramaViewVtable;

typedef struct EnbDramaEnvSceneView {
    u8 reserved_00[0x4320];
    u8 draw_target_pool[0x7B1];
    u8 stepped_flag; /* +0x4AD1 */
} EnbDramaEnvSceneView;

typedef struct EnbDramaView {
    const EnbDramaViewVtable *vtable; /* +0x0000 */
    const void *sub_vtable_04; /* +0x0004 */
    u8 reserved_08[0x08];
    u8 render_slot[0x0C]; /* +0x0010 */
    s32 state_1c; /* +0x001C */
    EnbDramaEnvSceneView *env_scene_20; /* +0x0020 */
    u32 trigger_mask_24; /* +0x0024 */
    f32 elapsed_sec_28; /* +0x0028 */
    u8 paused_2c; /* +0x002C */
    u8 pad_2d[3];
    u8 draw_camera[0x20]; /* +0x0030 */
    f32 cam_matrix[16]; /* +0x0050 */
    u8 cam_tail[0x44]; /* +0x0090 */
    u32 cam_fade_cb_ctx; /* +0x00D4 */
    u8 camera_label[0xBA0]; /* +0x00D8 */
    u8 reserved_c78[0xA8];
    u8 sound_core[0x70]; /* +0x0D20 */
    s32 scene_timer_idx; /* +0x0D90 */
    u8 reserved_d94[4];
    u8 fmg_bank[0x30]; /* +0x0D98 */
    char scene_label[0x20]; /* +0x0DC8 */
    s32 cutscene_idx; /* +0x0DE8 */
    s32 bind_arg_dec; /* +0x0DEC */
    void *cam_label_ptr; /* +0x0DF0 */
    void *movie_player_ptr; /* +0x0DF4 */
    s32 cap_active_state; /* +0x0DF8 */
    EnbDramaAudioSub audio_sub; /* +0x0DFC */
    EnbOwnedMemBuf cap_buf; /* +0x0E10 */
    s32 voice_handle; /* +0x0E20 */
    u8 scene_link_cur[0x18]; /* +0x0E24 */
    const void *cam_file_vtable; /* +0x0E3C */
    u8 pad_ctrl_active; /* +0x0E40 */
    u8 pad_e41[3];
    u8 pad_viewport[0x550]; /* +0x0E44 */
    s32 movie_player_vtbl_placeholder; /* +0x1394 */
    s32 movie_state; /* +0x1398 */
    u8 reserved_139c[0x20];
    u8 movie_field_13bc[0x20]; /* +0x13BC */
    EnbDramaSlotArray slot_array; /* +0x13DC */
    u8 polyg_emitter[0x11F9]; /* +0x13E8 */
    u8 movie_active_25e1; /* +0x25E1 */
    u8 reserved_25e2[0x16];
    EnbOwnedMemBuf pgb_buf; /* +0x25F8 */
    EnbOwnedMemBuf polyg_buf; /* +0x2608 */
    s32 cutscene_type; /* +0x2618 */
    u8 scene_link_cur_261c[0x14]; /* +0x261C */
    EnbDramaScreenFilter *screen_filter; /* +0x2630 */
    EnbDramaScreenFlare *screen_flare; /* +0x2634 */
    void *ghost_flare; /* +0x2638 */
} EnbDramaView;

typedef struct EnbDramaViewSiblingBase {
    const void *vtable; /* +0x0000 */
    const void *sub_vtable_04; /* +0x0004 */
    u8 camera_label[0xC48]; /* +0x0008 */
    u8 sound_core[4]; /* +0x0C50 */
    u8 trail_slot[0x0C]; /* +0x0C54 */
    u8 voice_slot[0x44]; /* +0x0C60 */
    u8 emitter_holder[0x24]; /* +0x0CA4 */
    const void *fmg_vtable; /* +0x0CC8 */
    u8 fmg_body[0x2C]; /* +0x0CCC */
    char scene_label[0x20]; /* +0x0CF8 */
    s32 cutscene_idx; /* +0x0D18 */
} EnbDramaViewSiblingBase;

typedef struct EnbDramaPadPollInput {
    u32 reserved_00; /* +0x00 */
    u32 pressed_buttons; /* +0x04 */
} EnbDramaPadPollInput;

typedef struct EnbDramaViewportTexView {
    u8 reserved_00[0x200];
    const EnbScreenTexDesc *tex_stack_top; /* +0x200 */
} EnbDramaViewportTexView;

typedef struct EnbDramaCoreEnvView {
    u32 header_word; /* +0x00 */
    const u8 *env_sub_04; /* +0x04 */
} EnbDramaCoreEnvView;

typedef struct EnbDramaCoreEnvSubView {
    u8 reserved_00[0x14];
    const u8 *filter_rgb; /* +0x14 */
} EnbDramaCoreEnvSubView;

typedef struct EnbDramaMapEnvView {
    u8 reserved_00[0x374];
    u8 hud_filter_flag; /* +0x374 */
} EnbDramaMapEnvView;

typedef struct EnbDramaTitleViewport {
    const void *vtable; /* +0x0000 */
    const void *sub_vtable_04; /* +0x0004 */
    s32 mem_buf_04_data; /* +0x0008 */
    s32 mem_buf_04_size; /* +0x000C */
    u8 mem_buf_04_owned; /* +0x0010 */
    u8 reserved_11[0x3F];
    u32 node_state_word; /* +0x0050 */
    u32 entries_54_data; /* +0x0054 */
    u32 entries_54_capacity; /* +0x0058 */
    u8 entries_54_owned; /* +0x005C */
    u8 pad_5d[3];
    const void *cursor_vtable; /* +0x0060 */
    u32 mem_buf_60_data; /* +0x0064 */
    u32 mem_buf_60_size; /* +0x0068 */
    u8 mem_buf_60_owned; /* +0x006C */
    u8 pad_6d[3];
    u32 entries_70_data; /* +0x0070 */
    u32 entries_70_capacity; /* +0x0074 */
    u8 entries_70_owned; /* +0x0078 */
    u8 reserved_79[0x233];
    const void *slots_vtable; /* +0x02AC */
    u8 *slots_ptr; /* +0x02B0 */
    u32 slots_count; /* +0x02B4 */
    s32 slots_cap; /* +0x02B8 */
    u8 slots_buf[0x108]; /* +0x02BC */
    const void *proj_vtable; /* +0x03C4 */
    u32 proj_3c8; /* +0x03C8 */
    u32 proj_3cc; /* +0x03CC */
    const void *proj_3d0; /* +0x03D0 */
    u32 proj_3d4; /* +0x03D4 */
    u32 proj_3d8; /* +0x03DC - 4 */
    u8 proj_3dc; /* +0x03DC */
    u8 pad_3dd[3];
    u32 proj_3e0; /* +0x03E0 */
    u32 proj_3e4; /* +0x03E4 */
    u8 proj_3e8; /* +0x03E8 */
    u8 pad_3e9[3];
    u32 proj_3ec; /* +0x03EC */
    u32 proj_3f0; /* +0x03F0 */
    u8 reserved_3f4[0x11C];
    u8 debug_rect[0x40]; /* +0x0510 */
} EnbDramaTitleViewport;

void EnbDramaView_DispatchSceneCmd(void *view_raw, const void *cmd_raw);
void EnbDramaView_DestroySlotArray(void *view_raw);
void EnbDramaView_BindSceneSlots(void *view_raw, const void *unused_arg, s32 count, const void *entries_raw);
s32 EnbDramaView_AllocSceneSlotArray(void *slot_arr_raw, s32 count, const char *fmt, ...);
void *EnbDramaSlotEntry_Construct(void *slot_raw);
void EnbDramaView_OnVtableSlot13Noop(void);
void EnbDramaView_OnVtableSlot12Noop(void);
void EnbDramaView_ResetView(void *view_raw);
void EnbDramaView_ExitScene(void *view_raw);
void EnbDramaView_Render(void *view_raw, void *viewport_raw);
void EnbDramaView_StepPlayback(void *view_raw, void *pad_input_raw, f32 dt);
void EnbDramaView_EnterScene(void *view_raw);
void EnbTitleSceneMgr_CleanupSub(void *mgr_raw);
s32 EnbDramaView_LoadCutsceneAssets(void *view_raw, const void *entry_raw, s32 scene_idx, s32 flags);
char *EnbDramaView_FormatScenePath(char *dst, const char *fmt, ...);
s32 EnbDramaView_LoadCutscene(void *view_raw, const void *entry_raw, s32 scene_idx, s32 flags);
void *EnbDramaView_InitWork(void *view_raw);
void *EnbTitleSceneBase_Destroy(void *obj_raw, s16 delete_flag);
void *EnbTitleViewport_Construct(void *vp_raw);
const void *EnbDramaView_GetTitleTextEntry(void);

#endif
