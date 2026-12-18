#include "render/ghost_shader_scenes.h"

#include <stddef.h>

#include "audio/echo_sound_sys.h"
#include "boot/file_bind_archive.h"
#include "boot/file_manager.h"
#include "boot/memory_arena_core.h"
#include "boot/memory_containers.h"
#include "core/stack_vm.h"
#include "core/stream_channels.h"
#include "core/task_descriptors.h"
#include "field/ghost_region_dtors.h"
#include "field/scene_slots.h"
#include "field/world_scene_mgr.h"
#include "game_protos.h"
#include "globals.h"
#include "math/clamp_float.h"
#include "menu/title_list_panel.h"
#include "menu/title_scroll_widget.h"
#include "menu/title_sub_scene.h"
#include "menu/tweaker_panels.h"
#include "menu/tweaker_widgets.h"
#include "render/draw_system_frame.h"
#include "render/render_bindings.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_ghost_cleanup_common(
    void *res_list_raw, u8 *stack_flag, void *bind_handle_raw) {
    EnbSceneResList_Cleanup(res_list_raw);
    if (*stack_flag != 0) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        *stack_flag = 0;
    }
    EnbFileBindHandle_Reset(bind_handle_raw);
}

static void enb_ghost_init_link_and_viewport(
    EnbGhostLinkHandleView *link, EnbGhostViewportBlock *viewport) {
    EnbFileMgrHandle_Init(&link->bind_handle);
    link->bind_handle.desc_vtable_04 = kEnbSceneLinkCursor_Vtable;
    link->bind_handle.desc_flags_08 = 0;
    link->bind_handle.desc_tag_0C = 0;
    link->bind_handle.desc_active_10 = 0;
    EnbTaggedTaskDescriptor_Init(
        &link->bind_handle.task_desc_18,
        (u32)(sptr)&link->bind_handle,
        1U);
    link->stack_pushed_00 = 0;

    EnbGhostWorldRegionNode_Construct(viewport);
    viewport->vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init(&viewport->channel_70);
    EnbInlineByteStream_Init(&viewport->stream_2AC);
    EnbGhostRegionTable7c_Construct(viewport->proj_fade_3C4);
    EnbGhostCamAuxRect_Init(&viewport->pad_510);
    EnbDrawViewport_Construct(viewport);
}

static void enb_ghost_init_cursor(EnbGhostCursorView *cursor) {
    cursor->vtable = (const EnbGhostCursorVtable *)(const void *)&kEnbMiBase_Vtable;
    cursor->vtable = (const EnbGhostCursorVtable *)kEnbStaySceneSlot_Vtable;
    cursor->state_04 = 0;
    cursor->vtable = (const EnbGhostCursorVtable *)gEnbData_Table_429;
    cursor->cur_slot_08 = 0;
    cursor->state_10 = 0;
    cursor->state_0C = 0;
    cursor->active_14 = 0;
    cursor->fn_18 = (void *)(sptr)&EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(cursor);
}

static f32 enb_ghost_next_lcg_unit(void) {
    gEnbBss_Buffer_796 =
        (s32)((u32)gEnbBss_Buffer_796 * 0x41C64E6DU + 0x3039U);
    return (f32)((gEnbBss_Buffer_796 >> 16) & 0x7FFF) * (1.0f / 32768.0f);
}

static f32 enb_ghost_rand_signed_jitter(f32 half_span) {
    f32 neg = -half_span;
    return neg + ((half_span - neg) * enb_ghost_next_lcg_unit());
}

static void enb_ghost_tweaker_add_float(
    EnbGhostTweakerFolderView *folder,
    u8 *dso_guard,
    const char *fmt,
    f32 *target_val,
    s32 precision_flag,
    f32 min_val,
    f32 max_val,
    f32 step) {
    void *item;

    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(
            &gEnbMemoryArena,
            (void *)(sptr)&EnbMemoryArena_Destroy,
            dso_guard);
        gEnbMemoryArena_Initialized = 1;
    }
    item = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 3, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        item = EnbTweakerFloatItem_Init(
            item, fmt, target_val, precision_flag, min_val, max_val, step);
    }
    folder->vtable->add_item(folder, item, 1);
}

void EnbGhostShaderBaseA_CleanupScene(void *scene_raw) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    enb_ghost_cleanup_common(
        &scene->viewport, &scene->link.stack_pushed_00, &scene->link.bind_handle);
}

s32 EnbGhostShaderBaseA_SetParam10(void *scene_raw, s32 val) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;
    scene->owner_10.val = val;
    return 1;
}

void *EnbGhostShaderBaseA_Construct(void *scene_raw, u32 owner_handle) {
    EnbGhostShaderBaseAView *scene = (EnbGhostShaderBaseAView *)scene_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene_raw, owner_handle);
    scene->primary_vtable = gEnbData_Table_592;
    scene->secondary_vtable = gEnbData_Table_593;

    enb_ghost_init_link_and_viewport(&scene->link, &scene->viewport);
    enb_ghost_init_cursor(&scene->cursor_588);
    EnbTitleListSlot_Construct(&scene->list_5F8);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_684, -1);

    scene->cam_aux_vtable_694 = kEnbGhostCamAux_Vtable;
    scene->cam_aux_vtable_694 = gEnbData_Table_569;
    CRT__strncpy(scene->passcode_698, kEnbStr_EmptyName8, 7);
    EnbStr_Advance8(scene->passcode_698, 7)[0] = '\0';

    scene->state_param_6B0 = 0;
    scene->state_param_6AC = 0;
    scene->state_flag_6B4 = 0;
    scene->owner_10.val = 0;
    scene->state_ptmf_6A0 =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1348;
    scene->timer_6B8 = 0.0f;
    scene->code_mode_6BC = 0;
    return scene_raw;
}

void EnbGhostShaderA_CreateTweakerItems(void *osc_raw, const char *folder_name) {
    EnbGhostOscView *osc = (EnbGhostOscView *)osc_raw;
    EnbGhostTweakerFolderView *folder = (EnbGhostTweakerFolderView *)
        EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, folder_name);

    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2789,
        &osc->rate_base_0C,
        1,
        0.0f,
        10000.0f,
        1.0f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2790,
        &osc->rate_jit_10,
        1,
        0.0f,
        10000.0f,
        1.0f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2791,
        &osc->val_lo_18,
        1,
        0.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2792,
        &osc->jit_lo_1C,
        1,
        0.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2793,
        &osc->val_hi_20,
        1,
        0.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2794,
        &osc->jit_hi_24,
        1,
        0.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2795,
        &osc->prob_28,
        1,
        0.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2796,
        (f32 *)(sptr)(const void *)kEnbRoData_Table_1353,
        1,
        0.0f,
        100.0f,
        0.01f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_797,
        (const char *)(const void *)kEnbRoData_Table_2797,
        &osc->hold_param_2C,
        1,
        0.0f,
        100.0f,
        1.0f);
}

void EnbGhostOsc_ReverseRate(void *osc_raw) {
    EnbGhostOscView *osc = (EnbGhostOscView *)osc_raw;
    if (osc->dir_04 != 0) {
        osc->dir_04 = 0;
        EnbGhostOsc_PickNextTarget(osc);
    }
    osc->vel_08 = -100.0f / *(const f32 *)(const void *)kEnbRoData_Table_1353;
}

void EnbGhostOsc_PickNextTarget(void *osc_raw) {
    EnbGhostOscView *osc = (EnbGhostOscView *)osc_raw;
    f32 roll;

    if (osc->dir_04 == 0) {
        osc->target_14 = 0.0f;
        osc->vel_08 = -osc->vel_08;
        return;
    }

    roll = 0.0f + (enb_ghost_next_lcg_unit() * 100.0f);
    if (roll <= osc->prob_28) {
        osc->target_14 =
            osc->val_hi_20 + enb_ghost_rand_signed_jitter(osc->jit_hi_24);
    } else {
        osc->target_14 =
            osc->val_lo_18 + enb_ghost_rand_signed_jitter(osc->jit_lo_1C);
    }

    osc->vel_08 =
        osc->rate_base_0C + enb_ghost_rand_signed_jitter(osc->rate_jit_10);
    osc->vel_08 = *EnbMath_ClampF32Ptr(
        (const f32 *)(const void *)kEnbRoData_Table_1354,
        &osc->vel_08,
        (const f32 *)(const void *)kEnbRoData_Table_1355);
}

void EnbGhostOsc_Step(void *osc_raw, s32 clamp_zero, f32 dt) {
    EnbGhostOscView *osc = (EnbGhostOscView *)osc_raw;

    for (;;) {
        f32 old_cur = osc->cur_00;
        f32 next_val = old_cur + (osc->vel_08 * dt);
        u8 dir = osc->dir_04;

        if ((dir != 0 && next_val >= osc->target_14) ||
            (dir == 0 && next_val <= osc->target_14)) {
            if (clamp_zero != 0) {
                osc->vel_08 = 0.0f;
                osc->cur_00 = 0.0f;
                break;
            }
            osc->cur_00 = osc->target_14;
            dt -= (osc->target_14 - old_cur) / osc->vel_08;
            osc->dir_04 = (osc->dir_04 == 0) ? 1U : 0U;
            EnbGhostOsc_PickNextTarget(osc);
            if (dt <= 0.0f) {
                break;
            }
        } else {
            osc->cur_00 = next_val;
            break;
        }
    }
}

void EnbGhostShaderA_CleanupScene(void *scene_raw) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;
    enb_ghost_cleanup_common(
        &scene->viewport, &scene->link.stack_pushed_00, &scene->link.bind_handle);
    EnbEchoSoundSys_StopEmitter(
        gEnbEcho3_AppInstancePtr, scene->emitter_handle_628);
}

s32 EnbGhostShaderA_SetMode(void *scene_raw, s32 mode) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;
    scene->owner_10.val = 0;
    scene->state_ptmf_60C =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1352;
    scene->se_state_624 = 0;
    scene->se_delay_id_61C = 0;
    scene->se_delay_timer_618 = 0.0f;
    scene->se_delay_active_620 = 0;
    scene->owner_10.val = mode;
    return 1;
}

void *EnbGhostShaderA_Construct(void *scene_raw, u32 owner_handle) {
    EnbGhostShaderAView *scene = (EnbGhostShaderAView *)scene_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene_raw, owner_handle);
    scene->primary_vtable = gEnbData_Table_594;
    scene->secondary_vtable = gEnbData_Table_595;

    enb_ghost_init_link_and_viewport(&scene->link, &scene->viewport);
    enb_ghost_init_cursor(&scene->cursor_588);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_5F8, -1);

    scene->cam_aux_vtable_608 = kEnbGhostCamAux_Vtable;
    scene->cam_aux_vtable_608 = gEnbData_Table_569;
    scene->se_delay_id_61C = 0;
    scene->se_delay_timer_618 = 0.0f;
    EnbGhostOsc_ResetAndPick(&scene->osc1_62C);
    scene->se_delay_active_620 = 0;
    EnbGhostOsc_ResetAndPick(&scene->osc2_65C);

    scene->owner_10.val = 0;
    scene->state_ptmf_60C =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1352;
    scene->se_state_624 = 0;
    scene->se_delay_id_61C = 0;
    scene->se_delay_timer_618 = 0.0f;
    scene->se_delay_active_620 = 0;
    return scene_raw;
}

void EnbGhostOsc_ResetAndPick(void *osc_raw) {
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
    EnbGhostOsc_PickNextTarget(osc);
}

void EnbGhostShaderB_CreateTweakerFolder(void) {
    EnbGhostTweakerFolderView *folder = (EnbGhostTweakerFolderView *)
        EnbTweakerFolder_Create(
            gEnbMenu_VmdDebugRootPtr,
            (const char *)(const void *)kEnbRoData_Table_2807);

    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_801,
        (const char *)(const void *)kEnbRoData_Table_2808,
        (f32 *)(void *)gEnbBss_Buffer_798,
        0,
        -100.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_801,
        (const char *)(const void *)kEnbRoData_Table_2809,
        (f32 *)(void *)gEnbBss_Buffer_799,
        0,
        -100.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_801,
        (const char *)(const void *)kEnbRoData_Table_2810,
        (f32 *)(void *)gEnbBss_Buffer_800,
        0,
        -100.0f,
        100.0f,
        0.1f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_801,
        kEnbStr_rx_1f_2,
        (f32 *)(sptr)(const void *)kEnbRoData_Table_1363,
        1,
        -3.14f,
        3.14f,
        0.01f);
    enb_ghost_tweaker_add_float(
        folder,
        gEnbBss_Buffer_801,
        kEnbStr_ry_1f_2,
        (f32 *)(sptr)(const void *)kEnbRoData_Table_1364,
        1,
        -3.14f,
        3.14f,
        0.01f);
}

void EnbGhostShaderB_CleanupScene(void *scene_raw) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    enb_ghost_cleanup_common(
        &scene->viewport, &scene->link.stack_pushed_00, &scene->link.bind_handle);
}

s32 EnbGhostShaderB_SwitchScene(void *scene_raw, s32 param) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    void *sub_scene;

    scene->scene_param_1B4 = param;
    sub_scene = EnbWorld_SwitchScene(gEnbWorld_ActiveInstance, kEnbStr_m_113_03);
    scene->sub_scene_1B0 = (EnbGhostSubSceneView *)sub_scene;
    EnbGhostScene_SetActive(sub_scene, 1);
    return 1;
}

void *EnbGhostShaderB_Construct(void *scene_raw, u32 owner_handle) {
    EnbGhostShaderBView *scene = (EnbGhostShaderBView *)scene_raw;
    s32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene_raw, owner_handle);
    scene->primary_vtable = kEnbSceneMgrA_Vtable;
    scene->secondary_vtable = kEnbSceneMgrA_ExtVtable;
    scene->primary_vtable = kEnbSceneMgrA_BaseVtable;
    scene->secondary_vtable = kEnbSceneMgrA_SubVtable;

    scene->stay_entry_vtable_10 = kEnbStayEntryBase_Vtable;
    scene->stay_entry_buf_14 = scene->stay_entries_20;
    scene->stay_entry_count_18 = 0;
    scene->stay_entry_cap_1C = 8;
    scene->stay_entry_vtable_10 = kEnbStayEntrySub_Vtable;
    for (i = 0; i < 8; i++) {
        scene->stay_entries_20[i * 2] = 0;
        scene->stay_entries_20[i * 2 + 1] = 0;
    }

    scene->stay_node_vtable_60 = kEnbStayNodeBase_Vtable;
    scene->stay_node_buf_64 = scene->stay_node_data_70;
    scene->stay_node_count_68 = 0;
    scene->stay_node_cap_6C = 0x10;
    scene->stay_node_vtable_60 = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(scene_raw);

    scene->primary_vtable = gEnbData_Table_596;
    scene->secondary_vtable = gEnbData_Table_597;
    enb_ghost_init_link_and_viewport(&scene->link, &scene->viewport);
    enb_ghost_init_cursor(&scene->cursor_72C);
    enb_ghost_init_cursor(&scene->cursor_79C);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_80C, 3);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_81C, 3);

    scene->se_delay_id_83C = 0;
    scene->se_delay_timer_838 = 0.0f;
    scene->se_delay_active_840 = 0;
    EnbTitleSceneMgr_ConstructDefault(&scene->prompt_854);
    scene->scene_param_1B4 = 0;
    scene->sub_scene_1B0 = NULL;
    scene->state_ptmf_82C =
        *(const EnbVec3f *)(const void *)kEnbRoData_Table_1372;
    scene->fade_timer_844 = 0.0f;
    scene->prompt_active_1050 = 0;
    return scene_raw;
}
