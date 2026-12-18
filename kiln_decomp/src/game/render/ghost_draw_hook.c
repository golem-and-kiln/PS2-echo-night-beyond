#include "render/ghost_draw_hook.h"

#include "boot/memory_arena_core.h"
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

#include <math.h>

static void EnsureMemoryArenaReady(void) {
    if ((s8)gEnbMemoryArena_Initialized != 0) {
        return;
    }
    EnbMemoryArena_Construct(&gEnbMemoryArena);
    Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_753);
    gEnbMemoryArena_Initialized = 1;
}

static void AddTweakerChildToFolder(void *folder_raw, void *item_raw) {
    EnbTweakerFolder *folder = (EnbTweakerFolder *)folder_raw;
    folder->vtable->add_item(folder_raw, item_raw, 1);
}

static void *AllocTweakerComboItem(const char *tag_fmt, const void *label_fmt, const void *vtable_ptr,
                                   void *target_var, const EnbTweakerOption *options, s32 is_byte_mode) {
    EnbTweakerComboBox *item;
    EnsureMemoryArenaReady();
    item = (EnbTweakerComboBox *)EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, tag_fmt);
    if (item != NULL) {
        s32 count;
        s32 matched_idx = -1;
        s32 i;

        EnbTweakerIntItem_Init(item, (const char *)label_fmt, &item->selected_idx, 0, 1, 1, 1);
        item->base.vtable = vtable_ptr;
        item->target_ptr = target_var;
        item->options = options;
        count = item->base.max_val;
        if (count >= 0) {
            for (i = 0; i <= count; i++) {
                if (is_byte_mode != 0) {
                    if ((u32)(*(const u8 *)target_var) == ((u32)options[i].value & 0xFFU)) {
                        matched_idx = i;
                        break;
                    }
                } else {
                    if (*(const s32 *)target_var == options[i].value) {
                        matched_idx = i;
                        break;
                    }
                }
            }
        }
        item->selected_idx = matched_idx;
    }
    return item;
}

static void *AllocTweakerIntItem(const void *label_fmt, void *target_val, s32 min_val, s32 max_val) {
    void *item;
    EnsureMemoryArenaReady();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, (const char *)label_fmt, (s32 *)target_val, min_val, max_val, 1, 0);
    }
    return item;
}

static inline void PushGsAdPair(void *cursor_raw, const u64 *val_ptr, u64 reg_addr) {
    EnbGifStreamCursor *cursor = (EnbGifStreamCursor *)cursor_raw;
    u64 reg_val = *val_ptr;
    u64 *slot = cursor->write_ptr;
    slot[0] = reg_val;
    slot[1] = reg_addr;
    cursor->write_ptr = slot + 2;
}

static inline void WriteCursorQword(EnbGifStreamCursor *cursor, u64 lo, u64 hi) {
    u64 *q = cursor->write_ptr;
    cursor->write_ptr = q + 2;
    q[0] = lo;
    q[1] = hi;
}

static inline void WriteCursorU64(EnbGifStreamCursor *cursor, u64 val) {
    u64 *p = cursor->write_ptr;
    cursor->write_ptr = p + 1;
    *p = val;
}

static inline void WriteCursorFloat4(EnbGifStreamCursor *cursor, f32 x, f32 y, f32 z, f32 w) {
    f32 *p = (f32 *)cursor->write_ptr;
    cursor->write_ptr = (u64 *)(p + 4);
    p[0] = x;
    p[1] = y;
    p[2] = z;
    p[3] = w;
}

static inline s32 IsGhostDrawFilterEnabled(void) {
    return (((const u8 *)kEnbRoData_Table_1216)[0] != 0 && gEnbBss_Buffer_743 != 0) ? 1 : 0;
}

/* 0x0024FB30 */
void EnbGhostDrawHook_RegisterDebugTweakers(void *unused_raw, void *parent_folder_raw) {
    void *folder;
    (void)unused_raw;

    if (gEnbBss_Buffer_746 == 1U) {
        return;
    }

    folder = EnbTweakerFolder_Create(parent_folder_raw, (const char *)(const void *)kEnbRoData_Table_2700);
    AddTweakerChildToFolder(
        folder, AllocTweakerComboItem(kEnbStr_ComboBox, kEnbRoData_Table_2701, &kEnbDebugComboBox_Vtable,
                                      kEnbRoData_Table_1216, kEnbDebug_OnOffOptions, 1));
    AddTweakerChildToFolder(
        folder, AllocTweakerComboItem(kEnbStr_ComboBox_3, kEnbRoData_Table_2702, kEnbTweakerComboS32_Vtable,
                                      gEnbBss_Buffer_744, kEnbVmdOpt_OffOn, 0));
    AddTweakerChildToFolder(
        folder, AllocTweakerComboItem(kEnbStr_ComboBox_3, kEnbRoData_Table_2703, kEnbTweakerComboS32_Vtable,
                                      gEnbBss_Buffer_745, kEnbVmdOpt_OffOn, 0));
    AddTweakerChildToFolder(folder,
                            AllocTweakerIntItem(kEnbRoData_Table_2705, (void *)(uptr)kEnbRoData_Table_1219, -1, 0xFF));
    AddTweakerChildToFolder(folder,
                            AllocTweakerIntItem(kEnbRoData_Table_2706, (void *)(uptr)kEnbRoData_Table_1217, 0, 0xFF));
    AddTweakerChildToFolder(folder,
                            AllocTweakerIntItem(kEnbRoData_Table_2707, (void *)(uptr)kEnbRoData_Table_1220, 0, 0x80));
    gEnbBss_Buffer_746 = 1U;
}

/* 0x002501F0 */
void EnbGhostDrawHook_Submit(void *draw_hook, void *model_sys, void *renderer) {
    EnbGhostDrawHookNodeView *hook = (EnbGhostDrawHookNodeView *)draw_hook;
    EnbGhostModelSysView *sys = (EnbGhostModelSysView *)model_sys;
    EnbGhostDrawHookRenderer *ren = (EnbGhostDrawHookRenderer *)renderer;
    u32 ret = ren->vtable->check_active(renderer) & 0xFFU;

    gEnbBss_Buffer_743 = (ret == 1U) ? 0U : 1U;
    if (IsGhostDrawFilterEnabled() == 0) {
        return;
    }

    if (gEnbGp_State_306 == 1U) {
        EnbDrawZOrderTable_EnqueueDirect(&sys->zorder_main, 4, draw_hook, 0);
    }
    if (gEnbGp_State_306 == 1U) {
        EnbDrawZOrderTable_EnqueueDirect(&sys->zorder_main, 4, &hook->sub_vtable, sys->zorder_main.order_val_48 - 1);
    }
}

/* 0x002502E0 */
void EnbGhostDrawHook_DrawVmdPass(void *vmd_ctrl_raw, void *render_ctx_raw, void *bone_mats, void *vmd_opts) {
    EnbVmdCtrlObject *ctrl = (EnbVmdCtrlObject *)vmd_ctrl_raw;
    EnbGhostDrawHookRenderCtx *render_ctx = (EnbGhostDrawHookRenderCtx *)render_ctx_raw;
    EnbGifStreamCursor *cursor;
    u32 mat_tag;
    u32 dma_ret_tag = 0;
    u64 dma_cnt_tag = 0;
    u64 gs_rgbaq, gs_test2, gs_test1, gs_alpha2, gs_alpha1, gs_dummy, gs_frame2;
    u64 copy_buf;

    if (IsGhostDrawFilterEnabled() == 0 || ctrl->vmd_data == NULL) {
        return;
    }
    if (gEnbVmd_UseBatchPassFlag != 0) {
        EnbVmd_EmitBoneTransformVectors(ctrl, (EnbGifStreamCursor *)render_ctx_raw);
    }

    mat_tag = ctrl->vmd_data->header->model_magic;
    if (mat_tag != 0x97A5U && mat_tag != 5U) {
        return;
    }

    cursor = render_ctx->gif_cursor;
    EnbVmdRenderMode_SetDmaTableTag(gEnbVmd_ActiveDmaModePtr, cursor, 0xE);

    if (*(const s32 *)gEnbBss_Buffer_744 == 0) {
        gs_rgbaq = 0xA00ULL;
        gs_test2 = 0x50000ULL;
        gs_test1 = 0x50000ULL;
        gs_alpha2 = (0x80ULL << 32) | 0xA1ULL;
        gs_alpha1 = (0x80ULL << 32) | 0x68ULL;
        gs_dummy = 0ULL;
        gs_frame2 = 0ULL;
    } else {
        gs_rgbaq = 0x5000ULL;
        gs_test2 = 0x30000ULL;
        gs_test1 = 0x30000ULL;
        gs_alpha2 = (0x80ULL << 32) | 0x68ULL;
        gs_alpha1 = (0x80ULL << 32) | 0x68ULL;
        gs_dummy = 1ULL;
        gs_frame2 = 0ULL;
    }

    DmaPacket_WriteRetTag(&dma_ret_tag, 8U);
    DmaPacket_WriteCntTag(&dma_cnt_tag, 8U);
    GifPacket_PushQuad((EnbPacketCursor *)cursor, &dma_ret_tag, &dma_cnt_tag);
    EnbGifStream_PushAdTag(cursor, 1U, 7);

    EnbGhostDrawHook_PushGsFrame2(cursor, EnbGhostDrawHook_CopyWord64B(&copy_buf, &gs_frame2));
    EnbGhostDrawHook_PushGsClamp1(cursor, EnbGhostDrawHook_CopyWord64A(&copy_buf, &gs_dummy));
    EnbGhostDrawHook_PushGsAlpha1(cursor, EnbGsAlphaReg_Copy(&copy_buf, &gs_alpha1));
    EnbGhostDrawHook_PushGsAlpha2(cursor, EnbGsAlpha2Reg_Copy(&copy_buf, &gs_alpha2));
    EnbGhostDrawHook_PushGsTest1(cursor, EnbGsTestReg_Copy(&copy_buf, &gs_test1));
    EnbGhostDrawHook_PushGsTest2(cursor, EnbGsTest2Reg_Copy(&copy_buf, &gs_test2));
    EnbGhostDrawHook_PushGsRgbaq(cursor, EnbGsRgbaqReg_Copy(&copy_buf, &gs_rgbaq));

    EnbVmd_DrawWithCallbacks((EnbVmdCtrlObject *)ctrl, (EnbRenderContext *)render_ctx_raw, bone_mats,
                             (s32)(uptr)vmd_opts, 0);
    gEnbBss_Buffer_748++;
}

/* 0x00250640 */
void EnbGhostDrawHook_PushGsRgbaq(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x01ULL);
}

/* 0x00250670 */
void EnbGhostDrawHook_PushGsTest2(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x48ULL);
}

/* 0x002506A0 */
void EnbGhostDrawHook_PushGsTest1(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x47ULL);
}

/* 0x002506D0 */
void EnbGhostDrawHook_PushGsAlpha2(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x43ULL);
}

/* 0x00250700 */
void EnbGhostDrawHook_PushGsAlpha1(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x42ULL);
}

/* 0x00250730 */
void EnbGhostDrawHook_PushGsClamp1(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x46ULL);
}

/* 0x00250760 */
u64 *EnbGhostDrawHook_CopyWord64A(u64 *dst, const u64 *src) {
    *dst = *src;
    return dst;
}

/* 0x00250770 */
void EnbGhostDrawHook_PushGsFrame2(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x1AULL);
}

/* 0x002507A0 */
u64 *EnbGhostDrawHook_CopyWord64B(u64 *dst, const u64 *src) {
    *dst = *src;
    return dst;
}

/* 0x002507B0 */
void EnbGhostDrawHook_BindMaterialGsSimple(void *ctrl_raw, void *cursor_raw, void *mat_raw, u8 slot_tag,
                                           u8 prim_flag) {
    EnbVmd_BindMaterialGsSimple((EnbVmdCtrlObject *)ctrl_raw, (EnbGifStreamCursor *)cursor_raw,
                                (EnbVmdDrawMaterial *)mat_raw, slot_tag, prim_flag);
}

/* 0x002507C0 */
void EnbGhostDrawHook_EmitEnvAndNormalPacket(void *vmd_layout_raw, void *draw_ctrl_raw, void *gif_cursor_raw,
                                             const void *vertex_raw) {
    EnbGifStreamCursor *cursor = (EnbGifStreamCursor *)gif_cursor_raw;
    const EnbGhostDrawHookRenderCtx *draw_ctrl = (const EnbGhostDrawHookRenderCtx *)draw_ctrl_raw;
    const EnbGhostDrawHookVertex *vertex = (const EnbGhostDrawHookVertex *)vertex_raw;
    const EnbGhostDrawHookRenderTarget *scene_state;
    const EnbGhostDrawHookPassEnv *pass;
    u32 idx;
    f32 x_scale, y_scale;
    f32 dx, dy, dz, len;
    (void)vmd_layout_raw;

    WriteCursorQword(cursor, 0x10000006ULL, (0x6C06008CULL << 32));
    WriteCursorQword(cursor, (0x1002C000ULL << 32) | 0x8000ULL, 0x4ULL);
    WriteCursorQword(cursor, (0x10000006ULL << 32) | 0x8001ULL, 0xEULL);
    WriteCursorFloat4(cursor, 1792.0f, 1824.0f, 0.0f, 0.0f);

    WriteCursorU64(cursor, 0x240ULL);
    WriteCursorU64(cursor, 0x1BULL);

    x_scale = (f32)(*(const s32 *)kEnbRoData_Table_1213) / 512.0f;
    y_scale = (f32)(*(const s32 *)kEnbRoData_Table_1214) / 448.0f;
    WriteCursorFloat4(cursor, x_scale, y_scale, 1.0f, 1.0f);

    WriteCursorU64(cursor, 0x40ULL);
    WriteCursorU64(cursor, 0x1BULL);

    scene_state = draw_ctrl->render_target;
    idx = (scene_state->force_primary_only == 0U && scene_state->primary_active != 0U) ? 1U : 0U;
    pass = &scene_state->passes[idx];

    dx = vertex->pos.x - pass->focus_pos.x;
    dy = vertex->pos.y - pass->focus_pos.y;
    dz = vertex->pos.z - pass->focus_pos.z;
    len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len > 0.0f) {
        f32 inv = 1.0f / len;
        dx *= inv;
        dy *= inv;
        dz *= inv;
    }

    WriteCursorQword(cursor, 0x10000002ULL, (0x6C02009BULL << 32));
    WriteCursorFloat4(cursor, pass->focus_pos.x, pass->focus_pos.y, pass->focus_pos.z, 1.0f);
    WriteCursorFloat4(cursor, dx, dy, dz, 1.0f);
}

/* 0x00250A60 */
void EnbGhostDrawHook_EmitSplitPrim(void *ctrl_raw, void *render_ctx_raw, void *cursor_raw, const void *prim_raw) {
    EnbVmd_EmitSplitPrim((EnbVmdCtrlObject *)ctrl_raw, (EnbRenderContext *)render_ctx_raw,
                         (EnbGifStreamCursor *)cursor_raw, prim_raw);
}

/* 0x00250A70 */
s32 EnbGhostDrawHook_CalcPacketSize(void *ctrl_raw, void *render_ctx_raw, void *bone_mats, void *mat_opts) {
    EnbVmdDryRunObject dry_obj;
    s32 size_out;
    (void)render_ctx_raw;
    (void)bone_mats;
    (void)mat_opts;

    dry_obj.vtable = kEnbVmdTempObject_Vtable;
    dry_obj.start_addr = 0U;
    dry_obj.end_addr = 0U;
    dry_obj.reserved_14 = 0U;
    dry_obj.owned_18 = 0U;
    dry_obj.reserved_2c = 0U;
    dry_obj.reserved_30 = 0U;
    dry_obj.owned_34 = 0U;

    dry_obj.scratch_buf_38.vtable = (const EnbOwnedMemBufVtable *)kEnbSceneLinkCursor_Vtable;
    dry_obj.scratch_buf_38.data = NULL;
    dry_obj.scratch_buf_38.size = 0U;
    dry_obj.scratch_buf_38.owned = 0U;
    dry_obj.scratch_buf_38.vtable = (const EnbOwnedMemBufVtable *)kEnbPrintOwnedBufBase_Vtable;
    dry_obj.scratch_buf_38.vtable = (const EnbOwnedMemBufVtable *)kEnbPrintOwnedBufSub_Vtable;
    dry_obj.reserved_48 = 0U;
    dry_obj.reserved_4c = 0U;
    dry_obj.owned_50 = 0U;

    EnbVmd_InitDefaultRenderOpts(dry_obj.render_opts);
    dry_obj.dry_run_flag = 1U;

    ((const EnbVmdCtrlVtable *)dry_obj.vtable)->reset_state(&dry_obj);

    dry_obj.vtable = kEnbVmdStreamSlotMain_Vtable;
    size_out = EnbVmd_CalcPacketSizeForCtrl((EnbVmdCtrlObject *)ctrl_raw, &dry_obj, render_ctx_raw);
    dry_obj.vtable = kEnbVmdStreamSlotMain_Vtable;
    EnbVmdObject_Destroy(&dry_obj, 0);
    return size_out;
}

/* 0x00250B90 */
void EnbGhostDrawHook_SubmitNode(void *hook_raw, void *render_ctx_raw) {
    EnbGhostDrawHookNodeView *hook = (EnbGhostDrawHookNodeView *)hook_raw;
    EnbGhostDrawHookRenderCtx *render_ctx = (EnbGhostDrawHookRenderCtx *)render_ctx_raw;
    const EnbGhostDrawHookRenderTarget *scene_state;
    const EnbGhostDrawHookPassEnv *pass;
    u32 idx;
    EnbMat44 mul_mat, trans_mat, rot_mat, out_mat;

    if (IsGhostDrawFilterEnabled() == 0) {
        return;
    }

    gEnbBss_Buffer_747++;
    if (*(const s32 *)kEnbRoData_Table_1219 != -1 && *(const s32 *)kEnbRoData_Table_1219 != (gEnbBss_Buffer_747 - 1)) {
        return;
    }

    scene_state = render_ctx->render_target;
    idx = (scene_state->force_primary_only == 0U && scene_state->primary_active != 0U) ? 1U : 0U;
    pass = &scene_state->passes[idx];
    if (pass->ghost_alpha_scale <= 0.0f) {
        return;
    }

    if (hook->unit != NULL) {
        EnbGhostDrawHookUnit *unit = hook->unit;
        const EnbMat44 *src_mat = &unit->world_mtx;

        EnbVu0_CopyMat44(&render_ctx->work_mat_120, src_mat);
        EnbVu0_MulMatrices(&mul_mat, &render_ctx->work_mat_120,
                           EnbDrawViewport_GetWorkMatrixPtr(render_ctx_raw));
        EnbVu0_CopyMat44(&render_ctx->work_mat_160, &mul_mat);
        EnbVu0_LoadWorkMatrix((const EnbMat44 *)EnbVu0_IdentityMatPtr(&render_ctx->work_mat_160));
        EnbVu0_ApplyTransformToMat(&trans_mat, src_mat);
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&trans_mat, 0));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&trans_mat, 1));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&trans_mat, 2));
        EnbVec4_Set(EnbVu0_GetMatRow(&trans_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);
        EnbVu0_CopyMat3x3Rows(&rot_mat, &render_ctx->light_dir_mat);
        EnbVu0_MulMatrices(&out_mat, &trans_mat, &rot_mat);
        EnbVu0_CopyMat44(&render_ctx->work_mat_1a0, &out_mat);

        render_ctx->active_light_ptr = unit->light_slot;
        EnbModelMatrixSlot_SubmitVmdSlot(&unit->matrix_slot, 6, render_ctx_raw);
    } else if (hook->vmd_node != NULL) {
        EnbGhostVmdNode_SubmitSlot6(hook->vmd_node, render_ctx_raw);
    }
}

/* 0x00250DA0 */
void EnbGhostDrawHook_NoopA(void) {
}

/* 0x00250DB0 */
void EnbGhostDrawHook_NoopB(void) {
}
