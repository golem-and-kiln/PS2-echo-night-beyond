#include "actor/ghost_scr_cmd_eval.h"
#include "actor/ghost_res_and_filter.h"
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
#include <string.h>

extern void EnbSolarPanelMi2_TriggerAnim04(void *obj_raw, const void *track_raw);
extern void EnbSolarPanelMi2_TriggerAnim03(void *obj_raw, u32 pos_x_bits, u32 pos_y_bits, u32 pos_z_bits);
extern void EnbGhostModelObj_TriggerActionPair(void *model_obj, s32 action_a, s32 action_b);
extern void EnbGhostModelObj_HandleActionTable(void *model_obj, const void *table_raw, const void *pos_raw);
extern void EnbGhostModelObj_StartWalk(void *model_obj, u32 word_a, u32 word_b, u32 word_c);
extern void EnbGhostModelObj_RequestAnimMove(void *model_obj, s32 clip_id);
extern void EnbGhostModelObj_RequestWait(void *model_obj, s32 clip_id);
extern void EnbGhostModelObj_SyncHostMatrixFromOwner(void *model_obj);
extern void *EnbGhostModelObj_GetAnimCtrlObj(const void *model_obj);

static u32 EnbGhostScrCmd_ReadU32(EnbGhostScrVmView *vm) {
    u32 val;
    memcpy(&val, vm->pc_08, sizeof(val));
    vm->pc_08 += sizeof(u32);
    return val;
}

static s32 EnbGhostScrCmd_ReadS32(EnbGhostScrVmView *vm) {
    s32 val;
    memcpy(&val, vm->pc_08, sizeof(val));
    vm->pc_08 += sizeof(s32);
    return val;
}

static u8 EnbGhostScrCmd_ReadU8(EnbGhostScrVmView *vm) {
    u8 val = *vm->pc_08;
    vm->pc_08 += 1;
    return val;
}

static void EnbGhostHud_WriteVertex(EnbGhostHudDmaCursor *cursor, u32 rgba, u32 u, u32 v,
                                    f32 vx, f32 vy, f32 ox, f32 oy) {
    u32 *out = cursor->write_ptr;

    out[0] = rgba & 0xFFU;
    out[1] = (rgba >> 8) & 0xFFU;
    out[2] = (rgba >> 16) & 0xFFU;
    out[3] = (rgba >> 24) & 0xFFU;
    out += 4;

    out[0] = u;
    out[1] = v;
    out[2] = 0U;
    out[3] = 0U;
    out += 4;

    out[0] = (u32)(s32)(16.0f * (vx + ox));
    out[1] = (u32)(s32)(16.0f * (vy + oy));
    out[2] = 0x0007FFF0U;
    out[3] = 0U;
    out += 4;

    cursor->write_ptr = out;
}

static u32 EnbGhostHud_PackAlpha(u32 color, s32 alpha) {
    u32 clamped = (alpha >= 0) ? (u32)alpha : 0U;
    return (color & 0x00FFFFFFU) | ((clamped & 0xFFU) << 24);
}

/* 0x00236E00 */
s32 EnbGhostScrCmd_CmpEq(s32 lhs, s32 rhs) {
    return (lhs == rhs) ? 1 : 0;
}

/* 0x00236E10 */
s32 EnbGhostScrCmd_CmpNe(s32 lhs, s32 rhs) {
    return (lhs != rhs) ? 1 : 0;
}

/* 0x00236E20 */
s32 EnbGhostScrCmd_CmpGt(s32 lhs, s32 rhs) {
    return (lhs > rhs) ? 1 : 0;
}

/* 0x00236E30 */
s32 EnbGhostScrCmd_CmpLt(s32 lhs, s32 rhs) {
    return (lhs < rhs) ? 1 : 0;
}

/* 0x00236E40 */
s32 EnbGhostScrCmd_CmpGe(s32 lhs, s32 rhs) {
    return (lhs >= rhs) ? 1 : 0;
}

/* 0x00236E50 */
s32 EnbGhostScrCmd_CmpLe(s32 lhs, s32 rhs) {
    return (lhs <= rhs) ? 1 : 0;
}

/* 0x00236E60 */
s32 EnbGhostScrCmd_SetMapStageFlags(void *judge_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    const EnbGhostScrWorldView *world = (const EnbGhostScrWorldView *)gEnbWorld_ActiveInstance;
    char map_tag[0x18];
    s32 major = 0;
    s32 minor = 0;
    s32 stage_code = 0;

    EnbDocument_FormatCurrentMapTag(map_tag, (EnbDocument *)world->doc_22f0);
    if (SCE__sscanf(map_tag, kEnbStr_m_03d_02d, &major, &minor) == 2) {
        stage_code = (major * 100) + (minor % 100);
    }

    EnbGhostModelObj_TriggerActionPair(judge->handler_08, stage_code, 0);
    return 2;
}

/* 0x00236F00 */
s32 EnbGhostScrCmd_BindTimedClip(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    u32 hdr_flags = EnbGhostScrCmd_ReadU32(vm);
    u32 str_off = EnbGhostScrCmd_ReadU32(vm);
    const EnbGhostScrTimedClipRaw *raw_desc = (const EnbGhostScrTimedClipRaw *)&vm->str_pool_04[str_off];
    EnbGhostScrTimedClipDesc clip_desc;

    clip_desc.flags_00 = hdr_flags;
    clip_desc.id_04 = raw_desc->id_00;
    clip_desc.sec_08 = (f32)raw_desc->frames_04 * 0.01f;
    clip_desc.id_0c = raw_desc->id_08;
    clip_desc.sec_10 = (f32)raw_desc->frames_0c * 0.01f;
    clip_desc.id_14 = raw_desc->id_10;
    clip_desc.sec_18 = (f32)raw_desc->frames_14 * 0.01f;

    EnbSolarPanelMi2_TriggerAnim04(judge->handler_08->sync_148, &clip_desc);
    return 1;
}

/* 0x00236FC0 */
s32 EnbGhostScrCmd_SetActorFlag603(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    s32 flag_value = EnbGhostScrCmd_ReadS32(vm);

    EnbGhostActor_OnSpawnOrUpdateFlag(judge->sub_owner_04->sub_04, 0x603, flag_value);
    return 1;
}

/* 0x00237000 */
s32 EnbGhostScrCmd_SetActorFlag602(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    s32 flag_value = EnbGhostScrCmd_ReadS32(vm);

    EnbGhostActor_OnSpawnOrUpdateFlag(judge->sub_owner_04->sub_04, 0x602, flag_value);
    return 1;
}

/* 0x00237040 */
s32 EnbGhostScrCmd_WriteDocKey3(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    s32 val = EnbGhostScrCmd_ReadS32(vm);
    EnbGhostScrActorObj *actor = judge->handler_08->actor_ec;
    s32 entrance_id = actor->vtable->get_entrance_id(actor);
    u32 packed_key = EnbMath_PackU16Pair((u32)entrance_id, 3U);
    EnbGhostScrWorldView *world = (EnbGhostScrWorldView *)gEnbWorld_ActiveInstance;
    EnbGhostScrDocView *doc = (EnbGhostScrDocView *)world->doc_22f0;

    EnbDocCore_SetKeyValueFlag((EnbDocCore *)&doc->core_04_anchor, packed_key, val);
    return 1;
}

/* 0x002370C0 */
s32 EnbGhostScrCmd_BindTripletClip(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;

    if (vm->wait_state_38 == 0) {
        s32 clip_a = EnbGhostScrCmd_ReadS32(vm);
        s32 clip_b = EnbGhostScrCmd_ReadS32(vm);
        s32 clip_c = EnbGhostScrCmd_ReadS32(vm);
        (void)EnbGhostScrCmd_ReadS32(vm);

        EnbSolarPanelMi2_TriggerAnim03(judge->handler_08->sync_148, clip_a, clip_b, clip_c);
        vm->wait_state_38 += 1;
        vm->wait_timer_3c = 0;
        return 0;
    }

    return (judge->handler_08->sync_148->mode_130 == 3) ? 1 : 0;
}

/* 0x00237170 */
s32 EnbGhostScrCmd_ResetSyncAndAnim(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    s32 anim_id = EnbGhostScrCmd_ReadS32(vm);

    EnbGhostModelObj_RequestWait(judge->handler_08, anim_id);
    return 1;
}

/* 0x002371B0 */
s32 EnbGhostScrCmd_UpdateTaskFlagPair(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    s32 flag_a = EnbGhostScrCmd_ReadS32(vm);
    s32 flag_b = EnbGhostScrCmd_ReadS32(vm);
    u8 yield_flag;

    EnbGhostModelObj_TriggerActionPair(judge->handler_08, flag_a, flag_b);
    yield_flag = EnbGhostScrCmd_ReadU8(vm);
    return (yield_flag == 0U) ? 1 : 2;
}

/* 0x00237220 */
s32 EnbGhostScrCmd_WriteDocKey4(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    s32 val = EnbGhostScrCmd_ReadS32(vm);
    EnbGhostScrActorObj *actor = judge->handler_08->actor_ec;
    s32 entrance_id = actor->vtable->get_entrance_id(actor);
    u32 packed_key = EnbMath_PackU16Pair((u32)entrance_id, 4U);
    EnbGhostScrWorldView *world = (EnbGhostScrWorldView *)gEnbWorld_ActiveInstance;
    EnbGhostScrDocView *doc = (EnbGhostScrDocView *)world->doc_22f0;

    EnbDocCore_SetKeyValueFlag((EnbDocCore *)&doc->core_04_anchor, packed_key, val);
    return 1;
}

/* 0x002372A0 */
s32 EnbGhostScrCmd_DispatchStateMsg(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    u32 table_off = EnbGhostScrCmd_ReadU32(vm);
    s32 msg_hdr = EnbGhostScrCmd_ReadS32(vm);
    u8 *entry_ptr = &vm->str_pool_04[table_off];
    s32 sentinel;

    for (;;) {
        memcpy(&sentinel, entry_ptr, sizeof(sentinel));
        if (sentinel < 0) {
            break;
        }
        entry_ptr += 0x20;
    }

    EnbGhostModelObj_HandleActionTable(judge->handler_08, entry_ptr, &msg_hdr);
    return 1;
}

/* 0x00237330 */
s32 EnbGhostScrCmd_PlaySyncAndIdle(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;

    if (vm->wait_state_38 == 0) {
        s32 wait_mode = EnbGhostScrCmd_ReadS32(vm);
        s32 *slot_a = (s32 *)EnbGhostStride_AddWordIndex(&vm->arg_slot_44, 0);
        s32 anim_raw = EnbGhostScrCmd_ReadS32(vm);
        const s32 *slot_b;

        *slot_a = wait_mode;
        slot_b = (const s32 *)EnbGhostStride_AddWordIndex(&vm->arg_slot_44, 0);
        EnbGhostModelObj_RequestAnimMove(judge->handler_08, *slot_b);
        (void)anim_raw;

        if (wait_mode == 1) {
            vm->wait_state_38 += 1;
            vm->wait_timer_3c = 0;
            return 0;
        }
        return 1;
    }

    return (judge->handler_08->act_ctrl_144->wait_flag_220 == 0) ? 1 : 0;
}

/* 0x00237400 */
s32 EnbGhostScrCmd_ClearSyncGoal(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    s32 clip_a = EnbGhostScrCmd_ReadS32(vm);
    s32 clip_b = EnbGhostScrCmd_ReadS32(vm);
    s32 clip_c = EnbGhostScrCmd_ReadS32(vm);

    EnbGhostModelObj_StartWalk(judge->handler_08, clip_a, clip_b, clip_c);
    return 1;
}

/* 0x00237460 */
s32 EnbGhostScrCmd_DispatchEntranceMsg(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    EnbGhostScrHandlerView *handler;
    u16 mode;
    s32 entrance_id;

    (void)EnbGhostScrCmd_ReadS32(vm);
    handler = judge->handler_08;
    mode = ((u8)handler->vtable->is_hidden(handler) != 0U) ? 1U : 2U;
    entrance_id = handler->actor_ec->vtable->get_entrance_id(handler->actor_ec);
    handler->vtable->dispatch_event(handler, entrance_id, 0x004E0000U | (u32)mode, 0U, 0U);
    return 1;
}

/* 0x00237500 */
s32 EnbGhostScrCmd_SetOwnerAlphaMode(void *judge_raw, void *vm_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;
    u32 mode = EnbGhostScrCmd_ReadU32(vm);
    void *vmd_ctrl;

    (void)EnbGhostScrCmd_ReadU32(vm);
    vmd_ctrl = EnbGhostModelObj_GetAnimCtrlObj(judge->handler_08);
    EnbVmdCtrl_SetAlphaBlendMode(vmd_ctrl, (u8)mode, 2.0f);
    return 1;
}

/* 0x00237560 */
s32 EnbGhostScrCmd_SkipTwoArgs(void *judge_raw, void *vm_raw) {
    EnbGhostScrVmView *vm = (EnbGhostScrVmView *)vm_raw;

    (void)judge_raw;
    (void)EnbGhostScrCmd_ReadU32(vm);
    (void)EnbGhostScrCmd_ReadU32(vm);
    return 1;
}

/* 0x00237580 */
void EnbGhostScrCmd_SyncActorMatrix(void *judge_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostModelObj_SyncHostMatrixFromOwner(judge->handler_08);
}

/* 0x00237590 */
void EnbGhostScrCmd_Slot11Forward(void *judge_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrHandlerView *handler = judge->handler_08;
    handler->vtable->slot_2c(handler);
}

/* 0x002375B0 */
void EnbGhostScrCmd_Slot09Forward(void *judge_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostScrHandlerView *handler = judge->handler_08;
    handler->vtable->slot_28(handler);
}

/* 0x002375D0 */
void EnbGhostScrCmd_Slot08Noop(void) {
}

/* 0x002375E0 */
s32 EnbGhostScrCmd_RunFilterTarget(void *judge_raw, void *target_raw) {
    EnbGhostScrJudgeView *judge = (EnbGhostScrJudgeView *)judge_raw;
    EnbGhostFilterSlotView filter_slot;
    EnbAudioChannelAdapter adapter;
    EnbGhostScrAudioAdapterView *adapter_view = (EnbGhostScrAudioAdapterView *)&adapter;
    void *handler;

    memset(&filter_slot, 0, sizeof(filter_slot));
    EnbGhostFilterSlot_Release(&filter_slot);

    handler = judge->handler_08;
    EnbAudioChannelAdapter_Init(&adapter, (u32)(uptr)handler);
    adapter_view->vtable = gEnbData_Table_528;
    adapter_view->handler_08 = handler;

    EnbGhostFilterSlot_Reset(&filter_slot);
    EnbGhostFilterSlot_SetTarget(&filter_slot, target_raw);
    EnbGhostFilterSlot_Apply(&filter_slot, &adapter, 1.0f / 60.0f);

    adapter_view->vtable = gEnbData_Table_293;
    EnbGhostFilterSlot_Release(&filter_slot);
    return 2;
}

/* 0x002376A0 */
void EnbGhostScrCmd_DispatchCmdTable(void *judge_raw, const u32 *cmd_word_ptr) {
    u32 cmd_word = *cmd_word_ptr;
    u16 cmd_group = (u16)(cmd_word >> 16);
    u16 cmd_idx = (u16)(cmd_word & 0xFFFFU);

    if (cmd_group == 2U && cmd_idx < 0x11U) {
        (void)CRT____ptmf_scall(judge_raw, cmd_word_ptr, &gEnbBss_Buffer_641[cmd_idx * 12]);
        return;
    }

    EnbSceneObjCtrl_InvokeCmdTable(judge_raw, cmd_word_ptr);
}

/* 0x00237710 */
void *EnbGhostScrCmdTask_Init(void *task_raw, void *handler_raw) {
    EnbAudioChannelAdapter *adapter = (EnbAudioChannelAdapter *)task_raw;
    EnbGhostScrAudioAdapterView *task = (EnbGhostScrAudioAdapterView *)task_raw;

    EnbAudioChannelAdapter_Init(adapter, (u32)(uptr)handler_raw);
    task->vtable = gEnbData_Table_528;
    task->handler_08 = handler_raw;
    return task;
}

/* 0x00237760 */
void EnbGhostHud_EmitSegmentQuad(void *ctx_raw, const void *pt_a_raw, const void *pt_b_raw,
                                 const void *color_a_raw, const void *color_b_raw) {
    const EnbGhostHudOverlayView *hud = (const EnbGhostHudOverlayView *)ctx_raw;
    const EnbGhostHudDmaCtx *dma_ctx = (const EnbGhostHudDmaCtx *)ctx_raw;
    const EnbGhostHudPt2i *pt_a = (const EnbGhostHudPt2i *)pt_a_raw;
    const EnbGhostHudPt2i *pt_b = (const EnbGhostHudPt2i *)pt_b_raw;
    u32 rgba_a;
    u32 rgba_b;
    f32 dx = (f32)(pt_b->x - pt_a->x);
    f32 dy = (f32)(pt_b->y - pt_a->y);
    f32 nx = dy;
    f32 ny = -dx;
    f32 len = sqrtf((nx * nx) + (ny * ny));
    f32 ax;
    f32 ay;
    f32 bx;
    f32 by;
    f32 ox;
    f32 oy;
    EnbGhostHudDmaCursor *cursor;
    u32 *hdr;

    memcpy(&rgba_a, color_a_raw, sizeof(rgba_a));
    memcpy(&rgba_b, color_b_raw, sizeof(rgba_b));

    if (len > 0.0f) {
        nx /= len;
        ny /= len;
    }
    nx *= 2.0f;
    ny *= 2.0f;

    ax = (f32)pt_a->x;
    ay = (f32)pt_a->y;
    bx = (f32)pt_b->x;
    by = (f32)pt_b->y;
    ox = (f32)hud->origin_x_1e0;
    oy = (f32)hud->origin_y_1e4;

    cursor = dma_ctx->dma_110;
    hdr = cursor->write_ptr;
    hdr[0] = 0x1000000DU;
    hdr[1] = 0U;
    hdr[2] = 0U;
    hdr[3] = 0x5000000DU;
    cursor->write_ptr = hdr + 4;

    hdr = cursor->write_ptr;
    hdr[0] = 0x00008004U;
    hdr[1] = 0x30AE4000U;
    hdr[2] = 0x00000531U;
    hdr[3] = 0U;
    cursor->write_ptr = hdr + 4;

    EnbGhostHud_WriteVertex(cursor, rgba_a, 0U, 0xE0U, ax - nx, ay - ny, ox, oy);
    EnbGhostHud_WriteVertex(cursor, rgba_b, 0x200U, 0xE0U, bx - nx, by - ny, ox, oy);
    EnbGhostHud_WriteVertex(cursor, rgba_a, 0U, 0x120U, ax + nx, ay + ny, ox, oy);
    EnbGhostHud_WriteVertex(cursor, rgba_b, 0x200U, 0x120U, bx + nx, by + ny, ox, oy);
}

/* 0x00237BC0 */
void EnbGhostHud_DrawTrailRibbon(void *hud_raw, void *ctx_raw, const void *trail_raw) {
    const EnbGhostHudOverlayView *hud = (const EnbGhostHudOverlayView *)hud_raw;
    const EnbGhostHudTrailArray *trail = (const EnbGhostHudTrailArray *)trail_raw;
    EnbGhostHudTrailPt *pts = trail->items_04;
    EnbGhostHudTrailPt *end_pt = &pts[trail->count_08 - 1];
    EnbGhostHudTrailPt *cur = pts;
    u32 base_color = hud->palette_9a4[hud->palette_idx_9d0].color_00;
    f32 diff = end_pt->x - cur->x;
    f32 span = (diff < 150.0f) ? diff : 150.0f;
    f32 min_val_f = end_pt->x - span;
    s32 min_val_i = (s32)min_val_f;
    s32 init_alpha = (s32)(128.0f * ((150.0f - (f32)min_val_i) / 150.0f));
    u32 color_a = EnbGhostHud_PackAlpha(base_color, init_alpha);
    u32 color_b = base_color;

    while (cur != end_pt) {
        EnbGhostHudPt2i pt_a;
        EnbGhostHudPt2i pt_b;
        s32 x0_off;
        s32 y0_off;
        s32 x1_off;
        s32 y1_off;
        s32 alpha_b;

        if (cur[1].x > 200.0f) {
            cur[1].x = cur[0].x;
            cur[1].y = cur[0].y;
        }

        x0_off = (s32)((cur[0].x * (hud->zoom_568 - 8.0f)) / 200.0f);
        y0_off = (s32)((cur[0].y * hud->aspect_56c) / 150.0f);
        pt_a.x = (s32)((f32)gEnbCam_HudScreenLeft +
                       (0.8f * (gEnbCam_HudScaleX * (f32)(hud->viewport_w_570 + x0_off + 4))));
        pt_a.y = (s32)((f32)gEnbCam_HudScreenTop +
                       (gEnbCam_HudScaleY * (f32)(hud->viewport_h_574 - y0_off - 2)));

        x1_off = (s32)((cur[1].x * (hud->zoom_568 - 8.0f)) / 200.0f);
        y1_off = (s32)((cur[1].y * hud->aspect_56c) / 150.0f);
        pt_b.x = (s32)((f32)gEnbCam_HudScreenLeft +
                       (0.8f * (gEnbCam_HudScaleX * (f32)(hud->viewport_w_570 + x1_off + 4))));
        pt_b.y = (s32)((f32)gEnbCam_HudScreenTop +
                       (gEnbCam_HudScaleY * (f32)(hud->viewport_h_574 - y1_off - 2)));

        alpha_b = (s32)(128.0f * ((cur[1].x - (f32)min_val_i) / 150.0f));
        color_b = EnbGhostHud_PackAlpha(color_b, alpha_b);

        EnbGhostHud_EmitSegmentQuad(ctx_raw, &pt_a, &pt_b, &color_b, &color_a);
        color_a = color_b;
        cur += 1;
    }
}

/* 0x00237F20 */
f32 EnbGhostHud_EvalScrollRate(void *hud_raw, const void *pt_a_raw, const void *pt_b_raw) {
    EnbGhostHudOverlayView *hud = (EnbGhostHudOverlayView *)hud_raw;
    const EnbVec3f *pt_a = (const EnbVec3f *)pt_a_raw;
    const EnbVec3f *pt_b = (const EnbVec3f *)pt_b_raw;
    f32 rate = 0.0f;

    hud->zone_560 = 0;
    if (hud->span_x_580 == 0.0f || hud->span_y_584 == 0.0f) {
        hud->zone_560 = 5;
        return 0.0f;
    }

    if (pt_a->x >= 550.0f) {
        hud->zone_560 = 3;
        rate = (550.0f - hud->base_x_578) / hud->span_x_580;
    }

    if (hud->prev_zone_55c == 3 && !(pt_a->y < 0.0f && pt_b->y < 0.0f)) {
        hud->zone_560 = 4;
        return -hud->base_y_57c / hud->span_y_584;
    }

    if (pt_a->y >= hud->thresh_high_588) {
        hud->zone_560 = 1;
        return (hud->thresh_high_588 - hud->base_y_57c) / hud->span_y_584;
    }
    if (pt_a->y < hud->thresh_low_58c) {
        hud->zone_560 = 2;
        return (hud->thresh_low_58c - hud->base_y_57c) / hud->span_y_584;
    }

    return rate;
}
