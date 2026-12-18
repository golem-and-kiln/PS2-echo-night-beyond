#include "menu/drama_view_scene.h"
#include "menu/polyg_scene_ctrl.h"
#include "camera/camera_label_script.h"
#include "game_protos.h"
#include "globals.h"
#include "boot/file_bind_archive.h"
#include "boot/memory_arena_core.h"
#include "boot/memory_containers.h"
#include "core/echo3_app_init.h"
#include "field/ghost_scene_dispatch.h"
#include "field/scene_destructors.h"
#include "field/world_destructors.h"
#include "menu/menu_debug_overlay.h"
#include "menu/movie_player_scene.h"
#include "menu/title_viewport_res.h"
#include "render/draw_camera_utils.h"
#include "render/render_bindings.h"
#include "render/screen_filter_fx.h"
#include "render/screen_flare_fx.h"
#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbWorldSoundCore_ReleaseGhostAll(void *core, s32 ghost_id);
extern s32 EnbWorldSoundCore_LoadGhostVoices(void *core, s32 ghost_id);

static void enb_drama_init_cam_matrix(f32 *dst_mat) {
    f32 work_mat[16];
    f32 yaw_rad = -135.0f * kEnbMath_DegToRadF32;

    sceVu0UnitMatrix(work_mat);
    sceVu0RotMatrixY(work_mat, work_mat, yaw_rad);
    work_mat[12] = 2.5f;
    work_mat[13] = -1.0f;
    work_mat[14] = 2.5f;
    work_mat[15] = 1.0f;
    sceVu0CopyMatrix(dst_mat, work_mat);
}

static void enb_drama_copy_str32(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x1F);
        *((u8 *)Crt_InternalHelper_091(dst, 0x1F)) = 0;
    } else {
        *((u8 *)Crt_InternalHelper_091(dst, 0)) = 0;
    }
}

static void enb_drama_clear_fmg_and_sound(EnbDramaView *view, const char *scene_name) {
    *((u8 *)Crt_InternalHelper_091(view->scene_label, 0)) = 0;
    EnbFmgTextBank_Construct(view->fmg_bank);
    EnbCamera_ActivateFade(view->camera_label);
    EnbWorldSoundCore_ReleaseGhostAll(view->sound_core, view->cutscene_idx);
    EnbWorldSoundChannel_Cleanup(view->sound_core);
    if (scene_name != NULL) {
        enb_drama_copy_str32(view->scene_label, scene_name);
    }
}

static void enb_drama_release_cap_and_voice(EnbDramaView *view) {
    view->audio_sub.vtable->cleanup(&view->audio_sub);
    EnbOwnedMemBuf_Clear(&view->cap_buf);
    if (view->voice_handle >= 0) {
        EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)view->voice_handle);
        view->voice_handle = -1;
    }
    view->bind_arg_dec = 0;
    view->cap_active_state = 0;
}

/* 0x00228090 */
void EnbDramaView_DispatchSceneCmd(void *view_raw, const void *cmd_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;
    const EnbDramaCmdParam *cmd = (const EnbDramaCmdParam *)cmd_raw;
    EnbDramaSlotEntry *slot = NULL;
    s32 i;

    for (i = 0; i < view->slot_array.count; i++) {
        if (cmd->scene_id == view->slot_array.items[i].scene_id) {
            slot = &view->slot_array.items[i];
            break;
        }
    }

    if (slot != NULL && slot->wrap_obj != NULL) {
        gEnbBss_Buffer_586++;
        slot->wrap_obj->vtable->dispatch_cmd(slot->wrap_obj, cmd->param_10, cmd->param_04);
    }
}

/* 0x00228150 */
void EnbDramaView_DestroySlotArray(void *view_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;

    if (view->slot_array.owned != 0) {
        CRT____destroy_new_array(view->slot_array.items, EnbBaseSceneWrap_Destroy);
        view->slot_array.owned = 0;
    }
    view->slot_array.items = NULL;
    view->slot_array.count = 0;
}

/* 0x002281A0 */
void EnbDramaView_BindSceneSlots(void *view_raw, const void *unused_arg, s32 count, const void *entries_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;
    const EnbDramaBindEntry *entries = (const EnbDramaBindEntry *)entries_raw;
    s32 i;

    (void)unused_arg;
    EnbDramaView_AllocSceneSlotArray(&view->slot_array, count, (const char *)kEnbRoData_Table_2506);

    for (i = 0; i < count; i++) {
        void *obj = NULL;
        if (view->env_scene_20 != NULL) {
            obj = EnbScene_FindObjectByName(view->env_scene_20, entries[i].obj_name);
        }
        if (obj != NULL) {
            const EnbDramaSlotWrapObj *wrap_src = (const EnbDramaSlotWrapObj *)obj;
            EnbDramaSlotEntry *dst = &view->slot_array.items[i];
            dst->wrap_obj = (EnbDramaSlotWrapObj *)wrap_src->vtable->get_wrap_obj(obj);
            enb_drama_copy_str32(dst->name, entries[i].obj_name);
            dst->scene_id = entries[i].scene_id;
        }
    }
}

/* 0x002282B0 */
s32 EnbDramaView_AllocSceneSlotArray(void *slot_arr_raw, s32 count, const char *fmt, ...) {
    EnbDramaSlotArray *arr = (EnbDramaSlotArray *)slot_arr_raw;
    va_list ap;

    va_start(ap, fmt);
    if (arr->owned != 0) {
        CRT____destroy_new_array(arr->items, EnbBaseSceneWrap_Destroy);
        arr->owned = 0;
    }
    arr->items = NULL;
    arr->count = 0;

    if (count > 0) {
        char tag_buf[0x20];
        void *mem;

        enb_drama_copy_str32(tag_buf, kEnbStr_Empty);
        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 0x20, fmt, ap);
            *((u8 *)Crt_InternalHelper_091(tag_buf, 0x1F)) = 0;
        } else {
            *((u8 *)Crt_InternalHelper_091(tag_buf, 0)) = 0;
        }
        mem = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbDramaSlotEntry) + 0x10), tag_buf);
        arr->items = (EnbDramaSlotEntry *)CRT____construct_new_array(
            mem, EnbDramaSlotEntry_Construct, EnbBaseSceneWrap_Destroy, (s32)sizeof(EnbDramaSlotEntry), count);
        arr->count = count;
        arr->owned = 1;
    }

    va_end(ap);
    return arr->items != NULL;
}

/* 0x00228420 */
void *EnbDramaSlotEntry_Construct(void *slot_raw) {
    EnbDramaSlotEntry *slot = (EnbDramaSlotEntry *)slot_raw;

    slot->vtable = gEnbData_Table_358;
    enb_drama_copy_str32(slot->name, kEnbStr_Empty);
    slot->wrap_obj = NULL;
    *((u8 *)Crt_InternalHelper_091(slot->name, 0)) = 0;
    return slot;
}

/* 0x002284C0 */
void EnbDramaView_OnVtableSlot13Noop(void) {
}

/* 0x002284D0 */
void EnbDramaView_OnVtableSlot12Noop(void) {
}

/* 0x002284E0 */
void EnbDramaView_ResetView(void *view_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;

    view->elapsed_sec_28 = 0.0f;
    view->paused_2c = 0;
    EnbPolygEmitter_BuildScene(view->polyg_emitter);
    view->audio_sub.vtable->reset(&view->audio_sub, 0, 0);
    view->scene_timer_idx = -1;
    enb_drama_init_cam_matrix(view->cam_matrix);
    EnbDrawCamera_BuildMatrix(view->draw_camera);
}

/* 0x002285A0 */
void EnbDramaView_ExitScene(void *view_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;

    if (view->env_scene_20 != NULL) {
        EnbGhostScene_SetActive(view->env_scene_20, 0);
    }
    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
    EnbWorldSoundCore_StopAll(view->sound_core, 0.0f);
    EnbTitleSceneMgr_CleanupSub(view);
}

/* 0x00228600 */
void EnbDramaView_Render(void *view_raw, void *viewport_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;
    const EnbDramaViewportTexView *vp_tex = (const EnbDramaViewportTexView *)viewport_raw;
    const u8 *const *scene_table = (const u8 *const *)gEnbGp_State_55;
    u32 shifted = (u32)(view->cutscene_type - 6);
    u8 filter_flag = 1;

    *((u8 *)kEnbRoData_Table_433) = 1;
    if (shifted < 0x1CU && ((1U << shifted) & 0x08000401U) != 0U) {
        filter_flag = 0;
    }
    *((u8 *)kEnbRoData_Table_1216) = filter_flag;

    if (view->movie_state >= 0) {
        EnbMovieTex_RenderOverlay(&view->movie_player_vtbl_placeholder, viewport_raw);
    } else if (view->env_scene_20 != NULL) {
        EnbDrawViewport_ApplyCamera((EnbDrawViewport *)viewport_raw, (const EnbDrawCamera *)view->draw_camera);
        EnbGhostScene_Render(view->env_scene_20, viewport_raw, &view->state_1c);
    }

    *((u8 *)kEnbRoData_Table_1216) = 1;

    if (view->screen_filter != NULL) {
        const EnbScreenTexDesc *tex = vp_tex->tex_stack_top;
        view->screen_filter->rect_x0 = (f32)tex->viewport_rect.x0;
        view->screen_filter->rect_y0 = (f32)tex->viewport_rect.y0;
        view->screen_filter->rect_x1 = (f32)tex->viewport_rect.x1;
        view->screen_filter->rect_y1 = (f32)tex->viewport_rect.y1;
        view->screen_filter->vtable->render(view->screen_filter, viewport_raw);
    }

    if (view->screen_flare != NULL) {
        view->screen_flare->vtable->render(view->screen_flare, viewport_raw);
    }

    if (view->ghost_flare != NULL) {
        EnbGhostFlare_Render(view->ghost_flare, (EnbDrawViewport *)viewport_raw);
    }

    if ((*scene_table)[view->cutscene_type * 0x34 + 1] != 0) {
        const EnbDramaCoreEnvView *env_root = (const EnbDramaCoreEnvView *)gEnbScene_DefaultEnvRootPtr;
        const EnbDramaCoreEnvSubView *env_sub = (const EnbDramaCoreEnvSubView *)env_root->env_sub_04;
        const u8 *rgb = env_sub->filter_rgb;
        u32 out_res = 0;

        EnbGhostFilter_DrawNoiseOverlay(
            &out_res, viewport_raw, &vp_tex->tex_stack_top->viewport_rect, rgb[2], rgb[0], rgb[1]);
    }

    if ((vp_tex->tex_stack_top->viewport_rect.y1 - vp_tex->tex_stack_top->viewport_rect.y0) == 0x1C0
        && gEnbDraw_VideoFieldMode == 0) {
        EnbDramaMapEnvView *map_env = (EnbDramaMapEnvView *)(void *)gEnbScene_MapEnvSystemPtr;
        map_env->hud_filter_flag = 1;
    }

    EnbTitleDoc_DrawSubtitle(view->camera_label, viewport_raw);
    if (view->pad_ctrl_active != 0) {
        EnbDebugQuad_DrawBox(view->pad_viewport, viewport_raw, 1);
    }
    gEnbBss_Buffer_586 = 0;
}

/* 0x00228820 */
void EnbDramaView_StepPlayback(void *view_raw, void *pad_input_raw, f32 dt) {
    EnbDramaView *view = (EnbDramaView *)view_raw;
    const EnbDramaPadPollInput *pad_input = (const EnbDramaPadPollInput *)pad_input_raw;

    EnbGhostScene_StepDispatchFixed(view->env_scene_20, dt);
    if (view->paused_2c == 0 && view->movie_active_25e1 == 0) {
        EnbDrawTargetPool_ClearFlags((EnbDrawTargetPool *)view->env_scene_20->draw_target_pool);
        view->elapsed_sec_28 += dt;
        EnbPolygEmitter_StepAll(view->polyg_emitter);
        view->env_scene_20->stepped_flag = 1;
    }

    EnbPolygSceneWork_StepKeyframes(&view->bind_arg_dec, dt);
    EnbCamera_StepFadeAndUpdate(view->camera_label, &view->cam_fade_cb_ctx, dt);
    EnbWorldSoundCore_Update(view->sound_core, dt);

    if (view->pad_ctrl_active != 0) {
        if ((s8)gEnbGp_State_31 == 0) {
            EnbPadSpriteCfg_Construct((EnbSpriteDrawConfig *)gEnbGp_State_30);
            if (gEnbPad_DefaultSpriteCfgInit == 0) {
                EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
                gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
                Crt_InternalHelper_103(&gEnbPad_DefaultSpriteCfg, EnbPadDefaultSprite_Destroy, gEnbBss_Buffer_606);
                gEnbPad_DefaultSpriteCfgInit = 1;
            }
            EnbPadSpriteCtrl_AttachSprite(
                (EnbSpriteDrawConfig *)gEnbGp_State_30, &gEnbPad_DefaultSpriteCfg, 0, 0);
            Crt_InternalHelper_103(gEnbGp_State_30, EnbPadSpriteCfg_BaseDestroy, gEnbBss_Buffer_605);
            gEnbGp_State_31 = 1;
        }
        EnbTitleViewport_PollAndStep(view->pad_viewport, dt);
    }

    if (view->screen_filter != NULL) {
        EnbScreenFilter_Step(view->screen_filter, dt);
    }

    if (view->screen_flare != NULL) {
        EnbScreenFadeParams_Advance((EnbScreenFadeParams *)view->screen_flare, dt);
        EnbScalarTimer_Advance((EnbScalarTimerState *)view->screen_flare->aux_vtable, dt);
    }

    EnbEchoSoundSys_SetListenerMatrix(gEnbEcho3_AppInstancePtr, view->cam_matrix);

    if (view->movie_active_25e1 != 0) {
        EnbGhostCamSub_SendCmd(view, 1);
    } else if (view->paused_2c == 0 && (view->trigger_mask_24 & pad_input->pressed_buttons) != 0U) {
        view->paused_2c = 1;
        view->vtable->on_trigger(view);
        EnbGhostCamSub_SendCmd(view, 0);
    }
}

/* 0x00228A70 */
void EnbDramaView_EnterScene(void *view_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;

    EnbDramaView_ResetView(view);
    if (view->env_scene_20 != NULL) {
        EnbGhostScene_SetActive(view->env_scene_20, 1);
    }
}

/* 0x00228AB0 */
void EnbTitleSceneMgr_CleanupSub(void *mgr_raw) {
    EnbDramaView *view = (EnbDramaView *)mgr_raw;

    EnbDramaView_DestroySlotArray(view);
    EnbOwnedMemBuf_Clear(&view->polyg_buf);
    EnbOwnedMemBuf_Clear(&view->pgb_buf);
    enb_drama_release_cap_and_voice(view);
    view->bind_arg_dec = 0;
    enb_drama_clear_fmg_and_sound(view, NULL);
    EnbSceneResList_Cleanup(view->pad_viewport);
    view->pad_ctrl_active = 0;

    if (view->ghost_flare != NULL) {
        EnbDramaScreenFlare *gf = (EnbDramaScreenFlare *)view->ghost_flare;
        gf->vtable->destroy(gf, 1);
    }
    if (view->screen_flare != NULL) {
        EnbDramaScreenFlare *flare = view->screen_flare;
        flare->aux_vtable = kEnbDrawBase_Vtable;
        flare->vtable = (const EnbDramaScreenFlareVtable *)kEnbDrawBase_Vtable;
        EnbMemoryArena_DeleteArray(flare);
    }
    if (view->screen_filter != NULL) {
        view->screen_filter->vtable->destroy(view->screen_filter, 1);
    }

    view->env_scene_20 = NULL;
    view->trigger_mask_24 = 0;
    view->elapsed_sec_28 = 0.0f;
    sceVu0CopyMatrix(view->cam_matrix, kEnbStr_EmptySceneName);
    EnbDrawCamera_BuildMatrix(view->draw_camera);
    view->paused_2c = 0;
    view->screen_filter = NULL;
    view->screen_flare = NULL;
    view->cutscene_type = -1;
}

/* 0x00228C60 */
s32 EnbDramaView_LoadCutsceneAssets(void *view_raw, const void *entry_raw, s32 scene_idx, s32 flags) {
    EnbDramaView *view = (EnbDramaView *)view_raw;
    const EnbDramaCutsceneEntry *entry = (const EnbDramaCutsceneEntry *)entry_raw;
    const u8 *const *scene_table = (const u8 *const *)gEnbGp_State_55;
    s32 cutscene_type;
    const char *scene_name;
    char pgb_path[0x80];
    char cam_path[0x80];
    char fmg_path[0x80];
    char cap_path[0x80];
    EnbFileSystemObj *fs_obj;

    EnbTitleSceneMgr_CleanupSub(view);
    cutscene_type = (s32)entry->cutscene_type;
    scene_name = entry->scene_name;
    view->cutscene_type = cutscene_type;
    view->env_scene_20 = (EnbDramaEnvSceneView *)(sptr)scene_idx;
    view->trigger_mask_24 = (u32)flags;

    if (cutscene_type == 0 || (*scene_table)[cutscene_type * 0x34 + 1] != 0) {
        void *filter_mem;
        if (gEnbMemoryArena_Initialized == 0) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_607);
            gEnbMemoryArena_Initialized = 1;
        }
        filter_mem = EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena, 0, 0xDB0, (const char *)kEnbRoData_Table_2507);
        if (filter_mem != NULL) {
            filter_mem = EnbScreenFilter_Construct(filter_mem);
        }
        view->screen_filter = (EnbDramaScreenFilter *)filter_mem;
        EnbScreenFilter_Init(view->screen_filter, (void *)(uptr)kEnbRoData_Table_974);
    }

    if (cutscene_type == 0xE) {
        u32 init_rgba = (1U << 31) | 0x010101U;
        u32 post_rgba = (1U << 31) | 0x010101U;
        EnbDramaScreenFlare *flare = (EnbDramaScreenFlare *)EnbMemoryArena_OpNewArray(
            0x34U, (const char *)kEnbRoData_Table_2508);
        if (flare != NULL) {
            flare->vtable = (const EnbDramaScreenFlareVtable *)kEnbScreenQuadPass_Vtable;
            EnbScreenFadeParams_Reset((EnbScreenFadeParams *)flare);
            EnbGhostFlare_Construct((EnbGhostFlareState *)&flare->aux_vtable);
            EnbScreenFadeParams_SetImmediate(flare, &init_rgba);
        }
        view->screen_flare = flare;
        EnbScreenFadeParams_SetImmediate(view->screen_flare, &post_rgba);
    }

    EnbPathStatic_Format(pgb_path, 8, kEnbStr_s_s_pgb, scene_name, scene_name);
    fs_obj = *gEnbFileSystem_ActivePtr;
    if (fs_obj->vtable->load_file(fs_obj, &view->pgb_buf, pgb_path, 1) == 0) {
        return 0;
    }

    CRT__strncpy(cam_path, kEnbStr_EmptyName128, 0x7F);
    *((u8 *)EnbStr_Advance128(cam_path, 0x7F)) = 0;
    EnbDramaView_FormatScenePath(cam_path, kEnbStr_menu_polyg_02d_polyg_02d, cutscene_type, cutscene_type);
    EnbSceneCamFile_Load(&view->cam_file_vtable, cam_path);

    enb_drama_clear_fmg_and_sound(view, scene_name);
    view->cutscene_idx = cutscene_type;
    view->scene_timer_idx = -1;

    EnbPathStatic_Format(fmg_path, 8, kEnbStr_s_s_fmg, scene_name, scene_name);
    EnbFmgTextBank_Load(view->fmg_bank, fmg_path, NULL);
    EnbWorldSoundCore_Init(view->sound_core, 0x40);
    EnbWorldSoundCore_LoadGhostVoices(view->sound_core, cutscene_type);

    enb_drama_release_cap_and_voice(view);
    EnbPathStatic_Format(cap_path, 8, kEnbStr_s_main_cap, scene_name);
    view->bind_arg_dec = scene_idx;
    fs_obj = *gEnbFileSystem_ActivePtr;
    fs_obj->vtable->load_file(fs_obj, &view->cap_buf, cap_path, 0);
    view->audio_sub.vtable->load_cap(&view->audio_sub, view->cap_buf.data);

    EnbOwnedMemBuf_Realloc(&view->polyg_buf, 0x40000);
    EnbMoviePlayer_OpenTrack(view->polyg_emitter, &view->polyg_buf, view->render_slot);
    EnbMoviePlayer_LoadTrack(view->polyg_emitter, &view->pgb_buf);
    EnbTitleVoiceBank_LoadFlashTextures(&view->movie_player_vtbl_placeholder, scene_name, 6);
    enb_drama_init_cam_matrix(view->cam_matrix);
    EnbDrawCamera_BuildMatrix(view->draw_camera);
    return 1;
}

/* 0x002290C0 */
char *EnbDramaView_FormatScenePath(char *dst, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(dst, 0x80, fmt, ap);
        *((u8 *)EnbStr_Advance128(dst, 0x7F)) = 0;
    } else {
        *((u8 *)EnbStr_Advance128(dst, 0)) = 0;
    }
    va_end(ap);
    return dst;
}

/* 0x00229170 */
s32 EnbDramaView_LoadCutscene(void *view_raw, const void *entry_raw, s32 scene_idx, s32 flags) {
    u8 scope_tag[4];
    u8 heap_guard[0x0C];
    s32 ok;

    EnbMemTracker_TagPtr(scope_tag, (const char *)kEnbRoData_Table_2509);
    EnbHeapScopeGuard_Init((EnbHeapScopeGuard *)(void *)heap_guard, 1, 1);
    ok = EnbDramaView_LoadCutsceneAssets(view_raw, entry_raw, scene_idx, flags) & 0xFF;
    EnbHeapScopeGuard_Destroy((EnbHeapScopeGuard *)(void *)heap_guard, -1);
    EnbMemTracker_DetachScope(scope_tag, -1);
    return ok;
}

/* 0x00229210 */
void *EnbDramaView_InitWork(void *view_raw) {
    EnbDramaView *view = (EnbDramaView *)view_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)view, 0x6107U);
    EnbTitleRenderSlot_Construct(view->render_slot);
    view->vtable = (const EnbDramaViewVtable *)gEnbData_Table_493;
    view->sub_vtable_04 = gEnbData_Table_494;
    view->state_1c = (s32)(sptr)gEnbData_Table_496;
    EnbDrawCamera_Construct(view->draw_camera);
    EnbTitleDocument_Construct(view->camera_label);
    view->cam_label_ptr = view->camera_label;
    view->movie_player_ptr = &view->movie_player_vtbl_placeholder;
    view->audio_sub.vtable = (const EnbDramaAudioCbVtable *)kEnbGhostSoundRef_Vtable;
    view->audio_sub.vtable->cleanup(&view->audio_sub);
    view->voice_handle = -1;
    EnbApp_SetMiBaseVtable(&view->cam_file_vtable);
    view->cam_file_vtable = gEnbData_Table_148;
    EnbTitleViewport_Construct(view->pad_viewport);
    EnbCamera_ResetFlag(&view->cam_file_vtable);
    view->movie_state = -1;
    EnbMoviePlayer_InitVtable(view->polyg_emitter);
    EnbFileMgrHandle_Init(view->scene_link_cur_261c);
    EnbGhostEffectSub_AppendItem(view->scene_link_cur, view);
    view->ghost_flare = NULL;
    view->env_scene_20 = NULL;
    view->trigger_mask_24 = 0;
    view->elapsed_sec_28 = 0.0f;
    sceVu0CopyMatrix(view->cam_matrix, kEnbStr_EmptySceneName);
    EnbDrawCamera_BuildMatrix(view->draw_camera);
    view->paused_2c = 0;
    view->screen_filter = NULL;
    view->screen_flare = NULL;
    view->cutscene_type = -1;
    return view;
}

/* 0x00229450 */
void *EnbTitleSceneBase_Destroy(void *obj_raw, s16 delete_flag) {
    EnbDramaViewSiblingBase *obj = (EnbDramaViewSiblingBase *)obj_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_497;
        obj->sub_vtable_04 = gEnbData_Table_498;
        *((u8 *)Crt_InternalHelper_091(obj->scene_label, 0)) = 0;
        EnbFmgTextBank_Construct(obj->fmg_body);
        EnbCamera_ActivateFade(obj->camera_label);
        EnbWorldSoundCore_ReleaseGhostAll(obj->sound_core, obj->cutscene_idx);
        EnbWorldSoundChannel_Cleanup(obj->sound_core);
        obj->fmg_vtable = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)(void *)&obj->fmg_vtable);
        EnbWorldSoundChannel_Cleanup(obj->sound_core);
        EnbAudioEmitterHolder_Destroy(obj->emitter_holder, -1);
        EnbVoiceBankSlot_Destroy(obj->voice_slot, -1);
        EnbGhostTrailSlot_Destroy(obj->trail_slot, -1);
        obj->vtable = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00229560 */
void *EnbTitleViewport_Construct(void *vp_raw) {
    EnbDramaTitleViewport *vp = (EnbDramaTitleViewport *)vp_raw;

    vp->vtable = kEnbSceneLinkCursor_Vtable;
    vp->sub_vtable_04 = kEnbSceneLinkCursor_Vtable;
    vp->mem_buf_04_data = 0;
    vp->mem_buf_04_size = 0;
    vp->mem_buf_04_owned = 0;
    EnbGhostWorldNodeBase_Clear(vp);
    vp->vtable = gEnbData_Table_146;
    vp->entries_54_data = 0;
    vp->entries_54_capacity = 0;
    vp->entries_54_owned = 0;
    vp->cursor_vtable = kEnbSceneLinkCursor_Vtable;
    vp->mem_buf_60_data = 0;
    vp->mem_buf_60_size = 0;
    vp->mem_buf_60_owned = 0;
    vp->node_state_word = 0;
    vp->entries_70_data = 0;
    vp->entries_70_capacity = 0;
    vp->entries_70_owned = 0;
    vp->slots_vtable = kEnbInlineByteStream_Vtable;
    vp->slots_ptr = vp->slots_buf;
    vp->slots_count = 0;
    vp->slots_cap = 0x40;
    vp->proj_vtable = gEnbData_Table_145;
    vp->proj_3d0 = kEnbSceneLinkCursor_Vtable;
    vp->proj_3d4 = 0;
    vp->proj_3d8 = 0;
    vp->proj_3dc = 0;
    vp->proj_3e0 = 0;
    vp->proj_3e4 = 0;
    vp->proj_3e8 = 0;
    vp->proj_3ec = 0;
    vp->proj_3f0 = 0;
    vp->proj_3c8 = 0;
    vp->proj_3cc = 0;
    EnbDrawViewport_ProjInit(&vp->proj_vtable);
    EnbDebugRect_Reset(vp->debug_rect);
    EnbDrawViewport_Construct(vp);
    return vp;
}

/* 0x002296A0 */
const void *EnbDramaView_GetTitleTextEntry(void) {
    return kEnbRoData_Table_2502;
}
