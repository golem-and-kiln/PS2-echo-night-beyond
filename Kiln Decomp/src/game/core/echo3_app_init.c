/* Echo3App constructor, pad sprite controller destructor, and string/array helpers. */

#include "core/echo3_app_init.h"

#include "game_protos.h"
#include "globals.h"
#include <stdarg.h>
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_app_set_vtable(void *obj_raw, const void *vt) {
    EnbBaseSceneObject *obj = obj_raw;
    obj->vtable_address = vt;
}

static void enb_init_fixed_str128(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x7F);
        *EnbStr_Advance128(dst, 0x7F) = '\0';
    } else {
        *EnbStr_Advance128(dst, 0) = '\0';
    }
}

static void enb_init_scene_mgr_b(EnbSceneMgrBInit *mgr) {
    mgr->vtable = kEnbSceneMgrB_Vtable;
    EnbTaskList_FormatName16(mgr->name, kEnbStr_CTaskList);
    mgr->vtable = kEnbSceneMgrB_DerivedVtable;
    mgr->sub_vtable_14 = kEnbSceneMgrB_SubBaseVtable;
    mgr->items = mgr->inline_items;
    mgr->count = 0;
    mgr->capacity = 0x20;
    mgr->sub_vtable_14 = kEnbSceneMgrB_SubDerivedVtable;
}

/* 0x00135340 */
void *EnbPadSpriteCtrl_Destroy(void *self_raw, s16 delete_flag) {
    EnbPadSpriteCtrl *ctrl = self_raw;
    EnbBaseSceneObject *base_obj = self_raw;

    if (ctrl != NULL) {
        ctrl->base.vtable = &kEnbPadSpriteCtrl_Vtable;
        EnbPadSpriteCfg_Destroy(&ctrl->sprite_cfg);
        gEnbPad_SpriteCtrlPtr = NULL;

        ctrl->base.vtable = &kEnbPadManager_Vtable;
        EnbPadManager_ReleaseAll(&ctrl->base);
        base_obj->vtable_address = kEnbBaseSceneObject_Vtable;
        base_obj->vtable_address = kEnbBaseSceneObject_AltVtable;

        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ctrl);
        }
    }
    return ctrl;
}

/* 0x00135440 */
void *EnbEcho3App_Construct(void *self_raw) {
    EnbEcho3AppInitObj *app = self_raw;
    u32 i;

    EnbEcho3App_InitBaseState(app);
    app->base_vtable = kEnbDrawBase_Vtable;

    app->update_tasks.vtable = kEnbStayIdArray_Vtable;
    app->update_tasks.sub_vtable = kEnbStayManifestContainer_Vtable;
    app->update_tasks.items = app->inline_task_items;
    app->update_tasks.count = 0;
    app->update_tasks.capacity = 4;
    app->update_tasks.sub_vtable = kEnbStayManifestBase_Vtable;
    app->update_tasks.locked_flag = 0U;

    app->vtable = kEnbEcho3App_Vtable;
    app->base_vtable = kEnbEcho3App_SubVtable04;
    app->update_tasks.vtable = kEnbEcho3App_TaskListVtable;

    EnbStayDataNode_SetVtable(&app->cmdline_block);
    app->cmdline_block.vtable = kEnbStayListDerived_Vtable;
    EnbApp_InitStr64(app->cmdline_block.title);
    EnbBootCfg_InitStr128(app->cmdline_block.line_44.text);
    EnbBootCfg_InitStr128(app->cmdline_block.line_c4.text);
    EnbBootCfg_InitStr128(app->cmdline_block.line_144.text);
    EnbBootCfg_InitStr8(app->cmdline_block.tag_1c4);
    EnbBootCfg_InitStr128(app->cmdline_block.line_1cc.text);
    EnbAppArgBlock_Construct(&app->cmdline_block);

    EnbBootCfg_InitStr128(app->boot_cfg.line_a.text);
    EnbBootCfg_InitStr128(app->boot_cfg.line_b.text);
    EnbBootCfg_InitStr128(app->boot_cfg.line_c.text);
    EnbBootCfg_InitStr128(app->boot_cfg.line_d.text);
    EnbName32_InitEmpty(&app->boot_cfg.name_a);
    EnbName32_InitEmpty(&app->boot_cfg.name_b);
    EnbBootCfg_ClearLogLines13(app->boot_cfg.log_lines);
    {
        void *boot_ptr = &app->boot_cfg;
        EnbBootConfig_Init(boot_ptr);
    }

    EnbApp_SetMiBaseVtable(&app->stay_data);
    EnbStayDataSet_BindEnvRoot(&app->stay_data.owned_bufs);
    app->stay_data.vtable = kEnbStayDataSet_Vtable;
    {
        void *s6 = &app->stay_data.owned_bufs;
        void *s5 = &app->stay_data.resource_entries;
        void *s4 = &app->stay_data.scene_ids;
        void *s3 = &app->stay_data.manifest_entries;
        void *wb = &app->stay_data.work_buf;
        void *s2 = &app->stay_data.sub_bb0;
        void *s1 = &app->stay_data.sub_bbc;
        void *s0 = &app->stay_data.sub_bc8;
        EnbSceneLinkSlot_Reset6(s6);
        EnbSceneLinkSlot_Reset5(s5);
        EnbSceneLinkSlot_Reset4(s4);
        EnbSceneLinkSlot_Reset3(s3);
        EnbStayMemBuf_Init(&app->stay_data.stay_node);
        EnbSceneLinkCursor_Init(wb);
        EnbSceneLinkSlot_Reset2(s2);
        EnbSceneLinkSlot_Reset1(s1);
        EnbSceneLinkSlot_Reset0(s0);
    }

    {
        void *doc_ptr = &app->doc_state;
        EnbBaseSceneObject_Init(doc_ptr);
    }
    app->doc_state.vtable = kEnbDocument_Vtable;
    EnbDocCore_Init(&app->doc_state.core);
    EnbDocWatcher_Init(&app->doc_state.watcher);
    EnbSceneHandleSlot_Clear(&app->doc_state.handle_slot);
    EnbSceneRenderTint_InitDefaults(&app->doc_state.render_tint);
    EnbDocSpawnState_Init(&app->doc_state.spawn);
    EnbApp_InitStr64(app->doc_state.current_map_name);
    Sce_Mtap_Helper_2718(&app->doc_state);

    app->stack_cursor_15d4 = &app->file_mgr;
    app->file_mgr = NULL;
    app->pad_ctrl = NULL;
    app->memcard_mgr = NULL;
    app->draw_sys = NULL;
    app->sound_sys = NULL;

    {
        void *mgr_a_ptr = &app->scene_mgr_a;
        EnbRenderChainBinding_Init(mgr_a_ptr, 0x6000U);
    }
    app->scene_mgr_a.vtable = kEnbSceneMgrA_BaseVtable;
    app->scene_mgr_a.sub_vtable_04 = kEnbSceneMgrA_SubVtable;
    app->scene_mgr_a.sub_10_vtable = kEnbStayEntryBase_Vtable;
    app->scene_mgr_a.entries_ptr = app->scene_mgr_a.inline_entries;
    app->scene_mgr_a.entry_count = 0U;
    app->scene_mgr_a.entry_cap = 8U;
    app->scene_mgr_a.sub_10_vtable = kEnbStayEntrySub_Vtable;
    for (i = 0U; i < 8U; i++) {
        app->scene_mgr_a.inline_entries[i].key_word = 0U;
        app->scene_mgr_a.inline_entries[i].val_word = 0U;
    }

    app->scene_mgr_a.sub_60_vtable = kEnbStayNodeBase_Vtable;
    app->scene_mgr_a.nodes_ptr = app->scene_mgr_a.inline_nodes;
    app->scene_mgr_a.node_count = 0U;
    app->scene_mgr_a.node_cap = 0x10U;
    app->scene_mgr_a.sub_60_vtable = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(&app->scene_mgr_a);

    enb_init_scene_mgr_b(&app->scene_mgr_b);

    app->cur_ticks = 0U;
    app->prev_ticks = 0U;
    app->frame_steps = 1;
    app->delta_time = (f32)app->frame_steps * (1.0f / 60.0f);
    app->fps_accum_time = 0.0f;
    app->fps_frame_count = 0;
    app->measured_fps = 60.0f;
    app->total_elapsed_time = 0.0f;
    app->total_frame_count = 0U;
    app->step_break_enabled = 0U;
    app->quit_flag = 0U;

    enb_init_scene_mgr_b(&app->scene_mgr_c);

    app->debug_menu = NULL;
    app->debug_step_counter = 0;
    app->debug_break_requested = 1U;
    app->debug_menu_open = 0U;
    app->pause_in_debug_menu = 1U;
    app->fade_in_debug_menu = 1U;
    return app;
}

/* 0x00136730 */
char *EnbTaskList_FormatName16(char *dst, const char *fmt, ...) {
    if (fmt != NULL) {
        va_list args;
        va_start(args, fmt);
        SCE__vsnprintf(dst, 0x10, fmt, args);
        va_end(args);
        *EnbStr_AdvanceBytes(dst, 0x0F) = '\0';
    } else {
        *EnbStr_AdvanceBytes(dst, 0) = '\0';
    }
    return dst;
}

/* 0x00136D00 */
void *EnbApp_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00136DD0 */
void *EnbStayMemBuf_Init(void *self_raw) {
    EnbStayDataNode *node = self_raw;

    EnbFileMgrHandle_Init(node);
    enb_app_set_vtable(&node->mem_buf, kEnbSceneLinkCursor_Vtable);
    node->mem_buf.data = NULL;
    node->mem_buf.size = 0U;
    node->mem_buf.owned = 0U;
    return node;
}

/* 0x00136E90 */
void *EnbStayDataSet_BindEnvRoot(void *env_sub) {
    uptr base_addr = (uptr)env_sub - (uptr)offsetof(EnbStayDataSetObj, owned_bufs);
    EnbCoreEnvRoot *root = (EnbCoreEnvRoot *)base_addr;

    gEnbScene_DefaultEnvRootPtr = root;
    return env_sub;
}

/* 0x00136EB0 */
void *EnbApp_SetMiBaseVtable(void *self_raw) {
    EnbBaseSceneObject *obj = self_raw;

    obj->vtable_address = &kEnbMiBase_Vtable;
    return obj;
}

/* 0x00136ED0 */
void *EnbBootCfg_ClearLogLines13(void *self_raw) {
    EnbAppLogLine128 *lines = self_raw;
    u32 i;

    for (i = 0U; i < 13U; i++) {
        enb_init_fixed_str128(lines[i].text, kEnbStr_EmptyName128);
    }
    return lines;
}

/* 0x00136F50 */
char *EnbBootCfg_InitStr8(char *buf) {
    const char *src = kEnbStr_EmptyName8;

    if (src != NULL) {
        CRT__strncpy(buf, src, 7);
        *EnbStr_Advance8(buf, 7) = '\0';
    } else {
        *EnbStr_Advance8(buf, 0) = '\0';
    }
    return buf;
}

/* 0x00136FB0 */
char *EnbBootCfg_InitStr128(char *buf) {
    enb_init_fixed_str128(buf, kEnbStr_EmptyName128);
    return buf;
}

/* 0x00137010 */
char *EnbApp_InitStr64(char *buf) {
    const char *src = kEnbStr_EmptyDebugLabel;

    if (src != NULL) {
        CRT__strncpy(buf, src, 0x3F);
        *EnbStr_OffsetPtr(buf, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(buf, 0) = '\0';
    }
    return buf;
}

/* 0x00137070 */
void *EnbStayDataNode_SetVtable(void *self_raw) {
    EnbBaseSceneObject *obj = self_raw;

    obj->vtable_address = kEnbStayDataNode_Vtable;
    return obj;
}

/* 0x00137090 */
const void *EnbEcho3App_GetTypeInfo(void) {
    return kEnbEcho3App_TypeInfo;
}

/* 0x00137E70 */
char *EnbStr_AdvanceBytes(char *base, s32 offset) {
    return base + offset;
}

/* 0x00137E80 */
char *EnbStr_Advance8(char *base, s32 offset) {
    return base + offset;
}

/* 0x00137E90 */
char *EnbStr_Advance128(char *base, s32 offset) {
    return base + offset;
}

/* 0x00137EA0 */
char *EnbStr_OffsetPtr(char *buf, s32 offset) {
    return buf + offset;
}

/* 0x00137EB0 */
char *EnbStr_AdvancePtr(char *str, s32 offset) {
    return str + offset;
}

/* 0x00137EC0 */
s32 EnbPtrArray_Push(EnbTaskPtrArray *arr, void *item) {
    arr->items[arr->count] = item;
    arr->count += 1;
    return 1;
}
