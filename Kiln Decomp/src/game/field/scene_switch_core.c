#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "field/scene_switch_core.h"

/* 0x001CCBE0 */
void EnbSceneMgrA_InitSubChannels(void *mgr_a) {
    EnbSceneStackPresetMgr *mgr = mgr_a;

    mgr->stack_count = 0;
    mgr->preset_count_68 = 0;
}

/* 0x001CD090 */
f32 EnbSceneMgrA_InitSubsystems(EnbSceneMgrA *mgr_a, EnbSceneController *scene_ctrl, s32 mode) {
    void *mgr_raw = mgr_a;
    EnbSceneMgrAInitView *mgr = mgr_raw;
    const void *ro_raw = kEnbRoData_Table_494;
    const EnbVec3f *src_vec = ro_raw;
    EnbGhostCamPresetEntry entry;
    s32 idx;

    entry.vec.x = src_vec->x;
    entry.vec.y = src_vec->y;
    entry.vec.z = src_vec->z;
    entry.flags_0c = (u32)(sptr)scene_ctrl;
    entry.flags_10 = (u32)mode;

    idx = mgr->preset_count_68;
    mgr->presets_64[idx] = entry;
    mgr->preset_count_68 = idx + 1;
    return entry.vec.z;
}

/* 0x001CD110 */
s32 EnbGhostScene_ClearAndReset(void *scene) {
    EnbSceneStackPresetMgr *mgr = scene;

    while (mgr->stack_count != 0) {
        EnbSceneSwitchNode *top = NULL;

        if (mgr->stack_count > 0) {
            mgr->stack_count--;
            top = mgr->stack_entries[mgr->stack_count].node;
        }
        top->vtable->on_pause(top);
        top->vtable->on_exit(top);
        if (top->owner_0c != NULL) {
            top->owner_0c = NULL;
        }
        if (mgr->stack_count != 0) {
            EnbSceneSwitchNode *new_top = mgr->stack_entries[mgr->stack_count - 1].node;
            new_top->vtable->on_resume(new_top);
        }
    }

    mgr->stack_count = 0;
    mgr->preset_count_68 = 0;
    return 0;
}

/* 0x001CD230 */
s32 EnbGhostScene_DispatchRender(void *scene, void *render_ctx) {
    EnbSceneStackPresetMgr *mgr = scene;
    s32 result = 0;
    s32 i;

    for (i = 0; i < mgr->stack_count; i++) {
        EnbSceneSwitchNode *node = mgr->stack_entries[i].node;
        result = node->vtable->on_render_ctx(node, render_ctx);
    }
    return result;
}

/* 0x001CD350 */
f32 EnbGhostScene_StepCam(void *scene, void *input, f32 dt) {
    EnbSceneStackPresetMgr *mgr = scene;
    s32 i;

    while (mgr->preset_count_68 != 0) {
        EnbGhostCamPresetEntry entry = mgr->presets_64[0];

        (void)CRT____ptmf_scall(scene, entry.flags_0c, entry.flags_10, &entry.vec);
        EnbGhostCamView_RemovePresetAt(&mgr->preset_arr_60, 0);
    }

    if (mgr->stack_count > 0) {
        for (i = mgr->stack_count - 1; i >= 0; i--) {
            EnbSceneSwitchStackEntry *entry = &mgr->stack_entries[i];

            entry->node->vtable->step_draw(entry->node, input, dt);
            if (entry->param == 0) {
                break;
            }
        }
    }

    return dt;
}

/* 0x001CD4C0 */
void EnbSceneSwitch_ClearSlots(void *mgr_raw) {
    EnbSceneSwitchState *sw = mgr_raw;

    sw->active_10 = NULL;
    sw->next_14 = NULL;
    sw->delay_frames_18 = 0;
    sw->fade_in_dur_1c = 0.0f;
    sw->fade_out_dur_20 = 0.0f;
    sw->phase_28 = 0;
}

/* 0x001CD620 */
void EnbSceneSwitch_BeginTransition(void *mgr_raw, void *target_scene, f32 fade_out, f32 fade_in) {
    EnbSceneSwitchState *sw = mgr_raw;
    EnbDrawSystem *draw_sys = gEnbDraw_ActiveCorePtr;
    u32 fade_init_rgba = 0x00010101U;
    u32 fade_target_rgba = ((1U << 31) | 0x00010101U);

    if (sw->active_10 != NULL && sw->active_10->owner_0c != NULL) {
        sw->active_10->owner_0c = NULL;
    }

    sw->next_14 = target_scene;
    sw->delay_frames_18 = 2;
    sw->fade_out_dur_20 = fade_out;
    sw->fade_out_enable_25 = 0U;
    sw->fade_in_dur_1c = fade_in;
    sw->fade_in_enable_24 = 0U;
    sw->phase_28 = (sw->active_10 != NULL) ? 1 : 2;

    EnbScreenFadeParams_SetImmediate(&draw_sys->fade_ctrl, &fade_init_rgba);
    EnbScreenFadeParams_Start(&draw_sys->fade_ctrl, &fade_target_rgba, fade_out);
}

/* 0x001CD730 */
void EnbSceneSwitch_StepActive(void *mgr_raw) {
    EnbSceneSwitchState *sw = mgr_raw;
    EnbSceneStepNode *active = sw->active_step_10;

    if (active != NULL && (sw->phase_28 != 3 || sw->delay_frames_18 == 0)) {
        active->vtable->on_step_active(active);
    }
}

/* 0x001CD780 */
void EnbSceneSwitch_InitActive(void *mgr_raw) {
    EnbSceneSwitchState *sw = mgr_raw;
    EnbSceneSwitchNode *active = sw->active_10;

    if (active != NULL && (sw->phase_28 != 3 || sw->delay_frames_18 == 0)) {
        active->vtable->on_draw(active);
    } else {
        EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 1U, sw->order_payload_04);
    }
}

/* 0x001CDD40 */
s32 EnbSceneMgrA_ShutdownSubsystems(EnbSceneMgrA *mgr_a, s32 mode) {
    if (mgr_a != NULL) {
        void *mgr_raw = mgr_a;
        EnbSceneMgrAInitView *mgr = mgr_raw;

        mgr->vtable = kEnbRenderChainBinding_PrimaryVtable;
        mgr->sub_vtable_04 = kEnbRenderChainBinding_SecondaryVtable;
        if (mgr->sub_0c != NULL) {
            mgr->sub_0c = NULL;
        }
        mgr->sub_vtable_04 = kEnbDrawBase_Vtable;
        mgr->vtable = kEnbBaseSceneObject_Vtable;
        mgr->vtable = kEnbBaseSceneObject_AltVtable;

        if ((s16)mode > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_317);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, mgr);
        }
    }
    return (s32)(sptr)mgr_a;
}
