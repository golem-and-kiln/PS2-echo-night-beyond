#include "movie/pss_dispatch.h"

#include <stddef.h>
#include <string.h>

#include "audio/echo_sound_sys.h"
#include "boot/file_bind_archive.h"
#include "boot/file_manager.h"
#include "boot/memory_arena_core.h"
#include "boot/memory_containers.h"
#include "core/stack_vm.h"
#include "field/ghost_dispatch.h"
#include "field/scene_mgr_stack.h"
#include "field/shortcut_voice_scene.h"
#include "field/stay_scene_dtors.h"
#include "field/world_scene_mgr.h"
#include "game_protos.h"
#include "globals.h"
#include "math/clamp_float.h"
#include "menu/menu_debug_overlay.h"
#include "menu/menu_fade_ctrl.h"
#include "menu/menu_layout_ini.h"
#include "menu/menu_render_ops.h"
#include "menu/menu_widget_style.h"
#include "menu/overlay_print_sys.h"
#include "menu/title_list_panel.h"
#include "menu/title_scroll_widget.h"
#include "menu/title_sub_scene.h"
#include "menu/title_viewport_res.h"
#include "render/draw_camera_utils.h"
#include "render/draw_core.h"
#include "render/draw_proj.h"
#include "render/draw_system_frame.h"
#include "render/ghost_shader_scenes.h"
#include "render/screen_quad.h"
#include "save/doc_script_map.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void *EnbGhostShaderBase_Destroy(void *self_raw, s16 delete_flag);
extern void EnbGhostWorldScene_RenderPass(void *draw_ctx_raw, void *viewport_raw, const void *rot_matrix_raw);
extern void EnbGhostWorldScene_StepVoiceIfActive(void *unused_raw);

static EnbPssMenuWidgetView *enb_pss_get_widget(void *array_raw, s32 idx) {
    void **slot = (void **)EnbPtrArray_IndexU32(array_raw, idx);
    if (*slot != NULL) {
        slot = (void **)EnbPtrArray_IndexU32(array_raw, idx);
        return (EnbPssMenuWidgetView *)(*slot);
    }
    return (EnbPssMenuWidgetView *)(void *)gEnbBss_Buffer_451;
}

static void enb_pss_cleanup_common(
    void *res_list_raw, u8 *stack_flag, void *bind_handle_raw) {
    EnbSceneResList_Cleanup(res_list_raw);
    if (*stack_flag != 0) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        *stack_flag = 0;
    }
    EnbFileBindHandle_Reset(bind_handle_raw);
}

static void enb_pss_copy_passcode_blank(EnbGhostShaderBaseAView *scene) {
    char *dst = scene->passcode_698;
    const char *src =
        *(const char * const *)(const void *)kEnbRoData_Table_1342;
    EnbGhostCursorView *cursor = &scene->cursor_588;

    if (src != NULL) {
        CRT__strncpy(dst, src, 7);
        EnbStr_Advance8(dst, 7)[0] = '\0';
    } else {
        EnbStr_Advance8(dst, 0)[0] = '\0';
    }
    cursor->vtable->set_slot(cursor, 0);
}

static void enb_pss_update_passcode_digits(EnbGhostShaderBaseAView *scene) {
    void *widgets = scene->viewport.res_array_7C;
    s32 i;

    for (i = 1; i < 5; i++) {
        s8 ch = (s8)scene->passcode_698[i - 1];
        EnbPssMenuWidgetView *w = enb_pss_get_widget(widgets, i);
        if (ch == 0x20) {
            w->str_70 = kEnbRoData_Table_2784;
        } else if (scene->code_mode_6BC == 1) {
            EnbMenuWidget_SetTextId(w, 0x9CE);
        } else {
            EnbMenuWidget_SetTextId(w, (s32)ch + 0x7A0);
        }
    }
}

static s32 enb_pss_step_fade_and_title(
    void *fade_raw, void *viewport_raw, f32 dt) {
    if (EnbMenuFade_StepTimer(fade_raw, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(viewport_raw, gEnbGp_State_111, dt);
        return 1;
    }
    return 0;
}

static void enb_pss_step_delayed_se(
    u8 *active_flag, f32 *timer, s32 *se_id, f32 dt) {
    if (*active_flag != 0) {
        f32 rem = *timer - dt;
        if (rem <= 0.0f) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, *se_id, 1.0f);
            *se_id = 0;
            *timer = 0.0f;
            *active_flag = 0;
        } else {
            *timer = rem;
        }
    }
}

static void enb_pss_build_rot_matrix(
    f32 (*out_mat)[4], f32 rx, f32 ry, f32 rz,
    f32 tx, f32 ty, f32 tz) {
    sceVu0RotMatrixZ(
        (void *)out_mat,
        (void *)(sptr)(const void *)kEnbStr_EmptySceneName,
        rz);
    sceVu0RotMatrixX((void *)out_mat, (void *)out_mat, rx);
    sceVu0RotMatrixY((void *)out_mat, (void *)out_mat, ry);
    out_mat[3][0] = tx;
    out_mat[3][1] = ty;
    out_mat[3][2] = tz;
    out_mat[3][3] = 1.0f;
}

static s32 enb_pss_get_doc_flag(u32 key) {
    EnbPssWorldView *world = (EnbPssWorldView *)gEnbWorld_ActiveInstance;
    EnbPssWorldDocView *doc = world->doc_holder_22F0;
    return EnbDocCore_GetKeyValueFlagAlt(doc->doc_core_04, key, 0);
}

static void enb_pss_set_slot_color_range(
    void *widgets, s32 begin_idx, s32 end_idx, u32 rgba) {
    u32 i;
    for (i = (u32)begin_idx; i < (u32)end_idx; i++) {
        enb_pss_get_widget(widgets, (s32)i)->color_14 = rgba;
    }
}

void EnbShaderCScene_ClearFlag(void *scene_raw) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    EnbDebugViewport_ResetDefaultScissor();
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 1);
    enb_pss_cleanup_common(
        &scene->viewport, &scene->link.stack_pushed_00, &scene->link.bind_handle);
}

void EnbShaderCScene_Render(void *scene_raw, void *viewport_raw) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    f32 cam_mat[4][4];
    f32 angle = 0.0f * kEnbMath_DegToRadF32;

    enb_pss_build_rot_matrix(
        cam_mat, angle, angle, angle, -4.5f, -1.62f, 2.78f);
    EnbGhostWorldScene_RenderPass(&scene->cam_aux_vtable_694, viewport_raw, cam_mat);
    EnbDebugQuad_DrawBox(&scene->viewport, viewport_raw, 1);
}

void EnbShaderCScene_StepAnim(void *scene_raw, f32 dt) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    f32 rem = scene->timer_6B8 - dt;

    if (rem >= 0.0f) {
        scene->timer_6B8 = rem;
        return;
    }

    scene->code_mode_6BC = 0;
    scene->state_ptmf_6A0 =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1347;
    enb_pss_copy_passcode_blank(scene);
    enb_pss_update_passcode_digits(scene);
    EnbMenuWidget_SetTextId(
        enb_pss_get_widget(scene->viewport.res_array_7C, 0), 0x9C4);
    scene->timer_6B8 = 0.0f;
}

void EnbShaderCScene_StepTimer(void *scene_raw, f32 dt) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    f32 rem = scene->timer_6B8 - dt;

    if (rem >= 0.0f) {
        scene->timer_6B8 = rem;
        return;
    }

    if (scene->code_mode_6BC == 0) {
        scene->code_mode_6BC = 1;
        scene->state_ptmf_6A0 =
            *(const EnbVec3f *)(const void *)kEnbRoData_Table_1346;
        enb_pss_copy_passcode_blank(scene);
        enb_pss_update_passcode_digits(scene);
        EnbMenuWidget_SetTextId(
            enb_pss_get_widget(scene->viewport.res_array_7C, 0), 0x9C6);
    } else {
        EnbGhostSceneOwnerView *owner = scene->owner_10.ptr;
        EnbGhostScene_DispatchEvent(owner->dispatch_target, 0x1564, 0);
        EnbGhostCamSub_SendCmd(scene_raw, 0);
    }
    scene->timer_6B8 = 0.0f;
}

void EnbShaderCScene_HandleInput(void *scene_raw, void *pad_raw, f32 dt) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    const EnbGhostPadPollState *pad = (const EnbGhostPadPollState *)pad_raw;
    u32 btns = pad->pressed_buttons & pad->active_mask;

    if ((btns & 0x2000U) != 0) {
        EnbGhostCamSub_SendCmd(scene_raw, 0);
        return;
    }

    if ((btns & 0x4000U) != 0) {
        s32 cur_idx = scene->list_5F8.cell_val_84;
        if (cur_idx < 0xA) {
            s32 pos = scene->cursor_588.cur_slot_08;
            if (pos != -1) {
                EnbGhostCursorView *cursor = &scene->cursor_588;
                s32 next_pos;

                scene->passcode_698[pos] = (char)(cur_idx + 0x30);
                next_pos = pos + 1;
                if (next_pos < 0) {
                    next_pos = 0;
                } else if (next_pos >= 5) {
                    next_pos = 4;
                }

                if (next_pos == 4) {
                    scene->list_5F8.col_74 = 2;
                    scene->list_5F8.row_78 = 3;
                    EnbTitleCursor_SelectCell(scene->list_5F8.cursor_grid_70, 2, 3);
                    if (scene->list_5F8.cell_val_84 != scene->list_5F8.cur_idx_08) {
                        scene->list_5F8.cur_idx_08 = cur_idx;
                        scene->list_5F8.dirty_14 = 1;
                    }
                    cursor->vtable->set_slot(cursor, -1);
                } else {
                    cursor->vtable->set_slot(cursor, next_pos);
                }
            }
            enb_pss_update_passcode_digits(scene);
        } else if (cur_idx == 0xB) {
            const char * const *code_table =
                (const char * const *)(const void *)kEnbStr_p_2;
            const char *expected = code_table[scene->code_mode_6BC];
            s32 match = 0;

            if (expected != NULL) {
                match = (strcmp(scene->passcode_698, expected) == 0);
            }
            if (match != 0) {
                EnbMenuWidget_SetTextId(
                    enb_pss_get_widget(scene->viewport.res_array_7C, 0), 0x9C5);
                scene->state_ptmf_6A0 =
                    *(const EnbVec3f *)(const void *)kEnbRoData_Table_1344;
                scene->timer_6B8 = 1.0f;
            } else {
                EnbMenuWidget_SetTextId(
                    enb_pss_get_widget(scene->viewport.res_array_7C, 0), 0x9C7);
                scene->state_ptmf_6A0 =
                    *(const EnbVec3f *)(const void *)kEnbRoData_Table_1345;
                scene->timer_6B8 = 1.0f;
            }
            return;
        } else {
            enb_pss_copy_passcode_blank(scene);
            enb_pss_update_passcode_digits(scene);
        }
    }

    EnbTitleViewport_StepUpdate(&scene->viewport, pad_raw, dt);
}

void EnbShaderCScene_Update(
    void *scene_raw, void *pad_ctrl_raw, f32 dt) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;

    EnbGhostWorldScene_StepVoiceIfActive(&scene->cam_aux_vtable_694);
    if (enb_pss_step_fade_and_title(
            scene->viewport.proj_fade_3C4, &scene->viewport, dt) == 0) {
        EnbDebugInput_PollPad(&scene->viewport.pad_510, pad_ctrl_raw, dt);
        CRT____ptmf_scall(
            scene_raw, &scene->viewport.pad_510, dt, &scene->state_ptmf_6A0);
        scene->viewport.pad_mode_50C = 0;
    }
}

void EnbShaderCScene_OnEnter(void *scene_raw) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    char path_buf1[0x110];
    char path_buf2[0x110];
    EnbVec3f pos_vec;
    u32 scope_tag = 0;
    EnbGhostTitleListSlotView *cursor_5f8;
    EnbGhostCursorView *cursor_588;
    EnbPssMenuWidgetView *w6;

    EnbMemTracker_TagPtr(
        &scope_tag, (const char *)(const void *)kEnbRoData_Table_2785);
    EnbFileBindHandle_LoadFromFs(
        &scene->link.bind_handle,
        EnbPathStatic_Format(
            path_buf1,
            2,
            *(const char * const *)(const void *)kEnbRoData_Table_1341));
    EnbStackVm_PushWord(&gEnbScene_TaskVm, scene->link.bind_handle.bind_word_14);
    scene->link.stack_pushed_00 = 1;
    EnbSceneResList_LoadFromPath(
        &scene->viewport,
        EnbPathStatic_Format(
            path_buf2,
            1,
            *(const char * const *)(const void *)kEnbRoData_Table_1340),
        0);
    if (scene->link.stack_pushed_00 != 0) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->link.stack_pushed_00 = 0;
    }

    EnbTitlePanel_SetupCursor(
        &scene->list_5F8, 0xA, 0xC, kEnbRoData_Table_1343, 3, 4, 0);
    pos_vec = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    EnbTitleWidget_BindStorage(&scene->cursor_588, scene->cursor_588.storage_50);
    EnbStreamTransferWindow_BindTarget(
        (EnbStreamTransferWindow *)&scene->cursor_588, 1, 4);
    EnbTitleWidget_SetPos(&scene->cursor_588, &pos_vec);
    scene->cursor_588.mode_38 = 0;

    EnbTitlePanel_BindChild(&scene->viewport, 0, &scene->list_5F8);
    EnbTitlePanel_BindChild(&scene->viewport, 1, &scene->cursor_588);
    cursor_5f8 = &scene->list_5F8;
    cursor_588 = &scene->cursor_588;
    cursor_5f8->vtable->set_slot(cursor_5f8, 0);
    cursor_588->vtable->set_slot(cursor_588, 0);

    EnbTitlePanel_SetMode(&scene->viewport, 0);
    EnbListCursor_SetSoundAndPos(
        &scene->list_5F8, 0, (const EnbVec3f *)(const void *)gEnbGp_State_41);

    w6 = enb_pss_get_widget(scene->viewport.res_array_7C, 6);
    w6->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    scene->slot_684.widget_08 = w6;

    EnbTitlePanel_RegisterWidget(&scene->viewport, 0, &scene->slot_684);
    scene->cursor_588.target_slot_1C = -1;
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 0);
    EnbMenuWidget_SetTextId(
        enb_pss_get_widget(scene->viewport.res_array_7C, 0), 0x9C4);
    EnbDebugViewport_UpdateFieldScissor();
    EnbMemTracker_DetachScope(&scope_tag, -1);
}

void EnbShaderCScene_RenderThunk(void *sub_raw, void *viewport_raw) {
    EnbShaderCScene_Render((u8 *)sub_raw - 4, viewport_raw);
}

void *EnbShaderCScene_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostShaderBase_Destroy((u8 *)sub_raw - 4, delete_flag);
}

void EnbShaderOsc_StepPhase(void *osc_raw) {
    EnbGhostOscView *osc = (EnbGhostOscView *)osc_raw;
    osc->cur_00 = 0.0f;
    osc->dir_04 = 1;
    osc->target_14 = 0.0f;
    osc->val_lo_18 = 0.0f;
    osc->jit_lo_1C = 0.0f;
    osc->val_hi_20 = 0.0f;
    osc->jit_hi_24 = 0.0f;
    osc->prob_28 = 0.0f;
    osc->vel_08 = 0.0f;
    osc->rate_base_0C = 0.0f;
    osc->rate_jit_10 = 0.0f;
    osc->hold_param_2C = 0.0f;
}

void EnbShaderAScene_ClearFlag(void *scene_raw) {
    EnbDebugViewport_ResetDefaultScissor();
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 1);
    EnbGhostShaderA_CleanupScene(scene_raw);
}

void EnbShaderAScene_Render(void *scene_raw, void *viewport_raw) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;
    f32 cam_mat[4][4];
    f32 rx = -26.0f * kEnbMath_DegToRadF32;
    f32 ry = -90.0f * kEnbMath_DegToRadF32;
    EnbPssMenuWidgetView *w0;
    EnbPssMenuWidgetView *w2;
    s32 bar_val;
    s32 meter_val;
    s32 bar_x;
    f32 meter_y;

    enb_pss_build_rot_matrix(cam_mat, rx, ry, 0.0f, -3.05f, -1.2f, -0.6f);
    EnbGhostWorldScene_RenderPass(&scene->cam_aux_vtable_608, viewport_raw, cam_mat);

    w0 = enb_pss_get_widget(scene->viewport.res_array_7C, 0);
    bar_val = (s32)scene->osc1_62C.cur_00;
    bar_x = (s32)((f32)w0->data_04->base_x_20 +
                  ((256.0f * (f32)bar_val) / kEnbRoData_Table_2788));
    w0->x_0C = bar_x;
    w0->y_10 = w0->data_04->base_y_24;

    meter_val = (s32)scene->osc2_65C.cur_00;
    meter_y = kEnbRoData_Table_2786 +
              (kEnbRoData_Table_2787 * ((f32)meter_val / kEnbRoData_Table_2788));
    w2 = enb_pss_get_widget(scene->viewport.res_array_7C, 2);
    w2->anim_val_34 = meter_y;
    EnbMenuWidget_SetPtmf48Mode(w2, 5);

    EnbDebugQuad_DrawBox(&scene->viewport, viewport_raw, 1);
    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_bar_d,
        300.0,
        200.0,
        (s32)scene->osc1_62C.cur_00);
    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_meter_d,
        300.0,
        250.0,
        (s32)scene->osc2_65C.cur_00);
}

void EnbShaderAScene_StepTimers(void *scene_raw, f32 dt) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;
    if ((s32)scene->osc1_62C.cur_00 == 0 &&
        (s32)scene->osc2_65C.cur_00 == 0) {
        scene->state_ptmf_60C =
            *(const EnbVec3f *)(const void *)kEnbRoData_Table_1351;
        scene->osc1_62C.cur_00 = 0.0f;
        scene->osc1_62C.dir_04 = 1;
        EnbGhostOsc_PickNextTarget(&scene->osc1_62C);
        scene->osc2_65C.cur_00 = 0.0f;
        scene->osc2_65C.dir_04 = 1;
        EnbGhostOsc_PickNextTarget(&scene->osc2_65C);
    } else {
        EnbGhostOsc_Step(&scene->osc1_62C, 1, dt);
        EnbGhostOsc_Step(&scene->osc2_65C, 1, dt);
    }
}

void EnbShaderAScene_HandleInput(void *scene_raw, void *pad_raw, f32 dt) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;
    const EnbGhostPadPollState *pad = (const EnbGhostPadPollState *)pad_raw;
    u32 btns = pad->pressed_buttons & pad->active_mask;
    u32 confirm = (btns & 0x4000U) != 0 ? 1U : 0U;

    if (confirm != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x195, 1.0f);
    }
    if (confirm != 0) {
        if (scene->osc1_62C.cur_00 > scene->osc1_62C.hold_param_2C &&
            scene->osc2_65C.cur_00 > scene->osc2_65C.hold_param_2C) {
            EnbGhostSceneOwnerView *owner = scene->owner_10.ptr;
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x196, 1.0f);
            EnbGhostScene_DispatchEvent(owner->dispatch_target, 0x15C9, 0);
            EnbGhostCamSub_SendCmd(scene_raw, 0);
        } else {
            EnbGhostOsc_ReverseRate(&scene->osc1_62C);
            EnbGhostOsc_ReverseRate(&scene->osc2_65C);
            scene->state_ptmf_60C =
                *(const EnbVec3f *)(const void *)kEnbRoData_Table_1350;
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x197, 1.0f);
        }
        return;
    }

    EnbTitleViewport_StepUpdate(&scene->viewport, pad_raw, dt);
    EnbGhostOsc_Step(&scene->osc1_62C, 0, dt);
    EnbGhostOsc_Step(&scene->osc2_65C, 0, dt);
}

void EnbShaderAScene_Update(
    void *scene_raw, void *pad_ctrl_raw, f32 dt) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;

    EnbGhostWorldScene_StepVoiceIfActive(&scene->cam_aux_vtable_608);
    enb_pss_step_delayed_se(
        &scene->se_delay_active_620,
        &scene->se_delay_timer_618,
        &scene->se_delay_id_61C,
        dt);

    if (enb_pss_step_fade_and_title(
            scene->viewport.proj_fade_3C4, &scene->viewport, dt) == 0) {
        u32 btns;
        EnbDebugInput_PollPad(&scene->viewport.pad_510, pad_ctrl_raw, dt);
        btns = scene->viewport.pad_510.pressed_buttons &
               scene->viewport.pad_510.active_mask;
        if ((btns & 0x2000U) != 0) {
            EnbGhostCamSub_SendCmd(scene_raw, 0);
        } else {
            CRT____ptmf_scall(
                scene_raw, &scene->viewport.pad_510, dt, &scene->state_ptmf_60C);
            scene->viewport.pad_mode_50C = 0;
        }
    }
}

void EnbShaderAScene_OnEnter(void *scene_raw) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;
    char path_buf1[0x110];
    char path_buf2[0x110];
    u32 scope_tag = 0;
    EnbGhostOscView *osc1 = &scene->osc1_62C;
    EnbGhostOscView *osc2 = &scene->osc2_65C;
    EnbPssMenuWidgetView *w2;

    EnbMemTracker_TagPtr(
        &scope_tag, (const char *)(const void *)kEnbRoData_Table_2798);
    EnbFileBindHandle_LoadFromFs(
        &scene->link.bind_handle,
        EnbPathStatic_Format(
            path_buf1,
            2,
            *(const char * const *)(const void *)kEnbRoData_Table_1349));
    EnbStackVm_PushWord(&gEnbScene_TaskVm, scene->link.bind_handle.bind_word_14);
    scene->link.stack_pushed_00 = 1;
    EnbSceneResList_LoadFromPath(
        &scene->viewport,
        EnbPathStatic_Format(
            path_buf2,
            1,
            *(const char * const *)(const void *)kEnbStr_p_3),
        0);
    if (scene->link.stack_pushed_00 != 0) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->link.stack_pushed_00 = 0;
    }

    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 0);
    EnbShaderOsc_StepPhase(osc1);
    EnbGhostOsc_PickNextTarget(osc1);
    EnbShaderOsc_StepPhase(osc2);
    EnbGhostOsc_PickNextTarget(osc2);

    osc1->val_lo_18 = 10.0f;
    osc1->jit_lo_1C = 7.0f;
    osc1->val_hi_20 = 92.0f;
    osc1->jit_hi_24 = 8.0f;
    osc1->prob_28 = 15.0f;
    osc1->rate_base_0C = 50.0f;
    osc1->rate_jit_10 = 5.0f;
    osc1->hold_param_2C = 60.0f;

    osc2->val_lo_18 = 13.0f;
    osc2->jit_lo_1C = 7.0f;
    osc2->val_hi_20 = 95.0f;
    osc2->jit_hi_24 = 5.0f;
    osc2->prob_28 = 30.0f;
    osc2->rate_base_0C = 240.0f;
    osc2->rate_jit_10 = 40.0f;
    osc2->hold_param_2C = 70.0f;

    EnbGhostShaderA_CreateTweakerItems(
        osc1, (const char *)(const void *)kEnbRoData_Table_2799);
    EnbGhostShaderA_CreateTweakerItems(
        osc2, (const char *)(const void *)kEnbRoData_Table_2800);

    w2 = enb_pss_get_widget(scene->viewport.res_array_7C, 2);
    EnbMenuWidget_SetPtmf48Mode(w2, 5);
    w2 = enb_pss_get_widget(scene->viewport.res_array_7C, 2);
    w2->anim_val_34 = kEnbRoData_Table_2786;
    EnbMenuWidget_SetPtmf48Mode(w2, 5);

    scene->emitter_handle_628 =
        (u32)EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x198, 1.0f);
    EnbDebugViewport_UpdateFieldScissor();
    EnbMemTracker_DetachScope(&scope_tag, -1);
}

void EnbShaderAScene_RenderThunk(void *sub_raw, void *viewport_raw) {
    EnbShaderAScene_Render((u8 *)sub_raw - 4, viewport_raw);
}

void *EnbShaderAScene_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbStayShaderAScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}

void EnbShaderBScene_ClearDone(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    EnbDrawCore_EnqueueOrderNode(
        gEnbScene_MapEnvSystemPtr, 3, &scene->secondary_vtable);
    EnbSceneMgr_DrawStack(scene_raw);
}

s32 EnbShaderBScene_ApplySelection(void *scene_raw) {
    EnbPssWorldView *world = (EnbPssWorldView *)gEnbWorld_ActiveInstance;
    EnbPssWorldDocView *doc = world->doc_holder_22F0;
    s32 val_0 = EnbDocCore_GetKeyValueFlagAlt(doc->doc_core_04, 0x2C260000U, 0);
    s32 val_1 = EnbDocCore_GetKeyValueFlagAlt(doc->doc_core_04, 0x2C260001U, 0);
    s32 play_sec;
    s32 rem;
    s32 slot;
    (void)scene_raw;

    if (val_1 == 0 || val_1 == 1) {
        return -1;
    }

    play_sec = (s32)doc->play_time_964;
    rem = 0xA - (val_0 - play_sec);
    if (rem < 0) {
        rem = 0;
    } else if (rem > 0xA) {
        rem = 0xA;
    }

    slot = (s32)(5.0f * ((f32)rem / 10.0f));
    if (slot < 0) {
        slot = 0;
    } else if (slot >= 5) {
        slot = 4;
    }

    if (val_1 == 2) {
        slot = 4 - slot;
    }

    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_status_d_playtime_d_time,
        200.0,
        100.0,
        val_1,
        play_sec,
        2);
    return slot;
}

void EnbShaderBScene_ConfirmSelection(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    s32 val_0 = enb_pss_get_doc_flag(0x2C260000U);
    s32 slot = EnbShaderBScene_ApplySelection(scene_raw);
    EnbGhostCursorView *cursor = &scene->cursor_79C;
    EnbPssMenuWidgetView *w14;

    scene->slot_80C.state_04.flag_04 = 0;
    if (val_0 == 3) {
        enb_pss_set_slot_color_range(
            scene->viewport.res_array_7C, slot + 0x20, 0x24, 0x00808080U);
    } else {
        enb_pss_set_slot_color_range(
            scene->viewport.res_array_7C, 0x1F, slot + 0x1F, 0x00808080U);
    }

    scene->fade_timer_844 = 999.0f;
    scene->active_slot_84C = slot;
    scene->state_ptmf_82C =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1371;
    cursor->vtable->set_slot(cursor, ((u32)(val_0 - 1) < 2U) ? 1 : 0);

    w14 = enb_pss_get_widget(scene->viewport.res_array_7C, 0xE);
    w14->pos_48 = *(const EnbVec3f *)(const void *)kEnbRoData_Table_1356;
}

void EnbShaderBScene_StepClose(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    s32 val_0 = enb_pss_get_doc_flag(0x2C260000U);
    EnbGhostCursorView *cursor = &scene->cursor_79C;
    EnbPssMenuWidgetView *w14;

    scene->slot_80C.state_04.flag_04 = 1;
    enb_pss_set_slot_color_range(
        scene->viewport.res_array_7C, 0x1F, 0x24, 0x00808080U);
    scene->fade_timer_844 = 0.0f;
    scene->active_slot_84C = -1;
    scene->state_ptmf_82C =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1370;
    cursor->vtable->set_slot(cursor, ((u32)(val_0 - 1) < 2U) ? 1 : 0);

    w14 = enb_pss_get_widget(scene->viewport.res_array_7C, 0xE);
    w14->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
}

void EnbShaderBScene_FinishSetup(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 1);
    scene->prompt_active_1050 = 0;
}

void EnbShaderBScene_TriggerStart(void *scene_raw) {
    EnbShaderBScene_StepClose(scene_raw);
}

void EnbShaderBScene_ClearExitFlag(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    EnbGhostScene_ClearAndReset(scene_raw);
    enb_pss_cleanup_common(
        &scene->viewport, &scene->link.stack_pushed_00, &scene->link.bind_handle);
}

void EnbShaderBScene_DrawWidgets(void *scene_raw, void *viewport_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    EnbDrawViewport *vp = (EnbDrawViewport *)viewport_raw;
    EnbScreenTexDesc saved_tex = *vp->tex_stack_top;
    EnbScreenTexDesc popped_tex;
    EnbScreenTexDesc *cur_desc;
    EnbPssMenuWidgetView *w1;
    EnbVec4f fog_vec;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    EnbGhostSubSceneView *sub_scene;

    w1 = enb_pss_get_widget(scene->viewport.res_array_7C, 1);
    x0 = w1->x_0C;
    x1 = x0 + w1->w_40;
    y0 = w1->y_10;
    y1 = y0 + w1->h_44;
    saved_tex.viewport_rect.x0 = (s32)((f32)x0 * 0.8f);
    saved_tex.viewport_rect.y0 = y0;
    saved_tex.viewport_rect.x1 = (s32)((f32)x1 * 0.8f);
    saved_tex.viewport_rect.y1 = y1;
    saved_tex.origin_pos.w = 1.0f;

    --vp->tex_stack_top;
    *vp->tex_stack_top = saved_tex;
    EnbDrawViewport_PushRenderTarget(&saved_tex, vp, 0);

    sub_scene = scene->sub_scene_1B0;
    if (sub_scene != NULL) {
        EnbDrawCamera cam;
        f32 rot_mat[4][4];

        EnbDrawCamera_Construct(&cam);
        enb_pss_build_rot_matrix(
            rot_mat,
            *(const f32 *)(const void *)kEnbRoData_Table_1363,
            *(const f32 *)(const void *)kEnbRoData_Table_1364,
            0.0f,
            *(const f32 *)(const void *)gEnbBss_Buffer_798,
            *(const f32 *)(const void *)gEnbBss_Buffer_799,
            *(const f32 *)(const void *)gEnbBss_Buffer_800);
        sceVu0CopyMatrix(cam.view_mat, rot_mat);
        EnbDrawCamera_BuildMatrix(&cam);
        EnbDrawViewport_ApplyCamera(vp, &cam);
        sub_scene->vtable->draw(sub_scene, vp);
    }

    EnbScreenTexDesc_PopCopy(&popped_tex, &vp->tex_stack_top);
    cur_desc = EnbScreenTexDescPtr_Deref(&vp->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(vp, cur_desc, 0);
    cur_desc = EnbScreenTexDescPtr_Deref(&vp->tex_stack_top);
    {
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(cur_desc);
        EnbDrawViewport_UpdateProjVec(
            vp, EnbVec4_CopyFromVec3(&fog_vec, origin_raw));
    }
}

void EnbShaderBScene_Render(void *scene_raw, void *viewport_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    EnbPssMenuWidgetView *w0;

    w0 = enb_pss_get_widget(scene->viewport.res_array_7C, 0);
    EnbMenuWidget_DrawQuadThunk(w0, viewport_raw);
    EnbDebugOverlay_BuildFrameList(viewport_raw);
    EnbShaderBScene_DrawWidgets(scene_raw, viewport_raw);
    w0 = enb_pss_get_widget(scene->viewport.res_array_7C, 0);
    EnbMenuWidget_SetPtmf48Mode(w0, 2);
    EnbDebugQuad_DrawBox(&scene->viewport, viewport_raw, 1);
}

void EnbShaderBScene_HandleMainInput(void *scene_raw, void *pad_raw) {
    const EnbGhostPadPollState *pad = (const EnbGhostPadPollState *)pad_raw;
    u32 btns = pad->pressed_buttons & pad->active_mask;
    u32 cancel = (btns & 0x2000U) != 0 ? 1U : 0U;

    EnbGhostCamView_PushAltPreset(scene_raw);
    if (cancel != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbGhostCamSub_SendCmd(scene_raw, 0);
    }
}

void EnbShaderBScene_AdvanceReveal(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    EnbGhostCamView_PushAltPreset(scene_raw);
    scene->state_ptmf_82C =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1369;
}

void EnbShaderBScene_BeginReveal(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    EnbPssMenuWidgetView *w14;

    EnbGhostCamView_PushAltPreset(scene_raw);
    scene->slot_80C.state_04.flag_04 = 0;
    w14 = enb_pss_get_widget(scene->viewport.res_array_7C, 0xE);
    w14->pos_48 = *(const EnbVec3f *)(const void *)kEnbRoData_Table_1356;
    EnbGhostScene_DispatchEvent(scene->sub_scene_1B0, 0x1578, 0);
    scene->state_ptmf_82C =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1368;
}

void EnbShaderBScene_NoopCallback(void) {
}

void EnbShaderBScene_HandlePromptInput(void *scene_raw, void *pad_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    const EnbGhostPadPollState *pad = (const EnbGhostPadPollState *)pad_raw;
    u32 btns = pad->pressed_buttons & pad->active_mask;

    if ((btns & 0x2000U) != 0) {
        EnbGhostCamSub_SendCmd(scene_raw, 0);
        return;
    }

    if ((btns & 0x4000U) != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12F, 1.0f);
        scene->state_ptmf_82C =
            *(const EnbVec3f *)(const void *)kEnbRoData_Table_1367;
        EnbGhostScene_DispatchEvent(scene->sub_scene_1B0, 0x157D, 0);
        scene->prompt_active_1050 = 1;
        EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 0);
        EnbTitleSceneMgr_OpenConfirmPrompt(&scene->prompt_854, 4);
        scene->prompt_854.prompt_param_7F4 = 0x133;
        EnbSceneMgrA_InitSubsystems(
            (EnbSceneMgrA *)scene_raw,
            (EnbSceneController *)&scene->prompt_854,
            0);
    }
}

void EnbShaderBScene_Update(
    void *scene_raw, void *pad_ctrl_raw, f32 dt) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    void *sub_scene;

    EnbGhostScene_StepCam(scene_raw, pad_ctrl_raw, dt);
    enb_pss_step_delayed_se(
        &scene->se_delay_active_840,
        &scene->se_delay_timer_838,
        &scene->se_delay_id_83C,
        dt);

    sub_scene = scene->sub_scene_1B0;
    if (sub_scene != NULL) {
        EnbWorld_StepScene(gEnbWorld_ActiveInstance, sub_scene, dt);
    }

    if (enb_pss_step_fade_and_title(
            scene->viewport.proj_fade_3C4, &scene->viewport, dt) == 0) {
        EnbDebugInput_PollPad(&scene->viewport.pad_510, pad_ctrl_raw, dt);
        if (scene->prompt_active_1050 == 0) {
            s32 slot = EnbShaderBScene_ApplySelection(scene_raw);
            s32 pad_mode;
            EnbGhostCursorView *cursor_79c = &scene->cursor_79C;

            if (slot != -1) {
                s32 val_0;
                if (slot != scene->active_slot_84C) {
                    scene->fade_timer_844 = 0.0f;
                    scene->active_slot_84C = slot;
                }
                val_0 = enb_pss_get_doc_flag(0x2C260000U);
                if (val_0 == 3 || val_0 == 2) {
                    f32 norm_t = (scene->fade_timer_844 += dt) / 0.5f;
                    f32 clamped = *EnbMath_ClampF32Ptr(
                        (const f32 *)(const void *)kEnbRoData_Table_1365,
                        &norm_t,
                        (const f32 *)(const void *)kEnbRoData_Table_1366);
                    u32 alpha = (u32)(clamped * 128.0f) & 0xFFU;
                    enb_pss_get_widget(
                        scene->viewport.res_array_7C, slot + 0x1F)->color_14 =
                        (alpha << 24) | 0x00808080U;
                }
            }

            pad_mode = scene->viewport.pad_mode_50C;
            if (pad_mode == 2) {
                EnbGhostCamSub_SendCmd(scene_raw, 0);
            } else if (pad_mode == 0) {
                CRT____ptmf_scall(
                    scene_raw, &scene->viewport.pad_510, dt, &scene->state_ptmf_82C);
            }

            if (slot == -1) {
                EnbGhostCursorView *cursor_72c = &scene->cursor_72C;
                cursor_72c->vtable->step_input(
                    cursor_72c, &scene->viewport.pad_510, 1, dt);
            }
            cursor_79c->vtable->step_input(
                cursor_79c, &scene->viewport.pad_510, 1, dt);
            scene->viewport.pad_mode_50C = 0;
        }
    }
}

void EnbShaderBScene_OnEnter(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    char path_buf1[0x110];
    char path_buf2[0x110];
    char path_buf3[0x110];
    EnbVec3f pos1;
    EnbVec3f pos2;
    f32 local_mat[4][4];
    u32 scope_tag = 0;
    EnbGhostCursorView *cursor_72c;
    EnbPssMenuWidgetView *w42;
    EnbPssMenuWidgetView *w13;
    s32 val_0;
    EnbPssWorldView *world;

    EnbMemTracker_TagPtr(
        &scope_tag, (const char *)(const void *)kEnbRoData_Table_2811);
    EnbSceneMgrA_InitSubChannels(scene_raw);

    EnbFileBindHandle_LoadFromFs(
        &scene->link.bind_handle,
        EnbPathStatic_Format(
            path_buf1,
            2,
            *(const char * const *)(const void *)kEnbRoData_Table_1362));
    EnbStackVm_PushWord(&gEnbScene_TaskVm, scene->link.bind_handle.bind_word_14);
    scene->link.stack_pushed_00 = 1;

    EnbSceneResList_LoadFromPath(
        &scene->viewport,
        EnbPathStatic_Format(
            path_buf2, 1, *(const char * const *)(const void *)kEnbStr_r),
        0);
    EnbPathStatic_Format(
        path_buf3,
        1,
        *(const char * const *)(const void *)kEnbRoData_Table_1361);
    EnbDrawViewport_ProjInit(scene->viewport.proj_fade_3C4);
    EnbMenuLayout_LoadIni(scene->viewport.proj_fade_3C4, path_buf3);

    if (scene->link.stack_pushed_00 != 0) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->link.stack_pushed_00 = 0;
    }

    EnbMenuFade_Start(scene->viewport.proj_fade_3C4, &scene->viewport, 1);
    EnbTitlePanel_SetSlotsActive(&scene->viewport, 1);

    pos1 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    EnbTitleWidget_BindStorage(&scene->cursor_72C, scene->cursor_72C.storage_50);
    EnbStreamTransferWindow_BindTarget(
        (EnbStreamTransferWindow *)&scene->cursor_72C, 4, 1);
    EnbTitleWidget_SetPos(&scene->cursor_72C, &pos1);
    scene->cursor_72C.mode_38 = 0;

    pos2 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    EnbTitleWidget_BindStorage(&scene->cursor_79C, scene->cursor_79C.storage_50);
    EnbStreamTransferWindow_BindTarget(
        (EnbStreamTransferWindow *)&scene->cursor_79C, 0xB, 2);
    EnbTitleWidget_SetPos(&scene->cursor_79C, &pos2);

    EnbTitlePanel_BindChild(&scene->viewport, 0, &scene->cursor_72C);
    scene->cursor_79C.mode_38 = 0;
    EnbTitlePanel_BindChild(&scene->viewport, 1, &scene->cursor_79C);

    cursor_72c = &scene->cursor_72C;
    cursor_72c->vtable->set_slot(cursor_72c, 0);
    EnbTitlePanel_SetMode(&scene->viewport, 0);

    w42 = enb_pss_get_widget(scene->viewport.res_array_7C, 0x2A);
    w42->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    scene->slot_80C.widget_08 = w42;

    w13 = enb_pss_get_widget(scene->viewport.res_array_7C, 0xD);
    w13->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    scene->slot_81C.widget_08 = w13;

    EnbTitlePanel_RegisterWidget(&scene->viewport, 0, &scene->slot_80C);
    EnbTitlePanel_RegisterWidget(&scene->viewport, 1, &scene->slot_81C);
    scene->cursor_79C.target_slot_1C = 1;

    val_0 = enb_pss_get_doc_flag(0x2C260000U);
    if (val_0 == 0 || val_0 == 1) {
        EnbShaderBScene_StepClose(scene_raw);
    } else {
        EnbShaderBScene_ConfirmSelection(scene_raw);
    }

    EnbGhostShaderB_CreateTweakerFolder();

    sceVu0CopyMatrix(
        local_mat, (void *)(sptr)(const void *)kEnbStr_EmptySceneName);
    local_mat[3][0] += 0.0f;
    local_mat[3][1] += -10000.0f;
    local_mat[3][2] += 0.0f;
    world = (EnbPssWorldView *)gEnbWorld_ActiveInstance;
    world->cam_slot_2230 = world->saved_cam_slot_2388;
    sceVu0CopyMatrix(world->cam_mat_2240, local_mat);

    EnbMemTracker_DetachScope(&scope_tag, -1);
}
