#ifndef TYPES_MENU_H
#define TYPES_MENU_H

#include "common.h"
#include "types/boot.h"
#include "types/core.h"
#include "types/field.h"
#include "types/player.h"
#include "types/save.h"
#include "types/render.h"
#include "types/objects.h"


/* Super-Wave B Types (menu.h) */

struct EnbEcho3App;

/* C++ pointer-to-member-function tuple used by debug command items (0x0C bytes on PS2). */
typedef struct EnbPtmf {
    s32 delta;
    s32 vtable_offset;
    void (*fn)(struct EnbEcho3App *app);
} EnbPtmf;

/* Combo-box label/value pair entry (0x08 bytes on PS2). */
typedef struct EnbDebugToggleOption {
    const char *label;
    s32 value;
} EnbDebugToggleOption;

/* Virtual method table shared by debug menu panels and widgets (up to 0x40 bytes on PS2). */
typedef struct EnbDebugWidgetVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*slot_0c)(void *self);
    void (*slot_10)(void *self);
    void (*slot_14)(void *self);
    void (*slot_18)(void *self);
    void (*slot_1c)(void *self);
    void (*slot_20)(void *self);
    void (*attach_subpanel)(void *self, void *subpanel);
    void (*add_child)(void *self, void *child, s32 visible);
    void (*slot_2c)(void *self);
    void (*slot_30)(void *self);
    void (*slot_34)(void *self);
    void (*slot_38)(void *self);
    void (*slot_3c)(void *self);
} EnbDebugWidgetVtable;

/* Base debug menu widget node (0x54 bytes on PS2). */
typedef struct EnbDebugWidgetBase {
    const EnbDebugWidgetVtable *vtable;
    u8 visible_flag;
    u8 pad_05[3];
    s32 parent_node;
    s32 prev_node;
    s32 next_node;
    char label[64];
} EnbDebugWidgetBase;

/* Command-label debug menu item dispatching a PTMF on EnbEcho3App (0x68 bytes on PS2). */
typedef struct EnbDebugCommandLabel {
    EnbDebugWidgetBase base;
    void *target_obj;
    EnbPtmf callback;
    u32 callback_param;
} EnbDebugCommandLabel;

/* Combo-box selector debug menu item (0x74 bytes on PS2). */
typedef struct EnbTweakerOption {
    const char *label;
    s32 value;
} EnbTweakerOption;


typedef struct EnbDebugComboBox {
    const EnbDebugWidgetVtable *vtable;
    u8 widget_storage[0x5C];
    s32 max_option_index;
    u32 reserved_64;
    u8 *target_byte;
    s32 selected_index;
    const EnbTweakerOption *options;
} EnbDebugComboBox;

/* Base toggle/pad debug menu item (0x20+ bytes on PS2). */
typedef struct EnbDebugToggleItem {
    const EnbDebugWidgetVtable *vtable;
    u8 reserved_04[0x1C];
} EnbDebugToggleItem;

/* Debug menu panel header (0x470 bytes on PS2). */
typedef struct EnbDebugPanel {
    const EnbDebugWidgetVtable *vtable;
    u8 reserved_04[0x50];
    EnbDebugWidgetBase sub_widget;
    u8 reserved_a8[0x3C8];
} EnbDebugPanel;

/* GS register editor sub-panel list storage embedded at +0x468 (0x110 bytes on PS2). */
typedef struct EnbDebugGsRegList {
    const void *vtable;
    void **items;
    s32 count;
    s32 capacity;
    void *inline_items[64];
} EnbDebugGsRegList;

/* GS register editor panel with inline list of child register sub-panels (0x578 bytes on PS2). */
typedef struct EnbDebugGsRegPanel {
    const EnbDebugWidgetVtable *vtable;
    u8 reserved_04[0x464];
    EnbDebugGsRegList subpanel_list;
} EnbDebugGsRegPanel;

/* GS register sub-panel for SCISSOR / CLAMP / ALPHA / TEST (0x484..0x48C bytes on PS2). */
typedef struct EnbDebugGsSubPanel {
    const EnbDebugWidgetVtable *vtable;
    u8 reserved_04[0x488];
} EnbDebugGsSubPanel;

/* Generic scene subsystem slot vtable (0x38 bytes on PS2). */
typedef struct EnbAppSubsystemVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*slot_0c)(void *self);
    s32 (*slot_10)(void *self);
    void (*slot_14)(void *self);
    void (*slot_18)(void *self);
    void (*slot_1c)(void *self);
    void (*slot_20)(void *self);
    void (*slot_24)(void *self);
    void (*slot_28)(void *self);
    void (*slot_2c)(void *self, EnbSpriteDrawConfig *sprite_cfg, f32 dt);
    void (*slot_30)(void *self);
    void (*slot_34)(void *self);
} EnbAppSubsystemVtable;

/* Application IOP command-line argument block (0x24C bytes at app+0x30 on PS2). */
typedef struct EnbAppArgBlock {
    const EnbAppSubsystemVtable *vtable;
    char raw_args[0x248];
} EnbAppArgBlock;

/* Boot configuration block embedded at app+0x27C (0x8C4 bytes on PS2). */
typedef struct EnbBootConfig {
    u8 config_bytes[0x8C4];
} EnbBootConfig;

/* Raw storage mirror of EnbDocument sub-regions inside EnbEcho3App (0x9FC bytes at app+0xBD4 on PS2). */
typedef struct EnbDocRuntimeStorage {
    const void *vtable;
    u8 core_bytes[0x910];
    u8 watcher_bytes[0x74];
    u8 spawn_bytes[0x74];
} EnbDocRuntimeStorage;

/* Scene controller instance created at +0x18F8 of EnbEcho3App (0x48 bytes on PS2). */
typedef struct EnbSceneController {
    const EnbAppSubsystemVtable *vtable;
    u8 reserved_04[0x44];
} EnbSceneController;

/* Screen fade controller embedded at draw_sys+0x344. */
typedef struct EnbFadeCtrl {
    u8 reserved_00[0x10];
} EnbFadeCtrl;

/* DrawSystem subsystem allocated at +0x15F4 of EnbEcho3App (0x3F0 bytes on PS2). */
typedef struct EnbDrawSystem {
    const EnbAppSubsystemVtable *vtable;
    EnbTaskHookList draw_tasks;
    u8 reserved_1c[0x328];
    EnbFadeCtrl fade_ctrl;
    u8 reserved_354[0x9C];
} EnbDrawSystem;

/* File manager subsystem allocated at +0x15E8 of EnbEcho3App (0x20 bytes on PS2). */
typedef struct EnbFileManager {
    const EnbAppSubsystemVtable *vtable;
    u32 active_handle_slot;
    u8 handle_state[0x08];
    EnbOwnedMemBuf path_buf;
} EnbFileManager;

/* Echo SoundSystem subsystem allocated at +0x15FC of EnbEcho3App (0x2BE0 bytes on PS2). */
typedef struct EnbEchoSoundSystem {
    const EnbAppSubsystemVtable *vtable;
    u8 reserved_04[0x2BDC];
} EnbEchoSoundSystem;

/* Scene manager sub-system A embedded at app+0x1600 (0x1B0 bytes on PS2). */
typedef struct EnbSceneMgrA {
    const EnbAppSubsystemVtable *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[0x08];
    const void *sub_10;
    u8 reserved_14[0x4C];
    const void *sub_60;
    u8 reserved_64[0x14C];
} EnbSceneMgrA;

/* Scene manager sub-system B/C embedded at app+0x17B0 and app+0x1910 (0x124 bytes on PS2). */
typedef struct EnbSceneMgrB {
    const EnbAppSubsystemVtable *vtable;
    u8 reserved_04[0x10];
    const void *sub_vtable_14;
    u8 reserved_18[0x10C];
} EnbSceneMgrB;

/* Root application object (CEcho3App, 0x1A3C bytes on PS2). */
typedef struct EnbEcho3App {
    const void *vtable;
    const void *base_vtable;
    EnbTaskHookList update_tasks;
    u8 reserved_20[0x10];
    EnbAppArgBlock cmdline_block;
    EnbBootConfig boot_cfg;
    union {
        EnbSceneDataLoader loader;
        EnbStayDataSet stay;
    } stay_data;
    union {
        EnbDocument doc;
        EnbDocRuntimeStorage raw;
    } doc_state;
    EnbMemoryManager *mem_arena;
    void **stack_cursor_15d4;
    u8 reserved_15d8[0x10];
    EnbFileManager *file_mgr;
    EnbPadSpriteCtrl *pad_ctrl;
    void *memcard_mgr;
    EnbDrawSystem *draw_sys;
    EnbDrawSystemBase *print_sys;
    EnbEchoSoundSystem *sound_sys;
    EnbSceneMgrA scene_mgr_a;
    union {
        EnbSceneMgrB mgr;
        EnbSceneManifest manifest;
    } scene_mgr_b;
    u32 cur_ticks;
    u32 prev_ticks;
    s32 frame_steps;
    f32 delta_time;
    f32 fps_accum_time;
    s32 fps_frame_count;
    f32 measured_fps;
    f32 total_elapsed_time;
    u32 total_frame_count;
    EnbSceneController *scene_ctrl;
    u8 step_break_enabled;
    u8 quit_flag;
    u8 pad_18fe[2];
    EnbDebugPanel *debug_menu;
    EnbPerfCounterTask *perf_task;
    EnbDebugPanel *mem_debug_panel;
    EnbDebugGsRegPanel *gs_reg_panel;
    EnbSceneMgrB scene_mgr_c;
    s32 debug_step_counter;
    u8 debug_menu_open;
    u8 pause_in_debug_menu;
    u8 fade_in_debug_menu;
    u8 debug_break_requested;
} EnbEcho3App;

typedef struct EnbTweakerFolderVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
    u32 reserved_10;
    u32 reserved_14;
    u32 reserved_18;
    u32 reserved_1c;
    void (*cleanup)(void *self);
    s32 (*step_value)(void *self, s32 delta, s32 wrap_flag, s32 step_scale);
    void (*add_item)(void *self, void *item, s32 owns);
    u32 reserved_2c;
} EnbTweakerFolderVtable;

typedef struct EnbTweakerFolder {
    const EnbTweakerFolderVtable *vtable;
    u8 folder_storage[0x460];
} EnbTweakerFolder;

typedef struct EnbTweakerRoot {
    u8 pad_00[0x1DC];
    u8 prop_state[0x20];
} EnbTweakerRoot;

typedef struct EnbTweakerComboOption {
    const char *label;
    s32 value;
} EnbTweakerComboOption;

typedef struct EnbTweakerComboByte {
    const EnbTweakerFolderVtable *vtable;
    u8 header_pad[0x10];
    char fmt_buf[0x40];
    s32 *display_val_ptr;
    u8 mid_pad[0x08];
    s32 max_val;
    u32 item_flags;
    u8 *target_val_ptr;
    s32 selected_idx;
    const EnbTweakerComboOption *options;
} EnbTweakerComboByte;

typedef struct EnbTweakerIntItem {
    const void *vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[0x40];
    s32 *value_ptr;
    s32 step;
    s32 min_val;
    s32 max_val;
    u8 wrap_flag;
    u8 pad_65[3];
} EnbTweakerIntItem;

typedef struct EnbTweakerFloatItem {
    const void *vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[0x40];
    f32 *value_ptr;
    f32 step;
    f32 min_val;
    f32 max_val;
    u8 precision_flag;
    u8 pad_65[3];
} EnbTweakerFloatItem;

typedef struct EnbTweakerU8Item {
    const void *vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[0x40];
    u8 *value_ptr;
    u8 step;
    u8 min_val;
    u8 max_val;
    u8 wrap_flag;
} EnbTweakerU8Item;

typedef struct EnbTweakerComboBox {
    EnbTweakerIntItem base;
    void *target_ptr;
    s32 selected_idx;
    const EnbTweakerOption *options;
} EnbTweakerComboBox;

typedef struct EnbTexPreviewTweaker {
    const EnbTweakerFolderVtable *vtable;
    u8 reserved_04[0x464];
    u8 visible;
    u8 pad_469[3];
    s32 pos_x;
    s32 pos_y;
    s32 disp_w;
    s32 disp_h;
    s32 tex_w;
    s32 tex_h;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_487;
    s32 tbp_mode;
    s32 tbp;
    s32 psm;
    u8 color_comp;
    u8 tex_func;
    u8 pad_496[10];
    s32 cbp;
    s32 cpsm;
    u8 clut_mode;
    u8 clut_load_ctrl;
    u8 csa;
    u8 pad_4ab;
} EnbTexPreviewTweaker;


/* Super-Wave C Types (menu.h) */

/* SwC c1 */
typedef struct EnbDocumentObj {
    const void *vtable;
    EnbDocCoreObj core;
    s32 max_vitality_or_mode;
    f32 player_hp;
    EnbDocWatcherObj watcher;
    EnbSceneHandleSlot handle_slot;
    EnbSceneRenderTint render_tint;
    EnbDocSpawnStateObj spawn;
    char current_map_name[64];
} EnbDocumentObj;

typedef struct EnbDebugCallbackItem {
    const EnbDebugWidgetVtable *vtable;
    u32 reserved_04;
    u32 reserved_08;
    void (*callback)(void *arg);
    void *callback_arg;
} EnbDebugCallbackItem;

typedef struct EnbAppLogLine128 {
    char text[0x80];
} EnbAppLogLine128;

typedef struct EnbAppArgLines {
    const void *vtable;
    char title[0x40];
    EnbAppLogLine128 line_44;
    EnbAppLogLine128 line_c4;
    EnbAppLogLine128 line_144;
    char tag_1c4[8];
    EnbAppLogLine128 line_1cc;
} EnbAppArgLines;

typedef struct EnbBootConfigBlock {
    u8 reserved_00[4];
    EnbAppLogLine128 line_a;
    EnbAppLogLine128 line_b;
    EnbAppLogLine128 line_c;
    EnbAppLogLine128 line_d;
    EnbName32 name_a;
    EnbName32 name_b;
    EnbAppLogLine128 log_lines[13];
    u8 tail[0x244];
} EnbBootConfigBlock;

typedef struct EnbSceneEntryPair {
    u32 key_word;
    u32 val_word;
} EnbSceneEntryPair;

typedef struct EnbSceneMgrAInit {
    const void *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[0x08];
    const void *sub_10_vtable;
    EnbSceneEntryPair *entries_ptr;
    u32 entry_count;
    u32 entry_cap;
    EnbSceneEntryPair inline_entries[8];
    const void *sub_60_vtable;
    void *nodes_ptr;
    u32 node_count;
    u32 node_cap;
    u8 inline_nodes[0x140];
} EnbSceneMgrAInit;

typedef struct EnbSceneMgrBInit {
    const void *vtable;
    char name[0x10];
    const void *sub_vtable_14;
    void **items;
    s32 count;
    s32 capacity;
    void *inline_items[0x40];
} EnbSceneMgrBInit;

typedef struct EnbTaskHookListInit {
    const void *vtable;
    u8 locked_flag;
    u8 pad_05[3];
    const void *sub_vtable;
    EnbTaskHookNode **items;
    s32 count;
    s32 capacity;
} EnbTaskHookListInit;

typedef struct EnbEcho3AppInitObj {
    const void *vtable;
    const void *base_vtable;
    EnbTaskHookListInit update_tasks;
    EnbTaskHookNode *inline_task_items[4];
    EnbAppArgLines cmdline_block;
    EnbBootConfigBlock boot_cfg;
    EnbStayDataSetObj stay_data;
    EnbDocumentObj doc_state;
    EnbMemoryManager *mem_arena;
    void *stack_cursor_15d4;
    u8 reserved_15d8[0x10];
    EnbFileManager *file_mgr;
    EnbPadSpriteCtrl *pad_ctrl;
    void *memcard_mgr;
    EnbDrawSystem *draw_sys;
    EnbDrawSystemBase *print_sys;
    EnbEchoSoundSystem *sound_sys;
    EnbSceneMgrAInit scene_mgr_a;
    EnbSceneMgrBInit scene_mgr_b;
    u32 cur_ticks;
    u32 prev_ticks;
    s32 frame_steps;
    f32 delta_time;
    f32 fps_accum_time;
    s32 fps_frame_count;
    f32 measured_fps;
    f32 total_elapsed_time;
    u32 total_frame_count;
    EnbSceneController *scene_ctrl;
    u8 step_break_enabled;
    u8 quit_flag;
    u8 pad_18fe[2];
    EnbDebugPanel *debug_menu;
    EnbPerfCounterTask *perf_task;
    EnbDebugPanel *mem_debug_panel;
    EnbDebugGsRegPanel *gs_reg_panel;
    EnbSceneMgrBInit scene_mgr_c;
    s32 debug_step_counter;
    u8 debug_menu_open;
    u8 pause_in_debug_menu;
    u8 fade_in_debug_menu;
    u8 debug_break_requested;
} EnbEcho3AppInitObj;

/* SwC c2 */
/* Super-Wave C Cluster C2 Types (boot_config, mem_stream, debug_panel, tweaker_widgets) */

typedef struct EnbBootPathPair {
    const char *key;
    const char *default_path;
} EnbBootPathPair;

typedef struct EnbBootConfigView {
    s32 pad_id;
    char img_path[128];
    char replay_path[128];
    char binder_path[128];
    char user_name[128];
    char version_str[32];
    char ads_enable_str[32];
    char data_paths[13][128];
} EnbBootConfigView;

typedef struct EnbAppArgCursor {
    s32 argc;
    char **argv;
    s32 index;
} EnbAppArgCursor;

typedef struct EnbAppArgBlockView {
    const EnbAppSubsystemVtable *vtable;
    char padrec_path[64];
    char cnf_path[128];
    char img_path[128];
    char replay_path[128];
    char pad_id_str[8];
    char user_name[128];
} EnbAppArgBlockView;

typedef struct EnbAppArgPtmf {
    s32 delta;
    s32 vtable_offset;
    s32 (*fn)(void *arg_block_raw, void *cursor_raw);
} EnbAppArgPtmf;

typedef struct EnbAppArgOptionEntry {
    const char *name;
    EnbAppArgPtmf handler;
} EnbAppArgOptionEntry;

typedef struct EnbAppArgVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    s32 (*parse_all)(void *self, s32 argc, char **argv);
    s32 (*parse_option)(void *self, void *cursor);
} EnbAppArgVtable;

typedef struct EnbMemStreamBuf {
    const EnbDebugWidgetVtable *vtable;
    s32 state_04;
    s32 pos_08;
    void *base_ptr;
    s32 capacity;
    void *cur_ptr;
    s32 avail_bytes;
} EnbMemStreamBuf;

typedef struct EnbMemStreamVtable {
    u32 reserved_00;
    u32 reserved_04;
    s32 (*read_bytes)(void *self, void *dst_buf, s32 len);
    s32 (*seek_pos)(void *self, s32 pos);
    s32 (*tell_pos)(const void *self);
    void *(*destroy)(void *self, s16 delete_flag);
} EnbMemStreamVtable;

typedef struct EnbBootIniTextParser {
    union {
        EnbIniTextParser parser;
        struct {
            EnbIniTextStreamUnion stream;
            char file_buf[0x400];
        } raw;
    } head;
    EnbMemStreamBuf mem_stream;
} EnbBootIniTextParser;

struct EnbDebugPanelView;

typedef struct EnbDebugPanelDispatchVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*remove_child)(void *self, void *target);
    s32 (*handle_input)(void *self, void *root_panel, void *input);
    s32 (*confirm_action)(void *self, void *root_panel, void *input);
    s32 (*back_action)(void *self, void *root_panel, void *input);
    void (*draw)(void *self, void *draw_ctx);
    void (*clear_children)(void *self);
    s32 (*step_value)(void *self, s32 inc, s32 dec, s32 fast);
    void (*format_value)(void *self, char *out_buf, s32 buf_len);
} EnbDebugPanelDispatchVtable;

typedef union EnbDebugPanelVtableUnion {
    const EnbDebugWidgetVtable *widget;
    const EnbDebugPanelDispatchVtable *dispatch;
} EnbDebugPanelVtableUnion;

typedef struct EnbDebugWidgetList {
    const void *vtable;
    void **items;
    s32 count;
    s32 capacity;
    void *inline_items[256];
} EnbDebugWidgetList;

typedef struct EnbDebugPanelView {
    EnbDebugPanelVtableUnion vtable;
    u8 visible_flag;
    u8 pad_05[3];
    struct EnbDebugPanelView *parent_node;
    struct EnbDebugPanelView *prev_node;
    struct EnbDebugPanelView *next_node;
    char label[64];
    EnbDebugWidgetList children;
    s32 selected_index;
    struct EnbDebugPanelView *active_panel;
    u8 active_flag;
    u8 pad_46d[3];
} EnbDebugPanelView;

typedef struct EnbDebugInputState {
    u32 repeat_buttons;
    u32 alt_buttons;
    u32 pressed_buttons;
} EnbDebugInputState;

typedef struct EnbDebugTextDrawVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*begin_draw)(void *self, void *target);
    void (*end_draw)(void *self, void *target);
} EnbDebugTextDrawVtable;

typedef struct EnbDebugTextDrawScope {
    s32 header_00;
    u8 active_flag;
    u8 pad_05[3];
    f32 scale;
    const EnbDebugTextDrawVtable *vtable;
    void *target;
} EnbDebugTextDrawScope;

typedef struct EnbDebugDrawCtx {
    void *target_obj;
    EnbDebugPanelView *root_panel;
    f32 pos_x;
    f32 pos_y;
    f32 line_height;
    s32 cur_line;
    s32 scroll_top;
    s32 max_lines;
} EnbDebugDrawCtx;

typedef struct EnbTweakerPropLayout {
    s32 field_size;
    u32 struct_stride;
} EnbTweakerPropLayout;

typedef struct EnbTweakerPropField {
    u8 kind;
    u8 pad_01[3];
    const char *name;
    const char *desc;
    union {
        struct {
            u8 pad_0c;
            s8 step;
            s8 min_val;
            s8 max_val;
        } s8_range;
        struct {
            u8 pad_0c;
            u8 step;
            u8 min_val;
            u8 max_val;
        } u8_range;
        struct {
            u16 pad_0c;
            s16 step;
            s16 min_val;
            s16 max_val;
        } s16_range;
        struct {
            u16 pad_0c;
            u16 step;
            u16 min_val;
            u16 max_val;
        } u16_range;
        struct {
            u32 pad_0c;
            s32 step;
            s32 min_val;
            s32 max_val;
        } s32_range;
        struct {
            u32 pad_0c;
            f32 step;
            f32 min_val;
            f32 max_val;
        } f32_range;
    } range;
} EnbTweakerPropField;

typedef struct EnbTweakerPropSchema {
    EnbOwnedMemBuf buf;
    s32 prop_count;
    EnbTweakerPropField **fields;
    s32 max_name_len;
} EnbTweakerPropSchema;

typedef struct EnbTweakerU16Item {
    const void *vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[0x40];
    u16 *value_ptr;
    u16 step;
    u16 min_val;
    u16 max_val;
    u8 wrap_flag;
    u8 pad_5f;
} EnbTweakerU16Item;

typedef struct EnbTweakerS16Item {
    const void *vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[0x40];
    s16 *value_ptr;
    s16 step;
    s16 min_val;
    s16 max_val;
    u8 wrap_flag;
    u8 pad_5f;
} EnbTweakerS16Item;

typedef struct EnbTweakerS8Item {
    const void *vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[0x40];
    s8 *value_ptr;
    s8 step;
    s8 min_val;
    s8 max_val;
    u8 wrap_flag;
} EnbTweakerS8Item;

/* SwC c4 */
typedef struct EnbSceneDebugRootNode {
    u8 header_18[0x18];
    u8 sub_data[0x48];
} EnbSceneDebugRootNode;

typedef struct EnbGhostSceneAccessView {
    const EnbSceneMsgVtable *vtable;
    u8 pad_04[0x14];
    EnbSceneDebugRootNode *debug_root;
    u8 pad_1c[0x4B2C];
    char name_32[0x20];
    char id_str[0x88];
    u8 fog_wrap_4bf0[0x84];
    u8 pad_4c74[0xEC];
    void **fog_sub_items;
    s32 fog_sub_count;
    u8 pad_4d68[0x10];
    const void *dispatch_vtable;
    EnbGhostDispatchObj **dispatch_items;
    s32 dispatch_count;
    u8 pad_4d84[0x1C];
    EnbSceneFogController fog_ctrl;
    u8 pad_4e50[0x50];
    EnbTweakerFolder *debug_folder_4ea0;
    u8 pad_4ea4[0x0C];
} EnbGhostSceneAccessView;

typedef struct EnbTweakerBuildVtable {
    u32 reserved_00[11];
    void (*build_menu)(void *self, EnbTweakerFolder *folder);
} EnbTweakerBuildVtable;

typedef struct EnbTweakerBuildObj {
    const EnbTweakerBuildVtable *vtable;
} EnbTweakerBuildObj;

typedef struct EnbEcho3AudioApp {
    u8 pad_00[0x2650];
    EnbStreamAudioPlayer stream_player;
} EnbEcho3AudioApp;


/* Super-Wave D Types (menu.h) */

/* SwD c2 */
/* Super-Wave D Cluster C2: PTMF Relay Holders */

typedef struct EnbGhostPtmfHolder {
    void *cb_target;
    EnbPtmf callback;
} EnbGhostPtmfHolder;

typedef struct EnbGhostTransformRelay {
    u8 pad_00[0x04];
    void *cb_target;
    EnbPtmf callback;
    u8 pad_14[0x14];
    f32 offset_z;
} EnbGhostTransformRelay;

/* SwD c4 */
/* ---- Super-Wave D C4 Types (Menu / Raycast) ---- */
typedef struct EnbTweakerRootVtable {
    u32 reserved_00[3];
    void (*remove_child)(void *self, void *child);
} EnbTweakerRootVtable;

typedef struct EnbTweakerRootObj {
    const EnbTweakerRootVtable *vtable;
} EnbTweakerRootObj;

typedef struct EnbGhostRaySegPos {
    EnbVec4f pos;
    EnbVec4f dir;
} EnbGhostRaySegPos;

typedef struct EnbGhostRayStepHit {
    f32 t;
    f32 nx;
    f32 ny;
    u32 reserved_0c;
    f32 scale;
} EnbGhostRayStepHit;

typedef struct EnbGhostColliderVtable {
    u32 reserved_00[13];
    u8 (*test_segment_b)(void *self, f32 *out_dist, const EnbVec4f *seg_start);
    s32 (*raycast_obj)(void *self, void *step_hit, void *seg_pos);
    s32 (*raycast_mesh)(void *self, void *step_hit, void *seg_pos);
    void (*eval_ray_hit)(void *self, void *query);
    u32 reserved_44[3];
    s32 (*get_slot_id)(void *self, s32 idx);
} EnbGhostColliderVtable;

typedef struct EnbGhostColliderObj {
    const EnbGhostColliderVtable *vtable;
    u32 reserved_04;
    u8 flags_08;
    u8 pad_09[3];
} EnbGhostColliderObj;

typedef struct EnbGhostColliderStorage {
    const void *vtable;
    EnbGhostColliderObj **items;
    s32 count;
    s32 capacity;
} EnbGhostColliderStorage;

typedef struct EnbGhostRayQueryView {
    const void *vtable;
    void *scene;
    u32 reserved_08[2];
    EnbVec4f seg_start;
    EnbVec4f seg_dir;
    u8 hit_flag;
    u8 pad_31[3];
    void *hit_obj;
    u32 reserved_38[2];
    EnbVec4f out_delta;
    s32 hit_slot_id;
    void *hit_sub_obj;
    void *hit_extra;
} EnbGhostRayQueryView;


/* Super-Wave E Types (menu.h) */

/* SwE c1 */
/* ---- Super-Wave E C1 Types (Menu / Pad Replay Stream Hosts) ---- */
typedef struct EnbPadReplayRecorderSub {
    const EnbDebugWidgetVtable *vtable;
} EnbPadReplayRecorderSub;

typedef struct EnbPadReplayRecorderHost {
    const void *vtable;
    u8 reserved_04[0x10];
    EnbPadReplayRecorderSub sub_14;
} EnbPadReplayRecorderHost;

typedef struct EnbPadReplayFileStreamHost {
    const void *vtable;
    u8 reserved_04[0x1214];
    EnbMemStreamBuf mem_buf;
} EnbPadReplayFileStreamHost;

typedef struct EnbPadReplayReaderHost {
    const void *vtable;
    u8 reserved_04[0x0C];
    EnbPadReplayPacket packet_10;
    EnbPadReplayFileStreamHost stream_18;
} EnbPadReplayReaderHost;

/* SwE c2 */
/* Super-Wave E Cluster C2: Pad Debug Logger & INI Replay Views */
typedef struct EnbPadButtonNameEntry {
    u32 mask;
    const char *label;
} EnbPadButtonNameEntry;

typedef struct EnbPadInputSnapshot {
    u32 buttons;
    u8 left_x;
    u8 left_y;
    u8 right_x;
    u8 right_y;
} EnbPadInputSnapshot;

typedef struct EnbPadDebugStreamVtable {
    u32 reserved_00[3];
    s32 (*open)(void *self, const char *path, s32 flags);
    void (*flush_close)(void *self);
    void (*write_line)(void *self, const char *line, s32 len);
} EnbPadDebugStreamVtable;

typedef struct EnbPadDebugStreamView {
    const EnbPadDebugStreamVtable *vtable;
} EnbPadDebugStreamView;

typedef struct EnbPadDebugLogView {
    const void *vtable;
    u8 active_flag;
    u8 pad_05[3];
    s32 frame_count;
    EnbPadInputSnapshot prev_state;
    EnbPadDebugStreamView stream;
} EnbPadDebugLogView;

typedef struct EnbPadToggleItemView {
    const void *vtable;
    u8 enabled;
    u8 pad_05[3];
    u32 reserved_08;
    EnbPadInputSnapshot state;
    const EnbDebugWidgetVtable *stream_vtable;
    s32 toggle_id;
} EnbPadToggleItemView;

typedef struct EnbPadIniReplayView {
    const void *vtable;
    u8 active_flag;
    u8 pad_05[3];
    s32 frame_count;
    s32 target_frame;
    EnbPadInputSnapshot state;
    const void *ini_vtable;
    u8 ini_stream_body[0x214];
    u8 file_buf[0x1000];
    EnbMemStreamBuf mem_stream;
} EnbPadIniReplayView;

/* SwE c3 */
typedef struct EnbIniParserView {
    const EnbMemStreamVtable *vtable;
    s32 saved_pos_04;
    s32 line_num_08;
    char line_buf[0x100];
    u8 has_section_10c;
    u8 pad_10d[3];
    s32 sec_line_num_110;
    s32 sec_stream_pos_114;
    char section_name[0x100];
} EnbIniParserView;

typedef struct EnbStartCheckSceneObj {
    const void *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[0x08];
    const void *sub_vtable_10;
    u8 reserved_14[0x4C];
    const void *sub_vtable_60;
    u8 reserved_64[0x14C];
    u8 ready_flag_1b0;
    u8 pad_1b1[0x0F];
    EnbSceneDispatchBase inner_1c0;
    u8 reserved_1f4[0xDC];
    EnbStaySceneSlotList stay_list_1d0;
    EnbGhostWorldRegionNode region_node_2d0;
    EnbBaseSceneObject vmd_group_820;
} EnbStartCheckSceneObj;

typedef struct EnbGhostRenderGroupLayout {
    const void *vtable;
    EnbSceneLinkCursor cursors[4];
    const void *hit_header;
    EnbSceneArchiveSlot archive_48;
    EnbGhostRenderSub78 sub_78;
    EnbModelEmptyResSlot slots_b8[4];
    u32 active_vmd_word;
    EnbVmdCtrlObject vmd_ctrls[8];
    u32 pad_96c;
    EnbGhostRenderEffectSlot effect_970;
    EnbGhostRenderEffectSlot effect_c08;
} EnbGhostRenderGroupLayout;

typedef struct EnbRenderMatrixCallbackObj {
    u8 reserved_00[0x04];
    void *target;
    EnbPtmf callback;
    u8 reserved_14[0x14];
    f32 z_offset;
} EnbRenderMatrixCallbackObj;


/* Super-Wave F Types (menu.h) */

/* SwF c4 */
/* ---- Super-Wave F C4 Types (Menu / Debug Panels) ---- */
typedef struct EnbDebugRectAccum {
    EnbRect4i rect; /* +0x00 */
    u8 init_pending; /* +0x10 */
    u8 pad_11[3];    /* +0x11 */
} EnbDebugRectAccum;

typedef struct EnbDebugGsSubPanelVtable {
    u32 reserved_00[13]; /* +0x00..+0x33 */
    void (*slot_34)(void *self, void *render_ctx); /* +0x34 */
    void (*slot_38)(void *self, void *render_ctx); /* +0x38 */
} EnbDebugGsSubPanelVtable;

typedef struct EnbDebugGsSubPanelEntry {
    const EnbDebugGsSubPanelVtable *vtable; /* +0x000 */
    u8 reserved_04[0x464];                  /* +0x004 */
    s32 draw_mode;                          /* +0x468 */
} EnbDebugGsSubPanelEntry;

typedef struct EnbDebugGsScissorPanel {
    const EnbDebugWidgetVtable *vtable; /* +0x000 */
    u8 reserved_04[0x478];              /* +0x004 */
    s32 x;                              /* +0x47C */
    s32 y;                              /* +0x480 */
    s32 width;                          /* +0x484 */
    s32 height;                         /* +0x488 */
} EnbDebugGsScissorPanel;

#endif /* TYPES_MENU_H */
