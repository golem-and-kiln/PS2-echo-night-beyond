#ifndef FIELD_MAIN_GAME_SUB_H
#define FIELD_MAIN_GAME_SUB_H

#include "common.h"
#include "types/all_types.h"


typedef struct EnbMainGameSubSlotInfo {
    s32 port;
    s32 slot;
    s32 card_type;
    s32 formatted;
    s32 free_clusters;
} EnbMainGameSubSlotInfo;

typedef struct EnbMainGameSubPortList {
    s32 slot_tag;                       /* +0x000 */
    u8 valid_flag;                      /* +0x004 */
    u8 pad_05[3];                       /* +0x005 */
    union {
        EnbSceneRenderTint tint;        /* +0x008 (0x1C bytes) */
        struct {
            u8 pad_08[0x0C];
            void *prompt_ctrl_14;       /* +0x9D0 in EnbMainGameSub */
        } prompt_view;
    } state_08;
    EnbDocSaveSlotEntry slots[8];       /* +0x024 */
} EnbMainGameSubPortList;

typedef struct EnbMainGameSub {
    const void *vtable;                 /* +0x000 */
    const void *sub_vtable_04;          /* +0x004 */
    u8 reserved_08[0x08];               /* +0x008 */
    u8 list_10[0x08];                   /* +0x010 */
    s32 child_count_18;                 /* +0x018 */
    u8 list_1c[0x44];                   /* +0x01C */
    u8 links_60[0x150];                 /* +0x060 */
    u8 has_existing_save_1b0;           /* +0x1B0 */
    u8 pad_1b1[3];                      /* +0x1B1 */
    EnbPtmf step_cb_1b4;                /* +0x1B4 */
    u8 title_mgr_1c0[0x7D0];            /* +0x1C0 */
    s32 prompt_result_990;              /* +0x990 */
    u8 title_mgr_tail_994[0x28];        /* +0x994 */
    EnbMainGameSubPortList port_slots_9bc[2]; /* +0x9BC */
    u8 reserved_dc4[0x08];              /* +0xDC4 */
    s32 boot_delay_frames_dcc;          /* +0xDCC */
} EnbMainGameSub;

void EnbMainGameSub_SetDoneCallback(void *scene_raw);
void EnbMainGameSub_StartScanPort1(void *scene_raw);
void EnbMainGameSub_StartScanPort0(void *scene_raw);
void EnbMainGameSub_StepPromptOrFinish(void *scene_raw);
void EnbMainGameSub_EvalCheckCards(void *scene_raw);
void EnbMainGameSub_PromptInsertCard(void *scene_raw);
void EnbMainGameSub_StepBootDelay(void *scene_raw);
void EnbMainGameSub_Step(void *scene_raw, void *input_raw, f32 dt);
void EnbMainGameSub_OnExit(void *scene_raw);
void EnbMainGameSub_OnEnter(void *scene_raw);
void EnbMainGameSub_Cleanup(void *mgr_raw);
void EnbMainGameSub_PollCardsState(void *scene_raw);
void EnbMainGameSub_DrawCheckOverlay(void *scene_raw);
void EnbMainGameSub_DrawSavingOverlay(void *unused_raw);
void EnbMainGameSub_DrawCompleteOverlay(void *unused_raw);
const void *EnbMainGameSub_GetTypeId(void *scene_raw);
void EnbMainGameSub_BeginPrompt(void *scene_raw);
void EnbMainGameSub_Finish(void *scene_raw);
void *EnbMainGameSub_DestroyThunk(void *sub_self_raw, s16 delete_flag);

#endif /* FIELD_MAIN_GAME_SUB_H */
