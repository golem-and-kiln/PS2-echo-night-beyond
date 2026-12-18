#include "menu/polyg_scene_ctrl.h"
#include "camera/camera_label_script.h"
#include "game_protos.h"
#include "globals.h"
#include "boot/file_bind_archive.h"
#include "boot/memory_arena_core.h"
#include "core/echo3_app_init.h"
#include "core/fixed_string.h"
#include "field/ghost_scene_dispatch.h"
#include "field/ghost_subsystems.h"
#include "field/ghost_vtable_stubs.h"
#include "field/scene_obj_vm_dispatch.h"
#include "field/world_destructors.h"
#include "field/world_scene_mgr.h"
#include "math/scalar_utils.h"
#include "render/monitor_subwindow_draw.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbWorldSoundCore_ReleaseGhostAll(void *core, s32 ghost_id);

static void enb_polyg_copy_str32(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x1F);
        *((u8 *)Crt_InternalHelper_091(dst, 0x1F)) = 0;
    } else {
        *((u8 *)Crt_InternalHelper_091(dst, 0)) = 0;
    }
}

static void enb_polyg_copy_ptmf_table(u8 *const *dst_slots, const u32 *const *src_tables, s32 count) {
    s32 i;
    for (i = 0; i < count; i++) {
        u32 *dst = (u32 *)dst_slots[i];
        const u32 *src = src_tables[i];
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
    }
}

/* 0x002296B0 */
void EnbTitleDocument_OnVoiceStep(void *cb_ctx_raw) {
    const EnbPolygVoiceStepCtx *ctx = (const EnbPolygVoiceStepCtx *)cb_ctx_raw;
    EnbPolygTitleDocument *doc = ctx->doc;
    const void *entry = NULL;

    doc->voice_seq++;
    if (doc->voice_dir_count > 0) {
        EnbResourceDirectory_Lookup(&entry, doc->voice_dir, doc->voice_seq);
    }
    if (entry != NULL) {
        char vag_name[0x10];
        EnbCamera_SetActiveLabel(doc->camera_label, (const char *)entry);
        EnbWorld_FormatSoundBankName(vag_name, kEnbStr_PG_02d_03d_vpk, doc->cutscene_idx, doc->voice_seq);
        EnbWorldSoundCore_PlayPositional(doc->sound_core, vag_name, NULL, 1, 1);
    }
}

/* 0x00229760 */
void EnbPolygSceneWork_PostGhostMsg(void *work_raw, void *unused_cmd, void *msg_param) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;
    (void)unused_cmd;
    EnbGhostEffectSub_Broadcast((u8 *)work + 0x38, NULL, 0x6115U, msg_param);
}

/* 0x00229780 */
void EnbPolygSceneWork_StartFogFade(void *work_raw, void *unused_cmd, const void *arg_raw) {
    const EnbPolygFadeArg *arg = (const EnbPolygFadeArg *)arg_raw;
    EnbPolygMapEnvFadeView *map_env = (EnbPolygMapEnvFadeView *)(void *)gEnbScene_MapEnvSystemPtr;
    u32 rgba = (1U << 31) | ((u32)arg->b << 16) | ((u32)arg->g << 8) | (u32)arg->r;

    (void)work_raw;
    (void)unused_cmd;
    EnbScreenFadeParams_Start(map_env->fade_params, &rgba, arg->duration);
}

/* 0x002297E0 */
void EnbPolygSceneWork_StartWhiteFade(void *work_raw, void *unused_cmd, const void *arg_raw) {
    const EnbPolygFadeArg *arg = (const EnbPolygFadeArg *)arg_raw;
    EnbPolygMapEnvFadeView *map_env = (EnbPolygMapEnvFadeView *)(void *)gEnbScene_MapEnvSystemPtr;
    u32 rgba = 0x00010101U;

    (void)work_raw;
    (void)unused_cmd;
    EnbScreenFadeParams_Start(map_env->fade_params, &rgba, arg->duration);
}

/* 0x00229820 */
void EnbPolygSceneWork_SelectEntityByIdx(void *work_raw, void *unused_cmd, const void *arg_raw) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;
    const EnbPolygSelectIdxArg *arg = (const EnbPolygSelectIdxArg *)arg_raw;
    s32 idx = arg->index;

    (void)unused_cmd;
    if (idx >= 0) {
        EnbPolygEntityListHead *list = work->entity_list_08;
        if ((u32)idx < (u32)list->count) {
            list->selected_idx = idx;
        } else if (*((const u8 *)kEnbRoData_Table_977) != 0) {
            s32 ok = EnbDebug_AssertPrompt(
                kEnbStr_EN3_PolygScene_cpp, 0x1A6, (const char *)kEnbRoData_Table_2510);
            *((u8 *)kEnbRoData_Table_977) = (u8)((ok & 0xFF) == 1);
        }
    } else {
        work->entity_list_08->selected_idx = -1;
    }
}

/* 0x002298B0 */
void EnbPolygSceneWork_ToggleEntity(void *work_raw, void *unused_cmd, const void *arg_raw) {
    const EnbPolygToggleEntityArg *arg = (const EnbPolygToggleEntityArg *)arg_raw;

    (void)work_raw;
    (void)unused_cmd;
    if (arg != NULL) {
        EnbPolygActorObj *actor = (EnbPolygActorObj *)EnbWorld_FindEntityById(
            gEnbWorld_ActiveInstance, (s32)(sptr)arg->entity_name);
        if (actor != NULL) {
            void *wrap_obj = actor->vtable->get_wrap_obj(actor);
            if (wrap_obj != NULL) {
                EnbPolygActorObj *wrap = (EnbPolygActorObj *)wrap_obj;
                wrap->vtable->set_visible(wrap, arg->active != 0U);
                return;
            }
        }
        if (*((const u8 *)kEnbRoData_Table_995) != 0) {
            s32 ok = EnbDebug_AssertPrompt(
                kEnbStr_EN3_PolygScene_cpp, 0x31C, (const char *)kEnbRoData_Table_2511, arg->entity_name);
            *((u8 *)kEnbRoData_Table_995) = (u8)((ok & 0xFF) == 1);
        }
    }
}

/* 0x00229990 */
void EnbPolygSceneWork_TriggerStream(void *work_raw, void *unused_cmd, const void *arg_raw) {
    const EnbPolygStreamCmdArg *arg = (const EnbPolygStreamCmdArg *)arg_raw;

    (void)work_raw;
    (void)unused_cmd;
    if (arg != NULL) {
        EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 1.5f);
        if (arg->active != 0U && arg->slot_idx >= 0 && arg->slot_idx < 0x21) {
            EnbEchoSoundSys_TriggerStreamSlot(
                gEnbEcho3_AppInstancePtr, arg->slot_idx, arg->trigger != 0U);
        }
    }
}

/* 0x00229A00 */
void EnbPolygSceneWork_SetFogDensity(void *work_raw, void *unused_cmd, const void *arg_raw) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;
    const EnbPolygFogDensityArg *arg = (const EnbPolygFogDensityArg *)arg_raw;

    (void)unused_cmd;
    if (arg != NULL) {
        EnbGhostScene_SetFogDensity(work->env_scene_00, arg->flag, arg->duration);
    }
}

/* 0x00229A30 */
void EnbPolygSceneWork_SetObjectFlags(void *work_raw, void *unused_cmd, const void *arg_raw) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;
    const EnbPolygObjectFlagArg *arg = (const EnbPolygObjectFlagArg *)arg_raw;

    (void)unused_cmd;
    if (arg != NULL && work->env_scene_00 != NULL) {
        char obj_name[0x10];
        void *obj;

        CRT__strncpy(obj_name, kEnbStr_ReverbDefaultEmpty, 0xF);
        *((u8 *)EnbStr_AdvanceBytes(obj_name, 0xF)) = 0;
        EnbString_Format(obj_name, kEnbStr_c_e_03d_3, arg->suffix_id);
        obj = EnbScene_FindObjectByName(work->env_scene_00, obj_name);
        if (obj != NULL) {
            EnbGhostActor_OnSpawnOrUpdateFlag(obj, 0x51B, arg->flag_val);
        } else if (*((const u8 *)kEnbRoData_Table_994) != 0) {
            s32 ok = EnbDebug_AssertPrompt(
                kEnbStr_EN3_PolygScene_cpp, 0x2CD, (const char *)kEnbRoData_Table_2512, obj_name);
            *((u8 *)kEnbRoData_Table_994) = (u8)((ok & 0xFF) == 1);
        }
    }
}

/* 0x00229B30 */
void EnbPolygSceneWork_StopEmitter(void *work_raw) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;

    if (work->stream_handle_34 >= 0) {
        EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)work->stream_handle_34);
        work->stream_handle_34 = -1;
    }
}

/* 0x00229B70 */
void EnbPolygSceneWork_DispatchCommand(void *work_raw, const void *cmd_raw) {
    const EnbPolygSceneCmdPacket *cmd = (const EnbPolygSceneCmdPacket *)cmd_raw;
    static const u32 *const src_tables[12] = {
        kEnbRoData_Table_982, kEnbRoData_Table_983, kEnbRoData_Table_984, kEnbRoData_Table_985,
        kEnbRoData_Table_986, kEnbRoData_Table_987, kEnbRoData_Table_988, kEnbRoData_Table_989,
        kEnbRoData_Table_990, kEnbRoData_Table_991, kEnbRoData_Table_992, kEnbRoData_Table_993
    };
    u8 *const dst_slots[12] = {
        gEnbBss_Buffer_592, gEnbBss_Buffer_593, gEnbBss_Buffer_594, gEnbBss_Buffer_595,
        gEnbBss_Buffer_596, gEnbBss_Buffer_597, gEnbBss_Buffer_598, gEnbBss_Buffer_599,
        gEnbBss_Buffer_600, gEnbBss_Buffer_601, gEnbBss_Buffer_602, gEnbBss_Buffer_603
    };

    if ((s8)gEnbBss_Buffer_604 == 0) {
        enb_polyg_copy_ptmf_table(dst_slots, src_tables, 12);
        gEnbBss_Buffer_604 = 1;
    }

    if (cmd->cmd_id < 0x0CU) {
        CRT____ptmf_scall(work_raw, cmd_raw, cmd->payload, dst_slots[cmd->cmd_id]);
    }
}

/* 0x00229E00 */
void EnbPolygSceneWork_Noop(void) {
}

/* 0x00229E10 */
void EnbPolygSceneWork_PlaySound(void *work_raw, const void *arg_raw) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;
    const EnbPolygVoiceCmdArg *arg = (const EnbPolygVoiceCmdArg *)arg_raw;
    s32 handle;

    if (work->cur_pad_0c != NULL && arg->spatial_flag == 0U) {
        handle = EnbEchoSoundSys_PlayEntrySpatial(
            gEnbEcho3_AppInstancePtr, arg->sound_id, &work->cur_pad_0c->pos_50, 1.0f);
    } else {
        handle = EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, arg->sound_id, 1.0f);
    }

    if (handle >= 0) {
        const EnbPolygSoundBankEntry *entry = (const EnbPolygSoundBankEntry *)
            EnbEchoSoundSys_LookupBankEntry(gEnbEcho3_AppInstancePtr, arg->sound_id);
        if (entry != NULL && entry->stream_flag_06 == 1U) {
            work->stream_handle_34 = handle;
        }
    }
}

/* 0x00229EF0 */
void EnbPolygSceneWork_DispatchVoiceCmd(void *work_raw, const void *cmd_raw) {
    const EnbPolygVoiceCmdArg *cmd = (const EnbPolygVoiceCmdArg *)cmd_raw;
    static const u32 *const src_tables[4] = {
        kEnbRoData_Table_978, kEnbRoData_Table_979, kEnbRoData_Table_980, kEnbRoData_Table_981
    };
    u8 *const dst_slots[4] = {
        gEnbBss_Buffer_587, gEnbBss_Buffer_588, gEnbBss_Buffer_589, gEnbBss_Buffer_590
    };

    if ((s8)gEnbBss_Buffer_591 == 0) {
        enb_polyg_copy_ptmf_table(dst_slots, src_tables, 4);
        gEnbBss_Buffer_591 = 1;
    }

    if (cmd->cmd_id < 4U) {
        CRT____ptmf_scall(work_raw, cmd_raw, cmd->cmd_id, dst_slots[cmd->cmd_id]);
    }
}

/* 0x00229FE0 */
void EnbPolygSceneWork_VoiceNoop(void) {
}

/* 0x00229FF0 */
void EnbTitleSceneWork_StepA(void *obj) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)obj;

    EnbPolygSceneWork_FlushKeyframesByFlag(work, 0xFA);
    if (work->stream_handle_34 >= 0) {
        EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)work->stream_handle_34);
        work->stream_handle_34 = -1;
    }
}

static void enb_polyg_eval_voice_stack(EnbPolygSceneWork *work, EnbPolygSoundEvalStack *eval_ctx, u8 mode_flag) {
    EnbSceneObjKeyframeIter iter;

    eval_ctx->time_cur_0c = 0.0f;
    eval_ctx->loop_mode_10 = mode_flag;
    eval_ctx->stop_on_end_11 = 0;
    if (eval_ctx->sound_slot_04 == NULL || eval_ctx->time_cur_0c < 0.0f) {
        return;
    }

    EnbGhostSound_QueryKeyframes((EnbGhostSoundEvalCursor *)(void *)&iter, (EnbGhostSoundSlot *)eval_ctx, eval_ctx->loop_mode_10, 1.0f);
    while (EnbSceneObjNode_GetTimerFlag(&iter) == 0) {
        const u8 *const *ptr = EnbSceneObjNode_GetTimerPtr(&iter);
        EnbPolygSceneWork_DispatchVoiceCmd(work, (const void *)(sptr)(*(const u32 *)(const void *)ptr));
        if (eval_ctx->time_cur_0c < 0.0f) {
            break;
        }
        EnbSceneObjNode_SetTimerFlag(&iter);
    }

    if (EnbSceneObjNode_ResetTimerNoop(&iter) != 0) {
        eval_ctx->time_cur_0c = (eval_ctx->stop_on_end_11 != 0) ? 0.0f : -1.0f;
    } else {
        eval_ctx->time_cur_0c += 1.0f;
    }
    EnbGhostActor_DestroyArrayNode(&iter, -1);
}

/* 0x0022A040 */
void EnbTitleSceneWork_StepB(void *obj, void *pad_input, void *draw_ctx) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)obj;
    const EnbPolygVoicePadArg *pad = (const EnbPolygVoicePadArg *)draw_ctx;
    EnbPolygSoundEvalStack eval_ctx;

    work->cur_pad_0c = pad_input;
    eval_ctx.vtable = kEnbGhostSoundRef_Vtable;
    eval_ctx.sound_slot_04 = work->sound_slot_14;
    eval_ctx.sound_mode_08 = work->sound_mode_18;
    eval_ctx.time_cur_0c = work->time_cur_1c;
    eval_ctx.loop_mode_10 = work->loop_mode_20;
    eval_ctx.stop_on_end_11 = work->stop_on_end_21;

    enb_polyg_eval_voice_stack(work, &eval_ctx, (u8)pad->pad_flag);
    work->cur_pad_0c = NULL;
}

/* 0x0022A1D0 */
void EnbPolygSceneWork_FlushKeyframesByFlag(void *work_raw, s32 pad_flag) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;
    EnbPolygSoundEvalStack eval_ctx;

    eval_ctx.vtable = kEnbGhostSoundRef_Vtable;
    eval_ctx.sound_slot_04 = work->sound_slot_14;
    eval_ctx.sound_mode_08 = work->sound_mode_18;
    eval_ctx.time_cur_0c = work->time_cur_1c;
    eval_ctx.loop_mode_10 = work->loop_mode_20;
    eval_ctx.stop_on_end_11 = work->stop_on_end_21;

    enb_polyg_eval_voice_stack(work, &eval_ctx, (u8)pad_flag);
}

/* 0x0022A360 */
void EnbPolygSceneWork_StepKeyframes(void *work_raw, f32 dt) {
    EnbPolygSceneWork *work = (EnbPolygSceneWork *)work_raw;
    EnbSceneObjKeyframeIter iter;
    f32 step_frames;

    if (work->sound_slot_14 == NULL || work->time_cur_1c < 0.0f) {
        return;
    }

    step_frames = 60.0f * dt;
    EnbGhostSound_QueryKeyframes(
        (EnbGhostSoundEvalCursor *)(void *)&iter,
        (EnbGhostSoundSlot *)&work->sound_eval_vtable,
        work->loop_mode_20,
        step_frames);
    while (EnbSceneObjNode_GetTimerFlag(&iter) == 0) {
        const u8 *const *ptr = EnbSceneObjNode_GetTimerPtr(&iter);
        EnbPolygSceneWork_DispatchVoiceCmd(work, (const void *)(sptr)(*(const u32 *)(const void *)ptr));
        if (work->time_cur_1c < 0.0f) {
            break;
        }
        EnbSceneObjNode_SetTimerFlag(&iter);
    }

    if (EnbSceneObjNode_ResetTimerNoop(&iter) != 0) {
        work->time_cur_1c = (work->stop_on_end_21 != 0) ? 0.0f : -1.0f;
    } else {
        work->time_cur_1c += step_frames;
    }
    EnbGhostActor_DestroyArrayNode(&iter, -1);
}

/* 0x0022A490 */
void EnbMovieTex_RenderOverlay(void *tex_bank_raw, void *viewport_raw) {
    EnbPolygMovieTexBank *bank = (EnbPolygMovieTexBank *)tex_bank_raw;
    const EnbPolygViewportOverlayView *vp = (const EnbPolygViewportOverlayView *)viewport_raw;
    EnbSceneResourceEntry *entry = EnbSceneResourceDatabase_GetEntry(&bank->res_db, (u32)bank->tex_index);

    if (entry != NULL) {
        EnbRect4i dst_rect;
        EnbRect4i src_uv;
        s32 diff_x;
        s32 diff_y;
        s32 pad_x;
        s32 pad_y;
        u32 rgba_word = 0x80808080U;
        u32 rgba_copy = 0U;
        const void *uv_min;
        const void *uv_max;

        EnbDrawViewport_UploadAndBindTex(
            (EnbDrawViewport *)viewport_raw, (const EnbDrawTexBinding *)entry);
        dst_rect = vp->tex_stack_top->viewport_rect;

        src_uv.x0 = 0;
        src_uv.y0 = 0;
        src_uv.x1 = (s32)(1U << ((u32)(entry->tex0_reg >> 26) & 0xFU));
        src_uv.y1 = (s32)(1U << ((u32)(entry->tex0_reg >> 30) & 0xFU));

        diff_y = (src_uv.y1 - src_uv.y0) - (dst_rect.y1 - dst_rect.y0);
        diff_y = diff_y / 2;
        pad_y = *EnbMath_MaxS32Ptr((const s32 *)(const void *)kEnbRoData_Table_976, &diff_y);

        diff_x = (src_uv.x1 - src_uv.x0) - (dst_rect.x1 - dst_rect.x0);
        diff_x = diff_x / 2;
        pad_x = *EnbMath_MaxS32Ptr((const s32 *)(const void *)kEnbRoData_Table_975, &diff_x);

        src_uv.x0 += pad_x;
        src_uv.y0 += pad_y;
        src_uv.x1 -= pad_x;
        src_uv.y1 -= pad_y;

        uv_min = EnbMonitorRect_GetMinCorner(&src_uv);
        uv_max = EnbMonitorRect_GetMaxCorner(&src_uv);
        EnbWordValue_Assign(&rgba_copy, &rgba_word);
        EnbMonitorQuad_EmitClipped(viewport_raw, &dst_rect, uv_min, uv_max, &rgba_copy, 0x7FFFU);
    }
}

/* 0x0022A660 */
void EnbTitleVoiceBank_Cleanup(void *bank_raw) {
    EnbPolygVoiceBank *bank = (EnbPolygVoiceBank *)bank_raw;

    EnbTextureBank_Clear(&bank->tex_bank);
    bank->state_04 = -1;
}

/* 0x0022A690 */
s32 EnbTitleVoiceBank_LoadFlashTextures(void *bank_raw, const char *scene_name, s32 count) {
    EnbPolygVoiceBank *bank = (EnbPolygVoiceBank *)bank_raw;
    u8 heap_guard[0x0C];
    EnbPolygFsObj *fs;
    u32 vram_bytes;
    s32 tbp_base;
    s32 i;
    char tm2_path[0x100];

    EnbHeapScopeGuard_Init((EnbHeapScopeGuard *)(void *)heap_guard, 2, 1);
    fs = (EnbPolygFsObj *)(*gEnbFileSystem_ActivePtr);
    vram_bytes = EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
    vram_bytes += EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U) * 2U;
    vram_bytes += EnbGs_CalcColorBufferSize(0x140U, 0xE0U, 0U);
    vram_bytes += EnbGs_CalcDepthBufferSize(0x140U, 0x100U, 0x3AU);

    EnbTextureBank_ResetAndAlloc(&bank->tex_bank, count);
    if (count > 0) {
        tbp_base = ((s32)vram_bytes + 0xFF) / 256;
        for (i = 0; i < count; i++) {
            EnbPathStatic_Format(tm2_path, 1, kEnbStr_polyg_s_flash_02d_tm2, scene_name, i);
            if (fs->vtable->file_exists(fs, tm2_path) == 0) {
                break;
            }
            EnbTextureVramAlloc_FillTbpWords(bank->tex_bank.vram_tbp_words, tbp_base);
            EnbTextureBank_RegisterFile(&bank->tex_bank, tm2_path);
        }
    }

    EnbHeapScopeGuard_Destroy((EnbHeapScopeGuard *)(void *)heap_guard, -1);
    return bank->tex_bank.entry_count > 0;
}

/* 0x0022A800 */
void EnbTitleDoc_DrawSubtitle(void *doc_raw, void *viewport_raw) {
    EnbPolygTitleDocument *doc = (EnbPolygTitleDocument *)doc_raw;
    const u8 *const *scene_table = (const u8 *const *)gEnbGp_State_55;
    const EnbPolygCoreEnvRootView *env_root = (const EnbPolygCoreEnvRootView *)gEnbScene_DefaultEnvRootPtr;
    const EnbPolygSubLayout104 *layout = env_root->env_sub_04->sub_layout_104;
    EnbVec2f pos2;

    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
    if ((*scene_table)[doc->cutscene_idx * 0x34 + 1] != 0) {
        doc->label_pos_824 = (s32)layout->align_mode_on;
        doc->font_scale_818 = (f32)layout->font_size_on;
        pos2.x = (f32)layout->pos_x_on;
        pos2.y = (f32)layout->pos_y_on;
        EnbCamera_DrawLabelText(doc->camera_label, viewport_raw, &pos2, 0x20);
    } else {
        doc->label_pos_824 = (s32)layout->align_mode_off;
        doc->font_scale_818 = (f32)layout->font_size_off;
        pos2.x = (f32)layout->pos_x_off;
        pos2.y = (f32)layout->pos_y_off;
        EnbCamera_DrawLabelText(doc->camera_label, viewport_raw, &pos2, 0x20);
    }
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
}

/* 0x0022A9B0 */
void EnbTitleDocument_Cleanup(void *doc_raw) {
    EnbPolygTitleDocument *doc = (EnbPolygTitleDocument *)doc_raw;

    *((u8 *)Crt_InternalHelper_091(doc->scene_label, 0)) = 0;
    EnbFmgTextBank_Construct(&doc->fmg_vtable);
    EnbCamera_ActivateFade(doc->camera_label);
    EnbWorldSoundCore_ReleaseGhostAll(doc->sound_core, doc->cutscene_idx);
    EnbWorldSoundChannel_Cleanup(doc->sound_core);
}

/* 0x0022AA10 */
void *EnbTitleDocument_Construct(void *doc_raw) {
    EnbPolygTitleDocument *doc = (EnbPolygTitleDocument *)doc_raw;

    doc->vtable = gEnbData_Table_497;
    doc->sub_vtable_04 = gEnbData_Table_498;
    EnbCamera_Construct(doc->camera_label);
    EnbWorldAudioBankGroup_InitSlot(doc->sound_core + 4);
    EnbWorldAudioSub38_Construct(doc->sound_core + 0x10);
    EnbWorldAudioBankGroup_Construct(doc->sound_core + 0x54);
    EnbWorldSoundCore_ConstructTail(doc->sound_core);
    doc->fmg_vtable = kEnbSceneLinkCursor_Vtable;
    doc->voice_dir = NULL;
    doc->voice_dir_count = 0;
    doc->fmg_owned = 0;
    enb_polyg_copy_str32((char *)(void *)doc->fmg_tail, kEnbStr_Empty);
    enb_polyg_copy_str32(doc->scene_label, kEnbStr_Empty);
    doc->voice_state_cc4 = 0;
    doc->voice_seq = -1;
    EnbTitleDocList_PushPtr(&doc->emitter_holder, doc);
    return doc;
}

/* 0x0022AB60 */
const void *EnbTitleDocument_GetVersionText(void) {
    return kEnbStr_Text_35;
}

/* 0x0022AB70 */
void EnbCamera_ResetFlag(void *cam) {
    EnbPolygCamFlagWork *cam_work = (EnbPolygCamFlagWork *)cam;
    cam_work->active_flag = 0;
}

/* 0x0022AE10 */
s32 EnbTitleDocList_PushPtr(void *list_raw, void *item_ptr) {
    EnbPolygPtrList *list = (EnbPolygPtrList *)list_raw;
    list->items[list->count] = item_ptr;
    list->count++;
    return 1;
}
