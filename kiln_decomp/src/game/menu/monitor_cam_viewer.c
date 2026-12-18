#include "menu/monitor_cam_viewer.h"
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

extern void *EnbMonitorScreenScene_Destroy(void *scene_raw, s16 delete_flag);
extern void EnbPreviewScene_LoadAreaLayouts(void *scene_raw, void *area_list_raw);
extern void EnbPreviewScene_Draw(void *scene_raw, void *viewport_raw);
extern void EnbPreviewSceneMain_Destroy(void *scene_raw, void *arg_b);

static void *enb_monitor_get_widget(void *array_base, s32 index) {
    void **slot = EnbPtrArray_IndexU32(array_base, index);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(array_base, index);
        return *slot;
    }
    return gEnbBss_Buffer_451;
}

static void enb_monitor_copy_pad_string16(char *dst, const char *src) {
    char *nul_slot;

    if (kEnbStr_ReverbDefaultEmpty[0] != '\0') {
        CRT__strncpy(dst, kEnbStr_ReverbDefaultEmpty, 0xF);
        nul_slot = EnbStr_AdvanceBytes(dst, 0xF);
    } else {
        nul_slot = EnbStr_AdvanceBytes(dst, 0);
    }
    *nul_slot = '\0';

    if (src != NULL) {
        CRT__strncpy(dst, src, 0xF);
        nul_slot = EnbStr_AdvanceBytes(dst, 0xF);
    } else {
        nul_slot = EnbStr_AdvanceBytes(dst, 0);
    }
    *nul_slot = '\0';
}

/* 0x002200C0 */
void EnbMonitorCamViewer_Init(void *viewer_raw) {
    u8 *bytes = viewer_raw;
    u8 **list_slot = (void *)(bytes + 0x920);
    u8 *cam_list = *list_slot;
    s32 cam_count = *((const s32 *)(cam_list + 0x14));
    u32 scope_guard = 0U;
    char path_buf[0x110];
    char ini_buf[0x110];
    const char *res_name;
    const char *res_path;
    const char *ini_path;
    u8 *cursor_obj;
    EnbMonitorCamViewerHost *cursor_host;
    EnbStreamTransferWindow *cursor_win;
    void *selected_slot;
    u8 *selected_bytes;
    s32 *sel_a;
    s32 *sel_b;
    u8 **preview_slot;
    u8 *preview_info;
    s32 preview_val;
    void *widget_15;
    u8 *widget_15_bytes;
    void **w15_sub_slot;
    u8 *w15_sub;
    s32 *w15_val;
    s32 idx;
    u8 **cam_id_ptr;
    s32 lookup_id;
    s32 dir_entry = 0;
    void *widget_04;
    u8 *w04_bytes;
    s32 *w04_val;
    EnbVec3f widget_pos;
    const f32 *vec_src = (const void *)kEnbRoData_Table_930;
    const f32 *tint_src = (const void *)gEnbGp_State_41;
    u32 snd_id;

    EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2482);
    EnbSceneMgrA_InitSubChannels(viewer_raw);

    res_name = (bytes[0x940] != 0U)
        ? (const char *)kEnbRoData_Table_928
        : kEnbStr_p;
    res_path = EnbPathStatic_Format(path_buf, 1, res_name);
    EnbSceneResList_LoadFromPath(bytes + 0x3D0, res_path, 0x10);

    ini_path = EnbPathStatic_Format(ini_buf, 1, (const char *)kEnbRoData_Table_934);
    EnbDrawViewport_ProjInit(bytes + 0x794);
    EnbMenuLayout_LoadIni(bytes + 0x794, ini_path);

    EnbMenu_PreviewModel_LoadResources(bytes + 0x1C0, 1);

    widget_pos.x = vec_src[0];
    widget_pos.y = vec_src[1];
    widget_pos.z = vec_src[2];

    cursor_obj = bytes + 0x1308;
    EnbTitleWidget_BindStorage(cursor_obj, bytes + 0x1358);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)cursor_obj, 0x1EU, cam_count);
    EnbTitleWidget_SetPos(cursor_obj, &widget_pos);

    EnbTitlePanel_BindChild(bytes + 0x3D0, 0, cursor_obj);
    {
        void **panel_ref = (void *)(bytes + 0x1340);
        *panel_ref = (viewer_raw != NULL) ? (bytes + 0x1B0) : NULL;
    }

    cursor_host = (void *)cursor_obj;
    cursor_host->vtable->set_mode(cursor_obj, 0);

    EnbTitlePanel_SetMode(bytes + 0x3D0, 0);
    {
        u32 *state_word = (void *)(bytes + 0x1324);
        *state_word = 0U;
    }
    EnbTitleSaveSlot_InitList(bytes + 0x2D0);
    EnbTitlePanel_RegisterWidget(bytes + 0x3D0, 0, bytes + 0x2D0);

    selected_slot = EnbCursorGrid_GetCurrentSlot(cursor_obj);
    selected_bytes = selected_slot;
    sel_a = (void *)(selected_bytes + 0xC);
    sel_b = (void *)(selected_bytes + 0x10);
    *sel_a -= 0x10;
    *sel_b = *sel_b;
    (void)cursor_win;

    EnbMenuFade_Start(bytes + 0x794, bytes + 0x3D0, 1U);
    EnbTitlePanel_SetSlotsActive(bytes + 0x3D0, 1U);

    preview_slot = (void *)(bytes + 0x3E4);
    preview_info = *preview_slot;
    preview_val = *((const s32 *)(preview_info + 0xC));

    widget_15 = enb_monitor_get_widget(bytes + 0x44C, 0x15);
    widget_15_bytes = widget_15;
    w15_sub_slot = (void *)(widget_15_bytes + 0x8);
    w15_sub = *w15_sub_slot;
    w15_val = (void *)(w15_sub + 0x10);
    *w15_val = preview_val;

    EnbPreviewScene_LoadAreaLayouts(viewer_raw, *list_slot);

    for (idx = cam_count; (u32)idx < 7U; idx++) {
        u8 *w = enb_monitor_get_widget(bytes + 0x44C, idx + 0x1E);
        f32 *c0 = (void *)(w + 0x48);
        f32 *c1 = (void *)(w + 0x4C);
        f32 *c2 = (void *)(w + 0x50);
        c0[0] = tint_src[0];
        c1[0] = tint_src[1];
        c2[0] = tint_src[2];
    }

    {
        const u8 *loader_bytes = (const void *)gEnbScene_ActiveDataLoader;
        const s32 *loader_cnt = (const void *)(loader_bytes + 0x9E0);
        const EnbResourceDirectory *const *loader_dir = (const void *)(loader_bytes + 0x9DC);

        cam_id_ptr = (void *)(bytes + 0x1F0);
        lookup_id = *((const s32 *)(*cam_id_ptr));
        if (*loader_cnt > 0) {
            EnbResourceDirectory_Lookup((const void **)&dir_entry, *loader_dir, lookup_id * 10);
        }
    }

    widget_04 = enb_monitor_get_widget(bytes + 0x44C, 4);
    w04_bytes = widget_04;
    w04_val = (void *)(w04_bytes + 0x70);
    *w04_val = dir_entry;

    snd_id = 0xEU;
    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, (s32)snd_id, 1.0f);
    EnbMenu_PreviewModel_Select(bytes + 0x1C0, 0);
    EnbMemTracker_DetachScope(&scope_guard, -1);
}

/* 0x002203D0 */
void *EnbMonitorCamViewer_Construct(void *viewer_raw) {
    u8 *bytes = viewer_raw;
    const void **vt0 = (void *)bytes;
    const void **vt4 = (void *)(bytes + 0x4);
    const void **entry_vt = (void *)(bytes + 0x10);
    const void **node_vt = (void *)(bytes + 0x60);
    const void **panel_vt = (void *)(bytes + 0x1B0);
    const void **reg_vt = (void *)(bytes + 0x2D0);
    const void **res_vt = (void *)(bytes + 0x3D0);
    const void **cur_vt = (void *)(bytes + 0x1308);
    u8 *entry_sub;
    s32 idx;

    EnbRenderChainBinding_Init(viewer_raw, 0x600FU);
    *vt0 = kEnbSceneMgrA_Vtable;
    *vt4 = kEnbSceneMgrA_ExtVtable;
    *vt0 = kEnbSceneMgrA_BaseVtable;
    *vt4 = kEnbSceneMgrA_SubVtable;

    *entry_vt = kEnbStayEntryBase_Vtable;
    {
        void **entry_ptr = (void *)(bytes + 0x14);
        u32 *entry_count = (void *)(bytes + 0x18);
        u32 *entry_cap = (void *)(bytes + 0x1C);
        *entry_ptr = bytes + 0x20;
        *entry_count = 0U;
        *entry_cap = 8U;
    }
    *entry_vt = kEnbStayEntrySub_Vtable;

    entry_sub = bytes + 0x20;
    for (idx = 0; idx < 8; idx++) {
        u32 *pair = (void *)(entry_sub + (idx * 8));
        pair[0] = 0U;
        pair[1] = 0U;
    }

    *node_vt = kEnbStayNodeBase_Vtable;
    {
        void **node_ptr = (void *)(bytes + 0x64);
        u32 *node_count = (void *)(bytes + 0x68);
        u32 *node_cap = (void *)(bytes + 0x6C);
        *node_ptr = bytes + 0x70;
        *node_count = 0U;
        *node_cap = 16U;
    }
    *node_vt = kEnbStayNodeSub_Vtable;

    EnbSceneMgrA_InitSubChannels(viewer_raw);

    *panel_vt = gEnbData_Table_426;
    *vt0 = gEnbData_Table_482;
    *vt4 = gEnbData_Table_483;
    *panel_vt = gEnbData_Table_484;

    {
        u8 *preview = bytes + 0x1C0;
        EnbGalleryLinkNode_Construct(preview + 0x4);
        EnbGalleryFileSlot_Construct(preview + 0x2C);
        EnbVec4_InitWOne((void *)(preview + 0x50));
        EnbVec4_InitWOne((void *)(preview + 0x60));
        EnbVec4_InitWOne((void *)(preview + 0x70));
        EnbBootCfg_InitStr128((void *)(preview + 0x80));
        EnbMenu_PreviewModel_ResetState(preview);
    }

    *reg_vt = gEnbData_Table_381;
    *reg_vt = gEnbData_Table_481;
    CRT____construct_array(bytes + 0x2D8, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);

    {
        u8 *res_list = bytes + 0x3D0;
        EnbGhostWorldRegionNode_Construct(res_list);
        *res_vt = gEnbData_Table_147;
        EnbChannelDescriptor_Init((void *)(res_list + 0x70));
        EnbInlineByteStream_Init((void *)(res_list + 0x2AC));
        EnbGhostRegionTable7c_Construct(res_list + 0x3C4);
        EnbGhostCamAuxRect_Init(res_list + 0x510);
        EnbDrawViewport_Construct(res_list);
    }

    {
        f32 *scale = (void *)(bytes + 0x93C);
        *scale = 1.0f;
    }
    EnbMonitorCamViewer_ConstructSubScene(bytes + 0x944);

    *cur_vt = &kEnbMiBase_Vtable;
    *cur_vt = kEnbStaySceneSlot_Vtable;
    *cur_vt = gEnbData_Table_429;
    {
        u32 *c0 = (void *)(bytes + 0x130C);
        u32 *c1 = (void *)(bytes + 0x1310);
        u32 *c2 = (void *)(bytes + 0x1314);
        u32 *c3 = (void *)(bytes + 0x1318);
        void **clamp_fn = (void *)(bytes + 0x1320);
        *c0 = 0U;
        *c1 = 0U;
        *c2 = 0U;
        *c3 = 0U;
        bytes[0x131C] = 0U;
        *clamp_fn = (void *)EnbMath_ClampS32Range;
    }
    EnbTitleCursor_ResetState(bytes + 0x1308);

    {
        u32 *t0 = (void *)(bytes + 0x1378);
        u32 *t1 = (void *)(bytes + 0x137C);
        u32 *t2 = (void *)(bytes + 0x1384);
        void **list_ptr = (void *)(bytes + 0x920);
        *t0 = 0U;
        *t1 = 0U;
        bytes[0x1380] = 0U;
        *t2 = 0U;
        bytes[0x1388] = 0U;
        *list_ptr = NULL;
    }
    return viewer_raw;
}

/* 0x00220620 */
const char *EnbMonitorCamViewer_GetTypeName(void *viewer_raw) {
    (void)viewer_raw;
    return (const char *)kEnbRoData_Table_2447;
}

/* 0x00220630 */
void EnbMonitorCamViewer_LerpVec3EaseOut(void *out_vec_raw, const void *start_vec_raw, const void *end_vec_raw, f32 ratio) {
    EnbVec4f *out_v = out_vec_raw;
    const EnbVec4f *a = start_vec_raw;
    const EnbVec4f *b = end_vec_raw;
    f32 ease = ratio * (2.0f - ratio);

    out_v->w = 1.0f;
    out_v->x = a->x + ((b->x - a->x) * ease);
    out_v->y = a->y + ((b->y - a->y) * ease);
    out_v->z = a->z + ((b->z - a->z) * ease);
}

/* 0x002206A0 */
void EnbMonitorCamViewer_SubSlot01Thunk(void *sub_raw, void *viewport_raw) {
    u8 *bytes = sub_raw;
    EnbPreviewScene_Draw(bytes - 0x4, viewport_raw);
}

/* 0x002206B0 */
void *EnbMonitorCamViewer_SubDestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *bytes = sub_raw;
    EnbMonitorScreenScene_Destroy(bytes - 0x4, delete_flag);
    return bytes - 0x4;
}

/* 0x002206C0 */
void EnbMonitorCamViewer_PanelSlot02Thunk(void *panel_raw, void *init_arg) {
    u8 *bytes = panel_raw;
    EnbPreviewSceneMain_Destroy(bytes - 0x1B0, init_arg);
}

/* 0x002206D0 */
void EnbMonitorCamViewer_SubmitOverlayThunk(void *viewer_raw) {
    u8 *bytes = viewer_raw;
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, bytes + 0x4);
}

/* 0x002206F0 */
s32 EnbMonitorCamViewer_DispatchTriggerMsg(void *viewer_raw, s32 msg_a, s32 msg_b, s32 msg_c, s32 msg_d) {
    u8 *bytes = viewer_raw;
    EnbMonitorCamViewerHost *mgr = (void *)(bytes + 0x700);

    if (mgr->vtable->query_state(mgr) != 0) {
        return 1;
    }
    return Crt_PureVirtualCallTrap(viewer_raw, msg_a, msg_b, msg_c, msg_d);
}

/* 0x00220780 */
void EnbGhostTriggerGroup_Cleanup(void *group_raw) {
    u8 *bytes = group_raw;
    u32 *count_ptr = (void *)(bytes + 0x6F0);
    u32 *list_ptr = (void *)(bytes + 0x6F4);

    EnbSceneResList_Cleanup(bytes + 0x20);
    EnbMonitorSceneMgr_Close(bytes + 0x700);
    *count_ptr = 0U;
    *list_ptr = 0U;
}

/* 0x002207C0 */
s32 EnbMonitorCamViewer_LoadTriggerNames(void *viewer_raw, const void *trigger_list_raw, u8 active_flag) {
    u8 *bytes = viewer_raw;
    const u8 *list_bytes = trigger_list_raw;
    u32 *count_ptr = (void *)(bytes + 0x6F0);
    u32 *list_ptr = (void *)(bytes + 0x6F4);
    s32 *entry_count_ptr = (void *)(bytes + 0x5E8);
    void **entry_buf_slot = (void *)(bytes + 0x5E4);
    const s32 *src_count_ptr = (const void *)(list_bytes + 0x14);
    s32 src_count = *src_count_ptr;
    s32 idx;

    EnbSceneResList_Cleanup(bytes + 0x20);
    EnbMonitorSceneMgr_Close(bytes + 0x700);
    *count_ptr = 0U;
    *list_ptr = 0U;
    bytes[0x9C0] = active_flag;
    *entry_count_ptr = 0;

    if (src_count > 0) {
        const char *const *src_names_slot = (const void *)(list_bytes + 0x10);
        const char *src_names = *src_names_slot;

        for (idx = 0; idx < src_count; idx++) {
            char name_buf[16];
            char *dst_slot = ((char *)(*entry_buf_slot)) + ((*entry_count_ptr) * 16);

            enb_monitor_copy_pad_string16(name_buf, src_names + (idx * 0x80));
            CRT__strcpy(dst_slot, name_buf);
            *entry_count_ptr += 1;
        }
    }
    return 1;
}

/* 0x00220900 */
void EnbMonitorCamViewer_DrawFeedOverlay(void *viewer_raw, void *render_ctx) {
    u8 *bytes = viewer_raw;
    EnbMonitorCamViewerHost *mgr = (void *)(bytes + 0x700);
    u8 **ctrl_slot = (void *)(bytes + 0x9B4);
    u8 *cam_slot;
    u8 *cam_bytes;
    char text_buf[0x104];
    char *nul_slot;
    u8 mat_buf[0x40];
    const f32 *vec_ptr;
    const f32 *ang_ptr;
    const f32 *fov_ptr;
    f64 px;
    f64 py;
    f64 pz;
    f64 ax;
    f64 ay;
    f64 fv;
    u32 *cam_id_ptr;
    u8 *widget;
    void **text_dst;
    u8 *init_flag = (void *)kEnbRoData_Table_433;

    *init_flag = 1U;
    EnbMonitorCamSub_UpdateSubWindowLayouts(bytes + 0x20);
    mgr->vtable->render_overlay(mgr, render_ctx);

    cam_slot = EnbMonitorCamSub_GetActiveCamSlot(*ctrl_slot);
    if (kEnbStr_EmptyTweakerFmt[0] != '\0') {
        CRT__strncpy(text_buf, kEnbStr_EmptyTweakerFmt, 0xFF);
        nul_slot = EnbStr_OffsetPtr256(text_buf, 0xFF);
    } else {
        nul_slot = EnbStr_OffsetPtr256(text_buf, 0);
    }
    *nul_slot = '\0';

    EnbGhostCamRegion_ExtractTarget(mat_buf, cam_slot);
    cam_bytes = cam_slot;
    vec_ptr = (const void *)(mat_buf + 0x30);
    ang_ptr = (const void *)(cam_bytes + 0x1C);
    fov_ptr = (const void *)(cam_bytes + 0x24);

    px = SCE__fptodp(vec_ptr[0]);
    py = SCE__fptodp(vec_ptr[1]);
    pz = SCE__fptodp(vec_ptr[2]);
    ax = SCE__fptodp(ang_ptr[0] * kEnbMath_RadToDeg);
    ay = SCE__fptodp(ang_ptr[1] * kEnbMath_RadToDeg);
    fv = SCE__fptodp(*fov_ptr);

    cam_id_ptr = (void *)(bytes + 0x6F8);
    Sce_InternalHelper_960(text_buf, *cam_id_ptr, px, py, pz, ax, ay, fv);

    widget = enb_monitor_get_widget(bytes + 0x9C, 0x32);
    text_dst = (void *)(widget + 0x70);
    *text_dst = text_buf;

    EnbDebugQuad_DrawBox(bytes + 0x20, render_ctx, 1);
}

/* 0x00220AB0 */
void EnbMonitorCamViewer_StepFeedAndFade(void *viewer_raw, void *pad_input, f32 dt) {
    u8 *bytes = viewer_raw;
    EnbMonitorCamViewerHost *mgr = (void *)(bytes + 0x700);
    s32 *fade_state = (void *)(bytes + 0x52C);
    s32 fade_done;

    EnbDebugInput_PollPad(bytes + 0x530, pad_input, dt);
    fade_done = EnbMenuFade_StepTimer(bytes + 0x3E4, dt);

    if (fade_done != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(bytes + 0x20, gEnbGp_State_111, dt);

        if (gEnbGp_State_31 == 0) {
            EnbPadSpriteCfg_Construct((EnbSpriteDrawConfig *)gEnbGp_State_30);
            if (gEnbPad_DefaultSpriteCfgInit == 0U) {
                EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
                gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
                Crt_InternalHelper_103(&gEnbPad_DefaultSpriteCfg, EnbPadDefaultSprite_Destroy, gEnbBss_Buffer_575);
                gEnbPad_DefaultSpriteCfgInit = 1U;
            }
            EnbPadSpriteCtrl_AttachSprite((EnbSpriteDrawConfig *)gEnbGp_State_30, &gEnbPad_DefaultSpriteCfg, 0, 0);
            Crt_InternalHelper_103(gEnbGp_State_30, EnbPadSpriteCfg_BaseDestroy, gEnbBss_Buffer_574);
            gEnbGp_State_31 = 1;
        }
        mgr->vtable->step_input(mgr, gEnbGp_State_30, dt);
        return;
    }

    if (*fade_state == 2) {
        EnbGhostCamSub_SendCmd(viewer_raw, 0);
        return;
    }

    if (bytes[0x8B0] == 4U) {
        EnbMenuFade_Start(bytes + 0x3E4, bytes + 0x20, 0U);
        EnbTitlePanel_SetSlotsActive(bytes + 0x20, 0U);
        return;
    }

    mgr->vtable->step_input(mgr, pad_input, dt);
    {
        u8 **ctrl_slot = (void *)(bytes + 0x9B4);
        s32 feed_id = *((const s32 *)((*ctrl_slot) + 0xC68));
        EnbMonitorCamViewerHost *cursor_host = (void *)(bytes + 0x570);
        u8 *widget_1e;
        u8 **cam_name_ptr;

        cursor_host->vtable->set_mode(bytes + 0x570, feed_id);
        widget_1e = enb_monitor_get_widget(bytes + 0x9C, 0x1E);
        cam_name_ptr = (void *)(bytes + 0x6FC);
        EnbMenuWidget_SetTextId(widget_1e, (s32)(sptr)((*cam_name_ptr) + feed_id));
    }
}

/* 0x00220D00 */
void EnbMonitorCamViewer_CloseScene(void *viewer_raw) {
    u8 *bytes = viewer_raw;
    u32 *count_ptr = (void *)(bytes + 0x6F0);
    u32 *list_ptr = (void *)(bytes + 0x6F4);

    EnbSceneResList_Cleanup(bytes + 0x20);
    EnbMonitorSceneMgr_Close(bytes + 0x700);
    *count_ptr = 0U;
    *list_ptr = 0U;
}

/* 0x00220D40 */
void EnbMonitorCamViewer_OpenFeedScene(void *viewer_raw) {
    u8 *bytes = viewer_raw;
    u32 scope_guard = 0U;
    char res_buf[0x110];
    char ini_buf[0x110];
    const char *res_fmt;
    const char *res_path;
    const char *ini_path;
    u8 *cursor_obj;
    EnbMonitorCamViewerHost *cursor_host;
    EnbVec3f cur_pos;
    const f32 *pos_src = (const void *)kEnbRoData_Table_937;
    const f32 *tint_src = (const void *)gEnbGp_State_41;
    u8 *widget_25;
    void **w25_ptr_slot;
    u32 *w25_active = (void *)(bytes + 0x18);
    u8 *widget_24;
    s32 *w24_val;
    u8 *widget_1f;
    u8 **w1f_sub_slot;
    void **cam_tbl_slot;
    u32 *cur_idx_ptr = (void *)(bytes + 0x6F0);
    u8 **names_slot = (void *)(bytes + 0x5E4);
    const char *scene_name = ((const char *)(*names_slot)) + ((*cur_idx_ptr) * 16);
    void *scene_obj;
    u8 **ctrl_slot;
    s32 cam_count;
    s32 idx;
    u32 snd_id = 0x67U;
    u8 *widget_32;
    void **w32_sub_slot;
    u8 *w32_sub;
    u32 *w32_target;
    u32 *cam_id_ptr = (void *)(bytes + 0x6F8);

    EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2483);

    res_fmt = (bytes[0x9C0] != 0U)
        ? (const char *)kEnbRoData_Table_935
        : (const char *)kEnbRoData_Table_934;
    res_path = EnbPathStatic_Format(res_buf, 1, res_fmt);
    EnbSceneResList_LoadFromPath(bytes + 0x20, res_path, 0);

    ini_path = EnbPathStatic_Format(ini_buf, 1, (const char *)kEnbRoData_Table_936);
    EnbDrawViewport_ProjInit(bytes + 0x3E4);
    EnbMenuLayout_LoadIni(bytes + 0x3E4, ini_path);

    EnbMenuFade_Start(bytes + 0x3E4, bytes + 0x20, 1U);
    EnbTitlePanel_SetSlotsActive(bytes + 0x20, 1U);

    cur_pos.x = pos_src[0];
    cur_pos.y = pos_src[1];
    cur_pos.z = pos_src[2];

    cursor_obj = bytes + 0x570;
    EnbTitleWidget_BindStorage(cursor_obj, bytes + 0x5C0);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)cursor_obj, 0x1FU, 4);
    EnbTitleWidget_SetPos(cursor_obj, &cur_pos);
    EnbTitlePanel_BindChild(bytes + 0x20, 0, cursor_obj);
    {
        u32 *slot_5a8 = (void *)(bytes + 0x5A8);
        *slot_5a8 = 0U;
    }
    cursor_host = (void *)cursor_obj;
    cursor_host->vtable->set_mode(cursor_obj, 0);
    EnbTitlePanel_SetMode(bytes + 0x20, 0);

    widget_25 = enb_monitor_get_widget(bytes + 0x9C, 0x25);
    {
        f32 *c0 = (void *)(widget_25 + 0x48);
        f32 *c1 = (void *)(widget_25 + 0x4C);
        f32 *c2 = (void *)(widget_25 + 0x50);
        c0[0] = tint_src[0];
        c1[0] = tint_src[1];
        c2[0] = tint_src[2];
    }
    w25_ptr_slot = (void *)(bytes + 0x18);
    *w25_ptr_slot = widget_25;
    (void)w25_active;
    EnbTitlePanel_RegisterWidget(bytes + 0x20, 0, bytes + 0x10);

    widget_24 = enb_monitor_get_widget(bytes + 0x9C, 0x24);
    w24_val = (void *)(widget_24 + 0x70);
    *w24_val = *((const s32 *)(bytes + 0x6F4));

    widget_1f = enb_monitor_get_widget(bytes + 0x9C, 0x1F);
    w1f_sub_slot = (void *)(widget_1f + 0x4);
    cam_tbl_slot = (void *)(bytes + 0x6FC);
    *cam_tbl_slot = (void *)(sptr)(*((const s32 *)((*w1f_sub_slot) + 0x18)));

    scene_obj = EnbWorld_SwitchScene(gEnbWorld_ActiveInstance, scene_name);
    if (scene_obj == NULL) {
        u8 *assert_flag = (void *)kEnbRoData_Table_938;
        if (*assert_flag != 0U) {
            s32 prompt_res = EnbDebug_AssertPrompt(
                kEnbStr_EN3_MonitorCamera_cpp,
                0x46,
                (const char *)kEnbRoData_Table_2484,
                scene_name);
            *assert_flag = ((prompt_res & 0xFF) == 1) ? 0U : 1U;
        }
        EnbGhostCamSub_SendCmd(viewer_raw, 0);
    }

    EnbGhostScene_BroadcastMsg(scene_obj, 0x5A, 3, 0);
    EnbMonitorSceneMgr_Open(bytes + 0x700, scene_obj);

    ctrl_slot = (void *)(bytes + 0x9B4);
    cam_count = *((const s32 *)((*ctrl_slot) + 0x14));
    for (idx = 0; idx < cam_count; idx++) {
        u8 *w = enb_monitor_get_widget(bytes + 0x9C, idx + 0x1F);
        EnbMenuWidget_SetPtmf48Mode(w, 3);
        w = enb_monitor_get_widget(bytes + 0x9C, idx + 0x1F);
        EnbMenuWidget_SetTextId(w, (s32)(sptr)((*cam_tbl_slot)) + idx);
    }
    for (idx = cam_count; idx < 4; idx++) {
        u8 *w = enb_monitor_get_widget(bytes + 0x9C, idx + 0x1F);
        EnbMenuWidget_SetTextId(w, 0);
    }

    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, (s32)snd_id, 1.0f);

    widget_32 = enb_monitor_get_widget(bytes + 0x9C, 0x32);
    w32_sub_slot = (void *)(widget_32 + 0x70);
    w32_sub = *w32_sub_slot;
    w32_target = (void *)w32_sub;
    *cam_id_ptr = *w32_target;
    EnbMemTracker_DetachScope(&scope_guard, -1);
}

/* 0x00221180 */
void *EnbMonitorCamViewer_ConstructSubScene(void *viewer_raw) {
    u8 *bytes = viewer_raw;
    const void **vt0 = (void *)bytes;
    const void **vt4 = (void *)(bytes + 0x4);
    const void **acc_vt = (void *)(bytes + 0x10);
    u8 *res_list = bytes + 0x20;
    const void **res_vt = (void *)res_list;
    const void **cur_vt = (void *)(bytes + 0x570);
    const void **str_vt = (void *)(bytes + 0x5E0);
    u8 *str_base = bytes + 0x5E0;
    u8 *str_cur;
    u32 *count_ptr = (void *)(bytes + 0x6F0);
    u32 *list_ptr = (void *)(bytes + 0x6F4);

    EnbRenderChainBinding_Init(viewer_raw, 0x6010U);
    *vt0 = gEnbData_Table_485;
    *vt4 = gEnbData_Table_486;

    EnbSceneSlotAccessor_Init((void *)(bytes + 0x10), -1);
    *acc_vt = gEnbData_Table_478;

    EnbGhostWorldRegionNode_Construct(res_list);
    *res_vt = gEnbData_Table_147;
    EnbChannelDescriptor_Init((void *)(res_list + 0x70));
    EnbInlineByteStream_Init((void *)(res_list + 0x2AC));
    EnbGhostRegionTable7c_Construct(res_list + 0x3C4);
    EnbGhostCamAuxRect_Init(res_list + 0x510);
    EnbDrawViewport_Construct(res_list);

    *cur_vt = &kEnbMiBase_Vtable;
    *cur_vt = kEnbStaySceneSlot_Vtable;
    *cur_vt = gEnbData_Table_429;
    {
        u32 *c0 = (void *)(bytes + 0x574);
        u32 *c1 = (void *)(bytes + 0x578);
        u32 *c2 = (void *)(bytes + 0x57C);
        u32 *c3 = (void *)(bytes + 0x580);
        void **clamp_fn = (void *)(bytes + 0x588);
        *c0 = 0U;
        *c1 = 0U;
        *c2 = 0U;
        *c3 = 0U;
        bytes[0x584] = 0U;
        *clamp_fn = (void *)EnbMath_ClampS32Range;
    }
    EnbTitleCursor_ResetState(bytes + 0x570);

    *str_vt = gEnbData_Table_360;
    {
        void **str_buf_slot = (void *)(bytes + 0x5E4);
        u32 *str_cnt = (void *)(bytes + 0x5E8);
        u32 *str_cap = (void *)(bytes + 0x5EC);
        *str_buf_slot = str_base + 0x10;
        *str_cnt = 0U;
        *str_cap = 16U;
    }
    *str_vt = gEnbData_Table_361;

    str_cur = str_base + 0x10;
    while (str_cur != str_base + 0x110) {
        enb_monitor_copy_pad_string16((char *)str_cur, kEnbStr_ReverbDefaultEmpty);
        str_cur += 0x10;
    }

    EnbMonitorSceneMgr_Construct(bytes + 0x700);
    *count_ptr = 0U;
    *list_ptr = 0U;
    return viewer_raw;
}

/* 0x00221310 */
void EnbMonitorCamViewer_SubDrawThunk(void *sub_raw, void *render_ctx) {
    u8 *bytes = sub_raw;
    EnbMonitorCamViewer_DrawFeedOverlay(bytes - 0x4, render_ctx);
}

/* 0x00221320 */
void *EnbMonitorCamViewer_SubTriggerGroupDestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *bytes = sub_raw;
    return EnbGhostTriggerGroupScene_Destroy(bytes - 0x4, delete_flag);
}
