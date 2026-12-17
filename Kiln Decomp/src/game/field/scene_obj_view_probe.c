#include <math.h>
#include <string.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#include "field/scene_obj_view_probe.h"

static f32 enb_wrap_angle_rad(f32 angle) {
    f32 q = angle / kEnbMath_TwoPiF32;
    f32 trunc_q = (f32)(s32)q;
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * trunc_q);
    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static s32 enb_view_probe_check_pose(EnbSceneObjProbeEntity *obj, const EnbVec3f *delta, f32 min_deg, f32 max_deg) {
    EnbDebugTextWriterStorage writer;
    EnbMat44 inv_t;
    EnbMat44 rot;
    EnbVec3f local;
    f32 ang;
    u8 in_range;

    EnbDebugTextWriter_Construct(&writer);
    EnbDebugTextWriter_DrawFormatted(&writer, kEnbStr_World_f_f_f, 320.0f, 100.0f,
                                     (f64)delta->x, (f64)delta->y, (f64)delta->z);

    sceVu0TransposeMatrix(&inv_t, obj->vtable->get_matrix(obj));
    sceVu0CopyMatrix(&rot, &inv_t);
    local.x = (rot.m[0][0] * delta->x) + (rot.m[1][0] * delta->y) + (rot.m[2][0] * delta->z) + rot.m[3][0];
    local.y = (rot.m[0][1] * delta->x) + (rot.m[1][1] * delta->y) + (rot.m[2][1] * delta->z) + rot.m[3][1];
    local.z = (rot.m[0][2] * delta->x) + (rot.m[1][2] * delta->y) + (rot.m[2][2] * delta->z) + rot.m[3][2];

    EnbDebugTextWriter_DrawFormatted(&writer, kEnbStr_Local_f_f_f, 320.0f, 120.0f,
                                     (f64)local.x, (f64)local.y, (f64)local.z);

    ang = enb_wrap_angle_rad(atan2f(local.x, local.z));
    EnbDebugTextWriter_DrawFormatted(&writer, kEnbStr_Angle_f, 320.0f, 140.0f,
                                     (f64)(ang * kEnbMath_RadToDeg));

    if (min_deg <= max_deg) {
        in_range = (ang <= (max_deg * kEnbMath_DegToRadF32) && ang > (min_deg * kEnbMath_DegToRadF32)) ? 1U : 0U;
    } else {
        in_range = (ang <= (max_deg * kEnbMath_DegToRadF32) || ang > (min_deg * kEnbMath_DegToRadF32)) ? 1U : 0U;
    }

    EnbDebugTextWriter_Destroy(&writer, -1);
    return in_range != 0U;
}

s32 EnbSceneObj_DebugDrawWorldPose(void *obj_raw, s32 target_id, f32 max_dist_sq, f32 min_deg, f32 max_deg) {
    EnbSceneObjProbeEntity *obj = obj_raw;
    EnbVec3f delta;

    if (target_id == 0x63) {
        EnbSceneObjPlayerView *player = obj->vtable->get_entity(obj);
        const EnbMat44 *mtx;
        if (player == NULL) {
            return 0;
        }
        mtx = obj->vtable->get_matrix(obj);
        delta.x = player->pos.x - mtx->m[3][0];
        delta.y = player->pos.y - mtx->m[3][1];
        delta.z = player->pos.z - mtx->m[3][2];
    } else {
        EnbWorldCore *world = gEnbWorld_ActiveInstance;
        EnbSceneObjProbeEntity *ent;
        EnbSceneObjPoseModel *mdl;
        const EnbMat44 *obj_mtx;
        const EnbMat44 *ent_mtx;

        if (target_id >= 0xC8 && target_id < 0x12C) {
            u32 key = ((u32)target_id & 0xFFFFU) << 16;
            if (EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0) == 0x14) {
                return 0;
            }
        }
        ent = EnbWorld_FindEntityById(world, target_id);
        if (ent == NULL || (ent->flags_08 & 0x04U) == 0U) {
            return 0;
        }
        mdl = ent->vtable->get_model(ent);
        if (mdl == NULL) {
            return 0;
        }
        obj_mtx = obj->vtable->get_matrix(obj);
        ent_mtx = ent->vtable->get_model(ent)->vtable->get_matrix(mdl);
        delta.x = ent_mtx->m[3][0] - obj_mtx->m[3][0];
        delta.y = ent_mtx->m[3][1] - obj_mtx->m[3][1];
        delta.z = ent_mtx->m[3][2] - obj_mtx->m[3][2];
    }

    if ((delta.x * delta.x + delta.z * delta.z) > max_dist_sq) {
        return 0;
    }
    return enb_view_probe_check_pose(obj, &delta, min_deg, max_deg);
}

s32 EnbSceneObj_DebugDrawLocalPose(void *obj_raw, f32 max_dist_sq, f32 min_deg, f32 max_deg, f32 max_abs_dy) {
    EnbSceneObjProbeEntity *obj = obj_raw;
    EnbSceneObjPlayerView *player = obj->vtable->get_entity(obj);
    const EnbMat44 *mtx;
    EnbVec3f delta;

    if (player == NULL) {
        return 0;
    }
    mtx = obj->vtable->get_matrix(obj);
    delta.x = player->pos.x - mtx->m[3][0];
    delta.y = player->pos.y - mtx->m[3][1];
    delta.z = player->pos.z - mtx->m[3][2];

    if (max_dist_sq != 0.0f && (delta.x * delta.x + delta.z * delta.z) > max_dist_sq) {
        return 0;
    }
    if (max_abs_dy != 0.0f && !(-delta.y <= max_abs_dy && delta.y <= 0.0f)) {
        return 0;
    }
    return enb_view_probe_check_pose(obj, &delta, min_deg, max_deg);
}

s32 EnbSceneObj_GetWorldFrameFlag(void *disp_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *scene_v = disp->scene_obj->scene_inst;
    if (scene_v != NULL && world->voice_sub.bound_scene == scene_v) {
        return 1;
    }
    return 0;
}

void EnbSceneObj_LoadFilterTag(void *obj_raw, void *tag_name_arg, void *extra_arg) {
    EnbSceneObjEntity *obj = obj_raw;
    EnbSceneDataLoader_GetResourceByName(gEnbScene_ActiveDataLoader, obj->filter_tag_d8, tag_name_arg);
    EnbGhostActor_BindClipBank(&obj->flags_08, obj->owner, obj->filter_tag_d8, extra_arg);
}

void EnbSceneObj_SyncKeyframeTimers(void *obj_raw, u8 mode) {
    EnbSceneObjEntity *obj = obj_raw;
    EnbSceneObjSubSlot *src_slot = obj->vtable->get_sub_slot(obj);

    if (src_slot != NULL) {
        EnbGhostSoundSlot slot;
        EnbSceneObjKeyframeIter iter;
        EnbSceneObjCallbackPair cb_pair;

        slot.active_flag = src_slot->active_flag;
        slot.pad_08 = src_slot->pad_08;
        slot.timer = 0.0f;
        slot.mode = mode;
        slot.loop_flag = 0U;

        cb_pair.vtable = gEnbData_Table_272;
        cb_pair.target_obj = obj;

        if (slot.active_flag != 0U && slot.timer >= 0.0f) {
            void *iter_raw = &iter;
            EnbGhostSound_QueryKeyframes(iter_raw, &slot, slot.mode, 1.0f);
            while (!EnbSceneObjNode_GetTimerFlag(&iter)) {
                const u8 **kf_ptr = EnbSceneObjNode_GetTimerPtr(&iter);
                EnbGhostSound_SyncRefTimer(&cb_pair, *kf_ptr);
                if (slot.timer < 0.0f) {
                    break;
                }
                EnbSceneObjNode_SetTimerFlag(&iter);
            }
            if (EnbSceneObjNode_ResetTimerNoop(&iter) != 0U) {
                slot.timer = (slot.loop_flag != 0U) ? 0.0f : -1.0f;
            } else {
                slot.timer += 1.0f;
            }
            EnbGhostActor_DestroyArrayNode(&iter, -1);
        }
    }
}
