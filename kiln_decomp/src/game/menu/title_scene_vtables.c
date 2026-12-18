#include "menu/title_scene_vtables.h"
#include "menu/title_scene_mgr.h"
#include "menu/title_sub_scene.h"
#include "game_protos.h"
#include "globals.h"

static void *enb_adjust_sub_this(void *sub_self_raw, s32 offset_bytes) {
    u8 *bytes = sub_self_raw;
    return bytes - offset_bytes;
}

/* 0x001E4040 */
void EnbTitleSubSlot_NoopA(void *self_raw) {
    (void)self_raw;
}

/* 0x001E4050 */
s32 EnbTitleSubSlot_ReturnOneA(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x001E4060 */
s32 EnbTitleSubSlot_ReturnOneB(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x001E4070 */
s32 EnbTitleSubSlot_ReturnZeroA(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x001E4080 */
s32 EnbTitleSubSlot_ReturnZeroB(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x001E4090 */
void EnbTitleSubSlot_NoopB(void *self_raw) {
    (void)self_raw;
}

/* 0x001E40A0 */
void EnbTitleMenuSlot_NoopA(void *self_raw) {
    (void)self_raw;
}

/* 0x001E40B0 */
s32 EnbTitleMenuSlot_ReturnZeroA(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x001E40C0 */
s32 EnbTitleMenuSlot_ReturnZeroB(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x001E40D0 */
s32 EnbTitleMenuSlot_ReturnOne(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x001E40E0 */
void EnbTitleMenuSlot_NoopB(void *self_raw) {
    (void)self_raw;
}

/* 0x001E40F0 */
void EnbSlotScene_DrawSlotThunk(void *sub_self_raw, void *render_ctx) {
    EnbPlayerCtrlScene_Draw(enb_adjust_sub_this(sub_self_raw, 4), render_ctx);
}

/* 0x001E4100 */
void *EnbSlotScene_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbScreenQuadPassScene_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E4110 */
void EnbTitleMenuSlot_NoopAThunk(void *sub_self_raw) {
    EnbTitleMenuSlot_NoopA(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E4120 */
s32 EnbTitleMenuSlot_ReturnZeroAThunk(void *sub_self_raw) {
    return EnbTitleMenuSlot_ReturnZeroA(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E4130 */
s32 EnbTitleMenuSlot_ReturnZeroBThunk(void *sub_self_raw) {
    return EnbTitleMenuSlot_ReturnZeroB(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E4140 */
s32 EnbTitleMenuSlot_ReturnOneThunk(void *sub_self_raw) {
    return EnbTitleMenuSlot_ReturnOne(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E4150 */
void EnbTitleMenuSlot_NoopBThunk(void *sub_self_raw) {
    EnbTitleMenuSlot_NoopB(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E4160 */
void EnbMovieSceneSub_DrawSlotThunk(void *sub_self_raw, void *render_ctx) {
    EnbObjVisionScene_Draw(enb_adjust_sub_this(sub_self_raw, 4), render_ctx);
}

/* 0x001E4170 */
void *EnbMovieSceneSub_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbTitleAuxSub_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E4180 */
void EnbTitleSubSlot_NoopAThunk(void *sub_self_raw) {
    EnbTitleSubSlot_NoopA(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E4190 */
s32 EnbTitleSubSlot_ReturnOneAThunk(void *sub_self_raw) {
    return EnbTitleSubSlot_ReturnOneA(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E41A0 */
s32 EnbTitleSubSlot_ReturnOneBThunk(void *sub_self_raw) {
    return EnbTitleSubSlot_ReturnOneB(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E41B0 */
s32 EnbTitleSubSlot_ReturnZeroAThunk(void *sub_self_raw) {
    return EnbTitleSubSlot_ReturnZeroA(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E41C0 */
s32 EnbTitleSubSlot_ReturnZeroBThunk(void *sub_self_raw) {
    return EnbTitleSubSlot_ReturnZeroB(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E41D0 */
void EnbTitleSubSlot_NoopBThunk(void *sub_self_raw) {
    EnbTitleSubSlot_NoopB(enb_adjust_sub_this(sub_self_raw, 0x10));
}

/* 0x001E41E0 */
void EnbTitleMenuBase_DrawSlotThunk(void *sub_self_raw, void *render_ctx) {
    (void)render_ctx;
    EnbDramaView_OnDraw(enb_adjust_sub_this(sub_self_raw, 4));
}

/* 0x001E41F0 */
void *EnbTitleMenuBase_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbMainGameSubScene_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E4200 */
void *EnbOptionScene_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbGhostSceneObjA_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E4210 */
void *EnbTitleSubSlot_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbGhostSceneLinkSub_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E4220 */
void *EnbMainGameSceneManager_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbMainGameSceneManager_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E69A0 */
const char *EnbTitleSceneMgr_GetTypeName(void) {
    const void *raw = kEnbRoData_Table_2258;
    return raw;
}

/* 0x001E69B0 */
s32 EnbTitleSceneSlot_IsReady(void) {
    return 1;
}

/* 0x001E69C0 */
s32 EnbTitleSceneSlot_IsActive(void) {
    return 1;
}

/* 0x001E69D0 */
void *EnbPtrSlot_Index(void *base_raw, s32 index) {
    u8 *base = base_raw;
    return base + (index * 4);
}

/* 0x001E69E0 */
void EnbTitleSceneMgr_DrawThunk(void *sub_self_raw, void *render_ctx) {
    EnbTitleSceneMgr_SubmitSubOverlay(enb_adjust_sub_this(sub_self_raw, 4), render_ctx);
}

/* 0x001E69F0 */
void *EnbTitleSceneManager_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbTitleSceneManager_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E6A00 */
void EnbTitleMenu_DrawThunk(void *sub_self_raw, void *render_ctx) {
    EnbTitleMenu_Draw(enb_adjust_sub_this(sub_self_raw, 4), render_ctx);
}

/* 0x001E6A10 */
void *EnbTitleMenu_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbTitleMenu_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}

/* 0x001E6A20 */
void EnbTitleSubScene_DrawThunk(void *sub_self_raw, void *render_ctx) {
    EnbTitleSubScene_Draw(enb_adjust_sub_this(sub_self_raw, 4), render_ctx);
}

/* 0x001E6A30 */
void *EnbTitleSubScene_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbTitleSubScene_Destroy(enb_adjust_sub_this(sub_self_raw, 4), delete_flag);
}
