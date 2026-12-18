#include <math.h>
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "actor/mi2_anim_ctrl.h"
#include "core/profile_scope.h"
#include "core/task_hooks_thunks.h"
#include "math/clamp_float.h"
#include "math/collision_geom.h"
#include "math/vec_ops.h"
#include "render/draw_zorder.h"
#include "field/ghost_manipulator.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define ENB_GHOST_TARGET_STATE_ACTIVE_A    1U
#define ENB_GHOST_TARGET_STATE_ACTIVE_B    2U
#define ENB_GHOST_TARGET_STATE_CONDITIONAL 3U

#define ENB_GHOST_DRAW_MODE_NORMAL         0U
#define ENB_GHOST_DRAW_MODE_ZORDER         1U
#define ENB_GHOST_DRAW_MODE_BOUNDS         2U
#define ENB_GHOST_DRAW_MODE_FORCE_MESH     3U

static void enb_ghost_set_hook_vtable(EnbGhostVisibilityHook *hook, const void *vt) {
    hook->vtable = vt;
}

static void enb_ghost_target_info_set_default(EnbGhostTargetInfo *out_info) {
    out_info->pos.x = 0.0f;
    out_info->pos.y = 0.0f;
    out_info->pos.z = 0.0f;
    out_info->pos.w = 1.0f;
    out_info->active = 0U;
    out_info->min_dist = 0.0f;
    out_info->active_dist = 0.0f;
    out_info->max_dist = 0.0f;
}

static f32 enb_ghost_manip_wrap_angle_pi(f32 angle) {
    f32 wrapped = angle - kEnbMath_TwoPiF32 * (f32)(s32)(angle / kEnbMath_TwoPiF32);
    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

void EnbGhostActor_OnRenderSlot20(void *actor_raw) {
    EnbGhostActor_StepSlot20(actor_raw);
}

void EnbGhostActor_OnRenderSlot19(void *actor_raw, void *render_ctx) {
    EnbGhostActor_StepSlot19(actor_raw, render_ctx);
}

EnbGhostTargetInfo *EnbGhostActor_EvalTargetState(EnbGhostTargetInfo *out_info, void *actor_raw) {
    EnbGhostManipActor *actor = actor_raw;
    EnbGhostManipVmdCtrl *vmd_ctrl = actor->vmd_ctrl;
    const EnbGhostManipRouteTable *route_tbl = actor->route_tbl;
    f32 min_dist = route_tbl->min_dist;
    f32 max_dist = route_tbl->max_dist;

    if (vmd_ctrl == NULL) {
        enb_ghost_target_info_set_default(out_info);
        return out_info;
    }

    const EnbGhostManipVmdNode *node = vmd_ctrl->target_node;
    const EnbVec3f *node_pos = &node->pos;
    u32 state = (u32)vmd_ctrl->state_byte;
    if (state >= 7U) {
        enb_ghost_target_info_set_default(out_info);
        return out_info;
    }

    switch (state) {
        case ENB_GHOST_TARGET_STATE_ACTIVE_A:
        case ENB_GHOST_TARGET_STATE_ACTIVE_B: {
            out_info->pos.x = node_pos->x;
            out_info->pos.y = node_pos->y;
            out_info->pos.z = node_pos->z;
            out_info->pos.w = 1.0f;
            out_info->active = 1U;
            out_info->min_dist = min_dist;
            out_info->active_dist = route_tbl->active_dist;
            out_info->max_dist = max_dist;
            break;
        }
        case ENB_GHOST_TARGET_STATE_CONDITIONAL: {
            u32 actor_id = (u32)actor->vtable->get_id(actor);
            u32 doc_key = ((actor_id & 0xFFFFU) << 16) | 4U;
            EnbWorldCore *world = gEnbWorld_ActiveInstance;
            if (EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, doc_key, 0) != 0) {
                enb_ghost_target_info_set_default(out_info);
            } else {
                out_info->pos.x = node_pos->x;
                out_info->pos.y = node_pos->y;
                out_info->pos.z = node_pos->z;
                out_info->pos.w = 1.0f;
                out_info->active = 0U;
                out_info->min_dist = min_dist;
                out_info->active_dist = actor->route_tbl->step_dist;
                out_info->max_dist = max_dist;
            }
            break;
        }
        default: {
            enb_ghost_target_info_set_default(out_info);
            break;
        }
    }

    return out_info;
}

s32 EnbGhostActor_CheckSphereHit(void *actor_raw, EnbGhostRangeOut *out_hit, const EnbCylCollider *sphere) {
    EnbGhostManipActor *actor = actor_raw;
    if (actor->vtable->can_interact(actor) == 0) {
        return 0;
    }

    const EnbVec3f *center = actor->range_hook.pos_ptr;
    f32 actor_radius = actor->range_hook.radius;
    f32 sum_radius = actor_radius + sphere->radius;
    f32 dx = sphere->pos.x - center->x;
    f32 dz = sphere->pos.z - center->z;
    f32 dy = sphere->pos.y - center->y;

    if (dx > sum_radius || dz > sum_radius || dx < -sum_radius || dz < -sum_radius) {
        return 0;
    }
    if (dy > sphere->height || dy < -actor->range_hook.half_height) {
        return 0;
    }

    f32 horiz_dist = sqrtf(dx * dx + dz * dz);
    if (horiz_dist > sum_radius) {
        return 0;
    }

    f32 penetration = sum_radius - horiz_dist;
    f32 zero_min = 0.0f;
    f32 one_max = 1.0f;
    f32 norm_ratio = penetration / (0.6f * actor_radius);
    const f32 *clamped_ptr = EnbMath_ClampF32Ptr(&zero_min, &norm_ratio, &one_max);
    f32 zero_y = 0.0f;
    f32 len_3d = sqrtf(dx * dx + dz * dz + zero_y);
    if (len_3d > 0.0f) {
        dx /= len_3d;
        zero_y /= len_3d;
        dz /= len_3d;
    }

    f32 push_scale = penetration * (*clamped_ptr);
    f32 vx = dx * push_scale;
    f32 vy = zero_y * push_scale;
    f32 vz = dz * push_scale;
    f32 mag = sqrtf(vx * vx + vy * vy + vz * vz);

    out_hit->distance = mag;
    out_hit->dir.x = vx / mag;
    out_hit->dir.y = vy / mag;
    out_hit->dir.z = vz / mag;
    out_hit->dir.w = 1.0f;
    return 1;
}

s32 EnbGhostActor_CheckVisibilityCone(void *actor_raw, void *probe_out_raw, const void *seg_raw) {
    EnbGhostManipActor *actor = actor_raw;
    const EnbGhostManipAreaB *event_b = actor->event_b;
    const EnbVec3f *center = actor->range_hook.pos_ptr;
    const EnbSegment3f *seg = seg_raw;
    f32 sum_range = event_b->sight_range + event_b->box_width;

    f32 dx = seg->start.x - center->x;
    f32 dy = seg->start.y - center->y;
    f32 dz = seg->start.z - center->z;

    if (dx < -sum_range || dz < -sum_range || dx > sum_range || dz > sum_range) {
        return 0;
    }
    if ((dx * dx + dz * dz) > (sum_range * sum_range)) {
        return 0;
    }

    EnbMat44 transp_mtx;
    EnbMat44 local_copy;
    sceVu0TransposeMatrix(&transp_mtx, &actor->probe_mtx);
    sceVu0CopyMatrix(&local_copy, &transp_mtx);

    f32 local_x = local_copy.m[0][0] * dx + local_copy.m[1][0] * dy + local_copy.m[2][0] * dz;
    f32 local_z = local_copy.m[0][2] * dx + local_copy.m[1][2] * dy + local_copy.m[2][2] * dz;
    f32 raw_angle = Crt_InternalHelper_763(local_x, local_z);
    f32 wrapped = enb_ghost_manip_wrap_angle_pi(raw_angle);

    if (wrapped < event_b->min_angle) {
        wrapped += 360.0f * kEnbMath_DegToRadF32;
    }
    if (wrapped < event_b->min_angle || wrapped > event_b->max_angle) {
        return 0;
    }

    EnbGhostVisibilityHook hook;
    enb_ghost_set_hook_vtable(&hook, kEnbGhostRenderHook_Vtable);
    hook.sub_vtable_or_obj = kEnbGhostRenderHookSub_Vtable;
    EnbGhostRenderHook_Init(&hook);
    hook.sub_vtable_or_obj = kEnbGhostRenderHookEx_Vtable;
    EnbGhostRenderHook_SetRange(&hook, probe_out_raw, event_b->box_width, event_b->box_height);

    const EnbVec3f *hook_pos = hook.pos_ref;
    EnbCylCollider cyl;
    cyl.pos.x = hook_pos->x;
    cyl.pos.y = hook_pos->y;
    cyl.pos.z = hook_pos->z;
    cyl.reserved_w = 1.0f;
    cyl.height = hook.max_range;
    cyl.radius = hook.min_range;

    s32 hit = EnbGeom_IntersectSegmentCollider(&cyl, seg, probe_out_raw) != 0;
    hook.sub_vtable_or_obj = kEnbDrawBase_Vtable;
    enb_ghost_set_hook_vtable(&hook, &kEnbMiBase_Vtable);
    return hit;
}

EnbGhostObj *EnbGhostActor_GetModelObjAlt(const void *actor_raw) {
    const EnbGhostManipActor *actor = actor_raw;
    return actor->model_obj;
}

EnbGhostObj *EnbGhostActor_GetModelObj(const void *actor_raw) {
    const EnbGhostManipActor *actor = actor_raw;
    return actor->model_obj;
}

s32 EnbGhostActor_IsTargetRangeActive(const void *actor_raw) {
    const EnbGhostManipActor *actor = actor_raw;
    u32 bit1 = (actor->flags >> 1U) & 1U;
    u32 radius_ok = (actor->range_hook.radius > 0.0f) ? 1U : 0U;
    return (s32)((bit1 & radius_ok) != 0U);
}

s32 EnbGhostActor_ReturnZeroSlot09(void) {
    return 0;
}

void EnbGhostActor_EnterExitProfileScope(void) {
    u32 scope_token = 0U;
    EnbProfileScope_Enter(&scope_token, 0xBU);
    EnbProfileScope_Exit(&scope_token, -1);
}

void EnbGhostActor_ApplyTransformPose(void *actor_raw, const EnbGhostTransformParams *params) {
    EnbGhostManipActor *actor = actor_raw;
    EnbVec4f translation4;
    EnbVec3f translation3;
    EnbGhostRenderMatrixPair mat_pair;

    EnbVec4_CopyFromVec3(&translation4, &params->translation);
    EnbGhostMat44_SetIdentity(&actor->local_mtx);
    EnbGhostMat44_RotateX(&actor->local_mtx, EnbGhostManip_ReadFloatPtr(&params->rotation.x));
    EnbGhostMat44_RotateZ(&actor->local_mtx, EnbGhostManip_ReadFloatPtr(&params->rotation.z));
    EnbGhostMat44_RotateY(&actor->local_mtx, EnbGhostManip_ReadFloatPtr(&params->rotation.y));

    translation3.x = translation4.x;
    translation3.y = translation4.y;
    translation3.z = translation4.z;
    EnbMat44_SetTranslation(&actor->local_mtx, &translation3);
    EnbVu0_CopyMat44(&actor->world_mtx, &actor->local_mtx);

    actor->dirty_flag = 0U;
    EnbMat44_ConstructSelf(&mat_pair.local_mtx);
    EnbMat44_ConstructSelf(&mat_pair.world_mtx);
    EnbGhostActor_BuildTransformMatPair(&mat_pair, &params->translation, &params->rotation);
    EnbGhostModel_SubmitTransform(actor->model_obj, &mat_pair);
}

void EnbGhostActor_BuildTransformMatPair(
    EnbGhostRenderMatrixPair *out_pair,
    const EnbVec3f *pos,
    const EnbVec3f *rot) {
    f32 px = pos->x;
    f32 py = pos->y;
    f32 pz = pos->z;

    sceVu0UnitMatrix(&out_pair->local_mtx);
    sceVu0RotMatrixX(&out_pair->local_mtx, &out_pair->local_mtx, rot->x);
    sceVu0RotMatrixZ(&out_pair->local_mtx, &out_pair->local_mtx, rot->z);
    sceVu0RotMatrixY(&out_pair->local_mtx, &out_pair->local_mtx, rot->y);

    out_pair->local_mtx.m[3][0] = px;
    out_pair->local_mtx.m[3][1] = py;
    out_pair->local_mtx.m[3][2] = pz;
    out_pair->local_mtx.m[3][3] = 1.0f;

    sceVu0CopyMatrix(&out_pair->world_mtx, &out_pair->local_mtx);
    out_pair->dirty_flag = 0U;
}

EnbMat44 *EnbGhostMat44_RotateY(EnbMat44 *mat, f32 angle_rad) {
    sceVu0RotMatrixY(mat, mat, angle_rad);
    return mat;
}

EnbMat44 *EnbGhostMat44_RotateZ(EnbMat44 *mat, f32 angle_rad) {
    sceVu0RotMatrixZ(mat, mat, angle_rad);
    return mat;
}

EnbMat44 *EnbGhostMat44_RotateX(EnbMat44 *mat, f32 angle_rad) {
    sceVu0RotMatrixX(mat, mat, angle_rad);
    return mat;
}

f32 EnbGhostManip_ReadFloatPtr(const f32 *val_ptr) {
    return *val_ptr;
}

EnbMat44 *EnbGhostMat44_SetIdentity(EnbMat44 *mat) {
    sceVu0UnitMatrix(mat);
    return mat;
}

void EnbGhostActor_DrawOrEnqueueRender(void *actor_raw, void *render_ctx_raw, void *cam_ctx_raw) {
    EnbGhostManipActor *actor = actor_raw;
    const EnbGhostManipRenderCtx *render_ctx = render_ctx_raw;
    const EnbGhostManipCamObj *cam_ctx = cam_ctx_raw;
    f32 fade_bounds[4];

    actor->range_hook.radius = actor->event_a->radius;
    actor->range_hook.half_height = actor->event_a->half_height;

    fade_bounds[0] = actor->route_tbl->bounds[0] * actor->speed_scale;
    fade_bounds[1] = actor->route_tbl->bounds[1] * actor->speed_scale;
    if (cam_ctx->vtable->is_alt_bounds(cam_ctx_raw) != 0) {
        fade_bounds[2] = actor->route_tbl->bounds[4] * actor->speed_scale;
        fade_bounds[3] = actor->route_tbl->bounds[5] * actor->speed_scale;
    } else {
        fade_bounds[2] = actor->route_tbl->bounds[2] * actor->speed_scale;
        fade_bounds[3] = actor->route_tbl->bounds[3] * actor->speed_scale;
    }

    EnbGhostVmdCtrl_UpdateFadeBounds(actor->vmd_ctrl, fade_bounds);

    switch ((u32)gEnbDebug_GhostDrawMode) {
        case ENB_GHOST_DRAW_MODE_NORMAL: {
            const EnbGhostManipModelObj *model = actor->model_obj;
            if (model->vtable->is_hidden(actor->model_obj) != 0) {
                return;
            }
            if ((actor->flags & 1U) == 0U && cam_ctx->vtable->is_in_view(cam_ctx_raw, actor_raw) == 0) {
                return;
            }

            const EnbGhostManipVmdCtrl *vmd = actor->vmd_ctrl;
            const EnbGhostRangeLeaf *range_leaf = vmd->range_root->sub_b8->sub_38;
            if (range_leaf->max_z > 0.0f) {
                const EnbVec3f *bone_pos = &vmd->bone_pose->pos;
                const EnbMat44 *view = &render_ctx->view_mtx;
                f32 view_z = view->m[0][2] * bone_pos->x
                           + view->m[1][2] * bone_pos->y
                           + view->m[2][2] * bone_pos->z
                           + view->m[3][2];
                if (view_z > range_leaf->max_z) {
                    return;
                }
            }

            EnbGhostScene_DrawModel(
                actor->vmd_ctrl,
                render_ctx_raw,
                &actor->probe_mtx.m[3][0],
                &actor->probe_mtx,
                &actor->mi3_array,
                &actor->scene->tail_4e60);
            break;
        }
        case ENB_GHOST_DRAW_MODE_ZORDER: {
            if (gEnbGp_State_311 == 1U) {
                EnbVec4f pos4;
                pos4.x = actor->probe_mtx.m[3][0];
                pos4.y = actor->probe_mtx.m[3][1];
                pos4.z = actor->probe_mtx.m[3][2];
                pos4.w = 1.0f;
                EnbDrawZOrderTable_EnqueueProjected(
                    EnbPtr_AdvanceBytes(render_ctx_raw, 0x190),
                    0xB,
                    &actor->range_hook.sub_vtable,
                    &pos4);
            }
            break;
        }
        case ENB_GHOST_DRAW_MODE_BOUNDS: {
            EnbVec4f pos4;
            u32 rgba_color = ENB_GHOST_DEBUG_COLOR_BLUE;
            pos4.x = actor->probe_mtx.m[3][0];
            pos4.y = actor->probe_mtx.m[3][1];
            pos4.z = actor->probe_mtx.m[3][2];
            pos4.w = 1.0f;
            EnbGhostScene_AddEnvLightSlotA(
                render_ctx_raw,
                &pos4,
                &rgba_color,
                actor->event_b->box_width,
                actor->event_b->box_height);
            break;
        }
        case ENB_GHOST_DRAW_MODE_FORCE_MESH: {
            EnbGhostScene_DrawModel(
                actor->vmd_ctrl,
                render_ctx_raw,
                &actor->probe_mtx.m[3][0],
                &actor->probe_mtx,
                &actor->mi3_array,
                &actor->scene->tail_4e60);
            break;
        }
        default:
            break;
    }
}

s32 EnbGhostActor_HookSlot02Zero(void) {
    return 0;
}

s32 EnbGhostActor_HookSlot05Zero(void) {
    return 0;
}

void EnbGhostActor_StepVmdCtrlClear(void *actor_raw) {
    EnbGhostManipActor *actor = actor_raw;
    if (actor->vmd_ctrl != NULL) {
        EnbGhostVmdCtrl_ClearRuntime(actor->vmd_ctrl);
    }
}

void EnbGhostActor_StepSoundSlotsAndTarget(void *actor_raw, f32 dt) {
    EnbGhostManipActor *actor = actor_raw;
    EnbGhostModelRefProbe ref_probe;
    s32 i;

    const EnbGhostManipModelObj *model_obj = actor->model_obj;
    model_obj->vtable->step_model(actor->model_obj, dt);
    ref_probe.table_ptr = gEnbData_Table_272;
    ref_probe.model_obj = actor->model_obj;

    if (actor->sound_slot_count > 0) {
        f32 dt_frames = 60.0f * dt;
        for (i = 0; i < actor->sound_slot_count; i++) {
            EnbGhostSoundSlot *slot = &actor->sound_slots[i];
            if (slot->active_flag != 0U && slot->timer >= 0.0f) {
                EnbGhostSoundEvalCursor cursor;
                EnbGhostSound_QueryKeyframes(&cursor, slot, slot->mode, dt_frames);
                while (cursor.cur_node != NULL && cursor.cur_node != cursor.end_node) {
                    EnbGhostSound_SyncRefTimer(&ref_probe, &slot->mode);
                    if (slot->timer < 0.0f) {
                        break;
                    }
                    EnbGhostSoundKeyNode *cur_key = cursor.cur_node;
                    u8 prev_val = cur_key->value;
                    EnbGhostSoundKeyNode *next_key = EnbPtr_AdvanceBytes(cur_key, (s32)cur_key->stride);
                    cursor.cur_node = next_key;
                    cursor.changed_flag = (u8)(prev_val != next_key->value);
                }

                if (cursor.changed_flag != 0U) {
                    slot->timer = (slot->loop_flag != 0U) ? 0.0f : -1.0f;
                } else {
                    slot->timer += dt_frames;
                }
            }
        }
    }

    if (actor->scene != NULL && actor->vmd_ctrl != NULL) {
        EnbGhostTargetInfo target_info;
        EnbGhostActor_EvalTargetState(&target_info, actor);
        EnbGhostScene_SubmitTarget(&actor->scene->target_mgr_4cac, &target_info);
    }
}
