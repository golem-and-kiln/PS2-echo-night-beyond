#include "field/scene_mgr_stack.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_push_cam_preset_from_ro(void *view_raw, const u32 *ro_words) {
    EnbGhostCamPresetView *view = view_raw;
    const void *src_raw = ro_words;
    const EnbVec3f *src_vec = src_raw;
    EnbGhostCamPresetEntry entry;

    entry.vec.x = src_vec->x;
    entry.vec.y = src_vec->y;
    entry.vec.z = src_vec->z;
    entry.flags_0c = 0U;
    entry.flags_10 = 0U;

    view->presets_64[view->preset_count_68] = entry;
    view->preset_count_68++;
}

/* 0x001CCBF0 */
void EnbSceneMgr_ClearStack(void *mgr_raw) {
    EnbSceneStackMgr *mgr = mgr_raw;

    while (mgr->stack_count != 0) {
        EnbSceneStackNode *top = NULL;

        if (mgr->stack_count > 0) {
            top = mgr->stack_entries[mgr->stack_count - 1].node;
            mgr->stack_count--;
        }
        top->vtable->on_pause(top);
        top->vtable->on_exit(top);
        if (top->owner_0c != NULL) {
            top->owner_0c = NULL;
        }
        if (mgr->stack_count != 0) {
            EnbSceneStackNode *new_top = mgr->stack_entries[mgr->stack_count - 1].node;
            new_top->vtable->on_resume(new_top);
        }
    }
}

/* 0x001CCD00 */
void EnbSceneMgrExt_NoOpSlot05(void) {
}

/* 0x001CCD10 */
void EnbSceneMgr_PopScene(void *mgr_raw) {
    EnbSceneStackMgr *mgr = mgr_raw;
    EnbSceneStackNode *top = NULL;

    if (mgr->stack_count == 0) {
        return;
    }

    if (mgr->stack_count > 0) {
        top = mgr->stack_entries[mgr->stack_count - 1].node;
        mgr->stack_count--;
    }
    top->vtable->on_pause(top);
    top->vtable->on_exit(top);
    if (top->owner_0c != NULL) {
        top->owner_0c = NULL;
    }
    if (mgr->stack_count != 0) {
        EnbSceneStackNode *new_top = mgr->stack_entries[mgr->stack_count - 1].node;
        new_top->vtable->on_resume(new_top);
    }
}

/* 0x001CCDE0 */
void EnbSceneMgr_PushScene(void *mgr_raw, void *scene_raw, s32 param) {
    EnbSceneStackMgr *mgr = mgr_raw;
    EnbSceneStackNode *scene = scene_raw;

    if (mgr->stack_count != 0) {
        EnbSceneStackNode *prev = mgr->stack_entries[mgr->stack_count - 1].node;
        prev->vtable->on_pause(prev);
    }

    scene->owner_0c = mgr;
    scene->vtable->on_attach(scene);

    mgr->stack_entries[mgr->stack_count].node = scene;
    mgr->stack_entries[mgr->stack_count].param = param;
    mgr->stack_count++;

    scene->vtable->on_resume(scene);
}

/* 0x001CCEA0 */
void EnbSceneMgrSub_NoOpSlot02(void) {
}

/* 0x001CCEB0 */
s32 EnbSceneMgr_DispatchMessage(void *mgr_raw, s32 a1, s32 a2, s32 a3, s32 a4) {
    EnbSceneStackMgr *mgr = mgr_raw;
    s32 idx;

    for (idx = mgr->stack_count - 1; idx >= 0; idx--) {
        EnbSceneStackNode *node = mgr->stack_entries[idx].node;
        if (node->vtable->handle_msg(node, a1, a2, a3, a4) != 0) {
            return 1;
        }
    }
    return Crt_PureVirtualCallTrap(mgr, a1, a2, a3, a4);
}

/* 0x001CCF90 */
void EnbGhostCamView_PushDefaultPreset(void *view) {
    enb_push_cam_preset_from_ro(view, kEnbRoData_Table_496);
}

/* 0x001CD010 */
void EnbGhostCamView_PushAltPreset(void *view) {
    enb_push_cam_preset_from_ro(view, kEnbRoData_Table_495);
}

/* 0x001CD2C0 */
void EnbSceneMgrExt_NoOpSlot08(void *self_raw) {
    (void)self_raw;
}

/* 0x001CD2D0 */
void EnbSceneMgr_DrawStack(void *mgr_raw) {
    EnbSceneStackMgr *mgr = mgr_raw;
    s32 i;

    for (i = 0; i < mgr->stack_count; i++) {
        EnbSceneStackNode *node = mgr->stack_entries[i].node;
        node->vtable->on_draw(node);
    }
}

/* 0x001CD4A0 */
void EnbSceneMgrSub_NoOpSlot03(void) {
}

/* 0x001CD4B0 */
const char *EnbSceneMgrA_GetBaseTypeName(void) {
    const void *raw = kEnbRoData_Table_2104;
    return raw;
}

/* 0x001CD4E0 */
s32 EnbSceneSwitch_DispatchMessage(void *sw_raw, s32 a1, s32 a2, s32 a3, s32 a4) {
    EnbSceneSwitch *sw = sw_raw;

    if (sw->active_10 != NULL && sw->active_10->vtable->handle_msg(sw->active_10, a1, a2, a3, a4) != 0) {
        return 1;
    }
    return Crt_PureVirtualCallTrap(sw, a1, a2, a3, a4);
}

/* 0x001CD570 */
void EnbSceneSwitch_StartFadeTransition(
    void *sw_raw,
    void *next_raw,
    u8 fade_out_en,
    u8 fade_in_en,
    f32 fade_out_dur,
    f32 fade_in_dur) {
    EnbSceneSwitch *sw = sw_raw;
    EnbDrawSystem *draw_sys = gEnbDraw_ActiveCorePtr;
    u32 fade_init_rgba = 0x00010101U;
    u32 fade_target_rgba = ((1U << 31) | 0x00010101U);

    if (sw->active_10 != NULL && sw->active_10->owner_0c != NULL) {
        sw->active_10->owner_0c = NULL;
    }

    sw->next_14 = next_raw;
    sw->delay_frames_18 = 2;
    sw->fade_out_dur_20 = fade_out_dur;
    sw->fade_out_enable_25 = fade_out_en;
    sw->fade_in_dur_1c = fade_in_dur;
    sw->fade_in_enable_24 = fade_in_en;
    sw->phase_28 = (sw->active_10 != NULL) ? 1 : 2;

    EnbScreenFadeParams_SetImmediate(&draw_sys->fade_ctrl, &fade_init_rgba);
    EnbScreenFadeParams_Start(&draw_sys->fade_ctrl, &fade_target_rgba, fade_out_dur);
}

/* 0x001CD6D0 */
void EnbSceneSwitch_ResetAll(void *sw_raw) {
    EnbSceneSwitch *sw = sw_raw;

    if (sw->active_10 != NULL) {
        sw->active_10->vtable->on_exit(sw->active_10);
    }
    sw->active_10 = NULL;
    sw->next_14 = NULL;
    sw->delay_frames_18 = 0;
    sw->fade_in_dur_1c = 0.0f;
    sw->fade_out_dur_20 = 0.0f;
    sw->phase_28 = 0;
}
