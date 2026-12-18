#include "menu/menu_render_ops.h"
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

/* External callees not yet in game_protos.h */
extern void EnbCamera_DrawLabelTextFmt(void *cam, void *render_ctx, const void *pos_vec4, s32 param);
extern void EnbSceneResList_BindSlotTex(void *list_raw, void *vp_raw, u32 entry_idx);
extern s32 EnbMenuTween_StepDelta(void *tween_raw, f32 *cur_time_io);

/* Sibling functions declared in menu_widget_style.c */
extern void EnbMenuWidget_NoopDrawA(void *widget_raw, void *render_ctx_raw);
extern void EnbMenuWidget_NoopDrawB(void *widget_raw, void *render_ctx_raw);

static void EnbMenuWidget_StepAnimCommon(void *widget_raw, s32 always_write_pos);

static EnbMenuPtmfVoid EnbMenuRender_MakePtmf(void (*fn)(void)) {
    EnbMenuPtmfVoid ptmf;

    if (fn == NULL) {
        ptmf.delta = 0;
        ptmf.vtable_offset = 0;
        ptmf.fn = NULL;
    } else {
        ptmf.delta = 0;
        ptmf.vtable_offset = -1;
        ptmf.fn = fn;
    }
    return ptmf;
}

static void EnbMenuRender_InitStepPtmf(EnbMenuPtmfVoid *out_ptmf, void (*fn)(void *)) {
    out_ptmf->delta = 0;
    out_ptmf->vtable_offset = -1;
    {
        void *fn_raw = fn;
        out_ptmf->fn = fn_raw;
    }
}

static void EnbMenuRender_InitDrawPtmf(EnbMenuPtmfVoid *out_ptmf, void (*fn)(void *, void *)) {
    out_ptmf->delta = 0;
    out_ptmf->vtable_offset = -1;
    {
        void *fn_raw = fn;
        out_ptmf->fn = fn_raw;
    }
}

static void EnbMenuRender_PushAlphaMode(EnbGifStreamCursor *cursor, u64 alpha_val) {
    void *cursor_raw = cursor;
    EnbPacketCursor *pkt = cursor_raw;
    u64 reg_val = alpha_val;
    u64 cnt_tag = 0ULL;
    u32 ret_tag = 0U;
    u64 copied_val = 0ULL;

    DmaPacket_WriteRetTag(&ret_tag, 2U);
    DmaPacket_WriteCntTag(&cnt_tag, 2U);
    GifPacket_PushQuad(pkt, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGsAlphaReg_Copy(&copied_val, &reg_val);
    EnbGifCursor_PushAdQword(cursor, &copied_val);
}

static void EnbMenuRender_PushGifColorRgba(EnbGifStreamCursor *cursor, u32 rgba) {
    u64 *q = cursor->write_ptr;

    q[0] = (u64)(rgba & 0xFFU) | (((u64)((rgba >> 8) & 0xFFU)) << 32);
    q[1] = (u64)((rgba >> 16) & 0xFFU) | (((u64)((rgba >> 24) & 0xFFU)) << 32);
    cursor->write_ptr = q + 2;
}

/* 0x00203390 */
void EnbMenuWidget_DrawRotatedQuad(void *widget_raw, void *render_ctx_raw) {
    EnbMenuWidget *widget = widget_raw;
    EnbDrawViewport *ctx = render_ctx_raw;
    EnbGifStreamCursor *cursor;
    u8 tex_flag = 0U;
    f32 corners_x[4];
    f32 corners_y[4];
    f32 half_w;
    f32 half_h;
    f32 sin_a;
    f32 cos_a;
    f32 uv[4];
    f32 hud_x;
    f32 hud_y;
    s32 i;
    u64 *q;

    if (EnbMenuWidget_PrepareTexAndState(widget_raw, render_ctx_raw, &tex_flag) == 0) {
        return;
    }

    half_w = (f32)widget->w * 0.5f;
    half_h = (f32)widget->h * 0.5f;
    corners_x[0] = -half_w;
    corners_y[0] = -half_h;
    corners_x[1] = half_w;
    corners_y[1] = -half_h;
    corners_x[2] = -half_w;
    corners_y[2] = half_h;
    corners_x[3] = half_w;
    corners_y[3] = half_h;

    for (i = 0; i < 4; i++) {
        f32 px = corners_x[i];
        f32 py = corners_y[i];
        sin_a = CRT__sinf(widget->rot);
        cos_a = CRT__cosf(widget->rot);
        corners_x[i] = (cos_a * px) - (sin_a * py);
        corners_y[i] = (sin_a * px) + (cos_a * py);
    }

    uv[0] = widget->u0;
    uv[1] = widget->v0;
    uv[2] = widget->u1;
    uv[3] = widget->v1;

    cursor = ctx->gif_cursor;
    q = cursor->write_ptr;
    q[0] = 0x1000000DU;
    q[1] = 0x5000000D00000000ULL;
    q[2] = 0x0000000000008004ULL | (0x30AE4000ULL << 32);
    q[3] = 0x531ULL;
    cursor->write_ptr = q + 4;

    hud_x = (f32)gEnbCam_HudScreenLeft;
    hud_y = (f32)gEnbCam_HudScreenTop;

    for (i = 0; i < 4; i++) {
        f32 su = (i == 0 || i == 2) ? uv[0] : uv[2];
        f32 sv = (i < 2) ? uv[1] : uv[3];
        f32 cx = ((f32)widget->x + half_w + corners_x[i]) * gEnbCam_HudScaleX * 0.8f + hud_x;
        f32 cy = ((f32)widget->y + half_h + corners_y[i]) * gEnbCam_HudScaleY + hud_y;
        s32 x_fixed = (s32)((cx + (f32)ctx->gs_offset_x) * 16.0f);
        s32 y_fixed = (s32)((cy + (f32)ctx->gs_offset_y) * 16.0f);
        u32 su_bits = 0U;
        u32 sv_bits = 0U;
        f32 q_one = 1.0f;
        u32 q_bits = 0U;

        EnbMenuRender_PushGifColorRgba(cursor, widget->rgba);
        CRT__memcpy(&su_bits, &su, sizeof(su_bits));
        CRT__memcpy(&sv_bits, &sv, sizeof(sv_bits));
        CRT__memcpy(&q_bits, &q_one, sizeof(q_bits));
        q = cursor->write_ptr;
        q[0] = (u64)su_bits | (((u64)sv_bits) << 32);
        q[1] = (u64)q_bits;
        q[2] = (u64)(u32)x_fixed | (((u64)(u32)y_fixed) << 32);
        q[3] = 0x7FFF0ULL;
        cursor->write_ptr = q + 4;
    }
}

/* 0x00203B30 */
void EnbMenuWidget_DrawPushRenderTarget(void *widget_raw, void *vp_raw) {
    EnbMenuWidget *widget = widget_raw;
    EnbDrawViewport *vp = vp_raw;
    EnbScreenTexDesc saved = *vp->tex_stack_top;
    EnbScreenTexDesc target_desc = saved;
    s32 x0 = widget->x;
    s32 y0 = widget->y;
    s32 w = widget->w;
    s32 h = widget->h;
    s32 sx0 = (s32)((f32)x0 * 0.8f);
    s32 sx1 = (s32)((f32)(x0 + w) * 0.8f);

    target_desc.viewport_rect.x0 = sx0;
    target_desc.viewport_rect.y0 = y0;
    target_desc.viewport_rect.x1 = sx1;
    target_desc.viewport_rect.y1 = y0 + h;
    target_desc.scale_x = 1.0f;

    vp->tex_stack_top--;
    *vp->tex_stack_top = target_desc;
    EnbDrawViewport_PushRenderTarget(&target_desc, vp, 0);
}

/* 0x00203CD0 */
void EnbMenuWidget_SetTextId(void *widget_raw, s32 text_id) {
    EnbMenuWidget *widget = widget_raw;
    void *world_mgr_raw = gEnbWorld_ManagerPtr;
    EnbMenuWorldMgrView *world_mgr = world_mgr_raw;
    const void *str_out = NULL;

    widget->meta->text_id = text_id;
    if (world_mgr->entry_count_18 > 0) {
        EnbResourceDirectory_Lookup(&str_out, &world_mgr->dir, text_id);
    }
    widget->text = str_out;
}

/* 0x00203D40 */
void EnbMenuWidget_GetCenterPos(const void *widget_raw, void *out_pos2) {
    const EnbMenuWidget *widget = widget_raw;
    EnbMenuPoint2i *out = out_pos2;

    out->x = widget->x + (widget->w / 2);
    out->y = widget->y + (widget->h / 2);
}

/* 0x00203D90 */
void EnbMenuWidget_SetPosCentered(void *widget_raw, const void *center_pos2) {
    EnbMenuWidget *widget = widget_raw;
    const EnbMenuPoint2i *center = center_pos2;

    widget->x = center->x - (widget->w / 2);
    widget->y = center->y - (widget->h / 2);
}

/* 0x00203DE0 */
void EnbMenuWidget_SetSize(void *widget_raw, const void *size2) {
    EnbMenuWidget *widget = widget_raw;
    const EnbMenuPoint2i *sz = size2;

    widget->w = sz->x;
    widget->h = sz->y;
}

/* 0x00203E00 */
void EnbMenuWidget_AttachCamera(void *widget_raw, void *cam_raw) {
    EnbMenuWidget *widget = widget_raw;

    widget->camera = cam_raw;
    if (cam_raw != NULL) {
        void *world_mgr_raw = gEnbWorld_ManagerPtr;
        EnbMenuWorldMgrView *world_mgr = world_mgr_raw;
        EnbMenuCameraView *cam = cam_raw;
        const void *label_str = NULL;

        if (world_mgr->entry_count_18 > 0) {
            EnbResourceDirectory_Lookup(&label_str, &world_mgr->dir, widget->meta->text_id);
        }
        EnbCamera_SetActiveLabel(cam_raw, label_str);
        cam->font_size = widget->meta->font_size;
        if (widget->meta->tab_cols != 0) {
            f32 x0 = (f32)widget->x;
            f32 y0 = (f32)widget->y;
            cam->box_rect[0] = x0;
            cam->box_rect[1] = y0;
            cam->box_rect[2] = x0 + (f32)widget->w;
            cam->box_rect[3] = y0 + (f32)widget->h;
            cam->tab_cols = widget->meta->tab_cols;
        } else {
            cam->label_x = (f32)(widget->x + widget->meta->text_off_x);
            cam->label_y = (f32)(widget->y + widget->meta->text_off_y);
        }
    } else {
        EnbMenuRender_InitStepPtmf(&widget->step_cb, EnbMenuWidget_StepAnimAndUpdate);
    }
}

/* 0x00203FF0 */
void EnbMenuWidget_DrawText(void *widget_raw, void *render_ctx_raw) {
    EnbMenuWidget *widget = widget_raw;
    EnbMenuPtmfVoid ptmf_noop_b;
    EnbMenuPtmfVoid ptmf_quad;
    EnbMenuPtmfVoid ptmf_push_rt;
    EnbMenuPtmfVoid ptmf_scratch;
    EnbDrawSystemBase *draw_sys;
    u32 saved_rgba = 0U;

    EnbMenuRender_InitDrawPtmf(&ptmf_noop_b, EnbMenuWidget_NoopDrawB);
    if (CRT____ptmf_cmpr(&widget->draw_cb, &ptmf_noop_b) == 0) {
        EnbMenuRender_InitDrawPtmf(&widget->draw_cb, EnbMenuWidget_DrawQuadThunk);
        return;
    }

    EnbMenuRender_InitDrawPtmf(&ptmf_quad, EnbMenuWidget_DrawTexturedQuad);
    if (CRT____ptmf_cmpr(&widget->draw_cb, &ptmf_quad) != 0 && Sce_InternalHelper_108(&widget->draw_cb) == 0) {
        return;
    }

    if (widget->text == NULL) {
        return;
    }

    EnbMenuRender_InitDrawPtmf(&ptmf_push_rt, EnbMenuWidget_DrawPushRenderTarget);
    ptmf_scratch.delta = 0;
    ptmf_scratch.vtable_offset = -1;
    {
        void *scratch_fn = EnbDrawViewport_ApplyScratchTexPass;
        ptmf_scratch.fn = scratch_fn;
    }

    if (CRT____ptmf_cmpr(&widget->draw_cb, &ptmf_push_rt) == 0 ||
        CRT____ptmf_cmpr(&widget->draw_cb, &ptmf_scratch) == 0) {
        CRT____ptmf_scall(widget_raw, render_ctx_raw, &widget->draw_cb);
        return;
    }

    draw_sys = gEnbDebug_OverlayDrawSysPtr;
    EnbPrintSystem_SelectSlot(draw_sys, 1);
    draw_sys = gEnbDebug_OverlayDrawSysPtr;
    CRT__memcpy(&saved_rgba, draw_sys->reserved_04 + 8, sizeof(saved_rgba));
    EnbDrawColor_SetRgba(draw_sys, &widget->text_rgba);

    if (widget->camera != NULL) {
        EnbMenuCameraView *cam = widget->camera;
        if (widget->meta->tab_cols != 0) {
            EnbCamera_DrawLabelTextFmt(widget->camera, render_ctx_raw, cam->box_rect, cam->tab_cols);
        } else {
            EnbCamera_DrawLabelText(widget->camera, render_ctx_raw, &cam->label_x, 0);
        }
    } else {
        EnbDebugTextDrawScope scope;
        scope.header_00 = 0;
        scope.active_flag = 1U;
        scope.scale = 1000000.0f;
        scope.vtable = &kEnbDebugTextDraw_Vtable;
        scope.target = render_ctx_raw;
        scope.vtable->begin_draw(&scope, scope.target);

        EnbPrintSystem_SetFontSize(gEnbDebug_OverlayDrawSysPtr, widget->meta->font_size);
        EnbPrintSystem_SetTabSize(gEnbDebug_OverlayDrawSysPtr, widget->meta->tab_cols);

        if (widget->meta->tab_cols != 0) {
            EnbVec4f box;
            f32 x0 = (f32)widget->x;
            f32 y0 = (f32)widget->y;
            box.x = x0;
            box.y = y0;
            box.z = x0 + (f32)widget->w;
            box.w = y0 + (f32)widget->h;
            EnbDebugTextWriter_PrintLineV(&scope, &box, widget->text);
        } else {
            f32 tx = (f32)(widget->x + widget->meta->text_off_x);
            f32 ty = (f32)(widget->y + widget->meta->text_off_y);
            EnbDebugTextWriter_DrawFormatted(&scope, widget->text, tx, ty);
        }

        scope.vtable = &kEnbDebugTextDraw_Vtable;
        scope.vtable->end_draw(&scope, scope.target);
    }

    EnbDrawColor_SetRgba(gEnbDebug_OverlayDrawSysPtr, &saved_rgba);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
}

/* 0x002042D0 */
void EnbScreenLayout_ComputeRect(const void *layout, EnbRect4i *out_rect) {
    const EnbMenuWidget *widget = layout;
    f32 half_h = (f32)widget->h / 2.0f;
    f32 cy = (f32)widget->y + half_h;
    f32 scaled_hh = half_h * widget->scale_y;
    f32 half_w = (f32)widget->w / 2.0f;
    f32 cx = (f32)widget->x + half_w;
    f32 scaled_hw = half_w * widget->scale_x;

    out_rect->x0 = (s32)(cx - scaled_hw);
    out_rect->y0 = (s32)(cy - scaled_hh);
    out_rect->x1 = (s32)(cx + scaled_hw);
    out_rect->y1 = (s32)(cy + scaled_hh);
}

/* 0x00204360 */
void EnbMenuWidget_DrawTexturedQuad(void *widget_raw, void *render_ctx_raw) {
    EnbMenuWidget *widget = widget_raw;
    u8 tex_flag = 0U;
    f32 half_h;
    f32 half_w;
    f32 cx;
    f32 cy;
    f32 scaled_hw;
    f32 scaled_hh;
    f32 hud_x;
    f32 hud_y;
    EnbRect4i screen_rect;
    EnbRect4i uv_rect;
    const void *min_c;
    const void *max_c;
    u32 tmp_rgba = 0U;
    u32 final_rgba;

    if (EnbMenuWidget_PrepareTexAndState(widget_raw, render_ctx_raw, &tex_flag) == 0) {
        return;
    }

    half_h = (f32)widget->h / 2.0f;
    half_w = (f32)widget->w / 2.0f;
    cx = (f32)widget->x + half_w;
    cy = (f32)widget->y + half_h;
    scaled_hw = half_w * widget->scale_x;
    scaled_hh = half_h * widget->scale_y;
    hud_x = (f32)gEnbCam_HudScreenLeft;
    hud_y = (f32)gEnbCam_HudScreenTop;

    screen_rect.x0 = (s32)(hud_x + (cx - scaled_hw) * gEnbCam_HudScaleX * 0.8f);
    screen_rect.x1 = (s32)(hud_x + (cx + scaled_hw) * gEnbCam_HudScaleX * 0.8f);
    screen_rect.y0 = (s32)(hud_y + (cy - scaled_hh) * gEnbCam_HudScaleY);
    screen_rect.y1 = (s32)(hud_y + (cy + scaled_hh) * gEnbCam_HudScaleY);

    uv_rect.x0 = (s32)(widget->u0 * 16.0f);
    uv_rect.y0 = (s32)(widget->v0 * 16.0f);
    uv_rect.x1 = uv_rect.x0 + (s32)((widget->u1 - widget->u0) * 16.0f);
    uv_rect.y1 = uv_rect.y0 + (s32)((widget->v1 - widget->v0) * 16.0f);

    min_c = EnbMonitorRect_GetMinCorner(&uv_rect);
    max_c = EnbMonitorRect_GetMaxCorner(&uv_rect);
    tmp_rgba = widget->rgba;
    final_rgba = *EnbWordValue_Assign(&tmp_rgba, &widget->rgba);
    EnbMenuWidget_EmitSpriteQuad(render_ctx_raw, &screen_rect, min_c, max_c, final_rgba, 0x7FFF0U, tex_flag);
}

/* 0x00204590 */
void EnbMenuWidget_EmitSpriteQuad(
    void *render_ctx_raw,
    const void *rect_f4,
    const void *min_c,
    const void *max_c,
    u32 color,
    u32 z_val,
    u8 tex_flag
) {
    EnbDrawViewport *ctx = render_ctx_raw;
    EnbGifStreamCursor *cursor = ctx->gif_cursor;
    const s32 *rect = rect_f4;
    const u32 *uv_min = min_c;
    const u32 *uv_max = max_c;
    u64 *q = cursor->write_ptr;

    q[0] = 0x10000006ULL;
    q[1] = 0x5000000600000000ULL;
    q += 2;

    if (tex_flag != 0U) {
        q[0] = 0x0000000000008001ULL | (0x50AB4000ULL << 32);
    } else {
        q[0] = 0x0000000000008001ULL | (0x508B4000ULL << 32);
    }
    q[1] = 0x53531ULL;
    q += 2;
    cursor->write_ptr = q;

    EnbMenuRender_PushGifColorRgba(cursor, color);

    q = cursor->write_ptr;
    q[0] = (u64)uv_min[0] | (((u64)uv_min[1]) << 32);
    q += 2;
    cursor->write_ptr = q;

    {
        s32 x0 = (ctx->gs_offset_x << 4) + rect[0];
        s32 y0 = (ctx->gs_offset_y << 4) + rect[1];
        q = cursor->write_ptr;
        q[0] = (u64)(u32)x0 | (((u64)(u32)y0) << 32);
        q[1] = (u64)z_val;
        q += 2;
        cursor->write_ptr = q;
    }

    q = cursor->write_ptr;
    q[0] = (u64)uv_max[0] | (((u64)uv_max[1]) << 32);
    q += 2;
    cursor->write_ptr = q;

    {
        s32 x1 = (ctx->gs_offset_x << 4) + rect[2];
        s32 y1 = (ctx->gs_offset_y << 4) + rect[3];
        q = cursor->write_ptr;
        q[0] = (u64)(u32)x1 | (((u64)(u32)y1) << 32);
        q[1] = (u64)z_val;
        q += 2;
        cursor->write_ptr = q;
    }
}

/* 0x00204770 */
s32 EnbMenuWidget_PrepareTexAndState(void *widget_raw, void *render_ctx_raw, u8 *out_tex_flag) {
    EnbMenuWidget *widget = widget_raw;
    EnbDrawViewport *ctx = render_ctx_raw;
    s32 mode;

    *out_tex_flag = 0U;
    if (widget->direct_tex != NULL) {
        EnbDrawViewport_UploadAndBindTex(ctx, widget->direct_tex);
    } else if (EnbMenuRender_CheckTexChange(widget->tex->tex_id) != 0) {
        EnbSceneResList_BindSlotTex(widget->scene_res_list, ctx, (u32)widget->tex->tex_id);
    }

    mode = widget->tex->blend_mode;
    if (mode == 4) {
        return 0;
    }
    if (mode == 1) {
        return 1;
    }
    if (mode == 3) {
        EnbMenuRender_PushAlphaMode(ctx->gif_cursor, 0x42ULL);
    } else if (mode == 2) {
        EnbMenuRender_PushAlphaMode(ctx->gif_cursor, 0x48ULL);
    } else if (mode == 0) {
        EnbMenuRender_PushAlphaMode(ctx->gif_cursor, 0x44ULL);
    }

    *out_tex_flag = 1U;
    return 1;
}

/* 0x00204970 */
void EnbGifCursor_PushAdQword(void *cursor_raw, const u64 *val_ptr) {
    EnbGifStreamCursor *cursor = cursor_raw;
    u64 val = *val_ptr;

    cursor->write_ptr[0] = val;
    cursor->write_ptr++;
    cursor->write_ptr[0] = 0x42ULL;
    cursor->write_ptr++;
}

/* 0x002049A0 */
s32 EnbMenuRender_CheckTexChange(s32 tex_id) {
    s32 prev = gEnbBss_Buffer_445;

    gEnbBss_Buffer_445 = tex_id;
    return (prev != tex_id) ? 1 : 0;
}

/* 0x002049C0 */
void EnbMenuWidget_DrawQuadThunk(void *widget_raw, void *render_ctx_raw) {
    EnbMenuWidget_DrawTexturedQuad(widget_raw, render_ctx_raw);
}

static void EnbMenuWidget_StepAnimCommon(void *widget_raw, s32 always_write_pos) {
    EnbMenuWidget *widget = widget_raw;
    s32 running = EnbMenuTween_StepDelta(widget->anim_state, &widget->anim_time);
    s32 stopped = (running == 0) ? 1 : 0;
    const EnbMenuWidgetAnimVtable *vt = widget->anim_state->vtable;
    s32 pos_delta[2];
    s32 pos_changed;
    f32 scale_xy[2];

    pos_delta[0] = 0;
    pos_delta[1] = 0;
    pos_changed = vt->get_pos(widget->anim_state, pos_delta);
    if (always_write_pos != 0 || pos_changed != 0) {
        widget->x = widget->anchor_x + pos_delta[0];
        widget->y = widget->anchor_y + pos_delta[1];
    }

    vt = widget->anim_state->vtable;
    if (always_write_pos != 0) {
        vt->get_scale(widget->anim_state, &widget->scale_x);
        vt = widget->anim_state->vtable;
        vt->get_color1(widget->anim_state, &widget->rgba);
    } else {
        vt->get_color1(widget->anim_state, &widget->rgba);
        vt = widget->anim_state->vtable;
        vt->get_scale(widget->anim_state, scale_xy);
        widget->scale_x = scale_xy[0];
        widget->scale_y = scale_xy[1];
    }

    vt = widget->anim_state->vtable;
    vt->get_color2(widget->anim_state, &widget->text_rgba);
    vt = widget->anim_state->vtable;
    vt->get_uv(widget->anim_state, &widget->u0, &widget->tex->uv_left);
    vt = widget->anim_state->vtable;
    if (vt->get_rot(widget->anim_state, &widget->rot) != 0) {
        EnbMenuPtmfVoid draw_modes[6];
        draw_modes[0] = EnbMenuRender_MakePtmf(NULL);
        EnbMenuRender_InitDrawPtmf(&draw_modes[1], EnbMenuWidget_DrawQuadThunk);
        EnbMenuRender_InitDrawPtmf(&draw_modes[2], EnbMenuWidget_NoopDrawB);
        EnbMenuRender_InitDrawPtmf(&draw_modes[3], EnbMenuWidget_NoopDrawA);
        EnbMenuRender_InitDrawPtmf(&draw_modes[4], EnbMenuWidget_DrawTexturedQuad);
        EnbMenuRender_InitDrawPtmf(&draw_modes[5], EnbMenuWidget_DrawRotatedQuad);
        widget->draw_cb = draw_modes[5];
    }

    if (stopped != 0) {
        EnbMenuPtmfVoid step_modes[3];
        step_modes[0] = EnbMenuRender_MakePtmf(NULL);
        EnbMenuRender_InitStepPtmf(&step_modes[1], EnbMenuWidget_StepAnimDirect);
        EnbMenuRender_InitStepPtmf(&step_modes[2], EnbMenuWidget_StepAnimAndUpdate);
        widget->step_cb = step_modes[0];
        widget->anim_time = 0.0f;
        widget->anim_state = NULL;
    }
}

/* 0x002049D0 */
void EnbMenuWidget_StepAnimAndUpdate(void *widget_raw) {
    EnbMenuWidget_StepAnimCommon(widget_raw, 0);
}

/* 0x00204CA0 */
void EnbMenuWidget_StepAnimDirect(void *widget_raw) {
    EnbMenuWidget_StepAnimCommon(widget_raw, 1);
}

/* 0x00204F40 */
void EnbDrawMgr_FlushDefaultTex(void *mgr) {
    EnbMenuWidget *widget = mgr;
    EnbMenuCameraView *cam = widget->camera;

    if (cam->freeze_step == 0U) {
        EnbCamera_Step(cam, 0.0f);
    }
}
