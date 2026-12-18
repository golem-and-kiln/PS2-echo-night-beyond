#include "field/obj_vision_player_ctrl.h"
#include "field/main_game_types.h"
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

extern void EnbRenderUnit_PostDraw(void *unit_raw, void *viewport_raw);
extern void EnbRenderUnit_CopyCamMatrix(void *out_mat, void *unit_raw);
extern void EnbWorld_SamplePadInput(void *out_input, void *world_sub);
extern u8 EnbPlayerCtrlSub_IsMenuReady(const void *ctrl_sub_raw);
extern s32 EnbPlayerCtrlSub_CanPause(void *ctrl_sub_raw);
extern void EnbPlayerCtrlSub_ClearActive(void *ctrl_sub_raw);
extern s32 EnbPlayerCtrlSub_TryOpenShortcut(void *ctrl_sub_raw, s32 slot_cmd);
extern s32 EnbPlayerCtrlSub_OpenMenuByCmd(void *ctrl_sub_raw, s32 menu_cmd, void *input_raw);
extern s32 EnbPlayerCtrlSub_OpenSaveMenu(void *ctrl_sub_raw, void *arg_raw);
extern s32 EnbPlayerCtrlSub_OpenMainMenu(void *ctrl_sub_raw, void *arg_raw);
extern s32 EnbPlayerCtrlSub_OpenPauseMenu(void *ctrl_sub_raw, void *arg_raw);
extern void EnbPlayerCtrlSub_DrawHud(void *ctrl_sub_raw, void *viewport_raw);
extern void EnbPlayerCtrlSub_Step(void *ctrl_sub_raw, void *input_raw, f32 dt);

static const void *EnbObjVision_ResolveCamSource(EnbMainGameObjVisionScene *scene) {
    const void *cam_src = NULL;

    if (scene->target_obj_14 != NULL) {
        void *target_ptr = scene->target_obj_14->vtable->get_target_ptr(scene->target_obj_14);
        if (target_ptr != NULL) {
            EnbMainGameSceneNode *target_node = scene->target_obj_14->vtable->get_target_ptr(scene->target_obj_14);
            cam_src = target_node->vtable->get_label(target_node);
        }
    }
    return (cam_src != NULL) ? cam_src : (const void *)kEnbStr_EmptySceneName;
}

static void EnbPlayerCtrl_StartFadeTransition(EnbMainGamePlayerCtrlScene *scene, s32 target_mode, u8 use_env_alpha) {
    EnbMainGameEnvView *env = (void *)gEnbScene_DefaultEnvRootPtr->env_view;
    u32 fade_rgba = 0x00010101U;

    if (use_env_alpha != 0) {
        u32 alpha_byte = (u8)(u32)(128.0f * env->fade_cfg_74->fade_alpha);
        fade_rgba |= (alpha_byte << 24);
    }
    EnbScreenFadeParams_Start(&scene->fade_28, &fade_rgba, (f32)env->fade_cfg_74->fade_frames * 0.016666668f);
    scene->mode_14 = target_mode;
    scene->sub_mode_18 = 0;
    scene->sub_word_1c = 0;
}

static u8 EnbPlayerCtrl_DecodeMenuItemCode(s32 code) {
    if (code >= 100 && code < 200) {
        s32 offset = code - 100;
        return ((u32)offset < 100U) ? (u8)(u32)offset : 0U;
    }
    if (code >= 300 && code < 400) {
        s32 offset = code - 300;
        return ((u32)offset < 100U) ? (u8)(u32)offset : 0U;
    }
    if (code >= 16000 && code < 16040) {
        return 0x54U;
    }
    if (code >= 400 && code < 500) {
        return 0x4EU;
    }
    return 0U;
}

/* 0x001E25D0 */
void EnbObjVisionScene_Reset(void *scene_raw) {
    EnbMainGameObjVisionScene *scene = scene_raw;

    scene->target_obj_14 = NULL;
}

/* 0x001E25E0 */
void EnbObjVisionScene_Draw(void *scene_raw, void *viewport_raw) {
    EnbMainGameObjVisionScene *scene = scene_raw;
    EnbDrawCamera cam;
    EnbMainGameEnvView *env;
    const void *cam_src;

    *(u8 *)kEnbRoData_Table_433 = 1;
    EnbDrawCamera_Construct(&cam);
    env = (void *)gEnbScene_DefaultEnvRootPtr->env_view;
    cam.fov_rad = env->cam_cfg_b4->fov_rad;
    cam_src = EnbObjVision_ResolveCamSource(scene);
    sceVu0CopyMatrix(&cam.view_mat, cam_src);
    EnbDrawCamera_BuildMatrix(&cam);
    EnbDrawViewport_ApplyCamera(viewport_raw, &cam);
    EnbWorld_SendMsgToActiveScene(scene->world_18, viewport_raw, &scene->base_node_10);
}

/* 0x001E26E0 */
void EnbObjVisionScene_Step(void *scene_raw, void *input_raw, f32 dt) {
    EnbMainGameObjVisionScene *scene = scene_raw;
    EnbMainGameWorldView *world;
    EnbMat44 mat_tmp;
    u32 prev_cam_word;

    (void)input_raw;
    sceVu0CopyMatrix(&mat_tmp, EnbObjVision_ResolveCamSource(scene));
    world = scene->world_18;
    prev_cam_word = world->cam_word_2388;
    sceVu0CopyMatrix(&world->cam_mat_2240, &mat_tmp);
    world->cam_word_2230 = prev_cam_word;
    EnbWorld_StepActiveVoiceScene(scene->world_18, dt);
}

/* 0x001E27C0 */
void EnbObjVisionScene_NoOp(void *scene_raw) {
    (void)scene_raw;
}

/* 0x001E27D0 */
s32 EnbPlayerCtrlScene_ResetState(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    scene->time_stopped_20 = 0;
    scene->stop_caller_74 = NULL;
    return 1;
}

/* 0x001E27E0 */
s32 EnbPlayerCtrlScene_RequestTimeStop(void *scene_raw, void *caller_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    u8 *assert_once;

    if (scene->time_stopped_20 == 0) {
        scene->time_stopped_20 = 1;
        scene->stop_caller_74 = caller_raw;
        return 1;
    }

    assert_once = (u8 *)kEnbRoData_Table_566;
    if (*assert_once != 0) {
        EnbMainGameSceneNode *new_node = caller_raw;
        const char *new_name = (new_node != NULL) ? new_node->vtable->get_label(new_node) : kEnbStr_NULL;
        const char *old_name = (scene->stop_caller_74 != NULL)
            ? scene->stop_caller_74->vtable->get_label(scene->stop_caller_74)
            : kEnbStr_NULL;
        s32 keep = EnbDebug_AssertPrompt(
            kEnbStr_EN3_MainGame_cpp,
            0x1C0,
            (const char *)kEnbRoData_Table_2257,
            old_name,
            new_name);
        *assert_once = ((u8)keep != 0) ? 1 : 0;
    }
    return 0;
}

/* 0x001E28C0 */
s32 EnbPlayerCtrlScene_ClearTimeStop(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    scene->sub_70 = NULL;
    EnbPlayerCtrlSub_ClearActive(scene->ui_ctrl_40);
    EnbPlayerCtrl_StartFadeTransition(scene, 0, 0);
    return 1;
}

/* 0x001E2940 */
s32 EnbPlayerCtrlScene_BeginFadeOutSub(void *scene_raw, void *sub_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    if (sub_raw == NULL) {
        return 0;
    }
    scene->sub_70 = sub_raw;
    EnbPlayerCtrl_StartFadeTransition(scene, 2, 1);
    return 1;
}

/* 0x001E2A20 */
s32 EnbPlayerCtrlScene_BeginFadeOutSaveMenu(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    if (EnbPlayerCtrlSub_OpenSaveMenu(scene->ui_ctrl_40, NULL) == 0) {
        return 0;
    }
    EnbPlayerCtrl_StartFadeTransition(scene, 1, 1);
    return 1;
}

/* 0x001E2B00 */
s32 EnbPlayerCtrlScene_BeginFadeOutMenuByCmd(void *scene_raw, const void *cmd_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    const s32 *cmd_words = cmd_raw;

    if (cmd_words == NULL) {
        return 0;
    }
    return EnbPlayerCtrlSub_OpenMenuByCmd(scene->ui_ctrl_40, cmd_words[0], (void *)(sptr)cmd_words[1]);
}

/* 0x001E2B40 */
s32 EnbPlayerCtrlScene_BeginFadeOutMainMenu(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    if (scene->ui_ctrl_40 == NULL || EnbPlayerCtrlSub_CanPause(scene->ui_ctrl_40) == 0) {
        return 0;
    }
    EnbPlayerCtrlSub_OpenMainMenu(scene->ui_ctrl_40, scene->ui_ctrl_40);
    return 1;
}

/* 0x001E2BA0 */
s32 EnbPlayerCtrlScene_HandlePauseRequest(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    EnbMainGameUiFlagsView *ui = scene->ui_ctrl_40;

    if (EnbPlayerCtrlSub_CanPause(ui) == 0 || ui->active_state_10 == 3) {
        EnbPlayerCtrlSub_ClearActive(scene->ui_ctrl_40);
    }
    return 1;
}

/* 0x001E2C10 */
s32 EnbPlayerCtrlScene_BeginFadeOutPauseMenu(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    if (EnbPlayerCtrlSub_OpenPauseMenu(scene->ui_ctrl_40, NULL) == 0) {
        return 0;
    }
    EnbPlayerCtrl_StartFadeTransition(scene, 1, 1);
    return 1;
}

/* 0x001E2CF0 */
void EnbPlayerCtrlScene_RenderScene(void *scene_raw, EnbDrawViewport *viewport, s32 draw_filter) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    EnbDrawViewportView *vp_view = (void *)viewport;
    EnbMainGameWorldView *world = scene->world_24;
    EnbMainGameEnvView *env;
    EnbDrawCamera cam;
    EnbMat44 unit_mat;
    EnbGifStreamCursor *gif_cursor;
    u64 alpha_reg = 0x0000008000000064ULL;
    u64 test_reg = 0x32001ULL;
    u32 ret_tag_a[2];
    u64 cnt_tag_a;
    u64 copied_test;
    u64 copied_alpha;
    EnbRect4i tex_rect;
    u8 fade_bytes[4];
    s32 vp_x0;
    s32 vp_x1;
    s32 vp_y0;
    s32 vp_y1;
    s32 tex_x0;
    s32 tex_x1;
    s32 x0;
    s32 x1;
    s32 gs_x0;
    s32 gs_x1;
    s32 gs_y0;
    s32 gs_y1;
    u64 rgbaq_buf;
    s32 strip_count;
    u32 ret_tag_b[2];
    u64 cnt_tag_b;
    EnbGifTag gif_tag;
    s32 cur_x;
    EnbQuadWordBlock scr_quad;
    u64 scissor_buf;

    *(u8 *)kEnbRoData_Table_433 = 1;
    EnbDrawCamera_Construct(&cam);
    env = (void *)gEnbScene_DefaultEnvRootPtr->env_view;
    cam.fov_rad = env->cam_cfg_b4->fov_rad;
    EnbRenderUnit_CopyCamMatrix(&unit_mat, world->render_unit_a90);
    sceVu0CopyMatrix(&cam.view_mat, &unit_mat);
    EnbDrawCamera_BuildMatrix(&cam);
    EnbDrawViewport_ApplyCamera(viewport, &cam);
    EnbWorld_SendMsgToActiveScene(scene->world_24, viewport, &scene->render_node_10);
    if (draw_filter != 0) {
        scene->field_filter_3c->vtable->on_draw_slot3(scene->field_filter_3c, viewport);
    }

    gif_cursor = vp_view->gif_cursor;
    DmaPacket_WriteRetTag(ret_tag_a, 3);
    DmaPacket_WriteCntTag(&cnt_tag_a, 3);
    GifPacket_PushQuad((void *)gif_cursor, ret_tag_a, &cnt_tag_a);
    EnbGifStream_PushAdTag(gif_cursor, 1, 2);
    EnbPlayerCtrlScene_PushTestReg(gif_cursor, EnbGsTestReg_Copy(&copied_test, &test_reg));
    EnbPlayerCtrlScene_PushAlphaReg(gif_cursor, EnbGsAlphaReg_Copy(&copied_alpha, &alpha_reg));

    tex_rect = vp_view->tex_stack_top->viewport_rect;
    fade_bytes[0] = 0;
    fade_bytes[1] = 0;
    fade_bytes[2] = 0;
    fade_bytes[3] = 0;
    tex_x0 = EnbRect4i_GetX0(&tex_rect);
    vp_x0 = EnbRect4i_GetX0(EnbDrawViewport_GetCurrentViewportRect(viewport));
    x0 = *EnbMath_MaxS32Ptr(&vp_x0, &tex_x0);
    tex_x1 = EnbRect4i_GetX1(&tex_rect);
    vp_x1 = EnbRect4i_GetX1(EnbDrawViewport_GetCurrentViewportRect(viewport));
    x1 = *EnbMath_MinS32Ptr(&vp_x1, &tex_x1);
    vp_y0 = EnbRect4i_GetY0(EnbDrawViewport_GetCurrentViewportRect(viewport));
    vp_y1 = EnbRect4i_GetY1(EnbDrawViewport_GetCurrentViewportRect(viewport));

    gs_x0 = EnbGs_PixelToSubpixel(vp_view->gs_offset_x + EnbRect4i_GetX0(&tex_rect));
    gs_x1 = EnbGs_PixelToSubpixel(vp_view->gs_offset_x + EnbRect4i_GetX1(&tex_rect));
    gs_y0 = EnbGs_PixelToSubpixel(vp_view->gs_offset_y + EnbRect4i_GetY0(&tex_rect));
    gs_y1 = EnbGs_PixelToSubpixel(vp_view->gs_offset_y + EnbRect4i_GetY1(&tex_rect));
    EnbGifStream_PushRgbaqPacket(
        gif_cursor,
        EnbGsRgbaqReg_Pack(&rgbaq_buf, fade_bytes[0], fade_bytes[1], fade_bytes[2], fade_bytes[3], 0));

    strip_count = (((x1 + 0x3F) & ~0x3F) - (x0 & ~0x3F)) / 64;
    DmaPacket_WriteRetTag(ret_tag_b, (u16)(strip_count * 3 + 1));
    DmaPacket_WriteCntTag(&cnt_tag_b, (u32)(strip_count * 3 + 1));
    GifPacket_PushQuad((void *)gif_cursor, ret_tag_b, &cnt_tag_b);
    EnbGifTag_Pack3RegPrim(&gif_tag, 1, strip_count, (fade_bytes[3] < 0x80U) ? 0x46 : 6, 0xE, 5, 5);
    EnbGifStream_PushQuadword((void *)gif_cursor, (const void *)&gif_tag);

    for (cur_x = x0; cur_x < x1;) {
        s32 end_x = ((cur_x + 0x40) & ~0x3F) - 1;
        u64 scissor_bits = ((u64)(u32)cur_x)
            | (((u64)(u32)end_x & 0xFFFFULL) << 16)
            | (((u64)(u32)vp_y0) << 32)
            | (((u64)(u32)(vp_y1 - 1)) << 48);
        EnbGifStream_PushRegAd(gif_cursor, 0x40, scissor_bits);
        EnbQuadWriter_PushTriple((void *)gif_cursor, (u32)gs_x0, (u32)gs_y0, 0);
        EnbQuadWriter_PushTriple((void *)gif_cursor, (u32)gs_x1, (u32)gs_y1, 0);
        cur_x = end_x + 1;
    }

    EnbQuadWordBlock_Copy(&scr_quad, EnbScreenTexDesc_GetViewportRect(EnbDrawViewport_GetCurrentTexDesc(viewport)));
    EnbGifStream_PushScissor1Packet(
        gif_cursor,
        EnbGsScissorReg_Pack(
            &scissor_buf,
            EnbRect4i_GetX0(&scr_quad),
            EnbRect4i_GetX1(&scr_quad) - 1,
            EnbRect4i_GetY0(&scr_quad),
            EnbRect4i_GetY1(&scr_quad) - 1));

    EnbScreenFade_DrawFullQuad(&scene->fade_28, viewport);
    EnbRenderUnit_PostDraw(world->render_unit_a90, viewport);
    if (scene->sub_70 != NULL) {
        scene->sub_70->vtable->on_draw_slotb(scene->sub_70, viewport);
    }
    if (gEnbDebug_VisorVisible != 0) {
        EnbMainGameSceneNode *visor = (void *)&world->visor_vtable_16a0;
        visor->vtable->on_draw_slot6(visor, viewport);
    }
    EnbPlayerCtrlSub_DrawHud(scene->ui_ctrl_40, viewport);
}

/* 0x001E3200 */
void EnbPlayerCtrlScene_PushAlphaReg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *write_ptr = cursor->write_ptr;

    *write_ptr = *reg_val;
    cursor->write_ptr = write_ptr + 1;
    write_ptr = cursor->write_ptr;
    *write_ptr = 0x42ULL;
    cursor->write_ptr = write_ptr + 1;
}

/* 0x001E3230 */
void EnbPlayerCtrlScene_PushTestReg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *write_ptr = cursor->write_ptr;

    *write_ptr = *reg_val;
    cursor->write_ptr = write_ptr + 1;
    write_ptr = cursor->write_ptr;
    *write_ptr = 0x47ULL;
    cursor->write_ptr = write_ptr + 1;
}

/* 0x001E3260 */
s32 EnbPlayerCtrlScene_PollMenuInput(void *scene_raw, const void *input_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    const EnbMainGameUiFlagsView *input = input_raw;
    EnbMainGameWorldView *world;
    u32 buttons = input->ctrl_buttons_04;

    if ((buttons & 0x20U) != 0U) {
        if (EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x404, 0) != 0) {
            return 1;
        }
    }
    if ((buttons & 0x10U) != 0U) {
        if (EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x515, 0) != 0) {
            return 1;
        }
    }
    if ((buttons & 0x08U) != 0U) {
        if (EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x516, 0) != 0) {
            return 1;
        }
    }
    if ((buttons & 0x01U) != 0U) {
        world = scene->world_24;
        if (world->event_target_2140 != NULL) {
            if (world->event_target_2140->vtable->handle_msg(world->event_target_2140, 0x63, 0x004E0001, 0, 0) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x001E3390 */
void EnbPlayerCtrlScene_StepFadeOutPause(void *scene_raw, void *input_raw, f32 dt) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    const EnbMainGameUiFlagsView *input = input_raw;
    s32 sub_mode = scene->sub_mode_18;

    if (sub_mode == 0) {
        s32 code = scene->sub_70->vtable->get_drama_state(scene->sub_70);
        u8 item_id = EnbPlayerCtrl_DecodeMenuItemCode(code);

        EnbPlayerCtrlSub_TryOpenShortcut(scene->ui_ctrl_40, (s32)item_id + 0x64);
        scene->sub_mode_18 += 1;
    } else if (sub_mode == 1) {
        if ((input->ctrl_buttons_04 & 0x2000U) != 0U) {
            scene->sub_mode_18 += 1;
            scene->sub_70->vtable->handle_msg(scene->sub_70, 0, 0x05020000, 0, 0);
        } else if (EnbPlayerCtrlSub_IsMenuReady(scene->ui_ctrl_40) != 0 && (input->ctrl_buttons_04 & 0x4000U) != 0U) {
            s32 code;
            u8 item_id;

            scene->sub_mode_18 += 1;
            code = scene->sub_70->vtable->get_drama_state(scene->sub_70);
            item_id = EnbPlayerCtrl_DecodeMenuItemCode(code);
            EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50B, item_id);
            scene->sub_70->vtable->handle_msg(scene->sub_70, 0, 0x05010000, 0, 0);
        }
    } else {
        EnbMainGameStepDtNode *sub_step = (void *)scene->sub_70;
        sub_step->vtable->on_step(sub_step, dt);
    }
}

/* 0x001E3660 */
void EnbPlayerCtrlScene_StepFadeOutMenu(void *scene_raw, const void *input_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    const EnbMainGameUiFlagsView *input = input_raw;

    if (EnbPlayerCtrlSub_IsMenuReady(scene->ui_ctrl_40) == 0) {
        return;
    }
    if ((input->ctrl_buttons_04 & 0xF000U) == 0U) {
        return;
    }
    EnbPlayerCtrlSub_ClearActive(scene->ui_ctrl_40);
    EnbPlayerCtrl_StartFadeTransition(scene, 0, 0);
}

/* 0x001E3710 */
void EnbPlayerCtrlScene_StepActive(void *scene_raw, void *input_raw, f32 dt) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    (void)input_raw;
    if (scene->time_stopped_20 != 0) {
        if (scene->stop_caller_74 != NULL) {
            scene->stop_caller_74->vtable->on_step(scene->stop_caller_74);
        }
        return;
    }
    if (scene->wait_frames_44 > 0) {
        scene->wait_frames_44 -= 1;
    } else {
        u8 pad_buf[0x20];
        EnbWorld_SamplePadInput(pad_buf, (u8 *)scene->world_24 + 0x10);
        if (EnbPlayerCtrlScene_PollMenuInput(scene, pad_buf) != 0) {
            scene->wait_frames_44 = 3;
        }
    }
    EnbWorld_StepActiveVoiceScene(scene->world_24, dt);
}

/* 0x001E37D0 */
void EnbPlayerCtrlScene_Exit(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    EnbScreenImage_Reset(&scene->screen_img_4c);
    gEnbBss_Buffer_349 = 0;
}

/* 0x001E3800 */
void EnbPlayerCtrlScene_Draw(void *scene_raw, EnbDrawViewport *viewport) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    s32 phase = scene->step_phase_48;

    if (phase == 0) {
        EnbPlayerCtrlScene_RenderScene(scene, viewport, 1);
    } else if (phase == 1) {
        EnbPlayerCtrlScene_RenderScene(scene, viewport, 0);
        scene->step_phase_48 += 1;
    } else if (phase == 2) {
        EnbMainGameMapEnvView *env_sys = (void *)gEnbScene_MapEnvSystemPtr;
        env_sys->capture_img_378 = &scene->screen_img_4c;
        EnbPlayerCtrlScene_RenderScene(scene, viewport, 0);
        scene->step_phase_48 += 1;
    } else if (phase == 3) {
        EnbMainGameSceneNode *img_node = (void *)&scene->screen_img_4c;
        img_node->vtable->on_draw_slot3(img_node, viewport);
    } else {
        EnbPlayerCtrlScene_RenderScene(scene, viewport, 1);
    }
}

/* 0x001E38B0 */
void EnbPlayerCtrlScene_Step(void *scene_raw, void *input_raw, f32 dt) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    if (scene->step_phase_48 == 0) {
        EnbMainGameWorldView *world;
        EnbMainGameSpawnPose pose;

        if (scene->mode_14 == 0) {
            EnbPlayerCtrlScene_StepActive(scene, input_raw, dt);
        } else if (scene->mode_14 == 1) {
            EnbPlayerCtrlScene_StepFadeOutMenu(scene, input_raw);
        } else if (scene->mode_14 == 2) {
            EnbPlayerCtrlScene_StepFadeOutPause(scene, input_raw, dt);
        }
        EnbPlayerCtrlSub_Step(scene->ui_ctrl_40, input_raw, dt);
        world = scene->world_24;
        EnbWorldSceneMgr_GetSpawnPose(&pose, (u8 *)world + 0x10);
        world->cam_word_2230 = pose.tag;
        sceVu0CopyMatrix(&world->cam_mat_2240, &pose.mat);
    }
    EnbScreenFadeParams_Advance(&scene->fade_28, dt);
}

/* 0x001E39F0 */
void EnbPlayerCtrlScene_Enter(void *scene_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;
    u32 fade_rgba = 0x00010101U;
    EnbHeapScopeGuard heap_guard;

    gEnbBss_Buffer_349 = 1;
    *(s32 *)kEnbRoData_Table_522 = -1;
    *(s32 *)kEnbRoData_Table_523 = -1;
    EnbPlayerCtrlSub_ClearActive(scene->ui_ctrl_40);
    EnbScreenFadeParams_Start(&scene->fade_28, &fade_rgba, 0.0f);
    EnbHeapScopeGuard_Init(&heap_guard, 1, 1);
    scene->step_phase_48 = 0;
    scene->time_stopped_20 = 0;
    scene->stop_caller_74 = NULL;
    EnbScreenImage_Resize(&scene->screen_img_4c, 0x200, 0x1C0);
    EnbHeapScopeGuard_Destroy(&heap_guard, -1);
}

/* 0x001E3A90 */
void *EnbPlayerCtrlScene_Construct(void *scene_raw, void *world_raw, void *ui_ctrl_raw) {
    EnbMainGamePlayerCtrlScene *scene = scene_raw;

    EnbRenderChainBinding_Init((void *)scene, 0x6106);
    scene->vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_376;
    scene->sub_vtable_04 = gEnbData_Table_377;
    scene->render_node_10.vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_378;
    scene->world_24 = world_raw;
    EnbScreenFadeParams_Reset(&scene->fade_28);
    scene->ui_ctrl_40 = ui_ctrl_raw;
    EnbScreenImage_MarkInvalid(&scene->screen_img_4c);
    scene->screen_img_4c.vtable = kEnbDrawTargetSub_Vtable;
    scene->mode_14 = 0;
    scene->sub_mode_18 = 0;
    scene->sub_word_1c = 0;
    scene->field_filter_3c = NULL;
    scene->sub_70 = NULL;
    scene->stop_caller_74 = NULL;
    scene->time_stopped_20 = 0;
    scene->wait_frames_44 = 0;
    scene->step_phase_48 = 0;
    return scene;
}
