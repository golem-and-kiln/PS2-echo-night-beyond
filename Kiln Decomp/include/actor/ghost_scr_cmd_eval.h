#ifndef ACTOR_GHOST_SCR_CMD_EVAL_H
#define ACTOR_GHOST_SCR_CMD_EVAL_H

#include "common.h"
#include "types/math.h"

typedef struct EnbGhostScrVmView {
    const void *vtable;
    u8 *str_pool_04;
    u8 *pc_08;
    u8 reserved_0c[0x2C];
    s32 wait_state_38;
    s32 wait_timer_3c;
    u32 reserved_40;
    u32 arg_slot_44;
} EnbGhostScrVmView;

typedef struct EnbGhostScrActorVtable {
    u32 reserved_00[19];
    s32 (*get_entrance_id)(void *self);
} EnbGhostScrActorVtable;

typedef struct EnbGhostScrActorObj {
    const EnbGhostScrActorVtable *vtable;
} EnbGhostScrActorObj;

typedef struct EnbGhostScrActCtrlView {
    u8 reserved_00[0x220];
    s32 wait_flag_220;
} EnbGhostScrActCtrlView;

typedef struct EnbGhostScrSyncView {
    u8 reserved_00[0x130];
    s32 mode_130;
} EnbGhostScrSyncView;

typedef struct EnbGhostScrHandlerVtable {
    u32 reserved_00[4];
    void (*dispatch_event)(void *self, s32 entrance_id, u32 msg_word, u32 arg_a, u32 arg_b);
    u32 reserved_14[5];
    void (*slot_28)(void *self);
    void (*slot_2c)(void *self);
    u32 reserved_30[26];
    s32 (*is_hidden)(void *self);
} EnbGhostScrHandlerVtable;

typedef struct EnbGhostScrHandlerView {
    const EnbGhostScrHandlerVtable *vtable;
    void *sub_04;
    u8 reserved_08[0xE4];
    EnbGhostScrActorObj *actor_ec;
    u8 reserved_f0[0x54];
    EnbGhostScrActCtrlView *act_ctrl_144;
    EnbGhostScrSyncView *sync_148;
} EnbGhostScrHandlerView;

typedef struct EnbGhostScrJudgeView {
    const void *vtable;
    EnbGhostScrHandlerView *sub_owner_04;
    EnbGhostScrHandlerView *handler_08;
} EnbGhostScrJudgeView;

typedef struct EnbGhostScrWorldView {
    u8 reserved_00[0x22F0];
    void *doc_22f0;
} EnbGhostScrWorldView;

typedef struct EnbGhostScrDocView {
    u32 reserved_00;
    u32 core_04_anchor;
} EnbGhostScrDocView;

typedef struct EnbGhostScrTimedClipRaw {
    s32 id_00;
    s32 frames_04;
    s32 id_08;
    s32 frames_0c;
    s32 id_10;
    s32 frames_14;
} EnbGhostScrTimedClipRaw;

typedef struct EnbGhostScrTimedClipDesc {
    u32 flags_00;
    s32 id_04;
    f32 sec_08;
    s32 id_0c;
    f32 sec_10;
    s32 id_14;
    f32 sec_18;
} EnbGhostScrTimedClipDesc;

typedef struct EnbGhostScrAudioAdapterView {
    const void *vtable;
    u32 channel_param_04;
    void *handler_08;
} EnbGhostScrAudioAdapterView;

typedef struct EnbGhostHudDmaCursor {
    u32 base_address;
    u32 *write_ptr;
} EnbGhostHudDmaCursor;

typedef struct EnbGhostHudDmaCtx {
    u8 reserved_00[0x110];
    EnbGhostHudDmaCursor *dma_110;
} EnbGhostHudDmaCtx;

typedef struct EnbGhostHudPt2i {
    s32 x;
    s32 y;
} EnbGhostHudPt2i;

typedef struct EnbGhostHudTrailPt {
    f32 x;
    f32 y;
} EnbGhostHudTrailPt;

typedef struct EnbGhostHudTrailArray {
    u32 header_00;
    EnbGhostHudTrailPt *items_04;
    s32 count_08;
} EnbGhostHudTrailArray;

typedef struct EnbGhostHudPaletteEntry {
    u32 color_00;
    u32 reserved_04;
    u32 reserved_08;
} EnbGhostHudPaletteEntry;

typedef struct EnbGhostHudOverlayView {
    u8 reserved_00[0x1E0];
    s32 origin_x_1e0;
    s32 origin_y_1e4;
    u8 reserved_1e8[0x374];
    s32 prev_zone_55c;
    s32 zone_560;
    u32 reserved_564;
    f32 zoom_568;
    f32 aspect_56c;
    s32 viewport_w_570;
    s32 viewport_h_574;
    f32 base_x_578;
    f32 base_y_57c;
    f32 span_x_580;
    f32 span_y_584;
    f32 thresh_high_588;
    f32 thresh_low_58c;
    u8 reserved_590[0x414];
    EnbGhostHudPaletteEntry palette_9a4[4];
    s32 palette_idx_9d0;
} EnbGhostHudOverlayView;

s32 EnbGhostScrCmd_CmpEq(s32 lhs, s32 rhs);
s32 EnbGhostScrCmd_CmpNe(s32 lhs, s32 rhs);
s32 EnbGhostScrCmd_CmpGt(s32 lhs, s32 rhs);
s32 EnbGhostScrCmd_CmpLt(s32 lhs, s32 rhs);
s32 EnbGhostScrCmd_CmpGe(s32 lhs, s32 rhs);
s32 EnbGhostScrCmd_CmpLe(s32 lhs, s32 rhs);
s32 EnbGhostScrCmd_SetMapStageFlags(void *judge_raw);
s32 EnbGhostScrCmd_BindTimedClip(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_SetActorFlag603(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_SetActorFlag602(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_WriteDocKey3(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_BindTripletClip(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_ResetSyncAndAnim(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_UpdateTaskFlagPair(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_WriteDocKey4(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_DispatchStateMsg(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_PlaySyncAndIdle(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_ClearSyncGoal(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_DispatchEntranceMsg(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_SetOwnerAlphaMode(void *judge_raw, void *vm_raw);
s32 EnbGhostScrCmd_SkipTwoArgs(void *judge_raw, void *vm_raw);
void EnbGhostScrCmd_SyncActorMatrix(void *judge_raw);
void EnbGhostScrCmd_Slot11Forward(void *judge_raw);
void EnbGhostScrCmd_Slot09Forward(void *judge_raw);
void EnbGhostScrCmd_Slot08Noop(void);
s32 EnbGhostScrCmd_RunFilterTarget(void *judge_raw, void *target_raw);
void EnbGhostScrCmd_DispatchCmdTable(void *judge_raw, const u32 *cmd_word_ptr);
void *EnbGhostScrCmdTask_Init(void *task_raw, void *handler_raw);
void EnbGhostHud_EmitSegmentQuad(void *ctx_raw, const void *pt_a_raw, const void *pt_b_raw,
                                 const void *color_a_raw, const void *color_b_raw);
void EnbGhostHud_DrawTrailRibbon(void *hud_raw, void *ctx_raw, const void *trail_raw);
f32 EnbGhostHud_EvalScrollRate(void *hud_raw, const void *pt_a_raw, const void *pt_b_raw);

#endif
