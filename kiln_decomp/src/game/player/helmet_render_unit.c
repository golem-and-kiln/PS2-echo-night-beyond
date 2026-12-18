#include "player/helmet_render_unit.h"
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

extern void EnbPlayerCoord_GetViewOrigin(EnbVec4f *out_pos, void *coord_raw);
extern void EnbSuitVisor_SyncAlertTier(void *visor_raw);
extern void *EnbSuitVisor_Construct(void *visor_raw);
extern void EnbSuitVisor_Render(void *visor_raw, void *viewport_raw);
extern void EnbSuitVisor_SetHudHidden(void *visor_raw, s32 hidden);
extern void EnbSuitVisor_ResetState(void *visor_raw);
extern void EnbSuitVisor_Step(void *visor_raw, f32 dt);
extern void EnbSuitVisor_Init(void *visor_raw);
extern void *EnbHelmetMesh_Construct(void *mesh_raw);
extern void EnbHelmetMesh_Render(void *mesh_raw, void *viewport_raw);
extern void EnbHelmetMesh_ResetState(void *mesh_raw, s32 mode);
extern void EnbHelmetMesh_SetMode(void *mesh_raw, s32 mode);
extern void EnbHelmetMesh_Step(void *mesh_raw, f32 dt);
extern void EnbHelmetMesh_LoadAsset(void *mesh_raw);

static f32 wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    f32 wrapped = angle - (two_pi * (f32)(s32)(angle / two_pi));

    if (wrapped > pi) {
        wrapped -= two_pi;
    } else if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

static void submit_viewport_transform(EnbHelmetViewportAccess *vp, const EnbMat44 *model_mat) {
    EnbMat44 tmp_mat;
    EnbMat44 xf_mat;
    EnbMat44 rot_mat;
    EnbMat44 out_mat;

    EnbVu0_CopyMat44(&vp->work_mat_120, model_mat);
    EnbVu0_MulMatrices(&tmp_mat, &vp->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(vp));
    EnbVu0_CopyMat44(&vp->work_mat_160, &tmp_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&vp->work_mat_160));
    EnbVu0_ApplyTransformToMat(&xf_mat, model_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&xf_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);
    EnbVu0_CopyMat3x3Rows(&rot_mat, &vp->light_mat_a0);
    EnbVu0_MulMatrices(&out_mat, &xf_mat, &rot_mat);
    EnbVu0_CopyMat44(&vp->work_mat_1a0, &out_mat);
}

/* 0x0020D790 */
void EnbHelmetRenderUnit_ResetMesh(void *unit_raw, s32 mode) {
    EnbHelmetRenderUnit *unit = unit_raw;

    if (unit->mesh_obj_974 != NULL) {
        EnbHelmetMesh_ResetState(unit->mesh_obj_974, mode);
    }
}

/* 0x0020D7C0 */
void EnbHelmetRenderUnit_SetAlertLevel(void *unit_raw, s32 alert_level) {
    EnbHelmetRenderUnit *unit = unit_raw;
    EnbHelmetAlertMapEntry level_map[5];
    const void *table_raw = kEnbRoData_Table_821;
    const EnbHelmetAlertMapEntry *src_map = table_raw;
    s32 mapped_mode = 3;
    s32 i;

    if (unit->mesh_obj_974 == NULL) {
        return;
    }

    for (i = 0; i < 5; i++) {
        level_map[i] = src_map[i];
    }
    for (i = 0; i < 5; i++) {
        if (alert_level == level_map[i].input_level) {
            mapped_mode = level_map[i].mapped_mode;
            break;
        }
    }

    EnbHelmetMesh_SetMode(unit->mesh_obj_974, mapped_mode);
}

/* 0x0020D850 */
void EnbHelmetRenderUnit_ResetVisor(void *unit_raw) {
    EnbHelmetRenderUnit *unit = unit_raw;

    if (unit->visor_obj_970 != NULL) {
        EnbSuitVisor_ResetState(unit->visor_obj_970);
    }
}

/* 0x0020D880 */
void EnbHelmetRenderUnit_TriggerAlarm(void *unit_raw) {
    EnbHelmetRenderUnit *unit = unit_raw;

    if (unit->alarm_sound_handle_9a0 >= 0) {
        EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)unit->alarm_sound_handle_9a0);
    }
    unit->alarm_sound_handle_9a0 = EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x13, 1.0f);

    if (unit->visor_obj_970 != NULL) {
        unit->visor_obj_970->alert_timer_558 = 0;
        EnbSuitVisor_SyncAlertTier(unit->visor_obj_970);
    }
}

/* 0x0020D8F0 */
void EnbHelmetRenderUnit_SetAlertTimer(void *unit_raw, s32 timer_ticks) {
    EnbHelmetRenderUnit *unit = unit_raw;
    s32 clamped = timer_ticks;

    if (unit->visor_obj_970 == NULL) {
        return;
    }

    if (clamped < 0) {
        clamped = 0;
    } else if (clamped > 0x168) {
        clamped = 0x168;
    }

    unit->visor_obj_970->alert_timer_558 = clamped;
    EnbSuitVisor_SyncAlertTier(unit->visor_obj_970);

    if (unit->visor_obj_970->alert_timer_558 != 0) {
        unit->visor_obj_970->alert_active_55C = 1;
    }
}

/* 0x0020D960 */
s32 EnbHelmetRenderUnit_SetHudHidden(void *unit_raw, s32 hidden) {
    EnbHelmetRenderUnit *unit = unit_raw;

    if (unit->visor_obj_970 != NULL) {
        EnbSuitVisor_SetHudHidden(unit->visor_obj_970, (hidden != 0) ? 1 : 0);
    }
    return 1;
}

/* 0x0020D990 */
void EnbHelmetRenderUnit_RenderVisorOverlay(void *unit_raw, void *viewport_raw) {
    EnbHelmetRenderUnit *unit = unit_raw;
    EnbDrawViewport *viewport = viewport_raw;
    EnbHelmetAudioTagPair tag_pair;
    EnbScreenTexDesc tex_desc;
    EnbScreenTexDesc popped_desc;
    EnbGifStreamCursor *gif;
    void *gif_raw;
    EnbPacketCursor *pkt_cursor;
    EnbQuadWriterCursor *quad_writer;
    EnbQuadStreamWriter *quad_stream;
    u64 test_init = 0x30000ULL;
    u64 alpha_init = (0x80ULL << 32) | 0x44ULL;
    u64 clamp_init = 0ULL;
    u64 gs_test = 0ULL;
    u64 gs_alpha = 0ULL;
    u64 gs_clamp = 0ULL;
    u64 rgbaq_reg = 0ULL;
    u64 scissor_reg = 0ULL;
    u64 cnt_tag = 0ULL;
    u32 ret_tag = 0U;
    EnbRect4i tex_rect;
    EnbRect4i saved_rect;
    const void *cur_vp_rect;
    const void *cur_tex_rect;
    s32 min_x;
    s32 max_x;
    s32 min_y;
    s32 max_y;
    s32 sub_x0;
    s32 sub_x1;
    s32 sub_y0;
    s32 sub_y1;
    s32 strip_count;
    s32 qwc;
    s32 strip_x;
    EnbGifTag gif_tag;
    EnbDrawCamera saved_cam;
    EnbDrawCamera cam;
    const EnbHelmetEnvView *env_view;
    EnbVec4f fog_vec;
    const void *origin_raw;
    const EnbHelmetZOrderVtable *zorder_vt;

    EnbDrawZOrderTable_ResetBuckets(&unit->zorder_table_9b0);

    tag_pair.vtable_ptr = gEnbData_Table_312;
    tag_pair.zorder_table = &unit->zorder_table_9b0;
    EnbSceneAudioPool_SubmitTag(unit->audio_pool_9a4, &tag_pair);

    tex_desc.origin_pos.w = 1.0f;
    EnbScreenTexDesc_Init(&tex_desc, 0x118U, 0, 0x100, 0x100, 0x3A000138ULL);
    tex_desc.origin_pos.x = 0.5f;
    tex_desc.origin_pos.y = 4.0f / 7.0f;
    tex_desc.origin_pos.z = 1.0f;

    viewport->tex_stack_top -= 1;
    *viewport->tex_stack_top = tex_desc;
    viewport->tex_stack_top->origin_pos.w = 1.0f;
    EnbDrawViewport_PushRenderTarget(&tex_desc, viewport, 1);

    gif = viewport->gif_cursor;
    gif_raw = gif;
    pkt_cursor = gif_raw;
    quad_writer = gif_raw;
    quad_stream = gif_raw;

    DmaPacket_WriteRetTag(&ret_tag, 4U);
    DmaPacket_WriteCntTag(&cnt_tag, 4U);
    GifPacket_PushQuad(pkt_cursor, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(gif, 1U, 3);

    EnbGsTestReg_Copy(&gs_test, &test_init);
    EnbHelmetGif_PushTestReg(gif, &gs_test);

    EnbGsAlphaReg_Copy(&gs_alpha, &alpha_init);
    EnbHelmetGif_PushAlphaReg(gif, &gs_alpha);

    EnbGsClampReg_Copy(&gs_clamp, &clamp_init);
    EnbHelmetGif_PushClampReg(gif, &gs_clamp);

    tex_rect.x0 = 0;
    tex_rect.y0 = 0;
    tex_rect.x1 = 0x100;
    tex_rect.y1 = 0x100;

    cur_vp_rect = EnbDrawViewport_GetCurrentViewportRect(viewport);
    {
        s32 tex_x0 = EnbRect4i_GetX0(&tex_rect);
        s32 vp_x0 = EnbRect4i_GetX0(cur_vp_rect);
        min_x = *EnbMath_MaxS32Ptr(&vp_x0, &tex_x0);
    }
    {
        s32 tex_x1 = EnbRect4i_GetX1(&tex_rect);
        s32 vp_x1 = EnbRect4i_GetX1(cur_vp_rect);
        max_x = *EnbMath_MinS32Ptr(&vp_x1, &tex_x1);
    }
    min_y = EnbRect4i_GetY0(cur_vp_rect);
    max_y = EnbRect4i_GetY1(cur_vp_rect);

    sub_x0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&tex_rect));
    sub_x1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&tex_rect));
    sub_y0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&tex_rect));
    sub_y1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&tex_rect));

    EnbGifStream_PushRgbaqPacket(gif, EnbGsRgbaqReg_Pack(&rgbaq_reg, 0, 0, 0, 0, 0));

    strip_count = (((max_x + 63) & ~63) - (min_x & ~63)) / 64;
    qwc = (strip_count * 3) + 1;
    DmaPacket_WriteRetTag(&ret_tag, (u16)qwc);
    DmaPacket_WriteCntTag(&cnt_tag, (u32)qwc);
    GifPacket_PushQuad(pkt_cursor, &ret_tag, &cnt_tag);

    EnbGifTag_Pack3RegPrim(&gif_tag, 1U, strip_count, 6, 0x0EU, 0x05U, 0x05U);
    EnbGifStream_PushQuadword(quad_stream, (const EnbQuadWordBlock *)(const void *)&gif_tag);

    if (min_x < max_x) {
        u64 uv_lo = ((u64)(u32)min_y << 32);
        u64 uv_hi = ((u64)(u32)(max_y - 1) & 0xFFFFFFFFULL) << 16;
        s32 x = min_x;
        while (x < max_x) {
            s32 next_x = ((x + 64) & ~63) - 1;
            u64 uv_reg = uv_lo | uv_hi | (u64)(u32)x | ((u64)(u32)next_x << 16);
            EnbGifStream_PushRegAd(gif, 0x40, uv_reg);
            EnbQuadWriter_PushTriple(quad_writer, (u32)sub_x0, (u32)sub_y0, 0U);
            EnbQuadWriter_PushTriple(quad_writer, (u32)sub_x1, (u32)sub_y1, 0U);
            x = next_x + 1;
        }
    }
    (void)strip_x;

    cur_tex_rect = EnbScreenTexDesc_GetViewportRect(EnbDrawViewport_GetCurrentTexDesc(viewport));
    EnbQuadWordBlock_Copy((EnbQuadWordBlock *)(void *)&saved_rect, cur_tex_rect);
    {
        s32 sc_x0 = EnbRect4i_GetX0(&saved_rect);
        s32 sc_x1 = EnbRect4i_GetX1(&saved_rect) - 1;
        s32 sc_y0 = EnbRect4i_GetY0(&saved_rect);
        s32 sc_y1 = EnbRect4i_GetY1(&saved_rect) - 1;
        EnbGifStream_PushScissor1Packet(gif, EnbGsScissorReg_Pack(&scissor_reg, sc_x0, sc_x1, sc_y0, sc_y1));
    }

    saved_cam = viewport->camera;

    EnbDrawCamera_Construct(&cam);
    sceVu0UnitMatrix(cam.view_mat.m);
    cam.view_mat.m[3][0] = 0.0f;
    cam.view_mat.m[3][1] = 0.0f;
    cam.view_mat.m[3][2] = 0.0f;
    cam.view_mat.m[3][3] = 1.0f;

    env_view = (const void *)gEnbScene_DefaultEnvRootPtr->env_view;
    cam.fov_rad = env_view->cam_cfg_b4->fov_rad;
    sceVu0CopyMatrix(cam.cam_mat.m, cam.view_mat.m);
    EnbDrawCamera_BuildMatrix(&cam);
    EnbDrawViewport_ApplyCamera(viewport, &cam);

    zorder_vt = unit->zorder_table_9b0.vtable;
    zorder_vt->draw(&unit->zorder_table_9b0, viewport);

    EnbScreenTexDesc_PopCopy(&popped_desc, &viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);

    origin_raw = EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top));
    EnbVec4_CopyFromVec3(&fog_vec, origin_raw);
    EnbDrawViewport_UpdateProjVec(viewport, &fog_vec);
    EnbDrawViewport_ApplyCamera(viewport, &saved_cam);
}

/* 0x0020DF90 */
void EnbHelmetGif_PushClampReg(void *cursor_raw, const u64 *reg_val) {
    EnbGifStreamCursor *cursor = cursor_raw;

    *cursor->write_ptr++ = *reg_val;
    *cursor->write_ptr++ = 0x08ULL;
}

/* 0x0020DFC0 */
void EnbHelmetGif_PushAlphaReg(void *cursor_raw, const u64 *reg_val) {
    EnbGifStreamCursor *cursor = cursor_raw;

    *cursor->write_ptr++ = *reg_val;
    *cursor->write_ptr++ = 0x42ULL;
}

/* 0x0020DFF0 */
void EnbHelmetGif_PushTestReg(void *cursor_raw, const u64 *reg_val) {
    EnbGifStreamCursor *cursor = cursor_raw;

    *cursor->write_ptr++ = *reg_val;
    *cursor->write_ptr++ = 0x47ULL;
}

/* 0x0020E020 */
void EnbHelmetRenderUnit_SubmitRenderPass(void *unit_raw, void *viewport_raw, const void *mat_raw) {
    EnbHelmetRenderUnit *unit = unit_raw;
    EnbHelmetViewportAccess *viewport = viewport_raw;
    const EnbMat44 *in_mat = mat_raw;
    EnbMat44 cam_mat;
    const EnbHelmetEnvView *env_view;
    f32 scale;
    f32 z_off;
    f32 y_off;
    s32 row;

    if (unit->visor_obj_970 != NULL) {
        EnbSuitVisor_Render(unit->visor_obj_970, viewport);
    }
    if (unit->mesh_obj_974 != NULL) {
        EnbHelmetMesh_Render(unit->mesh_obj_974, viewport);
    }

    EnbHelmetRenderUnit_RenderVisorOverlay(unit, viewport);
    sceVu0CopyMatrix(cam_mat.m, in_mat->m);

    env_view = (const void *)gEnbScene_DefaultEnvRootPtr->env_view;
    z_off = env_view->cam_sub_24->cam_offset_z_64;
    cam_mat.m[3][0] += (in_mat->m[2][0] * z_off) + in_mat->m[3][0];
    cam_mat.m[3][1] += (in_mat->m[2][1] * z_off) + in_mat->m[3][1];
    cam_mat.m[3][2] += (in_mat->m[2][2] * z_off) + in_mat->m[3][2];

    y_off = -env_view->cam_sub_24->cam_offset_y_60;
    cam_mat.m[3][0] += (in_mat->m[1][0] * y_off) + in_mat->m[3][0];
    cam_mat.m[3][1] += (in_mat->m[1][1] * y_off) + in_mat->m[3][1];
    cam_mat.m[3][2] += (in_mat->m[1][2] * y_off) + in_mat->m[3][2];

    scale = env_view->cam_sub_24->cam_scale_68;
    for (row = 0; row < 3; row++) {
        cam_mat.m[row][0] *= scale;
        cam_mat.m[row][1] *= scale;
        cam_mat.m[row][2] *= scale;
    }

    submit_viewport_transform(viewport, &cam_mat);

    unit->sub_node_984.vtable->submit_mat(&unit->sub_node_984, &cam_mat);
    EnbModelMatrixSlot_SubmitVmdSlot((EnbModelMatrixRenderSlot *)(void *)&unit->sub_node_984, 0, viewport);
}

/* 0x0020E320 */
void EnbHelmetRenderUnit_UpdateRenderPose(void *unit_raw, void *viewport_raw) {
    EnbHelmetRenderUnit *unit = unit_raw;
    EnbMat44 rot_mat;
    EnbMat44 submit_mat;
    EnbVec4f look_dir;

    if (unit->player_owner_99c == NULL) {
        return;
    }

    sceVu0RotMatrixZ(rot_mat.m, kEnbStr_EmptySceneName, 0.0f);
    sceVu0RotMatrixX(rot_mat.m, rot_mat.m, unit->look_yaw_978);
    sceVu0RotMatrixY(rot_mat.m, rot_mat.m, unit->look_pitch_97c);

    if (unit->player_owner_99c != NULL) {
        EnbPlayerCoord_GetViewOrigin(&look_dir, unit->player_owner_99c->look_pose_af0);
        rot_mat.m[3][0] = look_dir.x;
        rot_mat.m[3][1] = look_dir.y;
        rot_mat.m[3][2] = look_dir.z;
        rot_mat.m[3][3] = 1.0f;
    }

    rot_mat.m[3][1] = unit->head_bob_980;
    sceVu0CopyMatrix(submit_mat.m, rot_mat.m);
    unit->vtable->submit_render_pass(unit, viewport_raw, &submit_mat);
}

/* 0x0020E410 */
void EnbHelmetRenderUnit_ResetHeadAngles(void *unit_raw) {
    EnbHelmetRenderUnit *unit = unit_raw;
    EnbVec4f look_dir;

    if (unit->player_owner_99c != NULL) {
        unit->look_yaw_978 = unit->player_owner_99c->look_yaw_162c;
        unit->look_pitch_97c = wrap_angle_pi(unit->player_owner_99c->look_pitch_1630);
        EnbPlayerCoord_GetViewOrigin(&look_dir, unit->player_owner_99c->look_pose_af0);
        unit->head_bob_980 = look_dir.y;
    } else {
        unit->look_yaw_978 = 0.0f;
        unit->look_pitch_97c = 0.0f;
        unit->head_bob_980 = 0.0f;
    }

    if (unit->visor_obj_970 != NULL) {
        EnbSuitVisor_SetHudHidden(unit->visor_obj_970, 1);
    }
}

/* 0x0020E560 */
void EnbHelmetRenderUnit_StepHeadBob(void *unit_raw, f32 dt) {
    EnbHelmetRenderUnit *unit = unit_raw;
    const EnbHelmetEnvView *env_view;
    const EnbHelmetEnvFadeCfg *fade_cfg;
    f32 target_yaw;
    f32 target_pitch;
    f32 wrapped_yaw_diff;
    f32 wrapped_pitch_diff;
    f32 yaw_step_in;
    f32 pitch_step_in;
    f32 min_yaw;
    f32 min_pitch;
    f32 clamped_yaw;
    f32 clamped_pitch;
    EnbVec4f look_dir_a;
    EnbVec4f look_dir_b;
    f32 bob_diff;
    f32 bob_scaled;
    f32 bob_clamped_a;
    f32 bob_clamped_b;
    const f32 *ro_min_a = (const void *)kEnbRoData_Table_817;
    const f32 *ro_max_a = (const void *)kEnbRoData_Table_818;
    const f32 *ro_min_b = (const void *)kEnbRoData_Table_819;
    const f32 *ro_max_b = (const void *)kEnbRoData_Table_820;

    if (unit->player_owner_99c == NULL) {
        return;
    }

    if (unit->visor_obj_970 != NULL) {
        EnbSuitVisor_Step(unit->visor_obj_970, dt);
    }
    if (unit->mesh_obj_974 != NULL) {
        EnbHelmetMesh_Step(unit->mesh_obj_974, dt);
    }

    env_view = (const void *)gEnbScene_DefaultEnvRootPtr->env_view;
    fade_cfg = env_view->fade_cfg_74;

    target_yaw = unit->player_owner_99c->look_yaw_162c;
    wrapped_yaw_diff = wrap_angle_pi(unit->look_yaw_978 - target_yaw);
    yaw_step_in = wrapped_yaw_diff * fade_cfg->interp_rate_50;
    min_yaw = -fade_cfg->max_yaw_step_58;
    clamped_yaw = *EnbMath_ClampF32PtrAlt(&min_yaw, &yaw_step_in, &fade_cfg->max_yaw_step_58);
    unit->look_yaw_978 = unit->player_owner_99c->look_yaw_162c + clamped_yaw;

    target_pitch = wrap_angle_pi(unit->player_owner_99c->look_pitch_1630);
    wrapped_pitch_diff = wrap_angle_pi(unit->look_pitch_97c - target_pitch);
    pitch_step_in = wrapped_pitch_diff * fade_cfg->interp_rate_50;
    min_pitch = -fade_cfg->max_pitch_step_54;
    clamped_pitch = *EnbMath_ClampF32PtrAlt(&min_pitch, &pitch_step_in, &fade_cfg->max_pitch_step_54);
    unit->look_pitch_97c = wrap_angle_pi(wrap_angle_pi(unit->player_owner_99c->look_pitch_1630) + clamped_pitch);

    EnbPlayerCoord_GetViewOrigin(&look_dir_a, unit->player_owner_99c->look_pose_af0);
    bob_diff = unit->head_bob_980 - look_dir_a.y;
    bob_clamped_a = *EnbMath_ClampF32Ptr(ro_min_a, &bob_diff, ro_max_a);
    bob_scaled = bob_clamped_a * 0.9f;

    EnbPlayerCoord_GetViewOrigin(&look_dir_b, unit->player_owner_99c->look_pose_af0);
    bob_clamped_b = *EnbMath_ClampF32Ptr(ro_min_b, &bob_scaled, ro_max_b);
    unit->head_bob_980 = look_dir_b.y + bob_clamped_b;

    EnbSceneAudioPool_Step(unit->audio_pool_9a4, dt);
}

/* 0x0020EAF0 */
void EnbGhostRenderUnit_Cleanup(void *unit) {
    EnbHelmetRenderUnit *self = unit;

    EnbRefCountedHandle_Release(self->audio_pool_9a4);
    self->model_sub_04.vtable->cleanup(&self->model_sub_04);
    self->sub_node_984.vtable->cleanup(&self->sub_node_984);

    if (self->mesh_obj_974 != NULL) {
        self->mesh_obj_974->vtable->destroy(self->mesh_obj_974, 1);
    }
    if (self->visor_obj_970 != NULL) {
        self->visor_obj_970->vtable->destroy(self->visor_obj_970, 1);
    }
    if (self->alarm_sound_handle_9a0 >= 0) {
        EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)self->alarm_sound_handle_9a0);
        self->alarm_sound_handle_9a0 = -1;
    }

    self->player_owner_99c = NULL;
    self->visor_obj_970 = NULL;
    self->mesh_obj_974 = NULL;
}

/* 0x0020EBB0 */
void EnbHelmetRenderUnit_LoadAssets(void *unit_raw, void *player_raw) {
    EnbHelmetRenderUnit *unit = unit_raw;
    EnbHelmetPlayerOwner *player = player_raw;
    EnbHelmetUnitWithFlag *unit_flag = unit_raw;
    char path_buf[0x100];
    const char *asset_path;
    void *visor_mem;
    void *mesh_mem;
    s32 init_timer;
    u32 ref_handle = 0U;

    unit->player_owner_99c = player;
    asset_path = EnbPathStatic_Format(path_buf, 1, kEnbStr_char_cha_c_c001_helmet_h);
    unit->model_sub_04.vtable->bind_or_load(&unit->model_sub_04, asset_path);
    unit->sub_node_984.vtable->bind_or_load(&unit->sub_node_984, &unit->model_sub_04);

    visor_mem = EnbMemoryArena_OpNewArray(0xA44U, (const char *)kEnbRoData_Table_2395);
    if (visor_mem != NULL) {
        visor_mem = EnbSuitVisor_Construct(visor_mem);
    }
    unit->visor_obj_970 = visor_mem;
    EnbSuitVisor_Init(unit->visor_obj_970);
    unit->visor_obj_970->visor_range_580 = 200.0f;

    init_timer = (s32)player->init_alert_15d4;
    if (init_timer < 0) {
        init_timer = 0;
    } else if (init_timer > 0x168) {
        init_timer = 0x168;
    }
    unit->visor_obj_970->alert_timer_558 = init_timer;
    EnbSuitVisor_SyncAlertTier(unit->visor_obj_970);

    mesh_mem = EnbMemoryArena_OpNewArray(0xBDCU, (const char *)kEnbRoData_Table_2396);
    if (mesh_mem != NULL) {
        mesh_mem = EnbHelmetMesh_Construct(mesh_mem);
    }
    unit->mesh_obj_974 = mesh_mem;
    EnbHelmetMesh_LoadAsset(unit->mesh_obj_974);
    EnbHelmetMesh_SetMode(unit->mesh_obj_974, 3);

    EnbHelmetRenderUnit_ResetHeadAngles(unit);

    EnbSceneRefHandle_FromSoundMgr(&ref_handle, gEnbGhost_ActiveEmitterMgr);
    EnbSceneAudioPool_Bind(unit->audio_pool_9a4, &ref_handle);
    EnbRefCountedHandle_Release(&ref_handle);

    EnbDrawZOrderTable_InitBuckets(&unit->zorder_table_9b0, 1, 100, -100.0f, 100.0f);
    *unit_flag->active_flag_9d8 = 1U;
}

/* 0x0020ED20 */
const void *EnbHelmetRenderUnit_GetTypeName(void) {
    return kEnbStr_Text_29;
}

/* 0x0020F120 */
void *EnbVisorGaugeBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = gEnbData_Table_437;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x0020F170 */
void *EnbVisorGauge_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = gEnbData_Table_438;
        obj->vtable_address = gEnbData_Table_437;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x0020F1D0 */
s32 EnbHelmetModelSub_GetPriority(const void *self_raw) {
    (void)self_raw;
    return 0x63;
}

/* 0x0020F1E0 */
const void *EnbHelmetModelSub_GetModelTag(void) {
    return kEnbStr_c_c001;
}

/* 0x0020F1F0 */
void EnbHelmetModelSub_ForwardSubmit(void *sub_raw, void *target_raw) {
    EnbHelmetSubNode *target = target_raw;

    target->vtable->submit_mat(target, sub_raw);
}

/* 0x0020F210 */
void EnbHelmetSprite_SubmitProjected(void *out_raw, void *host_raw, s32 bucket_id, const void *draw_param, const void *owner_raw, const void *pos_raw, const void *cfg_raw) {
    EnbHelmetSpriteNode *out = out_raw;
    EnbHelmetZOrderHost *host = host_raw;
    const EnbVec3f *pos = pos_raw;
    const EnbHelmetSpriteCullCfg *cfg = cfg_raw;
    EnbVec3f local_pos;
    EnbVec4f proj_pos;

    local_pos = *pos;
    if (cfg->enabled_20 == 0U) {
        return;
    }

    proj_pos.w = 1.0f;
    if (EnbHitCull_TestAndProject((void *)(uptr)cfg, &proj_pos, draw_param) == 0) {
        return;
    }

    if (gEnbWorld_DrawOrderEnabled[bucket_id] == 1U) {
        if (bucket_id != 7) {
            EnbDrawZOrderTable_EnqueueProjected(host->zorder_190, bucket_id, out, &proj_pos);
        } else if (gEnbGp_State_308 == 1U) {
            EnbDrawZOrderTable_EnqueueProjected(host->zorder_2a20, 0xF, out, &proj_pos);
        }
    }

    out->owner_handle_04 = owner_raw;
    out->pos_08 = local_pos;
    out->color_20 = cfg->color_10;
    out->w_2c = 1.0f;
}

/* 0x0020F370 */
void *EnbHelmetModelSub_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *base_ptr = (u8 *)sub_raw - 0x04;

    return EnbGhostModelBundle_Destroy(base_ptr, delete_flag);
}

/* 0x0020F380 */
void *EnbHelmetTrackSub_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *base_ptr = (u8 *)sub_raw - 0x18;

    return EnbGhostModelBundle_Destroy(base_ptr, delete_flag);
}
