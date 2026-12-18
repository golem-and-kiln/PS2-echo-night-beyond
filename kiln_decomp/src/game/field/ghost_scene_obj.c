#include "field/ghost_scene_obj.h"

#include "game_protos.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_ghost_subsys_free_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbWorldDtor_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static f32 enb_ghost_wrap_angle_rad(f32 angle) {
    f32 q = (f32)(s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * q);

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

/* 0x00153F80 */
void *EnbGhostSubsys_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSubsys *subsys = self_raw;

    if (subsys != NULL) {
        subsys->vtable = gEnbData_Table_168;
        subsys->sub_vtable_04 = gEnbData_Table_169;
        if (subsys->entries.owned != 0U) {
            CRT____destroy_new_array(subsys->entries.data, &EnbGhostSubsysEntry_Destroy);
            subsys->entries.owned = 0U;
        }
        subsys->entries.data = NULL;
        subsys->entries.capacity = 0;

        subsys->state_flags = 0U;
        if (EnbTypeId_IsDefaultSentinel(subsys->type_id_c74) == 0) {
            EnbTypeId_Release(subsys->type_id_c74);
            subsys->type_id_c74 = EnbTypeId_GetDefault();
        }

        if (subsys->entries.owned != 0U) {
            CRT____destroy_new_array(subsys->entries.data, &EnbGhostSubsysEntry_Destroy);
            subsys->entries.owned = 0U;
        }
        subsys->entries.data = NULL;
        subsys->entries.capacity = 0;

        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_ghost_subsys_free_slot0(subsys);
        }
    }
    return subsys;
}

/* 0x001540D0 */
void *EnbGhostSubsysEntry_Destroy(void *entry_raw, s16 delete_flag) {
    EnbGhostSubsysEntry *entry = entry_raw;

    if (entry != NULL && delete_flag > 0) {
        entry->vtable = gEnbData_Table_156;
        EnbMemoryArena_DeleteArray(entry_raw);
    }
    return entry;
}

/* 0x00154120 */
void EnbGhostCamCtrl_BindTypeMsg(void *ctrl_raw, void **type_id_slot, s32 msg_tag, s32 trigger_flag) {
    EnbGhostTypeDesc *desc;

    if (trigger_flag == 0) {
        EnbTypeId_ResetSlot(type_id_slot);
        return;
    }

    desc = *type_id_slot;
    if (desc->tag < 0) {
        EnbGhostSceneObj scene_obj;
        void *bound_type;
        void *scene_obj_raw = &scene_obj;
        void *mem_buf_raw = &scene_obj.mem_buf;

        EnbBaseSceneObject_Init(scene_obj_raw);
        scene_obj.reserved_04 = (u32)(uptr)ctrl_raw;
        scene_obj.vtable = kEnbGhostSceneObjBase_Vtable;
        EnbGhostFilterObj_Construct(&scene_obj.filter_08);
        EnbSceneLinkCursor_Init(mem_buf_raw);

        EnbGhostScene_BindTypeId(&bound_type, &scene_obj, msg_tag);
        if (EnbTypeId_IsDefaultSentinel(*type_id_slot) == 0) {
            EnbTypeId_Release(*type_id_slot);
            *type_id_slot = EnbTypeId_GetDefault();
        }
        *type_id_slot = bound_type;
        desc = *type_id_slot;
        desc->ref_count += 1;

        if (EnbTypeId_IsDefaultSentinel(bound_type) == 0) {
            EnbTypeId_Release(bound_type);
            bound_type = EnbTypeId_GetDefault();
        }

        scene_obj.vtable = kEnbGhostSceneObjBase_Vtable;
        EnbOwnedMemBuf_Destroy(&scene_obj.mem_buf, -1);
        EnbGhostFilterObj_Destroy(&scene_obj.filter_08, -1);
        EnbDocument_DestroyBase(&scene_obj, 0);

        desc = *type_id_slot;
        desc->timeout_armed = 1U;
    }

    desc = *type_id_slot;
    desc->keepalive_flag = 1U;
}

/* 0x00154270 */
void *EnbSceneEntityObj_Destroy(void *obj_raw, s16 delete_flag) {
    EnbGhostSceneObj *obj = obj_raw;

    if (obj != NULL) {
        obj->vtable = kEnbGhostSceneObjBase_Vtable;
        obj->tail_vtable = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear(&obj->mem_buf);

        obj->filter_08.vtable = kEnbGhostFilterObj_Vtable;
        EnbGhostFilterBase_Cleanup(&obj->filter_08);
        EnbGhostFilterSlot_Release(obj->filter_08.sub_70);
        EnbGhostFilterSlot_Release(obj->filter_08.sub_18);
        EnbGhostFilterSlot_Cleanup(obj->filter_08.sub_10);
        obj->filter_08.vtable = kEnbBaseSceneObject_Vtable;
        obj->filter_08.vtable = kEnbBaseSceneObject_AltVtable;

        obj->vtable = kEnbBaseSceneObject_Vtable;
        obj->vtable = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj_raw);
        }
    }
    return obj;
}

/* 0x00154390 */
void *EnbGhostFilterObj_Construct(void *filter_raw) {
    EnbGhostFilterObj *filter = filter_raw;
    u32 idx;

    filter->vtable = kEnbBaseSceneObject_AltVtable;
    filter->vtable = kEnbBaseSceneObject_Vtable;
    filter->vtable = kEnbGhostFilterObj_Vtable;
    EnbGhostSlot_ResetLink(filter->sub_10);
    for (idx = 4U; idx < 0x1CU; idx++) {
        filter->sub_18[idx] = 0U;
    }
    EnbGhostFilterSlot_Release(filter->sub_18);

    for (idx = 4U; idx < 0x1CU; idx++) {
        filter->sub_70[idx] = 0U;
    }
    EnbGhostFilterSlot_Release(filter->sub_70);

    EnbGhostFilterSub_ResetTail(filter_raw);
    return filter_raw;
}

/* 0x00154430 */
s32 EnbGhostCamCtrl_TryArmSmoothers(void *ctrl_raw, s32 flag_arg) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;

    if (flag_arg == 0) {
        return 0;
    }
    if (ctrl->state_ed0 == 0) {
        EnbCamAxisSmoother_Arm(&ctrl->axis_x_142c);
        EnbCamAxisSmoother_Arm(&ctrl->axis_y_1440);
    }
    ctrl->state_ed0 = 2;
    return 1;
}

/* 0x00154490 */
s32 EnbGhostCamCtrl_LookAtTarget(void *ctrl_raw, const EnbVec4f *target_pos) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;
    const EnbGhostCamPreset *preset;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz_dist;
    f32 cur_pitch;
    f32 cur_yaw;
    f32 target_pitch;
    f32 target_yaw;
    f32 delta_pitch;
    f32 delta_yaw;
    f32 scaled_pitch;
    f32 scaled_yaw;
    f32 min_step;
    f32 max_step;
    f32 max_rate;
    f32 full_circle;

    if (target_pos == NULL) {
        return 0;
    }

    ctrl->state_ed1 = 2;
    preset = ctrl->preset;
    dx = target_pos->x - preset->origin.x;
    dy = target_pos->y - preset->origin.y;
    dz = target_pos->z - preset->origin.z;
    cur_pitch = ctrl->pitch;
    horiz_dist = CRT____ieee754_sqrtf((dx * dx) + (dz * dz));

    target_pitch = enb_ghost_wrap_angle_rad(CRT____ieee754_atan2f(-dy, horiz_dist));
    delta_pitch = enb_ghost_wrap_angle_rad(target_pitch - cur_pitch);

    cur_yaw = ctrl->yaw;
    target_yaw = enb_ghost_wrap_angle_rad(CRT____ieee754_atan2f(dx, dz));
    delta_yaw = enb_ghost_wrap_angle_rad(target_yaw - cur_yaw);

    max_step = 270.0f * kEnbMath_DegToRadF32;
    min_step = -max_step;
    max_rate = delta_pitch * 0.9f;
    scaled_pitch = *EnbMath_ClampF32PtrAlt(&min_step, &max_rate, &max_step);
    scaled_pitch = ctrl->pitch + (scaled_pitch * target_pos->w);
    ctrl->pitch = *EnbMath_ClampF32Ptr(&ctrl->preset->pitch_min, &scaled_pitch, &ctrl->preset->pitch_max);

    max_rate = delta_yaw * 0.9f;
    scaled_yaw = *EnbMath_ClampF32PtrAlt(&min_step, &max_rate, &max_step);
    scaled_yaw = ctrl->yaw + (scaled_yaw * target_pos->w);
    ctrl->yaw = *EnbMath_ClampF32Ptr(&ctrl->preset->yaw_min, &scaled_yaw, &ctrl->preset->yaw_max);

    full_circle = 360.0f * kEnbMath_DegToRadF32;
    if ((ctrl->preset->yaw_max - ctrl->preset->yaw_min) >= full_circle) {
        ctrl->yaw = enb_ghost_wrap_angle_rad(ctrl->yaw);
    }

    return 1;
}

/* 0x00154AD0 */
void EnbGhostCamCtrl_ClearTypeSlots(void *ctrl_raw) {
    EnbGhostCamCtrl *ctrl = ctrl_raw;

    EnbTypeId_ResetSlot(&ctrl->type_ecc);
    EnbTypeId_ResetSlot(&ctrl->type_ec8);
    EnbGhostScene_ClearPrimaryType(ctrl);
}
