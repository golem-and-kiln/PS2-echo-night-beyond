/* Logo & start-check scene lifecycle, resource loading, input polling, and fade transitions. */

#include "menu/logo_start_scenes.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbDebugQuad_DrawBox(void *node_raw, void *viewport_raw, s32 mode);
extern void EnbSceneResList_Cleanup(void *list_raw);
extern void EnbSceneResList_LoadFromPath(void *list_raw, const char *path, s32 mode);

static void enb_logo_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_367);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static const char *enb_logo_read_ro_str_ptr(const u32 *table) {
    const void *raw = table;
    const char *const *str_slot = raw;

    return *str_slot;
}

static const char *enb_logo_ro_cstr(const u32 *table) {
    const void *raw = table;

    return raw;
}

/* 0x001DDA50 */
void EnbFromLogoRenderSlot_Submit(void *slot_raw) {
    EnbLogoRenderSlotView *slot = slot_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &slot->node_04);
}

/* 0x001DDA70 */
void *EnbFromLogoSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbFromLogoSubView *sub = self_raw;

    if (sub != NULL) {
        sub->vtable = gEnbData_Table_354;
        sub->sub_vtable_04 = gEnbData_Table_355;
        EnbSceneResList_Cleanup(&sub->res_list_vt_18);
        sub->res_list_vt_18 = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(sub->table_3dc, -1);
        EnbGhostRegionStream_Destroy(sub->stream_2c4, -1);
        EnbGhostRegionEntryAList_Destroy(sub->entry_list_88, -1);
        EnbGhostZoneNode_Destroy(&sub->res_list_vt_18, 0);
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_logo_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, sub);
        }
    }
    return sub;
}

/* 0x001DDB80 */
s32 EnbFromLogoSub_OnDone(void *sub_raw) {
    return EnbGhostCamSub_SendCmd(sub_raw, 1);
}

/* 0x001DDB90 */
void EnbFromLogoSub_BeginFade(void *sub_raw) {
    EnbFromLogoSubView *sub = sub_raw;

    (void)sub->from_logo_54;
    EnbSceneSwitch_ClearSlots(sub_raw);
}

/* 0x001DDBB0 */
s32 EnbFromLogoSub_OnSkip(void *sub_raw) {
    return EnbGhostCamSub_SendCmd(sub_raw, 0);
}

/* 0x001DDBC0 */
void EnbFromLogoSub_Exit(void *sub_raw) {
    EnbFromLogoSubView *sub = sub_raw;

    EnbSceneSwitch_ResetAll(sub_raw);
    if (sub->agetec_logo_50 != NULL) {
        sub->agetec_logo_50->vtable->destroy(sub->agetec_logo_50, 1);
    }
    if (sub->from_logo_54 != NULL) {
        sub->from_logo_54->vtable->destroy(sub->from_logo_54, 1);
    }
    if (sub->vm_pushed_2c != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        sub->vm_pushed_2c = 0U;
    }
    EnbFileBindHandle_Reset(&sub->file_mgr_30);
    sub->agetec_logo_50 = NULL;
    sub->from_logo_54 = NULL;
}

/* 0x001DDC50 */
void EnbFromLogoSub_Enter(void *sub_raw) {
    EnbFromLogoSubView *sub = sub_raw;
    u32 scope_token;
    char path_buf[0x10C];
    const char *bnd_path;

    EnbMemTracker_TagPtr(&scope_token, enb_logo_ro_cstr(kEnbRoData_Table_2186));
    if (sub->agetec_logo_50 != NULL) {
        sub->agetec_logo_50->vtable->destroy(sub->agetec_logo_50, 1);
    }
    if (sub->from_logo_54 != NULL) {
        sub->from_logo_54->vtable->destroy(sub->from_logo_54, 1);
    }
    if (sub->vm_pushed_2c != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        sub->vm_pushed_2c = 0U;
    }
    EnbFileBindHandle_Reset(&sub->file_mgr_30);
    sub->agetec_logo_50 = NULL;
    sub->from_logo_54 = NULL;

    bnd_path = EnbPathStatic_Format(path_buf, 2, enb_logo_read_ro_str_ptr(kEnbRoData_Table_545));
    EnbFileBindHandle_LoadFromFs(&sub->file_mgr_30, bnd_path);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&sub->task_desc_44);
    sub->vm_pushed_2c = 1U;

    sub->agetec_logo_50 = EnbAgetecLogo_Create(sub);
    sub->from_logo_54 = EnbFromLogo_Create(sub);

    if (sub->vm_pushed_2c != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        sub->vm_pushed_2c = 0U;
    }
    EnbSceneSwitch_ClearSlots(sub_raw);
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001DDE20 */
void EnbStartCheckSub_Cleanup(void *sub_raw) {
    EnbFromLogoSubView *sub = sub_raw;

    EnbRenderChainBinding_Init(sub_raw, 0x6005U);
    sub->vtable = kEnbSceneMgrA_Vtable;
    sub->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    sub->vtable = kEnbSceneMgrMain_Vtable;
    sub->sub_vtable_04 = kEnbSceneDrawSlotA_Vtable;
    EnbSceneSwitch_BeginTransition(sub_raw, NULL, 0.0f, 0.0f);
    sub->vtable = kEnbStartCheckScene_Vtable;
    sub->sub_vtable_04 = kEnbStartCheckScene_SubVtable;
    EnbFileMgrHandle_Init(&sub->file_mgr_30);
    sub->file_mgr_30.link_vtable_04 = kEnbSceneLinkCursor_Vtable;
    sub->file_mgr_30.buf_data = 0U;
    sub->file_mgr_30.buf_size = 0U;
    sub->file_mgr_30.active_10 = 0U;
    EnbTaggedTaskDescriptor_Init(&sub->task_desc_44, (u32)(uptr)&sub->file_mgr_30, 1U);
    sub->vm_pushed_2c = 0U;
    sub->agetec_logo_50 = NULL;
    sub->from_logo_54 = NULL;
}

/* 0x001DDEF0 */
const void *EnbAgetecLogoScene_GetTypeName(void) {
    return kEnbRoData_Table_2180;
}

/* 0x001DDF00 */
void EnbLogoScreenBase_ReleaseList(void *logo_raw) {
    EnbLogoScreenView *logo = logo_raw;

    EnbSceneResList_Cleanup(&logo->res_list_vt_18);
}

/* 0x001DDF10 */
void *EnbAgetecLogo_Create(void *owner_raw) {
    void *raw_mem;

    enb_logo_ensure_arena();
    raw_mem = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena,
        0U,
        0x568,
        enb_logo_read_ro_str_ptr(kEnbRoData_Table_549));
    if (raw_mem == NULL) {
        return NULL;
    }
    return EnbLogoScreen_Construct(raw_mem, owner_raw, enb_logo_read_ro_str_ptr(kEnbRoData_Table_548));
}

/* 0x001DDFC0 */
void *EnbFromLogo_Create(void *owner_raw) {
    void *raw_mem;

    enb_logo_ensure_arena();
    raw_mem = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena,
        0U,
        0x568,
        enb_logo_read_ro_str_ptr(kEnbRoData_Table_547));
    if (raw_mem == NULL) {
        return NULL;
    }
    return EnbLogoScreen_Construct(raw_mem, owner_raw, enb_logo_read_ro_str_ptr(kEnbRoData_Table_546));
}

/* 0x001DE070 */
void EnbLogoScreen_RenderOverlay(void *logo_raw, void *viewport_raw) {
    EnbLogoScreenView *logo = logo_raw;

    EnbOverlay_DrawStatusText(gEnbDebug_OverlayDrawSysPtr, logo->info_10->label_04, 120.0, 220.0);
    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        enb_logo_ro_cstr(kEnbRoData_Table_2187),
        120.0,
        250.0,
        (f64)logo->elapsed_time_14);
    EnbDebugQuad_DrawBox(&logo->res_list_vt_18, viewport_raw, 1);
}

/* 0x001DE100 */
void EnbLogoScreen_StepInputAndTimer(void *logo_raw, f32 dt) {
    EnbLogoScreenView *logo = logo_raw;
    f32 next_time;

    EnbDebugInput_PollPad(&logo->pad_528, &logo->pad_528, dt);
    next_time = logo->elapsed_time_14 + dt;
    if (next_time < 3.0f) {
        logo->elapsed_time_14 = next_time;
        if ((logo->pad_528.cur_buttons & logo->pad_528.pressed_buttons & 0x4008U) != 0U) {
            EnbGhostCamSub_SendCmd(logo_raw, 0);
        }
    } else {
        logo->elapsed_time_14 = 0.0f;
        EnbGhostCamSub_SendCmd(logo_raw, 1);
    }
}

/* 0x001DE1A0 */
void EnbLogoScreen_Enter(void *logo_raw) {
    EnbLogoScreenView *logo = logo_raw;
    u32 scope_token;
    char path_buf[0x104];
    const char *res_path;
    EnbLogoDrawCoreView *draw_core;
    u32 init_rgba = 0x00010101U;
    u32 target_rgba = (0x80U << 24) | 0x00010101U;

    EnbMemTracker_TagPtr(&scope_token, enb_logo_ro_cstr(kEnbRoData_Table_2179));
    res_path = EnbPathStatic_Format(path_buf, 1, logo->info_10->path_00);
    EnbSceneResList_LoadFromPath(&logo->res_list_vt_18, res_path, 0);

    draw_core = gEnbDraw_ActiveCorePtr;
    EnbScreenFadeParams_SetImmediate(draw_core->fade_ctrl_344, &init_rgba);
    EnbScreenFadeParams_Start(draw_core->fade_ctrl_344, &target_rgba, 0.0f);
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001DE240 */
void *EnbLogoScreen_Construct(void *logo_raw, void *owner_raw, const void *info_raw) {
    EnbLogoScreenView *logo = logo_raw;

    void *chan_raw = logo->channel_desc_88;
    void *stream_raw = logo->byte_stream_2c4;

    EnbRenderChainBinding_Init(logo_raw, (u32)(uptr)owner_raw);
    logo->vtable = gEnbData_Table_354;
    logo->sub_vtable_04 = gEnbData_Table_355;
    logo->info_10 = info_raw;
    EnbGhostWorldRegionNode_Construct(&logo->res_list_vt_18);
    logo->res_list_vt_18 = gEnbData_Table_147;
    EnbChannelDescriptor_Init(chan_raw);
    EnbInlineByteStream_Init(stream_raw);
    EnbGhostRegionTable7c_Construct(logo->table_3dc);
    EnbGhostCamAuxRect_Init(&logo->table_3dc[0x134]);
    EnbDrawViewport_Construct(&logo->res_list_vt_18);
    logo->elapsed_time_14 = 0.0f;
    return logo;
}

/* 0x001DE2E0 */
void EnbLogoScreen_SubmitRender(void *slot_raw) {
    EnbLogoRenderSlotView *slot = slot_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &slot->node_04);
}

/* 0x001DE300 */
void EnbLogoScreen_RenderOverlayThunk(void *sub_raw, void *viewport_raw) {
    EnbLogoThunkOffsetView *sub = sub_raw;

    EnbLogoScreen_RenderOverlay(sub - 1, viewport_raw);
}

/* 0x001DE310 */
void *EnbFromLogoSub_DestroyThunk(void *sub_raw, s16 delete_flag) {
    EnbLogoThunkOffsetView *sub = sub_raw;

    return EnbFromLogoSub_Destroy(sub - 1, delete_flag);
}

/* 0x001DE320 */
void *EnbFromLogoScene_DestroyThunk(void *sub_raw, s16 delete_flag) {
    EnbLogoThunkOffsetView *sub = sub_raw;

    return EnbFromLogoScene_Destroy(sub - 1, delete_flag);
}
