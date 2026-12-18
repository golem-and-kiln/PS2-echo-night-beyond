#include "camera/camera_label_script.h"
#include "menu/drama_view_scene.h"
#include "game_protos.h"
#include "globals.h"
#include "camera/ghost_cam_ctrl.h"
#include "field/scene_destructors.h"
#include "math/clamp_float.h"
#include "math/scalar_utils.h"
#include "menu/movie_player_scene.h"
#include <stdarg.h>
#include <string.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_cam_reset_cursor_text(EnbCameraLabelObj *cam) {
    const char *empty_str = (const char *)kEnbRoData_Table_2514;
    EnbCamera_AdvanceCharPtr(cam, 0);
    cam->text_buf[0] = '\0';
    cam->cursor.start_ptr = (empty_str != NULL) ? empty_str : (const char *)kEnbRoData_Table_2517;
    cam->cursor.read_ptr = cam->cursor.start_ptr;
    cam->cursor.char_idx = 0;
    cam->cursor.accum_pos = 0.0f;
    cam->cursor.wait_timer = 0.0f;
}

static s32 enb_script_is_printable(const char *p) {
    s8 c0 = p[0];
    if (c0 == '\0' || c0 == '\r' || c0 == '\n') {
        return 0;
    }
    if (c0 == '#' && p[1] != '#') {
        return 0;
    }
    return 1;
}

static void enb_script_advance_one(EnbScriptHandler *handler, EnbScriptCursor *cursor) {
    s32 len = EnbScriptCursor_MeasureChar(cursor);
    if (len > 0) {
        if (enb_script_is_printable(cursor->read_ptr) != 0) {
            cursor->char_idx++;
            if (cursor->char_idx == 1) {
                handler->vtable->on_first_char(handler);
            }
        }
        cursor->read_ptr += len;
        if (*cursor->read_ptr == '\0') {
            handler->vtable->on_end_of_text(handler);
        }
    }
}

static void enb_script_copy_cursor(EnbScriptCursor *dst, const EnbScriptCursor *src) {
    dst->start_ptr = src->start_ptr;
    dst->read_ptr = src->read_ptr;
    dst->char_idx = src->char_idx;
    dst->accum_pos = src->accum_pos;
    dst->chars_per_sec = src->chars_per_sec;
    dst->wait_timer = src->wait_timer;
}

/* 0x0022AE40 */
void EnbDramaView_RenderSubThunk(void *sub_raw, void *viewport_raw) {
    EnbDramaView_Render((u8 *)sub_raw - 0x4, viewport_raw);
}

/* 0x0022AE50 */
void *EnbTitleSceneWork_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    return EnbTitleSceneWork_Destroy((u8 *)sub_raw - 0x4, delete_flag);
}

/* 0x0022AE60 */
void EnbVisionPolygScene_StopAudioAndResetThunk(void *sub_raw) {
    EnbVisionPolygScene_StopAudioAndReset((u8 *)sub_raw - 0x10);
}

/* 0x0022AE70 */
void EnbVisionPolygScene_SetWorldMatrixThunk(void *sub_raw, const void *cam_mat_raw) {
    EnbVisionPolygScene_SetWorldMatrix((u8 *)sub_raw - 0x10, cam_mat_raw);
}

/* 0x0022AE80 */
void EnbVisionPolygScene_UpdateFrustumThunk(void *sub_raw, const void *cam_mat_raw) {
    EnbVisionPolygScene_UpdateFrustum((u8 *)sub_raw - 0x10, cam_mat_raw);
}

/* 0x0022AE90 */
void EnbVisionPolygScene_ApplyAspectScaleThunk(void *sub_raw, const void *cam_cfg_raw) {
    EnbVisionPolygScene_ApplyAspectScale((u8 *)sub_raw - 0x10, cam_cfg_raw);
}

/* 0x0022AEA0 */
void EnbVisionPolygScene_StepOverlayThunk(void *sub_raw, void *pad_input, void *draw_ctx) {
    EnbVisionPolygScene_StepOverlay((u8 *)sub_raw - 0x10, pad_input, draw_ctx);
}

/* 0x0022AEB0 */
void EnbDramaView_DispatchSceneCmdThunk(void *sub_raw, const void *cmd_raw) {
    EnbDramaView_DispatchSceneCmd((u8 *)sub_raw - 0x10, cmd_raw);
}

/* 0x0022AEC0 */
void EnbDramaView_DestroySlotArrayThunk(void *sub_raw) {
    EnbDramaView_DestroySlotArray((u8 *)sub_raw - 0x10);
}

/* 0x0022AED0 */
void EnbDramaView_BindSceneSlotsThunk(void *sub_raw, const void *unused_arg, s32 count, const void *entries_raw) {
    EnbDramaView_BindSceneSlots((u8 *)sub_raw - 0x10, unused_arg, count, entries_raw);
}

/* 0x0022AEE0 */
void EnbDramaView_OnVtableSlot13NoopThunk(void *sub_raw) {
    (void)sub_raw;
    EnbDramaView_OnVtableSlot13Noop();
}

/* 0x0022AEF0 */
void EnbDramaView_OnVtableSlot12NoopThunk(void *sub_raw) {
    (void)sub_raw;
    EnbDramaView_OnVtableSlot12Noop();
}

/* 0x0022AF00 */
s32 EnbVisionPolygScene_CanActivateThunk(void *sub_raw) {
    return EnbVisionPolygScene_CanActivate((u8 *)sub_raw - 0x1C);
}

/* 0x0022AF10 */
s32 EnbVisionPolygScene_CheckTriggerThunk(void *sub_raw) {
    return EnbVisionPolygScene_CheckTrigger((u8 *)sub_raw - 0x1C);
}

/* 0x0022AF20 */
s32 EnbVisionPolygScene_IsReadyThunk(void *sub_raw) {
    return EnbVisionPolygScene_IsReady((u8 *)sub_raw - 0x1C);
}

/* 0x0022AF30 */
s32 EnbVisionPolygScene_GetModeFlagThunk(void *sub_raw) {
    return EnbVisionPolygScene_GetModeFlag((u8 *)sub_raw - 0x1C);
}

/* 0x0022AF40 */
s32 EnbVisionPolygScene_HasPendingEventThunk(void *sub_raw) {
    return EnbVisionPolygScene_HasPendingEvent((u8 *)sub_raw - 0x1C);
}

/* 0x0022AF50 */
void EnbCamera_ActivateFade(void *cam) {
    EnbCameraLabelObj *label = (EnbCameraLabelObj *)cam;

    if (label->fade_duration != 0.0f) {
        label->fade_active = 1;
        label->active_flag = 1;
    } else {
        enb_cam_reset_cursor_text(label);
        label->active_flag = 1;
    }
}

/* 0x0022AFE0 */
void EnbCamera_SetActiveLabel(void *cam, const char *fmt, ...) {
    EnbCameraLabelObj *label = (EnbCameraLabelObj *)cam;
    va_list ap;

    va_start(ap, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(label->text_buf, 0x800, fmt, ap);
        *((u8 *)EnbCamera_AdvanceCharPtr(label, 0x7FF)) = 0;
    } else {
        *((u8 *)EnbCamera_AdvanceCharPtr(label, 0)) = 0;
    }
    va_end(ap);

    label->cursor.start_ptr = (label != NULL) ? label->text_buf : (const char *)kEnbRoData_Table_2517;
    label->cursor.read_ptr = label->cursor.start_ptr;
    label->cursor.char_idx = 0;
    label->cursor.accum_pos = 0.0f;
    label->cursor.wait_timer = 0.0f;
    label->active_flag = 0;
    CRT__memset(label->char_alphas, 0, 0x400);
    label->fade_active = 0;
}

/* 0x0022B0D0 */
void EnbCamera_DrawLabelTextFmt(void *cam, void *render_ctx, const void *pos_vec4, s32 param) {
    EnbCameraLabelObj *label = (EnbCameraLabelObj *)cam;
    EnbCameraTextWriter writer;
    void *saved_ctx = render_ctx;

    writer.reserved_00 = 0;
    writer.active_04 = 1;
    writer.max_dist_08 = 1000000.0f;
    writer.draw_vtable = (const EnbCameraTextDrawVtable *)(const void *)&kEnbDebugTextDraw_Vtable;
    writer.draw_vtable->begin_draw(&writer, saved_ctx);

    writer.max_dist_08 = (f32)label->cursor.char_idx + label->cursor.accum_pos;
    EnbPrintSystem_SetTabSize(gEnbPrint_SystemPtr, param);
    EnbPrintSystem_SetFontSize((EnbDrawSystemBase *)gEnbPrint_SystemPtr, label->font_size);

    if (label->active_flag == 0) {
        f32 clamped = 1.0f;
        (void)*EnbMath_ClampF32Ptr(
            (const f32 *)(const void *)kEnbRoData_Table_1014,
            &clamped,
            (const f32 *)(const void *)kEnbRoData_Table_1015);
    }
    EnbDebugTextWriter_PrintLineV(&writer, (const EnbVec4f *)pos_vec4, label->cursor.start_ptr);

    writer.draw_vtable = (const EnbCameraTextDrawVtable *)(const void *)&kEnbDebugTextDraw_Vtable;
    writer.draw_vtable->end_draw(&writer, saved_ctx);
}

/* 0x0022B220 */
void EnbCamera_DrawLabelText(void *cam, void *render_ctx, const void *pos2, s32 max_chars) {
    EnbCameraLabelObj *label = (EnbCameraLabelObj *)cam;
    const EnbVec2f *pos = (const EnbVec2f *)pos2;
    EnbCameraTextWriter writer;
    void *saved_ctx = render_ctx;

    writer.reserved_00 = 0;
    writer.active_04 = 1;
    writer.max_dist_08 = 1000000.0f;
    writer.draw_vtable = (const EnbCameraTextDrawVtable *)(const void *)&kEnbDebugTextDraw_Vtable;
    writer.draw_vtable->begin_draw(&writer, saved_ctx);

    writer.max_dist_08 = (f32)label->cursor.char_idx + label->cursor.accum_pos;
    EnbPrintSystem_SetTabSize(gEnbPrint_SystemPtr, max_chars);
    EnbPrintSystem_SetFontSize((EnbDrawSystemBase *)gEnbPrint_SystemPtr, label->font_size);

    if (label->fade_duration != 0.0f) {
        EnbPrintSystem_SetScreenOffset((EnbDrawSystemBase *)gEnbPrint_SystemPtr, (s32)(sptr)label->char_alphas, 0x100);
        EnbDebugTextWriter_DrawFormatted(&writer, label->cursor.start_ptr, pos->x, pos->y);
        EnbPrintSystem_SetScreenOffset((EnbDrawSystemBase *)gEnbPrint_SystemPtr, 0, 0);
    } else {
        EnbDebugTextWriter_DrawFormatted(&writer, label->cursor.start_ptr, pos->x, pos->y);
    }

    writer.draw_vtable = (const EnbCameraTextDrawVtable *)(const void *)&kEnbDebugTextDraw_Vtable;
    writer.draw_vtable->end_draw(&writer, saved_ctx);
}

/* 0x0022B380 */
void EnbCamera_Step(void *cam, f32 dt) {
    void *cb_ctx = gEnbData_Table_400;
    EnbCamera_StepFadeAndUpdate(cam, &cb_ctx, dt);
}

/* 0x0022B3B0 */
void EnbCamera_StepFadeAndUpdate(void *cam_raw, void *cb_ctx, f32 dt) {
    EnbCameraLabelObj *label = (EnbCameraLabelObj *)cam_raw;
    f32 cursor_pos;

    label->active_flag = (u8)(*label->cursor.read_ptr == '\0');
    EnbScriptCursor_StepAdvance(&label->cursor, label, cb_ctx, dt);
    if (label->fade_duration == 0.0f) {
        return;
    }

    cursor_pos = (f32)label->cursor.char_idx + label->cursor.accum_pos;
    if (label->fade_active != 0) {
        s32 i;
        for (i = 0xFF; i >= 0; i--) {
            f32 *slot = (f32 *)EnbCamera_GetAlphaSlotPtr(label->char_alphas, i);
            *slot -= dt / label->fade_duration;
            *slot = *EnbMath_ClampF32Ptr(
                (const f32 *)(const void *)kEnbRoData_Table_1010,
                slot,
                (const f32 *)(const void *)kEnbRoData_Table_1011);
        }
        if (*((f32 *)EnbCamera_GetAlphaSlotPtr(label->char_alphas, 0)) == 0.0f) {
            label->fade_active = 0;
            enb_cam_reset_cursor_text(label);
        }
    } else {
        s32 idx = (s32)cursor_pos;
        label->active_flag = (u8)(*label->cursor.read_ptr == '\0');
        while (idx >= 0) {
            f32 *slot = (f32 *)EnbCamera_GetAlphaSlotPtr(label->char_alphas, idx);
            if (*slot == 1.0f) {
                break;
            }
            *slot += dt / label->fade_duration;
            *slot = *EnbMath_ClampF32Ptr(
                (const f32 *)(const void *)kEnbRoData_Table_1012,
                slot,
                (const f32 *)(const void *)kEnbRoData_Table_1013);
            idx--;
        }
    }
}

/* 0x0022B5D0 */
void *EnbCamera_Construct(void *cam) {
    EnbCameraLabelObj *label = (EnbCameraLabelObj *)cam;
    const char *init_text = (const char *)kEnbRoData_Table_2516;
    const char *empty_str = (const char *)kEnbRoData_Table_2514;

    if (init_text != NULL) {
        CRT__strncpy(label->text_buf, init_text, 0x7FF);
        *((u8 *)EnbCamera_AdvanceCharPtr(label, 0x7FF)) = 0;
    } else {
        *((u8 *)EnbCamera_AdvanceCharPtr(label, 0)) = 0;
    }

    label->cursor.start_ptr = empty_str;
    label->cursor.read_ptr = empty_str;
    label->cursor.char_idx = 0;
    label->cursor.accum_pos = 0.0f;
    label->cursor.chars_per_sec = 60.0f;
    label->cursor.wait_timer = 0.0f;
    label->font_size = 0x20;
    label->tab_reserve = 0;
    label->fade_duration = 0.0f;
    label->tail_c2c = 0;
    label->delay_frames = 300.0f;
    label->tail_c34 = 0;
    label->tail_c38 = 0;
    label->tail_c3c = 0;
    label->tail_c40 = 0;
    label->tail_c44 = 0;
    return label;
}

/* 0x0022B680 */
void EnbScript_CmdResetOnCmd9(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;

    (void)arg_str;
    handler->vtable->on_cmd_9(handler);
    enb_script_advance_one(handler, cursor);
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022B7F0 */
void EnbScript_CmdResetOnCmd8(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;

    (void)arg_str;
    handler->vtable->on_cmd_8(handler);
    enb_script_advance_one(handler, cursor);
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022B960 */
void EnbScript_CmdSetIntCmd7(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;
    s32 val = 0;

    if (SCE__sscanf(arg_str, kEnbRoData_Table_2515, &val) != 0) {
        handler->vtable->on_cmd_7(handler, val);
    }
    enb_script_advance_one(handler, cursor);
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022BAF0 */
void EnbScript_CmdResetLine(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;

    (void)arg_str;
    if (handler->vtable->on_cmd_6(handler) != 0) {
        while (*cursor->read_ptr != '\0') {
            s8 prev_c = *cursor->read_ptr;
            enb_script_advance_one(handler, cursor);
            if (prev_c == '\n') {
                break;
            }
        }
        cursor->start_ptr = (cursor->read_ptr != NULL) ? cursor->read_ptr : (const char *)kEnbRoData_Table_2517;
        cursor->read_ptr = cursor->start_ptr;
        cursor->char_idx = 0;
        cursor->accum_pos = 0.0f;
        cursor->wait_timer = 0.0f;
    }
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022BCE0 */
void EnbScript_CmdCondJumpIfCmd6(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;
    s32 val = 0;

    if (SCE__sscanf(arg_str, kEnbRoData_Table_2515, &val) != 0) {
        if (handler->vtable->on_cmd_5(handler, val) != 0) {
            enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
            return;
        }
    }
    enb_script_advance_one(handler, cursor);
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022BFD0 */
void EnbScript_CmdSkipTag(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;
    EnbScriptCursor *out = (EnbScriptCursor *)out_cursor;

    (void)arg_str;
    enb_script_advance_one(handler, cursor);
    out->start_ptr = (cursor->read_ptr != NULL) ? cursor->read_ptr : (const char *)kEnbRoData_Table_2517;
    out->read_ptr = out->start_ptr;
    out->char_idx = 0;
    out->accum_pos = 0.0f;
    out->wait_timer = 0.0f;
}

/* 0x0022C130 */
void EnbScript_CmdSetIntCmd4(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;
    s32 val = 0;

    if (SCE__sscanf(arg_str, kEnbRoData_Table_2515, &val) != 0) {
        handler->vtable->on_cmd_4(handler, val);
    }
    enb_script_advance_one(handler, cursor);
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022C2C0 */
void EnbScript_CmdSetWaitFrames(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;
    s32 frames = 0;

    if (SCE__sscanf(arg_str, kEnbRoData_Table_2515, &frames) != 0) {
        cursor->wait_timer = (f32)frames * (1.0f / 60.0f);
        cursor->accum_pos = 0.0f;
    }
    enb_script_advance_one(handler, cursor);
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022C460 */
void EnbScript_ParseTag(void *out_cursor, void *handler_raw, void *cursor_raw) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;
    char tag_buf[0x80];
    char fmt_buf[0x80];
    s32 len;
    s32 capped_len;
    s32 cmd_id = 0;
    s32 consumed = 0;

    CRT__strncpy(tag_buf, kEnbStr_EmptyName128, 0x7F);
    *((u8 *)EnbStr_Advance128(tag_buf, 0x7F)) = 0;

    len = EnbScriptCursor_MeasureChar(cursor);
    EnbPath128_Format(fmt_buf, cursor->read_ptr);
    capped_len = *EnbMath_MinS32Ptr((const s32 *)(const void *)kEnbRoData_Table_998, &len);
    *((u8 *)EnbStr_Advance128(fmt_buf, capped_len)) = 0;
    CRT__strcpy(tag_buf, fmt_buf);

    if (SCE__sscanf(tag_buf, kEnbStr_d_n, &cmd_id, &consumed) == 1 && (u32)cmd_id < 9U) {
        EnbScriptCursor next_cursor;
        s32 zero = 0;
        s32 slen = (s32)strlen(tag_buf);
        s32 dst_start = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_1008, &zero, &slen);
        s32 src_start = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_1009, &consumed, &slen);
        s32 i;
        s32 slen2;
        s32 trim_dst;
        s32 trim_src;

        for (i = 0; src_start + i <= slen; i++) {
            tag_buf[dst_start + i] = tag_buf[src_start + i];
        }

        slen2 = (s32)strlen(tag_buf);
        trim_dst = slen2 - 1;
        trim_dst = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_1008, &trim_dst, &slen2);
        trim_src = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_1009, &slen2, &slen2);
        for (i = 0; trim_src + i <= slen2; i++) {
            tag_buf[trim_dst + i] = tag_buf[trim_src + i];
        }

        CRT____ptmf_scall4(
            &next_cursor, handler_raw, cursor_raw, tag_buf, &gEnbBss_Buffer_608[cmd_id * 12]);
        enb_script_copy_cursor(cursor, &next_cursor);
    } else {
        enb_script_advance_one(handler, cursor);
    }

    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022C9A0 */
void EnbScript_CmdAdvanceNoop(void *out_cursor, void *handler_raw, void *cursor_raw, const char *arg_str) {
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;

    (void)arg_str;
    enb_script_advance_one(handler, cursor);
    enb_script_copy_cursor((EnbScriptCursor *)out_cursor, cursor);
}

/* 0x0022CB00 */
s32 EnbScriptCursor_MeasureChar(const void *cursor_raw) {
    const EnbScriptCursor *cursor = (const EnbScriptCursor *)cursor_raw;
    const char *p = cursor->read_ptr;
    u8 c0 = (u8)p[0];

    if (c0 == 0U) {
        return 0;
    }
    if ((u8)(c0 - 0x81U) < 0x1EU || (u8)(c0 - 0xE0U) < 0x1CU) {
        return 2;
    }
    if (c0 == (u8)'#' && p[1] != '#') {
        const char *q = p + 1;
        while (*q != '\0') {
            if (*q == ']') {
                q++;
                break;
            }
            q++;
        }
        return (s32)(q - p);
    }
    return 1;
}

/* 0x0022CC20 */
void EnbScriptCursor_StepAdvance(void *cursor_raw, void *unused_cam, void *handler_raw, f32 dt) {
    EnbScriptCursor *cursor = (EnbScriptCursor *)cursor_raw;
    EnbScriptHandler *handler = (EnbScriptHandler *)handler_raw;
    f32 step_budget;

    (void)unused_cam;
    if (cursor->wait_timer != 0.0f) {
        if (cursor->wait_timer > 0.0f) {
            cursor->wait_timer -= dt;
            if (cursor->wait_timer < 0.0f) {
                dt = -cursor->wait_timer;
                cursor->wait_timer = 0.0f;
            } else {
                dt = 0.0f;
            }
        } else {
            dt = 0.0f;
        }
    }

    if (dt != 0.0f && *cursor->read_ptr != '\0') {
        cursor->accum_pos += dt * cursor->chars_per_sec;
    }

    step_budget = cursor->accum_pos;
    cursor->accum_pos = step_budget - (f32)(s32)step_budget;

    while (step_budget > 0.0f && cursor->wait_timer == 0.0f && *cursor->read_ptr != '\0') {
        char path_buf[0x80];
        char tmp_buf[0x80];
        s32 len;
        s32 capped_len;
        const char *p;
        s32 is_tag;

        CRT__strncpy(path_buf, kEnbStr_EmptyName128, 0x7F);
        *((u8 *)EnbStr_Advance128(path_buf, 0x7F)) = 0;

        len = EnbScriptCursor_MeasureChar(cursor);
        EnbPath128_Format(tmp_buf, cursor->read_ptr);
        capped_len = *EnbMath_MinS32Ptr((const s32 *)(const void *)kEnbRoData_Table_998, &len);
        *((u8 *)EnbStr_Advance128(tmp_buf, capped_len)) = 0;
        CRT__strcpy(path_buf, tmp_buf);

        p = cursor->read_ptr;
        is_tag = (p[0] == '#' && p[1] != '#');
        if (is_tag != 0) {
            const char *prev_start = cursor->start_ptr;
            EnbScriptCursor tag_out;
            EnbScript_ParseTag(&tag_out, handler, cursor);
            if (cursor->read_ptr == p && cursor->start_ptr == prev_start) {
                cursor->wait_timer = 0.0f;
                break;
            }
        } else {
            if (enb_script_is_printable(p) != 0 && step_budget < 1.0f) {
                break;
            }
            enb_script_advance_one(handler, cursor);
            step_budget -= 1.0f;
        }
    }
}

/* 0x0022CFE0 */
void *EnbCamera_GetAlphaSlotPtr(void *base_raw, s32 idx) {
    return (u8 *)base_raw + (idx * 4);
}

/* 0x0022CFF0 */
void *EnbCamera_AdvanceCharPtr(void *base_raw, s32 offset) {
    return (u8 *)base_raw + offset;
}

/* 0x0022D000 */
void EnbGhostCamView_PushAltPresetThunk(void *view_raw) {
    EnbGhostCamView_PushAltPreset(view_raw);
}
