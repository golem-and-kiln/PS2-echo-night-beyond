#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/ghost_cam_filter.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

f32 EnbGhostCamFilter_EvalWeight(const void *filter) {
    const EnbGhostCamViewFilter *cam_filter = filter;
    f32 ratio;
    u8 phase;

    if (cam_filter->duration <= 0.0f) {
        return 0.0f;
    }

    phase = cam_filter->phase;
    if (phase == ENB_GHOST_CAM_PHASE_IDLE) {
        return 0.0f;
    }

    ratio = cam_filter->elapsed / cam_filter->duration;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }

    if (phase == ENB_GHOST_CAM_PHASE_ACTIVE) {
        return ratio;
    }

    if (phase == ENB_GHOST_CAM_PHASE_FADEOUT) {
        if (ratio == 1.0f) {
            if (!EnbScreenFilter_HasActiveLayer(cam_filter->filter_state)) {
                return 0.0f;
            }
            return ENB_GHOST_CAM_MIN_ALPHA_DONE;
        }
        return 1.0f - ratio;
    }

    return 0.0f;
}

void EnbGhostCamView_Step(void *view_raw, f32 dt) {
    EnbGhostCamViewFilter *cam_filter = view_raw;
    u8 phase = cam_filter->phase;
    f32 ratio;
    f32 next_weight;

    if (phase == ENB_GHOST_CAM_PHASE_IDLE) {
        return;
    }

    if (phase == ENB_GHOST_CAM_PHASE_ACTIVE) {
        cam_filter->elapsed += dt;
        ratio = cam_filter->elapsed / cam_filter->duration;
        if (ratio > 0.5f) {
            if (cam_filter->duration <= 0.0f) {
                next_weight = cam_filter->max_weight;
            } else {
                next_weight = ratio - 0.5f;
            }
            if (next_weight > cam_filter->max_weight) {
                next_weight = cam_filter->max_weight;
            }
            cam_filter->cur_weight = next_weight;
        }
        cam_filter->config.clear_spawn_chance = 8;
        cam_filter->config.tex_spawn_chance_a = 16;
        cam_filter->config.tex_spawn_chance_b = 4;
        cam_filter->config.scan_layer_count = 1;
    } else if (phase == ENB_GHOST_CAM_PHASE_FADEOUT) {
        cam_filter->elapsed += dt;
        ratio = cam_filter->elapsed / cam_filter->duration;
        if (ratio < 0.5f) {
            next_weight = 0.0f;
            if (cam_filter->duration > 0.0f) {
                next_weight = cam_filter->max_weight * (1.0f - (ratio * 2.0f));
            }
            if (next_weight < 0.0f) {
                next_weight = 0.0f;
            }
            cam_filter->cur_weight = next_weight;
        }
        if (ratio > ENB_GHOST_CAM_CUTOFF_RATIO) {
            cam_filter->config.clear_spawn_chance = 0;
            cam_filter->config.tex_spawn_chance_a = 0;
            cam_filter->config.tex_spawn_chance_b = 0;
            cam_filter->config.scan_layer_count = 0;
        }
        if (EnbGhostCamFilter_EvalWeight(cam_filter) == 0.0f) {
            cam_filter->phase = ENB_GHOST_CAM_PHASE_IDLE;
        }
    }

    cam_filter->filter_state->noise_param_ptr = &cam_filter->config;
    EnbScreenFilter_Step(cam_filter->filter_state, dt);
}

void EnbGhostCamFilter_Init(EnbGhostCamViewFilter *filter) {
    EnbScreenFilterState *state;
    const void *env_view_raw;
    const EnbFilterEnvView *env_view;
    const EnbScreenFilterConfig *src_cfg;
    const void *tag_raw;
    const char *tag_str;

    filter->duration = 0.0f;
    filter->elapsed = 0.0f;
    filter->max_weight = ENB_GHOST_CAM_MAX_WEIGHT;

    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        /* CRT__internal_sub_00103750(atexit cleanup) omitted in native C99 arena lifecycle */
        gEnbMemoryArena_Initialized = 1U;
    }

    tag_raw = kEnbRoData_Table_1938;
    tag_str = tag_raw;
    state = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0xDB0, tag_str);
    if (state != NULL) {
        state->vtable_mi = kEnbScreenFilter_MiVtable;
        state->vtable_draw = kEnbScreenFilter_DrawVtable;
        state->fade_mode = 0U;
        state->active_flags = 0;
        state->clear_alpha = 0;
        state->noise_param_ptr = NULL;
    }

    filter->filter_state = state;
    env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    env_view = env_view_raw;
    src_cfg = env_view->filter_cfg_e4;
    {
        EnbMutBytePtrView cfg_view;
        cfg_view.ro_ptr = &src_cfg->clear_layer_count;
        EnbScreenFilter_Init(filter->filter_state, cfg_view.rw_void);
    }

    env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    env_view = env_view_raw;
    filter->config = *env_view->filter_cfg_e4;
    filter->config.clear_spawn_chance = 0;
    filter->config.clear_span_min = 0;
    filter->config.clear_span_max = 0;
    filter->config.tex_layer_count = 32;
    filter->config.tex_spawn_chance_a = 0;
    filter->config.tex_spawn_chance_b = 0;
    filter->config.tex_span_min = 120;
    filter->config.tex_span_max = 120;
    filter->config.mono_flag = 0U;
    filter->config.pad_81[0] = 0U;
    filter->config.pad_81[1] = 0U;
    filter->config.pad_81[2] = 0U;
    filter->config.scan_scale = ENB_GHOST_CAM_SCAN_SCALE;
    filter->config.scan_height_max = 18;
    filter->config.scan_layer_count = 0;
}

void *EnbOwnedObj_ReleaseAndFree(void *slot_ptr, s16 delete_flag) {
    EnbGhostOwnedPtrHolder *holder = slot_ptr;

    if (holder != NULL) {
        if (holder->obj != NULL) {
            const EnbGhostDestructibleVtable *vt = holder->obj->vtable;
            vt->destroy(holder->obj, 1);
        }
        if (delete_flag > 0) {
            holder->obj = NULL;
            EnbMemoryArena_DeleteArray(holder);
        }
    }
    return holder;
}

void *EnbGhostFilterSub_Construct(void *sub_raw) {
    EnbGhostCamViewFilter *filter = sub_raw;

    filter->active_flag = 0;
    filter->phase = ENB_GHOST_CAM_PHASE_IDLE;
    filter->cur_weight = 0.0f;
    EnbGhostCamFilter_Init(filter);
    return filter;
}

void EnbWorldStepTimer_Update(void *timer_state, f32 dt) {
    EnbWorldStepTimer *timer = timer_state;
    const void *min_raw = kEnbRoData_Table_279;
    const f32 *min_ptr = min_raw;
    f32 candidate = timer->elapsed + dt;
    const f32 *clamped = EnbMath_ClampF32Ptr(min_ptr, &candidate, &timer->max_duration);

    timer->elapsed = *clamped;
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 2U, timer);
}
