#include "menu/menu_subscene_dtors.h"
#include "menu/item_inspect_scenes.h"
#include "menu/item_view_tweaker.h"
#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#define ENB_MENU_TRANS_START_FLAG (1U << 31)

/* External callees not yet declared in game_protos.h */
extern void EnbExtraScene_CleanupResources(void *scene_raw);
extern void EnbGallerySub_CleanupResources(void *scene_raw);
extern void EnbScrollList_ResetSelection(void *panel_raw, void *box_raw);
extern void EnbScrollGrid_ResetLayout(void *grid_raw);
extern void EnbScrollNode_InitVtable(void *node_raw);
extern void EnbCursorGrid_Reset(void *range_raw);
extern void EnbSceneResHeader_ResetBuf(void *buf_raw);
extern void EnbMenuTween_Init(void *tween_raw);
extern void EnbMenuTexEntry_BindSlot(void *widget_raw, void *tex_raw, void *meta_raw);
extern void EnbFmgTextBank_Construct(void *bank_raw);

/* Cluster-local sibling callee implemented in item_menu_list.c */
extern void EnbMainMenuSlotList_Cleanup(void *menu_raw);

typedef void (*EnbMenuSlotVoidCb)(void *self_raw);
typedef void *(*EnbMenuSlotDtorCb)(void *self_raw, s16 delete_flag);

static void enb_menu_free_arena_ptr(void *ptr, void *guard_node) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, guard_node);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_menu_reset_box_vtables(const void **box_vtable) {
    *box_vtable = gEnbData_Table_366;
    *box_vtable = gEnbData_Table_365;
    *box_vtable = kEnbMonitorCamScene_Vtable;
    *box_vtable = kEnbMonitorCamSceneBase_Vtable;
    *box_vtable = &kEnbMiBase_Vtable;
}

static void enb_menu_teardown_region_block(EnbMenuRegionBlock *region) {
    region->vtable = gEnbData_Table_147;
    EnbGhostRegionTable7c_Destroy(region->table7c_3C4, -1);
    EnbGhostRegionStream_Destroy(region->byte_stream_2AC, -1);
    EnbGhostRegionEntryAList_Destroy(region->ch_desc_70, -1);
    EnbGhostZoneNode_Destroy(region, 0);
}

static void enb_menu_teardown_stay_base(const void **vtable_00, const void **vtable_04, EnbMenuResArrayHeader *res_10, EnbMenuResArrayHeader *node_60, void *obj_raw) {
    *vtable_00 = kEnbSceneMgrA_BaseVtable;
    *vtable_04 = kEnbSceneMgrA_SubVtable;
    node_60->vtable = kEnbStayNodeSub_Vtable;
    node_60->vtable = kEnbStayNodeBase_Vtable;
    res_10->vtable = kEnbStayEntrySub_Vtable;
    res_10->vtable = kEnbStayEntryBase_Vtable;
    *vtable_00 = kEnbSceneMgrA_Vtable;
    *vtable_04 = kEnbSceneMgrA_ExtVtable;
    EnbSceneMgrA_ShutdownSubsystems(obj_raw, 0);
}

static void enb_menu_init_extra_slot(EnbMenuBoxView *box, const void *ro_pos, const void *name_str) {
    const EnbVec3f *src_pos = ro_pos;
    void *rect_raw = box->rect_E8;

    EnbMenuBox_Construct(box);
    EnbRect4i_Construct(rect_raw);
    box->vtable = gEnbData_Table_366;
    EnbMenuBox_ResetRectBounds(box);
    EnbMenuBox_NoOp(box);
    box->pos_48 = *src_pos;
    EnbMenuBox_SetName15(box, name_str);
    EnbMenuBox_SetLabelPtr(box, kEnbRoData_Table_2303);
}

/* 0x001F46B0 */
void EnbItemGrid_CalcCellBounds(void *grid_raw, void *out_rect_raw) {
    EnbItemMenuGrid *grid = grid_raw;
    s32 *out_rect = out_rect_raw;
    s32 x0 = grid->origin_x_70;
    s32 y0 = grid->origin_y_74;
    s32 x1 = x0 + ((grid->cell_w_88 * grid->col_count_128) - grid->margin_x_80);
    s32 y1 = y0 + ((grid->cell_h_8C * grid->row_count_12C) - grid->margin_y_84);

    out_rect[0] = x0;
    out_rect[1] = y0;
    out_rect[2] = x1;
    out_rect[3] = y1;
}

/* 0x001F4700 */
void *EnbItemMenuScene_Construct(void *scene_raw, void *item_bag_raw) {
    EnbItemMenuSceneView *scene = scene_raw;
    void *bind_raw = scene_raw;
    void *task_raw = scene->task_1CC;
    void *acc_raw = scene->slot_acc_728;
    void *vp_raw = &scene->region_1D8;
    u32 i;

    EnbRenderChainBinding_Init(bind_raw, 0x6017U);
    scene->vtable = kEnbSceneMgrA_Vtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    scene->vtable = kEnbSceneMgrA_BaseVtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_SubVtable;
    scene->res_list_10.vtable = kEnbStayEntryBase_Vtable;
    scene->res_list_10.buf_ptr_04 = scene->res_words_20;
    scene->res_list_10.count_08 = 0U;
    scene->res_list_10.capacity_0C = 8U;
    scene->res_list_10.vtable = kEnbStayEntrySub_Vtable;
    for (i = 0U; i < 16U; i++) {
        scene->res_words_20[i] = 0U;
    }

    scene->node_list_60.vtable = kEnbStayNodeBase_Vtable;
    scene->node_list_60.buf_ptr_04 = scene->node_words_70;
    scene->node_list_60.count_08 = 0U;
    scene->node_list_60.capacity_0C = 0x10U;
    scene->node_list_60.vtable = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(scene);

    scene->sub_vtable_1B0 = kEnbSceneMgrA_ExtVtable;
    scene->vtable = gEnbData_Table_405;
    scene->sub_vtable_04 = gEnbData_Table_406;
    scene->sub_vtable_1B0 = gEnbData_Table_407;

    {
        u32 *fm_words = (void *)scene->file_mgr_1B8;
        const void **fm_vt = (void *)(fm_words + 1);

        EnbFileMgrHandle_Init(scene->file_mgr_1B8);
        *fm_vt = kEnbSceneLinkCursor_Vtable;
        fm_words[2] = 0U;
        fm_words[3] = 0U;
        scene->task_1CC[0] = 0U;
        EnbTaggedTaskDescriptor_Init(task_raw, (u32)(uptr)fm_words, 1U);
    }

    scene->open_flag_1B4 = 0U;
    EnbGhostWorldRegionNode_Construct(&scene->region_1D8);
    scene->region_1D8.vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init((void *)scene->region_1D8.ch_desc_70);
    EnbInlineByteStream_Init((void *)scene->region_1D8.byte_stream_2AC);
    EnbGhostRegionTable7c_Construct(scene->region_1D8.table7c_3C4);
    EnbGhostCamAuxRect_Init(scene->region_1D8.aux_rect_510);
    EnbDrawViewport_Construct(vp_raw);

    EnbSceneSlotAccessor_Init(acc_raw, -1);
    {
        const void **acc_vt = acc_raw;
        *acc_vt = gEnbData_Table_478;
    }

    EnbMenuGridCursor_Construct(&scene->cursor_738);
    scene->cursor_738.vtable = gEnbData_Table_427;
    EnbMenuPadClamp_Construct(scene->cursor_738.pad_clamp_138);
    EnbMenuNavCtrl_Construct(scene->cursor_738.nav_ctrl_sub_14C);
    EnbScrollGrid_ResetLayout(&scene->cursor_738);

    CRT____construct_array(scene->slots_8BC, EnbMenuBox_Construct, EnbMainGameCamScene_Destroy, 0xE8, 0x1E);
    enb_menu_init_extra_slot(&scene->extra_slot_23EC, kEnbRoData_Table_667, kEnbStr_Scissor_Start);
    enb_menu_init_extra_slot(&scene->extra_slot_24E4, kEnbRoData_Table_668, kEnbStr_Scissor_End);

    scene->item_bag_25DC = item_bag_raw;
    EnbItemModelScene_Construct(scene->inspect_scene_25E0);
    scene->exit_flag_3EE0 = 0U;
    return scene_raw;
}

/* 0x001F4A10 */
void *EnbItemModelSubScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbItemModelSubSceneDtorView *sub = self_raw;

    if (sub != NULL) {
        const void **anim_vt = (void *)sub->anim_B20;
        const void **vp_vt = (void *)sub->viewport_1B4;
        const EnbMenuSlotVoidCb *anim_fns = *anim_vt;
        const EnbMenuSlotVoidCb *vp_fns = *vp_vt;

        sub->vtable = gEnbData_Table_403;
        sub->sub_vtable_04 = gEnbData_Table_404;
        EnbSceneResList_Cleanup(&sub->region_1390);
        anim_fns[4](sub->anim_B20);
        EnbAnimCtrl_Release((void *)sub->anim_extra_B38);
        vp_fns[4](sub->viewport_1B4);

        if (sub->model_unit_18E8 != NULL) {
            const void **unit_vt = sub->model_unit_18E8;
            const EnbMenuSlotDtorCb *unit_fns = *unit_vt;

            unit_fns[2](sub->model_unit_18E8, 1);
            sub->model_unit_18E8 = NULL;
        }

        enb_menu_teardown_region_block(&sub->region_1390);
        sub->sub_vtable_1B0 = gEnbData_Table_398;
        EnbItemModelScene_UnloadModel(&sub->sub_vtable_1B0);
        EnbGhostMi3ObjArray_Destroy(sub->mi3_arr_1380, -1);
        EnbDrawTargetPool_Cleanup(sub->target_pool_B70, -1);
        EnbGhostSoundSlotNode_Destroy(sub->anim_extra_B38, -1);
        EnbSceneLoaderSubObj_Destroy(sub->anim_B20, -1);
        EnbSceneDataLoader_BaseCleanupDestroy(sub->viewport_1B4, -1);

        enb_menu_teardown_stay_base(
            &sub->vtable,
            &sub->sub_vtable_04,
            &sub->res_list_10,
            &sub->node_list_60,
            sub
        );
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(sub, gEnbBss_Buffer_440);
        }
    }
    return self_raw;
}

/* 0x001F4C50 */
void *EnbMenuScissorRegion_Destroy(void *self_raw, s16 delete_flag) {
    EnbMenuScissorRegionView *reg = self_raw;

    if (reg != NULL) {
        reg->vtable = gEnbData_Table_427;
        reg->vtable = gEnbData_Table_364;
        EnbMenuScissorSub_Destroy(&reg->sub_vtable_D0, -1);
        EnbSceneVmdGroup_Destroy(reg, 0);
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(reg, gEnbBss_Buffer_440);
        }
    }
    return self_raw;
}

/* 0x001F4D20 */
void *EnbMenuScissorSub_Destroy(void *self_raw, s16 delete_flag) {
    const void **vtable_ptr = self_raw;

    if (vtable_ptr != NULL) {
        *vtable_ptr = kEnbGhostRegionNode_Vtable;
        *vtable_ptr = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(vtable_ptr, gEnbBss_Buffer_440);
        }
    }
    return self_raw;
}

/* 0x001F4DD0 */
void EnbMenuBox_SetLabelPtr(void *box_raw, const void *label_ptr) {
    EnbMenuBoxView *box = box_raw;

    box->label_70 = label_ptr;
}

/* 0x001F4DE0 */
void *EnbMenuBox_SetName15(void *box_raw, const char *name) {
    EnbMenuBoxView *box = box_raw;

    return CRT__strncpy(box->name_buf_08, name, 0xFU);
}

/* 0x001F4DF0 */
void EnbMenuBox_NoOp(void *box_raw) {
    (void)box_raw;
}

/* 0x001F4E00 */
void EnbMenuBox_ResetRectBounds(void *box_raw) {
    EnbMenuBoxView *box = box_raw;

    box->rect_E8[0] = 0U;
    box->rect_E8[1] = 0U;
    box->rect_E8[2] = 0U;
    box->rect_E8[3] = 0U;
}

/* 0x001F4E20 */
void *EnbMenuBox_Construct(void *box_raw) {
    EnbMenuBoxView *box = box_raw;

    box->vtable = &kEnbMiBase_Vtable;
    box->vtable = kEnbMonitorCamSceneBase_Vtable;
    box->vtable = kEnbMonitorCamScene_Vtable;
    box->vtable = gEnbData_Table_365;
    CRT__memset(box->tex_part_a_78, 0, 0x40U);
    CRT__memset(box->tex_part_b_B8, 0, 0x30U);
    EnbMenuTexEntry_BindSlot(box, box->tex_part_b_B8, box->tex_part_a_78);
    return box_raw;
}

/* 0x001F4EB0 */
void *EnbMenuNavCtrl_Construct(void *ctrl_raw) {
    EnbCursorGrid_Reset(ctrl_raw);
    return ctrl_raw;
}

/* 0x001F4EE0 */
void *EnbMenuPadClamp_Construct(void *obj_raw) {
    EnbMenuPadClampView *obj = obj_raw;

    obj->min_00 = 0U;
    obj->val_04 = 0U;
    obj->max_08 = 0U;
    obj->dirty = 0U;
    obj->clamp_fn_10 = (const void *)EnbMath_ClampS32Range;
    return obj_raw;
}

/* 0x001F4F10 */
void *EnbMenuGridCursor_Construct(void *cursor_raw) {
    EnbMenuGridCursorView *cursor = cursor_raw;

    cursor->vtable = &kEnbMiBase_Vtable;
    cursor->vtable = kEnbStaySceneSlot_Vtable;
    cursor->val_04 = 0U;
    cursor->vtable = gEnbData_Table_429;
    cursor->val_08 = 0U;
    cursor->val_10 = 0U;
    cursor->val_0C = 0U;
    cursor->dirty = 0U;
    cursor->clamp_fn_18 = (const void *)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(cursor);

    cursor->vtable = gEnbData_Table_364;
    EnbCursorGrid_Reset(cursor->nav_ctrl_9C);
    cursor->scissor_vtable_D0 = &kEnbMiBase_Vtable;
    cursor->scissor_vtable_D0 = kEnbGhostRegionNode_Vtable;
    EnbMenuTween_Init(&cursor->scissor_vtable_D0);
    EnbScrollNode_InitVtable(cursor);
    return cursor_raw;
}

/* 0x001F4FC0 */
const void *EnbItemModelSubScene_GetTypeInfo(void *self_raw) {
    (void)self_raw;
    return kEnbRoData_Table_2281;
}

/* 0x001F4FD0 */
const void *EnbItemMenuScene_GetTypeInfo(void *self_raw) {
    (void)self_raw;
    return kEnbRoData_Table_2277;
}

/* 0x001F4FE0 */
s32 EnbItemMsgView_ReturnOneSlot04(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x001F4FF0 */
void EnbItemMsgView_EnqueueRender(void *self_raw) {
    EnbItemMsgSubView *view = self_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &view->sub_vtable_04);
}

/* 0x001F5010 */
void EnbItemModelScene_NoOpSlot01(void *self_raw) {
    (void)self_raw;
}

/* 0x001F5020 */
void *EnbItemMenuScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbItemMenuSceneView *scene = self_raw;

    if (scene != NULL) {
        scene->vtable = gEnbData_Table_405;
        scene->sub_vtable_04 = gEnbData_Table_406;
        scene->sub_vtable_1B0 = gEnbData_Table_407;
        EnbSceneResList_Cleanup(&scene->region_1D8);
        if (scene->open_flag_1B4 != 0U) {
            EnbStackVm_PopWord(&gEnbScene_TaskVm);
            scene->open_flag_1B4 = 0U;
        }
        EnbFileBindHandle_Reset(scene->file_mgr_1B8);

        {
            EnbItemModelSubSceneDtorView *inspect = (void *)scene->inspect_scene_25E0;

            inspect->vtable = gEnbData_Table_403;
            inspect->sub_vtable_04 = gEnbData_Table_404;
            EnbItemModelScene_Cleanup(inspect);
            EnbGhostWorldRegionNode_Destroy((u8 *)inspect + 0x1390, -1);
            EnbItemModelUnit_Destroy((u8 *)inspect + 0x1B0, -1);
            EnbSceneMgrA_Destroy(inspect, 0);
        }

        enb_menu_reset_box_vtables(&scene->extra_slot_24E4.vtable);
        enb_menu_reset_box_vtables(&scene->extra_slot_23EC.vtable);
        CRT____destroy_arr(scene->slots_8BC, EnbMainGameCamScene_Destroy, 0xE8, 0x1E);
        scene->cursor_738.vtable = gEnbData_Table_427;
        EnbGhostRegionNode_Destroy_Alt(&scene->cursor_738, 0);
        enb_menu_teardown_region_block(&scene->region_1D8);
        EnbFromLogoBindSlot_Cleanup(&scene->open_flag_1B4);
        EnbFileSystemHandle_Destroy(scene->task_1CC, -1);
        EnbStayDataEntry_Destroy(scene->file_mgr_1B8, -1);

        enb_menu_teardown_stay_base(
            &scene->vtable,
            &scene->sub_vtable_04,
            &scene->res_list_10,
            &scene->node_list_60,
            scene
        );
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(scene, gEnbBss_Buffer_440);
        }
    }
    return self_raw;
}

/* 0x001F5340 */
f32 EnbMenu_WrapFloatRange(const void *min_ptr, const void *val_ptr, const void *max_ptr) {
    f32 min_val = *(const f32 *)min_ptr;
    f32 cur_val = *(const f32 *)val_ptr;
    f32 max_val = *(const f32 *)max_ptr;

    if (cur_val < min_val) {
        return max_val - (min_val - cur_val);
    }
    if (!(cur_val <= max_val)) {
        return min_val + (cur_val - max_val);
    }
    return cur_val;
}

/* 0x001F5390 */
void EnbItemInspectScreen_Draw_Thunk04(void *sub_raw, void *render_ctx_raw) {
    EnbItemInspectScreen_Draw((u8 *)sub_raw - 0x04, render_ctx_raw);
}

/* 0x001F53A0 */
void *EnbItemMenuScene_Destroy_Thunk04(void *sub_raw, s16 delete_flag) {
    return EnbItemMenuScene_Destroy((u8 *)sub_raw - 0x04, delete_flag);
}

/* 0x001F53B0 */
void EnbItemInspectScreen_PopulateGridPage_Thunk1B0(void *sub_raw, void *grid_raw, s32 prev_page_flag) {
    EnbItemInspectScreen_PopulateGridPage((u8 *)sub_raw - 0x1B0, grid_raw, prev_page_flag);
}

/* 0x001F53C0 */
void EnbItemModelScene_DrawOverlay_Thunk04(void *sub_raw, void *render_ctx_raw) {
    EnbItemModelScene_DrawOverlay((u8 *)sub_raw - 0x04, render_ctx_raw);
}

/* 0x001F53D0 */
void *EnbItemModelSubScene_Destroy_Thunk04(void *sub_raw, s16 delete_flag) {
    return EnbItemModelSubScene_Destroy((u8 *)sub_raw - 0x04, delete_flag);
}

/* 0x001F53E0 */
void EnbItemMsgView_Draw_Thunk04(void *sub_raw, void *render_ctx_raw) {
    EnbItemMsgView_Draw((u8 *)sub_raw - 0x04, render_ctx_raw);
}

/* 0x001F53F0 */
void *EnbItemModelScene_Destroy_Thunk04(void *sub_raw, s16 delete_flag) {
    return EnbItemModelScene_Destroy((u8 *)sub_raw - 0x04, delete_flag);
}

/* 0x001F5400 */
void EnbItemMenuGrid_NoOpSlot00(void *self_raw) {
    (void)self_raw;
}

/* 0x001F5410 */
void EnbMainMenuGrid_OnCursorMove(void *menu_raw, void *entry_raw) {
    EnbMainMenuSceneDtorView *menu = menu_raw;
    EnbMenuGridEntry *entry = entry_raw;

    if (entry->active_14 != 0U) {
        menu->bar_group_6DC->top_bar_58->x_68 = entry->geom_04->base_x_10 + entry->offset_x_08;
        menu->bar_group_6DC->bot_bar_D0->x_68 = entry->geom_04->base_x_10 + entry->offset_y_0C;
        EnbMenuFade_Start(menu->fade_6C0, menu->panel_2FC, ENB_MENU_TRANS_START_FLAG);
        EnbTitlePanel_SetSlotsActive(menu->panel_2FC, 1U);
    }
    EnbScrollList_ResetSelection(&menu->sub_vtable_1B0, entry_raw);
}

/* 0x001F54B0 */
void EnbMainMenuScene_CleanupSubScenes(void *menu_raw) {
    EnbMainMenuSceneDtorView *menu = menu_raw;
    u32 i;

    for (i = 0U; i < 4U; i++) {
        void *sub = menu->subscenes_1B8[i];

        if (sub != NULL) {
            const void **vt = sub;
            const EnbMenuSlotDtorCb *fns = *vt;

            fns[2](sub, 1);
            menu->subscenes_1B8[i] = NULL;
        }
    }
    EnbSceneResList_Cleanup(menu->panel_2FC);
    if (menu->vm_pushed_1D8 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        menu->vm_pushed_1D8 = 0U;
    }
    EnbFileBindHandle_Reset(menu->file_bind_1DC);
    for (i = 0U; i < 4U; i++) {
        menu->subscenes_1B8[i] = NULL;
    }
    CRT__memset(menu->bind_pad_1C8, 0, 0x10U);
}

/* 0x001F55E0 */
void *EnbMainMenuScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainMenuSceneDtorView *menu = self_raw;

    if (menu != NULL) {
        menu->vtable = gEnbData_Table_421;
        menu->sub_vtable_04 = gEnbData_Table_422;
        menu->sub_vtable_1B0 = gEnbData_Table_423;
        EnbGallerySub_CleanupResources(menu);
        menu->cursor_vtable_838 = gEnbData_Table_429;
        menu->cursor_vtable_838 = kEnbStaySceneSlot_Vtable;
        menu->cursor_vtable_838 = &kEnbMiBase_Vtable;

        enb_menu_teardown_region_block(&menu->region_2E8);
        menu->entry_pair_vtable_1E8 = gEnbData_Table_481;
        CRT____destroy_arr(menu->entry_pair_arr_1F0, EnbGhostRegionEntryA_Destroy, 0x78, 2);
        EnbFromLogoBindSlot_Cleanup(menu->bind_pad_1C8 + 0x0C);
        EnbFileSystemHandle_Destroy(menu->file_bind_1DC, -1);
        EnbStayDataEntry_Destroy(menu->bind_pad_1C8, -1);

        enb_menu_teardown_stay_base(
            &menu->vtable,
            &menu->sub_vtable_04,
            &menu->res_list_10,
            &menu->node_list_60,
            menu
        );
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(menu, gEnbBss_Buffer_441);
        }
    }
    return self_raw;
}

/* 0x001F5810 */
void *EnbDataMenuScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbDataMenuSceneDtorView *menu = self_raw;

    if (menu != NULL) {
        menu->vtable = gEnbData_Table_415;
        menu->sub_vtable_04 = gEnbData_Table_416;
        menu->sub_vtable_10 = gEnbData_Table_417;
        EnbMainMenuSlotList_Cleanup(menu);

        EnbSceneResHeader_ResetBuf(&menu->layout_vtable_ED4);
        menu->layout_vtable_ED4 = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((void *)&menu->layout_vtable_ED4);

        CRT____destroy_arr(menu->icon_slots_D60, EnbMenuIconSlot_Destroy, 0x1C, 3);
        menu->tex_bank_D18.vtable = gEnbData_Table_414;
        EnbTextureBank_Clear((void *)menu->tex_bank_D18.bank_04);
        EnbOwnedMemBuf_Clear((void *)menu->tex_bank_D18.own_buf_34);
        if (menu->tex_bank_D18.arr_owned_30 != 0U) {
            CRT____destroy_new_array3(menu->tex_bank_D18.arr_ptr_28, EnbSceneResourceEntry_Destroy, EnbMi3Obj_DeleteThunk, 0);
            menu->tex_bank_D18.arr_owned_30 = 0U;
        }
        menu->tex_bank_D18.arr_ptr_28 = NULL;
        menu->tex_bank_D18.arr_cap_2C = 0U;

        menu->text_pair_vtable_CB4 = gEnbData_Table_413;
        EnbFmgTextBank_Construct(menu->text_bank_a_CB8);
        EnbFmgTextBank_Construct(menu->text_bank_b_CE8);
        EnbOwnedMemBuf_Clear((void *)menu->text_bank_b_CE8);
        EnbOwnedMemBuf_Clear((void *)menu->text_bank_a_CB8);

        enb_menu_reset_box_vtables(&menu->box_vtable_BBC);
        enb_menu_reset_box_vtables(&menu->box_vtable_AC4);

        menu->arr_vtable_9AC = gEnbData_Table_474;
        menu->pair_vtable_9C4 = gEnbData_Table_481;
        CRT____destroy_arr(menu->pair_arr_9CC, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        CRT____destroy_arr(menu->vmd_slots_5F8, EnbMenuVmdSlot_Destroy, 0x134, 3);
        menu->cursor_vtable_588 = gEnbData_Table_429;
        menu->cursor_vtable_588 = kEnbStaySceneSlot_Vtable;
        menu->cursor_vtable_588 = &kEnbMiBase_Vtable;

        enb_menu_teardown_region_block(&menu->region_38);
        EnbFromLogoBindSlot_Cleanup(menu->bind_slot_14);
        EnbFileSystemHandle_Destroy(menu->fs_handle_2C, -1);
        EnbStayDataEntry_Destroy(menu->stay_entry_18, -1);
        EnbSceneMgrA_ShutdownSubsystems((void *)menu, 0);
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(menu, gEnbBss_Buffer_441);
        }
    }
    return self_raw;
}

/* 0x001F5BD0 */
void *EnbMenuVmdSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbMenuScissorRegionView *slot = self_raw;

    if (slot != NULL) {
        slot->vtable = gEnbData_Table_428;
        EnbMenuScissorSub_Destroy(&slot->sub_vtable_D0, -1);
        EnbSceneVmdGroup_Destroy(slot, 0);
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(slot, gEnbBss_Buffer_441);
        }
    }
    return self_raw;
}

/* 0x001F5CA0 */
void *EnbMenuIconSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbMenuIconSlotView *slot = self_raw;

    if (slot != NULL) {
        slot->vtable = gEnbData_Table_412;
        if (slot->owned_18 != 0U) {
            EnbMemoryArena_Delete(slot->buf_ptr_10);
            slot->owned_18 = 0U;
        }
        slot->buf_ptr_10 = NULL;
        slot->buf_size_14 = 0U;
        if (slot->owned_18 != 0U) {
            EnbMemoryArena_Delete(slot->buf_ptr_10);
            slot->owned_18 = 0U;
        }
        slot->buf_ptr_10 = NULL;
        slot->buf_size_14 = 0U;
        slot->vtable = gEnbData_Table_411;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(slot);
        }
    }
    return self_raw;
}

/* 0x001F5D50 */
void *EnbSystemMenuScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbSystemMenuSceneDtorView *menu = self_raw;

    if (menu != NULL) {
        menu->vtable = gEnbData_Table_418;
        menu->sub_vtable_04 = gEnbData_Table_419;
        menu->sub_vtable_10 = gEnbData_Table_420;
        EnbExtraScene_CleanupResources(menu);

        menu->scissor_vtable_AC8 = kEnbGhostRegionNode_Vtable;
        menu->scissor_vtable_AC8 = &kEnbMiBase_Vtable;
        enb_menu_reset_box_vtables(&menu->box_vtable_9CC);
        enb_menu_reset_box_vtables(&menu->box_vtable_8D4);

        menu->cursor_vtable_7A0 = gEnbData_Table_428;
        EnbGhostRegionNode_Destroy_Alt(&menu->cursor_vtable_7A0, 0);

        enb_menu_teardown_region_block(&menu->region_250);
        menu->pair_vtable_150 = gEnbData_Table_481;
        CRT____destroy_arr(menu->pair_arr_158, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        EnbGhostNodeHolder_Cleanup(menu->holder_40);
        EnbMainGameOwnedBufNode_Destroy(menu->owned_buf_6C, -1);
        EnbMenuSaveTextSlot_Destroy(menu->save_text_44, -1);

        EnbFromLogoBindSlot_Cleanup(menu->bind_slot_14);
        EnbFileSystemHandle_Destroy(menu->fs_handle_2C, -1);
        EnbStayDataEntry_Destroy(menu->stay_entry_18, -1);
        EnbSceneMgrA_ShutdownSubsystems((void *)menu, 0);
        if (delete_flag > 0) {
            enb_menu_free_arena_ptr(menu, gEnbBss_Buffer_441);
        }
    }
    return self_raw;
}

/* 0x001F5FF0 */
void *EnbMenuSaveTextSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbMenuSaveTextSlotView *slot = self_raw;

    if (slot != NULL) {
        EnbOwnedMemBuf_Clear(self_raw);
        slot->data_10 = 0U;
        slot->size_14 = 0U;
        slot->cap_18 = 0U;
        slot->vtable = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear(self_raw);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}
