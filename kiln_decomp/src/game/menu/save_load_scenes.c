#include "menu/save_load_scenes.h"
#include "movie/pss_sync_memcard.h"
#include "game_protos.h"
#include "globals.h"
#include "boot/file_bind_archive.h"
#include "boot/memory_arena_core.h"
#include "core/echo3_app_init.h"
#include "field/ghost_scene_dispatch.h"
#include "field/scene_destructors.h"
#include "menu/menu_fade_ctrl.h"
#include "menu/menu_layout_ini.h"
#include "menu/title_save_slots.h"
#include "menu/title_scene_mgr.h"
#include "menu/title_scroll_widget.h"
#include "menu/title_viewport_res.h"
#include "render/draw_camera_utils.h"
#include "render/render_bindings.h"
#include "save/doc_destructors.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void *EnbPastVisionSaveSlots_ResetAll(void *slots_raw);
extern void *EnbPssStreamCtrl_DestroyBase(void *ctrl_raw, s16 delete_flag);
extern void EnbPssStreamCtrl_ReleaseResources(void *ctrl_raw);
extern void EnbPssStreamCtrl_DrawViewport(void *ctrl_raw, void *render_ctx);
extern void *EnbPssStreamCtrl_Construct(void *ctrl_raw, void *slot_mgr_raw, u32 owner_handle);
extern void EnbTitleSceneMgrSub_DrawDebugOverlay(void *mgr_raw, void *render_ctx);
extern void *EnbPssStreamCtrl_Destroy(void *ctrl_raw, s16 delete_flag);

static void enb_save_load_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_764);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static const char *enb_save_load_read_ro_cstr(const void *slot_raw) {
    u32 ptr_word = 0U;

    CRT__memcpy(&ptr_word, slot_raw, sizeof(ptr_word));
    return (const char *)(uptr)ptr_word;
}

static void enb_save_load_copy_ptmf(EnbPtmf *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

static void enb_save_load_set_widget_label(EnbSlotScene *scene, s32 text_id) {
    void **slot = EnbPtrArray_IndexU32(scene->widget_arr_354, 1);
    void *widget;

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(scene->widget_arr_354, 1);
        widget = *slot;
    } else {
        widget = gEnbBss_Buffer_451;
    }
    EnbMenuWidget_SetTextId(widget, text_id);
}

static void enb_save_load_destroy_subslot_obj(EnbSaveLoadSubSlot *sub_slot, s16 delete_flag) {
    EnbPssStreamCtrl_ReleaseResources(sub_slot);
    EnbArchiveFileHandle_Destroy(sub_slot->archive_handle_1194, -1);
    EnbStaySceneSlotList_Destroy(sub_slot->stay_slot_list_f70, -1);
    EnbTitleSceneMgr_DestroyMain(sub_slot->title_mgr_774, -1);
    EnbSceneVmdGroup_Destroy(sub_slot->vmd_group_704, -1);
    EnbGhostWorldRegionNode_Destroy(sub_slot->region_node_1b4, -1);
    EnbSceneMgrA_Destroy(sub_slot, 0);
    if (delete_flag > 0) {
        enb_save_load_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, sub_slot);
    }
}

/* 0x00258000 */
void EnbSlotScene_Step(void *scene_raw, void *input_raw, f32 dt) {
    EnbSlotScene *scene = (EnbSlotScene *)scene_raw;
    u8 pad_out[0x40];

    EnbGhostScene_StepCam(scene, input_raw, dt);
    EnbDebugInput_PollPad(pad_out, input_raw, dt);
    (void)CRT____ptmf_scall(scene, pad_out, dt, &scene->step_cb_109c);
    EnbMemCardManager_Update(gEnbGp_State_69, dt);
}

/* 0x00258080 */
void EnbSlotScene_OnEnter(void *scene_raw) {
    EnbSlotScene *scene = (EnbSlotScene *)scene_raw;
    u32 tracker_token = 0U;
    char path_bnd[0x100];
    char path_mnu[0x110];
    char path_anm[0x110];
    EnbPtmf init_ptmf;
    const char *path;
    EnbSaveLoadSubSlot *sub_slot;

    EnbMemTracker_TagPtr(&tracker_token, (const char *)kEnbRoData_Table_2766);
    scene->sub_slot_898 = NULL;
    EnbSceneMgrA_InitSubChannels(scene);
    scene->memcard_busy_10ac = 0U;

    path = EnbPathStatic_Format(path_bnd, 2, enb_save_load_read_ro_cstr(kEnbRoData_Table_1244));
    EnbFileBindHandle_LoadFromFs(scene->file_handle_1b4, path);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)scene->task_desc_1c8);
    scene->anim_active_1b0 = 1U;

    path = EnbPathStatic_Format(path_mnu, 1, enb_save_load_read_ro_cstr(kEnbRoData_Table_1243));
    EnbSceneResList_LoadFromPath(&scene->viewport_vt_2d8, path, 0);

    path = EnbPathStatic_Format(path_anm, 1, enb_save_load_read_ro_cstr(kEnbStr_g));
    EnbDrawViewport_ProjInit(scene->menu_layout_69c);
    EnbMenuLayout_LoadIni(scene->menu_layout_69c, path);

    EnbMenuFade_Start(scene->menu_layout_69c, &scene->viewport_vt_2d8, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->viewport_vt_2d8, 1U);

    enb_save_load_copy_ptmf(&init_ptmf, kEnbRoData_Table_1283);
    EnbTitleWidget_BindStorage(&scene->cursor_vt_828, scene->cursor_storage_878);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&scene->cursor_vt_828, 2U, 2);
    EnbTitleWidget_SetPos(&scene->cursor_vt_828, (const EnbVec3f *)&init_ptmf);
    EnbTitlePanel_BindChild(&scene->viewport_vt_2d8, 0, &scene->cursor_vt_828);
    scene->cursor_state_860 = 0U;
    scene->cursor_vt_828->reset_or_activate(&scene->cursor_vt_828, 0);
    EnbTitlePanel_SetMode(&scene->viewport_vt_2d8, 0);
    EnbTitleSaveSlot_InitList(&scene->region_arr_vt_1d8);
    EnbTitlePanel_RegisterWidget(&scene->viewport_vt_2d8, 0, &scene->region_arr_vt_1d8);

    enb_save_load_ensure_arena();
    if (scene->save_mode_89c == 0U) {
        sub_slot = (EnbSaveLoadSubSlot *)EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena, 0U, 0x11B0, (const char *)kEnbRoData_Table_2767);
        if (sub_slot != NULL) {
            EnbPssStreamCtrl_Construct(sub_slot, scene->doc_ptr_1d4, 0x6021U);
            sub_slot->vtable = gEnbData_Table_576;
            sub_slot->sub_vtable_04 = gEnbData_Table_577;
        }
        scene->sub_slot_898 = sub_slot;
        enb_save_load_set_widget_label(scene, 0x36B1);
    } else {
        sub_slot = (EnbSaveLoadSubSlot *)EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena, 0U, 0x11B0, (const char *)kEnbRoData_Table_2768);
        if (sub_slot != NULL) {
            EnbPssStreamCtrl_Construct(sub_slot, scene->doc_ptr_1d4, 0x6020U);
            sub_slot->vtable = gEnbData_Table_574;
            sub_slot->sub_vtable_04 = gEnbData_Table_575;
        }
        scene->sub_slot_898 = sub_slot;
        enb_save_load_set_widget_label(scene, 0x36B0);
    }

    EnbMemCardManager_RegisterListener(gEnbGp_State_69, scene->title_mgr_8a0);
    EnbMemCardManager_RegisterListener(gEnbGp_State_69, scene);
    enb_save_load_copy_ptmf(&scene->step_cb_109c, kEnbRoData_Table_1284);
    EnbMemTracker_DetachScope(&tracker_token, -1);
}

/* 0x00258400 */
void *EnbSlotScene_Construct(void *scene_raw, void *doc_ptr, s32 mode) {
    EnbSlotScene *scene = (EnbSlotScene *)scene_raw;
    u32 *stay_entry_words = (u32 *)scene->stay_entry_10;
    u32 *stay_node_words = (u32 *)scene->stay_node_60;
    s32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene, 0x601FU);
    scene->vtable = gEnbData_Table_580;
    scene->sub_vtable_04 = gEnbData_Table_581;

    stay_entry_words[0] = (u32)(uptr)kEnbStayEntrySub_Vtable;
    stay_entry_words[1] = (u32)(uptr)(stay_entry_words + 4);
    stay_entry_words[2] = 0U;
    stay_entry_words[3] = 8U;
    for (i = 0; i < 8; i++) {
        stay_entry_words[4 + (i * 2)] = 0U;
        stay_entry_words[5 + (i * 2)] = 0U;
    }

    stay_node_words[0] = (u32)(uptr)kEnbStayNodeSub_Vtable;
    stay_node_words[1] = (u32)(uptr)(stay_node_words + 4);
    stay_node_words[2] = 0U;
    stay_node_words[3] = 0x10U;

    EnbSceneMgrA_InitSubChannels(scene);
    scene->vtable = gEnbData_Table_580;
    scene->sub_vtable_04 = gEnbData_Table_581;

    EnbFileMgrHandle_Init(scene->file_handle_1b4);
    *((const void **)(scene->file_handle_1b4 + 4)) = kEnbSceneLinkCursor_Vtable;
    *((u32 *)(scene->file_handle_1b4 + 8)) = 0U;
    *((u32 *)(scene->file_handle_1b4 + 12)) = 0U;
    scene->file_handle_1b4[16] = 0U;
    EnbTaggedTaskDescriptor_Init((EnbTaggedTaskDescriptor *)scene->task_desc_1c8, (u32)(uptr)scene->file_handle_1b4, 1U);
    scene->anim_active_1b0 = 0U;

    scene->doc_ptr_1d4 = doc_ptr;
    scene->region_arr_vt_1d8 = gEnbData_Table_481;
    CRT____construct_array(scene->regions_1e0, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);

    EnbGhostWorldRegionNode_Construct(&scene->viewport_vt_2d8);
    scene->viewport_vt_2d8 = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)scene->chan_desc_348);
    EnbInlineByteStream_Init((EnbInlineByteStream *)scene->inline_stream_584);
    EnbGhostRegionTable7c_Construct(&scene->inline_stream_584[0x118]);
    EnbGhostCamAuxRect_Init(&scene->menu_layout_69c[0xEC]);
    EnbDrawViewport_Construct(&scene->viewport_vt_2d8);

    scene->cursor_vt_828 = (const EnbSaveLoadCursorVtable *)gEnbData_Table_429;
    scene->cursor_word_82c = 0U;
    scene->cursor_word_830 = 0U;
    scene->cursor_word_834 = 0U;
    scene->cursor_word_838 = 0U;
    scene->cursor_flag_83c = 0U;
    scene->cursor_clamp_840 = (void *)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&scene->cursor_vt_828);

    scene->save_mode_89c = (mode != 0) ? 1U : 0U;
    EnbTitleSceneMgr_ConstructDefault(scene->title_mgr_8a0);
    EnbSceneRenderTint_InitDefaults(&scene->tint_10bc);
    EnbPastVisionSaveSlots_ResetAll(scene->slot_list_10d8);
    scene->sub_slot_898 = NULL;
    scene->memcard_busy_10ac = 0U;

    return scene;
}

/* 0x00258660 */
const void *EnbSlotScene_GetTypeId(void *scene_raw) {
    (void)scene_raw;
    return kEnbRoData_Table_2734;
}

/* 0x00259300 */
void EnbSaveScene_SubmitOverlay(void *unused_raw, void *render_ctx) {
    (void)unused_raw;
    EnbTitleSceneMgr_SubmitOverlay(render_ctx);
}

/* 0x00259310 */
void EnbSaveScene_EnqueueRender(void *scene_raw) {
    EnbSaveScene *scene = (EnbSaveScene *)scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &scene->sub_vtable_04);
    EnbSceneMgr_DrawStack(scene);
}

/* 0x00259350 */
void EnbEndCreditScene_CleanupSub(void *scene_raw) {
    EnbSaveScene *scene = (EnbSaveScene *)scene_raw;
    EnbSaveLoadDestructible *slot_scene;

    if (scene->push_active_1b0 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->push_active_1b0 = 0U;
    }
    EnbFileBindHandle_Reset(scene->file_handle_1b4);
    slot_scene = (EnbSaveLoadDestructible *)scene->slot_scene_9d0;
    if (slot_scene != NULL) {
        slot_scene->vtable->destroy(slot_scene, 1);
        scene->slot_scene_9d0 = NULL;
    }
}

/* 0x002593C0 */
void EnbSaveScene_OnExit(void *scene_raw) {
    EnbSaveScene *scene = (EnbSaveScene *)scene_raw;
    EnbSaveLoadDestructible *slot_scene;

    EnbGhostScene_ClearAndReset(scene);
    if (scene->push_active_1b0 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->push_active_1b0 = 0U;
    }
    EnbFileBindHandle_Reset(scene->file_handle_1b4);
    slot_scene = (EnbSaveLoadDestructible *)scene->slot_scene_9d0;
    if (slot_scene != NULL) {
        slot_scene->vtable->destroy(slot_scene, 1);
        scene->slot_scene_9d0 = NULL;
    }
}

/* 0x00259440 */
void EnbSaveScene_Step(void *scene_raw, void *input_raw, f32 dt) {
    EnbGhostScene_StepCam(scene_raw, input_raw, dt);
}

/* 0x00259470 */
void EnbSaveScene_OnEnter(void *scene_raw) {
    EnbSaveScene *scene = (EnbSaveScene *)scene_raw;
    u32 tracker_token = 0U;
    EnbSlotScene *slot_scene;
    void *active_doc;

    EnbMemTracker_TagPtr(&tracker_token, (const char *)kEnbRoData_Table_2771);
    EnbSceneMgrA_InitSubChannels(scene);
    scene->slot_scene_9d0 = NULL;
    enb_save_load_ensure_arena();

    slot_scene = (EnbSlotScene *)EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 0U, 0x12B8, (const char *)kEnbRoData_Table_2773);
    if (slot_scene != NULL) {
        active_doc = ((EnbSaveWorldDocView *)gEnbWorld_ActiveInstance)->active_doc;
        EnbSlotScene_Construct(slot_scene, active_doc, 1);
    }
    scene->slot_scene_9d0 = slot_scene;
    EnbTitleSceneMgr_OpenConfirmPrompt(scene->title_mgr_1d4, 3);
    EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)scene, (EnbSceneController *)scene->title_mgr_1d4, 0);
    EnbMemTracker_DetachScope(&tracker_token, -1);
}

/* 0x00259560 */
void *EnbSaveScene_Construct(void *scene_raw) {
    EnbSaveScene *scene = (EnbSaveScene *)scene_raw;
    u32 *list_words = (u32 *)scene->list_10;
    u32 *links_words = (u32 *)scene->links_60;
    s32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene, 0x601BU);
    scene->vtable = gEnbData_Table_584;
    scene->sub_vtable_04 = gEnbData_Table_585;

    list_words[0] = (u32)(uptr)kEnbStayEntrySub_Vtable;
    list_words[1] = (u32)(uptr)(list_words + 4);
    list_words[2] = 0U;
    list_words[3] = 8U;
    for (i = 0; i < 8; i++) {
        list_words[4 + (i * 2)] = 0U;
        list_words[5 + (i * 2)] = 0U;
    }

    links_words[0] = (u32)(uptr)kEnbStayNodeSub_Vtable;
    links_words[1] = (u32)(uptr)(links_words + 4);
    links_words[2] = 0U;
    links_words[3] = 0x10U;

    EnbSceneMgrA_InitSubChannels(scene);
    scene->vtable = gEnbData_Table_584;
    scene->sub_vtable_04 = gEnbData_Table_585;

    EnbFileMgrHandle_Init(scene->file_handle_1b4);
    *((const void **)(scene->file_handle_1b4 + 4)) = kEnbSceneLinkCursor_Vtable;
    *((u32 *)(scene->file_handle_1b4 + 8)) = 0U;
    *((u32 *)(scene->file_handle_1b4 + 12)) = 0U;
    scene->file_handle_1b4[16] = 0U;
    EnbTaggedTaskDescriptor_Init(&scene->task_desc_1c8, (u32)(uptr)scene->file_handle_1b4, 1U);
    EnbTitleSceneMgr_ConstructDefault(scene->title_mgr_1d4);
    scene->push_active_1b0 = 0U;
    scene->slot_scene_9d0 = NULL;

    return scene;
}

/* 0x002596C0 */
const void *EnbSaveScene_GetTypeId(void *scene_raw) {
    (void)scene_raw;
    return kEnbRoData_Table_2722;
}

/* 0x002596D0 */
void *EnbSaveLoadSubSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbSaveLoadSubSlot *sub_slot = (EnbSaveLoadSubSlot *)self_raw;

    if (sub_slot != NULL) {
        sub_slot->vtable = gEnbData_Table_576;
        sub_slot->sub_vtable_04 = gEnbData_Table_577;
        enb_save_load_destroy_subslot_obj(sub_slot, delete_flag);
    }
    return sub_slot;
}

/* 0x002597F0 */
s32 EnbSaveLoadSubSlot_CountUsedSlots(const void *self_raw) {
    const EnbSaveLoadSubSlot *sub_slot = (const EnbSaveLoadSubSlot *)self_raw;
    const EnbDocSaveSlotList *slot_list = sub_slot->slot_list_1184;
    s32 count = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        u8 status = slot_list->slots[i].status;

        if (status == 1U || status == 2U) {
            count++;
        }
    }
    return count;
}

/* 0x00259850 */
const void *EnbSaveLoadSubSlot_GetUsedSlotByOrder(const void *self_raw, s32 order_idx) {
    const EnbSaveLoadSubSlot *sub_slot = (const EnbSaveLoadSubSlot *)self_raw;
    const EnbDocSaveSlotList *slot_list = sub_slot->slot_list_1184;
    s32 seen = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        u8 status = slot_list->slots[i].status;

        if (status == 1U || status == 2U) {
            if (seen == order_idx) {
                return &slot_list->slots[i];
            }
            seen++;
        }
    }
    return &slot_list->slots[8];
}

/* 0x002598C0 */
void *EnbSaveLoadSubSlot_FindUsedSlotEntry(void *self_raw, s32 order_idx) {
    EnbSaveLoadSubSlot *sub_slot = (EnbSaveLoadSubSlot *)self_raw;
    s32 seen = 0;
    s32 i;
    s32 found_idx = -1;

    for (i = 0; i < 8; i++) {
        EnbDocSaveSlotEntry *entry = (EnbDocSaveSlotEntry *)EnbDocSaveWork60_At(sub_slot->slot_list_1184->slots, i);
        u8 status = entry->status;

        if (status == 1U || status == 2U) {
            if (seen == order_idx) {
                found_idx = i;
                break;
            }
            seen++;
        }
    }
    return EnbDocSaveWork60_At(sub_slot->slot_list_1184->slots, found_idx);
}

/* 0x00259990 */
void *EnbSaveSlotView_GetDefaultEntry(void *self_raw) {
    static EnbDocSaveSlotEntry s_default_entry;
    char *nul_slot;

    (void)self_raw;
    if (kEnbStr_Empty[0] != '\0') {
        CRT__strncpy(s_default_entry.label.text, kEnbStr_Empty, 0x1F);
        nul_slot = Crt_InternalHelper_091(s_default_entry.label.text, 0x1F);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(s_default_entry.label.text, 0);
        *nul_slot = '\0';
    }
    EnbDocSaveSlotEntry_Reset(&s_default_entry);
    return &s_default_entry;
}

/* 0x00259A00 */
void EnbSaveScene_SubmitOverlayThunk(void *sub_self_raw, void *render_ctx) {
    EnbSaveScene_SubmitOverlay((u8 *)sub_self_raw - 4, render_ctx);
}

/* 0x00259A10 */
void *EnbSaveScene_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbTitleSceneMgr_Destroy((u8 *)sub_self_raw - 4, delete_flag);
}

/* 0x00259A30 */
void EnbSlotScene_SubDrawThunk(void *sub_self_raw, void *render_ctx) {
    EnbTitleSceneMgrSub_DrawDebugOverlay((u8 *)sub_self_raw - 4, render_ctx);
}

/* 0x00259A40 */
void *EnbSlotScene_SubDestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbTitleSceneList_Destroy((u8 *)sub_self_raw - 4, delete_flag);
}

/* 0x00259A50 */
void *EnbSaveSlotView_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbPssStreamCtrl_Destroy((u8 *)sub_self_raw - 4, delete_flag);
}

/* 0x00259A60 */
void *EnbSaveLoadSubSlot_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbSaveLoadSubSlot_Destroy((u8 *)sub_self_raw - 4, delete_flag);
}

/* 0x00259A70 */
void EnbSaveSlotPanel_DrawThunk(void *sub_self_raw, void *render_ctx) {
    EnbPssStreamCtrl_DrawViewport((u8 *)sub_self_raw - 4, render_ctx);
}

/* 0x00259A80 */
void *EnbSaveSlotPanel_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbPssStreamCtrl_DestroyBase((u8 *)sub_self_raw - 4, delete_flag);
}
