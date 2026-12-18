#include "field/ghost_target_node.h"
#include <math.h>

/* Upstream ee_sdk.h declares SDK/CRT helpers with empty () parameter lists. */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void scale_node_color(EnbGhostTargetNode *node, f32 scale) {
    const EnbGhostTargetLightDesc *desc = node->desc;
    node->color.x = desc->color_r * scale;
    node->color.y = desc->color_g * scale;
    node->color.z = desc->color_b * scale;
}

static f32 rand_unit_f32(void) {
    return (f32)SCE__rand() / 2147483648.0f;
}

/* 0x001B4D70 */
s32 EnbGhostTargetNode_StepPulse(EnbGhostTargetNode *node) {
    const EnbGhostTargetNodeConfig *cfg = node->desc->cfg;
    f32 step = 1.0f / 60.0f;

    if (cfg == NULL || cfg->pulse_period == 0.0f) {
        return 0;
    }

    node->pulse_phase += step;
    if (node->pulse_phase > cfg->pulse_period) {
        node->pulse_phase -= cfg->pulse_period;
    }

    if (cfg->pulse_mode == 1) {
        f32 freq_rad = (360.0f / (2.0f * cfg->pulse_period)) * kEnbMath_DegToRadF32;
        f32 s = fabsf(CRT__sinf(freq_rad * node->pulse_phase));
        f32 amp = cfg->pulse_amp;
        scale_node_color(node, (1.0f - amp) + amp * s);
    }
    return 1;
}

/* 0x001B4EF0 */
s32 EnbGhostTargetNode_StepFlicker(EnbGhostTargetNode *node) {
    const EnbGhostTargetNodeConfig *cfg = node->desc->cfg;
    f32 step = 1.0f / 60.0f;
    f32 half_fade = kEnbRoData_Table_397;

    if (cfg == NULL || cfg->flicker_chance == 0.0f) {
        return 0;
    }

    if (node->duration_3c <= 0.0f) {
        if ((60.0f * rand_unit_f32()) <= cfg->flicker_chance) {
            node->duration_3c = cfg->flicker_hold_min + cfg->flicker_hold_range * rand_unit_f32();
            node->timer_38 = half_fade;
            EnbEchoSoundSys_PlayEntrySpatial(gEnbEcho3_AppInstancePtr, 0xCF, &node->pos, 1.0f);
            return 1;
        }
        if (half_fade > 0.0f) {
            f32 scale = 1.0f;
            node->timer_38 -= step;
            if (node->timer_38 < 0.0f) {
                node->timer_38 = 0.0f;
            }
            if (half_fade > 0.0f) {
                f32 t = node->timer_38 / half_fade;
                scale = 1.0f - t * (1.0f - cfg->flicker_min_scale);
            }
            scale_node_color(node, scale);
            return 1;
        }
        scale_node_color(node, 1.0f);
        return 0;
    }

    node->timer_38 -= step;
    if (node->timer_38 < 0.0f) {
        node->timer_38 = 0.0f;
    }
    if (node->timer_38 == 0.0f) {
        node->duration_3c -= step;
        if (node->duration_3c < 0.0f) {
            node->duration_3c = 0.0f;
        }
        if (node->duration_3c == 0.0f) {
            node->timer_38 = half_fade;
        }
        scale_node_color(node, cfg->flicker_min_scale);
    } else {
        f32 t = node->timer_38 / half_fade;
        scale_node_color(node, cfg->flicker_min_scale + t * (1.0f - cfg->flicker_min_scale));
    }
    return 1;
}

/* 0x001B5220 */
void EnbGhostTargetNode_Step(EnbGhostTargetNode *node) {
    const EnbGhostTargetLightDesc *desc = node->desc;
    const EnbGhostTargetNodeConfig *cfg = desc->cfg;
    f32 step = 1.0f / 60.0f;

    if (node->state_mode == 0U) {
        if (EnbGhostTargetNode_StepFlicker(node) == 0) {
            (void)EnbGhostTargetNode_StepPulse(node);
        }
    } else if (node->state_mode == 2U) {
        if (node->timer_38 <= 0.0f) {
            scale_node_color(node, 1.0f);
            node->state_mode = 0U;
        } else {
            f32 t;
            node->timer_38 -= step;
            if (node->timer_38 < 0.0f) {
                node->timer_38 = 0.0f;
            }
            t = node->timer_38 / cfg->door_fade_time;
            scale_node_color(node, 1.0f - t * (1.0f - cfg->flicker_min_scale));
        }
    } else if (node->state_mode == 3U) {
        if (node->timer_38 <= 0.0f) {
            node->color.x = 0.0f;
            node->color.y = 0.0f;
            node->color.z = 0.0f;
            node->state_mode = 1U;
        } else {
            f32 t;
            node->timer_38 -= step;
            if (node->timer_38 < 0.0f) {
                node->timer_38 = 0.0f;
            }
            t = node->timer_38 / cfg->door_fade_time;
            scale_node_color(node, t * (1.0f - cfg->flicker_min_scale));
        }
    }

    node->active_range = 0.0f;
    if (cfg == NULL) {
        return;
    }
    if (desc->color_r > 0.0f) {
        node->active_range = cfg->range_scale_base * (1.0f - (node->color.x / desc->color_r));
    } else if (desc->color_g > 0.0f) {
        node->active_range = cfg->range_scale_base * (1.0f - (node->color.y / desc->color_g));
    } else if (desc->color_b > 0.0f) {
        node->active_range = cfg->range_scale_base * (1.0f - (node->color.z / desc->color_b));
    }
}

/* 0x001B54C0 */
void EnbGhostTargetNode_InitFromLight(EnbGhostTargetNode *node, const EnbVec4f *pos, const EnbGhostTargetLightDesc *desc) {
    node->pos.x = pos->x;
    node->pos.y = pos->y;
    node->pos.z = pos->z;
    node->color.x = desc->color_r;
    node->color.y = desc->color_g;
    node->color.z = desc->color_b;
    node->color.w = 1.0f;
    node->desc = desc;
    node->state_mode = 0U;
    node->timer_38 = 0.0f;
    node->duration_3c = 0.0f;
    node->pulse_phase = 0.0f;
    if (desc->cfg != NULL) {
        node->pulse_phase = desc->cfg->pulse_period * rand_unit_f32();
    }
    node->active_range = 0.0f;
}

/* 0x001B5580 */
void *EnbMi3Obj_ConstructThunk(void *obj) {
    EnbGhostTargetNode *node = obj;
    if (node != NULL) {
        /* MWERKS array dtor thunk runs base vtable teardown without individual delete. */
        node->vtable = gEnbData_Table_278;
        node->vtable = &kEnbMiBase_Vtable;
    }
    return node;
}

/* 0x001B5630 */
EnbGhostTargetNode *EnbGhostTargetNode_Construct(EnbGhostTargetNode *node) {
    node->vtable = &kEnbMiBase_Vtable;
    node->vtable = gEnbData_Table_278;
    node->pos.w = 1.0f;
    node->desc = NULL;
    return node;
}

/* 0x001B5660 */
void EnbShadowLightSlot_DestroyGlobalArray(void) {
    CRT____destroy_arr(gEnbShadow_LightSlots, EnbShadowLightSlot_Destroy, (s32)sizeof(EnbShadowLightSlot), 4);
}

/* 0x001B5680 */
void *EnbShadowLightSlot_Destroy(void *slot_raw, s16 delete_flag) {
    EnbShadowLightSlot *slot = slot_raw;
    if (slot != NULL) {
        slot->vtable = gEnbData_Table_279;
        slot->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_169);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, slot);
        }
    }
    return slot;
}

/* 0x001B5730 */
EnbShadowLightSlot *EnbShadowLightSlot_Construct(EnbShadowLightSlot *slot) {
    slot->vtable = &kEnbMiBase_Vtable;
    slot->vtable = gEnbData_Table_279;
    slot->dir_vec.w = 1.0f;
    slot->diffuse_color.w = 1.0f;
    slot->specular_color.w = 1.0f;
    return slot;
}

/* 0x001B5760 */
void *EnbGhostPassAdapter_Destroy(void *adapter_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = adapter_raw;
    if (obj != NULL) {
        obj->vtable_address = kEnbGhostVmdTrackSub_Vtable;
        obj->vtable_address = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}
