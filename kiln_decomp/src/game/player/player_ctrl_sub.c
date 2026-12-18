#include "player/player_ctrl_sub.h"

#include <stdarg.h>
#include "camera/camera_label_script.h"
#include "game_protos.h"
#include "globals.h"
#include "menu/polyg_scene_ctrl.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbVoiceMemoryPair_Stop(void *pair_raw);
extern void EnbVoiceMemoryPair_Update(void *pair, f32 dt);
extern s32 EnbVoiceMemoryPair_Play(void *pair, const char *path, const void *pos_raw, s32 aux_flag);
extern s32 EnbVoiceMemoryPair_AllocBuffers(void *pair, s32 buf_size);

/* 0x0022DC40 */
void EnbStayDataFullSub_ResetTimers(void *sub_raw) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)sub_raw;
    ctrl->active_input_obj = NULL;
    ctrl->active_slot_mode = 1;
    ctrl->skip_allowed = 0;
}

/* 0x0022DC60 */
s32 EnbPlayerCtrlSub_ShowEntry(void *ctrl_sub_raw, s32 slot_mode, const void *entry_raw, f32 duration) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    const EnbPlayerCtrlGpRootView *gp_root = (const EnbPlayerCtrlGpRootView *)gEnbGp_State_51;
    const EnbPlayerCtrlSlotTableEntry *slot_cfg = gp_root->slot_table_base;

    if (slot_mode == 2) {
        slot_cfg += 2;
    } else if (slot_mode == 4 || slot_mode == 3 || slot_mode == 1) {
        slot_cfg += 1;
    } else if (slot_mode != 0) {
        slot_cfg += 2;
    }

    ctrl->active_slot_mode = slot_mode;
    ctrl->hud_x = slot_cfg->hud_x;
    ctrl->hud_y = slot_cfg->hud_y;
    ctrl->skip_allowed = (slot_cfg->skip_enable != 0) ? 1U : 0U;
    ctrl->label_align = (s32)slot_cfg->align_mode;
    ctrl->label_width = (f32)slot_cfg->line_width;
    ctrl->label_duration = duration;
    EnbCamera_SetActiveLabel(ctrl->camera_label, (const char *)entry_raw);
    return 1;
}

/* 0x0022DD30 */
u8 EnbPlayerCtrlSub_IsMenuReady(const void *ctrl_sub_raw) {
    const EnbPlayerCtrlSubView *ctrl = (const EnbPlayerCtrlSubView *)ctrl_sub_raw;
    return ctrl->menu_ready;
}

/* 0x0022DD40 */
s32 EnbPlayerCtrlSub_CanPause(void *ctrl_sub_raw) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    const s8 *active_byte = (const s8 *)EnbByteOffset_Add(ctrl->camera_label, 0);
    return (*active_byte == 0) ? 1 : 0;
}

/* 0x0022DD70 */
void EnbPlayerCtrlSub_ClearActive(void *ctrl_sub_raw) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    EnbCamera_ActivateFade(ctrl->camera_label);
    ctrl->current_msg_obj = NULL;
}

/* 0x0022DDA0 */
s32 EnbPlayerCtrlSub_TryOpenShortcut(void *ctrl_sub_raw, s32 slot_cmd) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    const void *entry = NULL;

    if (ctrl->slot_count > 0) {
        const EnbPlayerCtrlDirSlotView *slot = &ctrl->slots[0];
        if (slot->entry_count > 0) {
            EnbResourceDirectory_Lookup(&entry, slot->directory, slot_cmd);
        }
    }

    if (entry == NULL) {
        return 0;
    }
    return EnbPlayerCtrlSub_ShowEntry(ctrl, 0, entry, 0.0f) & 0xFF;
}

/* 0x0022DE30 */
s32 EnbPlayerCtrlSub_OpenMenuByCmd(void *ctrl_sub_raw, s32 menu_cmd, void *input_raw) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    EnbPlayerCtrlInputObjView *input_obj = (EnbPlayerCtrlInputObjView *)input_raw;
    const void *entry = NULL;
    s32 is_cutscene_range = 0;
    s32 cmd_id;
    f32 duration;
    void *stream_param = NULL;
    char path_buf[0x10C];

    ctrl->current_msg_obj = NULL;
    if (input_obj != NULL) {
        cmd_id = input_obj->vtable->get_cmd_id(input_obj);
        if (cmd_id >= 200 && cmd_id < 300) {
            is_cutscene_range = 1;
        }
    }

    duration = (is_cutscene_range != 0) ? 0.5f : 0.0f;
    if ((u32)ctrl->slot_count >= 3U) {
        const EnbPlayerCtrlDirSlotView *slot = &ctrl->slots[2];
        if (slot->entry_count > 0) {
            EnbResourceDirectory_Lookup(&entry, slot->directory, menu_cmd);
        }
    }

    if (entry == NULL) {
        return 0;
    }
    if ((EnbPlayerCtrlSub_ShowEntry(ctrl, 2, entry, duration) & 0xFF) == 0) {
        return 0;
    }

    cmd_id = (input_obj != NULL) ? input_obj->vtable->get_cmd_id(input_obj) : -1;
    if (input_obj != NULL) {
        EnbPlayerCtrlSubObjView *sub_obj = input_obj->vtable->get_sub_obj(input_obj);
        sub_obj->vtable->on_open(sub_obj);
        stream_param = sub_obj->stream_param;
    }

    if (is_cutscene_range != 0) {
        const char *path = EnbPathStatic_Format(
            path_buf,
            1,
            kEnbStr_sound_vag_c_02d_04d_vpk,
            cmd_id - 200,
            menu_cmd % 10000);
        EnbVoiceMemoryPair_Play(ctrl->sound_stream_slot, path, stream_param, 0);
    } else if (cmd_id >= 15000 && cmd_id < 15004) {
        const char *path = EnbPathStatic_Format(path_buf, 1, kEnbStr_sound_vag_o_07d_vpk, menu_cmd);
        EnbVoiceMemoryPair_Play(ctrl->sound_stream_slot, path, NULL, 0);
    } else {
        const char *path = EnbPathStatic_Format(path_buf, 1, kEnbStr_sound_vag_o_07d_vpk, menu_cmd);
        EnbVoiceMemoryPair_Play(ctrl->sound_stream_slot, path, stream_param, 0);
    }

    EnbTitleDocList_PushPtr(ctrl->doc_ptr_list, input_obj);
    ctrl->active_input_obj = input_obj;
    return 1;
}

/* 0x0022E090 */
s32 EnbPlayerCtrlSub_OpenSaveMenu(void *ctrl_sub_raw, void *arg_raw) {
    return EnbPlayerCtrlSub_ShowEntry(ctrl_sub_raw, 4, arg_raw, 0.0f);
}

/* 0x0022E0B0 */
s32 EnbPlayerCtrlSub_OpenMainMenu(void *ctrl_sub_raw, void *arg_raw) {
    return EnbPlayerCtrlSub_ShowEntry(ctrl_sub_raw, 3, arg_raw, 0.0f);
}

/* 0x0022E0D0 */
s32 EnbPlayerCtrlSub_OpenPauseMenu(void *ctrl_sub_raw, void *arg_raw) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    const void *entry = NULL;

    if ((u32)ctrl->slot_count >= 2U) {
        const EnbPlayerCtrlDirSlotView *slot = &ctrl->slots[1];
        if (slot->entry_count > 0) {
            EnbResourceDirectory_Lookup(&entry, slot->directory, (s32)(sptr)arg_raw);
        }
    }

    if (entry == NULL) {
        return 0;
    }
    return EnbPlayerCtrlSub_ShowEntry(ctrl, 1, entry, 0.0f) & 0xFF;
}

/* 0x0022E170 */
void EnbPlayerCtrlSub_DrawHud(void *ctrl_sub_raw, void *viewport_raw) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    EnbVec2f pos;

    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
    pos.x = (f32)ctrl->hud_x;
    pos.y = (f32)ctrl->hud_y;
    EnbCamera_DrawLabelText(ctrl->camera_label, viewport_raw, &pos, 32);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
}

/* 0x0022E200 */
void EnbPlayerCtrlSub_Step(void *ctrl_sub_raw, void *input_raw, f32 dt) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)ctrl_sub_raw;
    const EnbPlayerCtrlPadInputView *pad = (const EnbPlayerCtrlPadInputView *)input_raw;
    EnbPlayerCtrlStepCbCtx cb_ctx;

    cb_ctx.vtable = gEnbData_Table_499;
    cb_ctx.skip_pressed = ((pad->pad_flags & 0xF000U) != 0U) ? 1U : 0U;
    cb_ctx.stream_slot = ctrl->sound_stream_slot;
    cb_ctx.active_input_obj = ctrl->active_input_obj;

    EnbCamera_StepFadeAndUpdate(ctrl->camera_label, &cb_ctx, dt);
    EnbVoiceMemoryPair_Update(ctrl->sound_stream_slot, dt);

    if (ctrl->skip_allowed != 0U && (pad->pad_flags & 0xF000U) != 0U) {
        if (ctrl->menu_ready == 0U) {
            EnbCamera_StepFadeAndUpdate(ctrl->camera_label, &cb_ctx, 99999.0f);
        } else {
            EnbPlayerCtrlInputObjView *active_obj = (EnbPlayerCtrlInputObjView *)ctrl->active_input_obj;
            if (active_obj != NULL) {
                EnbPlayerCtrlSubObjView *sub_obj = active_obj->vtable->get_sub_obj(active_obj);
                if (sub_obj != NULL) {
                    sub_obj->vtable->on_close(sub_obj, 0);
                }
                ctrl->active_input_obj = NULL;
                EnbVoiceMemoryPair_Stop(ctrl->sound_stream_slot);
            }
            EnbCamera_ActivateFade(ctrl->camera_label);
        }
    }
}

/* 0x0022E370 */
s32 EnbStayDataFullSub_LoadAll(void *sub_raw) {
    EnbPlayerCtrlSubView *ctrl = (EnbPlayerCtrlSubView *)sub_raw;
    const char *const *msg_files = (const char *const *)(const void *)kEnbStr_S_0L;
    u32 mem_scope = 0;
    s32 i;

    EnbMemTracker_TagPtr(&mem_scope, (const char *)(const void *)kEnbRoData_Table_2535);
    if (ctrl->slots_owned != 0U) {
        CRT____destroy_new_array(ctrl->slots, EnbMapEnvStreamSlot_Destroy);
        ctrl->slots_owned = 0;
    }

    ctrl->slots = NULL;
    ctrl->slot_count = 0;
    EnbMainGameSceneManager_Construct(ctrl->sound_stream_slot, NULL);
    ctrl->active_input_obj = NULL;
    ctrl->active_slot_mode = 1;
    ctrl->skip_allowed = 0;
    EnbVoiceMemoryPair_AllocBuffers(ctrl->sound_stream_slot, 0x64000);
    EnbStayMsgFileArray_Alloc(&ctrl->slots, 3, kEnbStr_m_aMsgFile);

    for (i = 0; i < 3; i++) {
        char path_buf[0x10C];
        const char *path = EnbPathStatic_Format(path_buf, 9, msg_files[i]);
        EnbFmgTextBank_Load(&ctrl->slots[i], path, (void *)(uptr)1);
    }

    EnbMemTracker_DetachScope(&mem_scope, -1);
    return 1;
}

/* 0x0022E480 */
s32 EnbStayMsgFileArray_Alloc(void *array_raw, s32 count, const char *fmt, ...) {
    EnbPlayerCtrlDirArrayView *arr = (EnbPlayerCtrlDirArrayView *)array_raw;
    va_list ap;

    va_start(ap, fmt);
    if (arr->owned != 0U) {
        CRT____destroy_new_array(arr->slots, EnbMapEnvStreamSlot_Destroy);
        arr->owned = 0;
    }
    arr->slots = NULL;
    arr->slot_count = 0;

    if (count > 0) {
        char tag_buf[32];
        void *mem;

        CRT__strncpy(tag_buf, kEnbStr_Empty, 31);
        *((u8 *)Crt_InternalHelper_091(tag_buf, 31)) = 0;

        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 32, fmt, ap);
            *((u8 *)Crt_InternalHelper_091(tag_buf, 31)) = 0;
        } else {
            *((u8 *)Crt_InternalHelper_091(tag_buf, 0)) = 0;
        }

        mem = EnbMemoryArena_OpNew((u32)(count * 0x30 + 0x10), tag_buf);
        arr->slots = (EnbPlayerCtrlDirSlotView *)CRT____construct_new_array(
            mem,
            EnbSceneNameBuf_Construct,
            EnbMapEnvStreamSlot_Destroy,
            0x30,
            count);
        arr->slot_count = count;
        arr->owned = 1;
    }

    va_end(ap);
    return (arr->slots != NULL) ? 1 : 0;
}

/* 0x0022E5F0 */
void EnbPlayerCtrlScene_DrawOrderNode(void *scene_raw) {
    EnbPlayerCtrlDrawOrderView *scene = (EnbPlayerCtrlDrawOrderView *)scene_raw;
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3, &scene->payload_start);
}
