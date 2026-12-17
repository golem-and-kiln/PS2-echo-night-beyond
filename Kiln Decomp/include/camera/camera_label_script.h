#ifndef ENB_CAMERA_CAMERA_LABEL_SCRIPT_H
#define ENB_CAMERA_CAMERA_LABEL_SCRIPT_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbScriptHandlerVtable {
    u32 reserved_00[2];
    void (*on_first_char)(void *handler); /* +0x08 */
    void (*on_end_of_text)(void *handler); /* +0x0C */
    void (*on_cmd_4)(void *handler, s32 val); /* +0x10 */
    s32 (*on_cmd_5)(void *handler, s32 val); /* +0x14 */
    s32 (*on_cmd_6)(void *handler); /* +0x18 */
    void (*on_cmd_7)(void *handler, s32 val); /* +0x1C */
    void (*on_cmd_8)(void *handler); /* +0x20 */
    void (*on_cmd_9)(void *handler); /* +0x24 */
} EnbScriptHandlerVtable;

typedef struct EnbScriptHandler {
    const EnbScriptHandlerVtable *vtable; /* +0x00 */
} EnbScriptHandler;

typedef struct EnbScriptCursor {
    const char *start_ptr; /* +0x00 */
    const char *read_ptr; /* +0x04 */
    s32 char_idx; /* +0x08 */
    f32 accum_pos; /* +0x0C */
    f32 chars_per_sec; /* +0x10 */
    f32 wait_timer; /* +0x14 */
} EnbScriptCursor;

typedef struct EnbCameraLabelObj {
    char text_buf[0x800]; /* +0x000 */
    EnbScriptCursor cursor; /* +0x800 */
    u8 active_flag; /* +0x818 */
    u8 pad_819[3];
    s32 font_size; /* +0x81C */
    s32 tab_reserve; /* +0x820 */
    f32 fade_duration; /* +0x824 */
    f32 char_alphas[256]; /* +0x828 */
    u8 fade_active; /* +0xC28 */
    u8 pad_c29[3];
    s32 tail_c2c; /* +0xC2C */
    f32 delay_frames; /* +0xC30 */
    s32 tail_c34; /* +0xC34 */
    s32 tail_c38; /* +0xC38 */
    s32 tail_c3c; /* +0xC3C */
    s32 tail_c40; /* +0xC40 */
    s32 tail_c44; /* +0xC44 */
} EnbCameraLabelObj;

typedef struct EnbCameraTextDrawVtable {
    u32 reserved_00[3];
    void (*begin_draw)(void *writer, void *render_ctx); /* +0x0C */
    void (*end_draw)(void *writer, void *render_ctx); /* +0x10 */
} EnbCameraTextDrawVtable;

typedef struct EnbCameraTextWriter {
    u32 reserved_00; /* +0x00 */
    u8 active_04; /* +0x04 */
    u8 pad_05[3];
    f32 max_dist_08; /* +0x08 */
    const EnbCameraTextDrawVtable *draw_vtable; /* +0x0C */
    void *render_ctx_10; /* +0x10 */
} EnbCameraTextWriter;

void EnbDramaView_RenderSubThunk(void *sub_raw, void *viewport_raw);
void *EnbTitleSceneWork_DestroySubThunk(void *sub_raw, s16 delete_flag);
void EnbVisionPolygScene_StopAudioAndResetThunk(void *sub_raw);
void EnbVisionPolygScene_SetWorldMatrixThunk(void *sub_raw, const void *cam_mat_raw);
void EnbVisionPolygScene_UpdateFrustumThunk(void *sub_raw, const void *cam_mat_raw);
void EnbVisionPolygScene_ApplyAspectScaleThunk(void *sub_raw, const void *cam_cfg_raw);
void EnbVisionPolygScene_StepOverlayThunk(void *sub_raw, void *pad_input, void *draw_ctx);
void EnbDramaView_DispatchSceneCmdThunk(void *sub_raw, const void *cmd_raw);
void EnbDramaView_DestroySlotArrayThunk(void *sub_raw);
void EnbDramaView_BindSceneSlotsThunk(void *sub_raw, const void *unused_arg, s32 count, const void *entries_raw);
void EnbDramaView_OnVtableSlot13NoopThunk(void *sub_raw);
void EnbDramaView_OnVtableSlot12NoopThunk(void *sub_raw);
s32 EnbVisionPolygScene_CanActivateThunk(void *sub_raw);
s32 EnbVisionPolygScene_CheckTriggerThunk(void *sub_raw);
s32 EnbVisionPolygScene_IsReadyThunk(void *sub_raw);
s32 EnbVisionPolygScene_GetModeFlagThunk(void *sub_raw);
s32 EnbVisionPolygScene_HasPendingEventThunk(void *sub_raw);
void EnbCamera_ActivateFade(void *cam);
void EnbCamera_SetActiveLabel(void *cam, const char *fmt, ...);
void EnbCamera_DrawLabelTextFmt(void *cam, void *render_ctx, const void *pos_vec4, s32 param);
void EnbCamera_DrawLabelText(void *cam, void *render_ctx, const void *pos2, s32 max_chars);
void EnbCamera_Step(void *cam, f32 dt);
void EnbCamera_StepFadeAndUpdate(void *cam_raw, void *cb_ctx, f32 dt);
void *EnbCamera_Construct(void *cam);
void EnbScript_CmdResetOnCmd9(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_CmdResetOnCmd8(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_CmdSetIntCmd7(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_CmdResetLine(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_CmdCondJumpIfCmd6(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_CmdSkipTag(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_CmdSetIntCmd4(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_CmdSetWaitFrames(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
void EnbScript_ParseTag(void *out_cursor, void *handler_raw, void *cursor_raw);
void EnbScript_CmdAdvanceNoop(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str);
s32 EnbScriptCursor_MeasureChar(const void *cursor_raw);
void EnbScriptCursor_StepAdvance(void *cursor_raw, void *unused_cam, void *handler_raw, f32 dt);
void *EnbCamera_GetAlphaSlotPtr(void *base_raw, s32 idx);
void *EnbCamera_AdvanceCharPtr(void *base_raw, s32 offset);
void EnbGhostCamView_PushAltPresetThunk(void *view_raw);

#endif
