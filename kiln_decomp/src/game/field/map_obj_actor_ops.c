#include "field/map_obj_actor_ops.h"

#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#include <math.h>

extern void EnbGhostScene_DestroyTargetPoolSlots(void *scene_raw, void *slot_raw);

static f32 EnbMapObjActor_WrapAngleRad(f32 angle) {
    s32 turns = (s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * (f32)turns);
    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static void EnbMapObjActor_TransformPoint(EnbVec4f *out, const EnbMat44 *mat, const EnbVec4f *v) {
    out->x = mat->m[0][0] * v->x + mat->m[1][0] * v->y + mat->m[2][0] * v->z + mat->m[3][0] * v->w;
    out->y = mat->m[0][1] * v->x + mat->m[1][1] * v->y + mat->m[2][1] * v->z + mat->m[3][1] * v->w;
    out->z = mat->m[0][2] * v->x + mat->m[1][2] * v->y + mat->m[2][2] * v->z + mat->m[3][2] * v->w;
    out->w = mat->m[0][3] * v->x + mat->m[1][3] * v->y + mat->m[2][3] * v->z + mat->m[3][3] * v->w;
}

static void EnbMapObjActor_BuildBasisAndCenter(
    const EnbMapObjActor *actor,
    EnbMat44 *out_inv_mat,
    EnbVec4f *out_center) {
    EnbMat44 basis_mat;
    EnbVec3f *fwd;
    EnbVec4f local_offset;

    EnbMat44_ConstructSelf(&basis_mat);
    basis_mat.m[2][0] = actor->world_mat_d0.m[2][0];
    basis_mat.m[2][1] = 0.0f;
    basis_mat.m[2][2] = actor->world_mat_d0.m[2][2];

    fwd = EnbMapObjVec3_Normalize(EnbMapObjMat44_GetRow2Ptr(&basis_mat));
    basis_mat.m[0][0] = fwd->z;
    basis_mat.m[0][1] = 0.0f;
    basis_mat.m[0][2] = -fwd->x;
    basis_mat.m[0][3] = 0.0f;

    basis_mat.m[1][0] = 0.0f;
    basis_mat.m[1][1] = 1.0f;
    basis_mat.m[1][2] = 0.0f;
    basis_mat.m[1][3] = 0.0f;

    basis_mat.m[2][3] = 0.0f;
    basis_mat.m[3][0] = actor->world_mat_d0.m[3][0];
    basis_mat.m[3][1] = actor->world_mat_d0.m[3][1];
    basis_mat.m[3][2] = actor->world_mat_d0.m[3][2];
    basis_mat.m[3][3] = 1.0f;

    EnbVu0_ApplyTransformToMat(out_inv_mat, &basis_mat);

    local_offset = actor->ctrl->offset;
    local_offset.w = 1.0f;
    EnbMapObjActor_TransformPoint(out_center, out_inv_mat, &local_offset);
}

static s32 EnbMapObjActor_CheckYawCone(
    const EnbMapObjOpsCtrlData *ctrl,
    const EnbMat44 *inv_mat,
    const EnbVec4f *center,
    const EnbVec3f *query_pos) {
    f32 base_yaw;
    f32 target_yaw;
    f32 rel_yaw;

    base_yaw = Crt_InternalHelper_763(inv_mat->m[2][0], inv_mat->m[2][2]);
    base_yaw = EnbMapObjActor_WrapAngleRad(base_yaw);
    target_yaw = Crt_InternalHelper_763(query_pos->x - center->x, query_pos->z - center->z);
    target_yaw = EnbMapObjActor_WrapAngleRad(target_yaw);
    rel_yaw = EnbMapObjActor_WrapAngleRad(target_yaw - base_yaw);

    return (rel_yaw >= ctrl->min_angle && rel_yaw <= ctrl->max_angle) ? 1 : 0;
}

static s32 EnbMapObjActor_TestCylinderSegment(
    const EnbMapObjOpsCtrlData *ctrl,
    const EnbVec4f *center,
    const EnbSegment3f *seg,
    EnbVec2f *out_t_range) {
    EnbGhostVisibilityHook cyl_hook;
    EnbCylCollider cyl;
    const EnbVec3f *pos_ref;
    s32 hit;

    cyl_hook.sub_vtable_or_obj = kEnbGhostRenderHookEx_Vtable;
    cyl_hook.vtable = (const void *)kEnbGhostRenderHook_Vtable;
    EnbGhostRenderHook_Init(&cyl_hook);
    EnbGhostRenderHook_SetRange(&cyl_hook, center, ctrl->radius, ctrl->half_height);

    pos_ref = cyl_hook.pos_ref;
    cyl.pos = *pos_ref;
    cyl.reserved_w = 1.0f;
    cyl.height = cyl_hook.max_range;
    cyl.radius = cyl_hook.min_range;

    hit = EnbGeom_IntersectSegmentCollider(&cyl, seg, out_t_range);
    return (hit != 0) ? 1 : 0;
}

static void EnbMapObjActor_BuildWorldWorkMatrix(
    EnbMapObjRenderCtxView *ctx_view,
    const EnbMat44 *actor_world_mat) {
    EnbMat44 local_cam;
    EnbMat44 cam_inv_copy;
    EnbMat44 rot_basis;
    EnbMat44 combined;

    EnbVu0_CopyMat44(&ctx_view->work_mat_120, actor_world_mat);
    EnbVu0_MulMatrices(&local_cam, &ctx_view->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(ctx_view));
    EnbVu0_CopyMat44(&ctx_view->work_mat_160, &local_cam);
    EnbVu0_IdentityMatPtr(&ctx_view->work_mat_160);
    EnbVu0_LoadWorkMatrix(&ctx_view->work_mat_160);
    EnbVu0_ApplyTransformToMat(&rot_basis, actor_world_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&rot_basis, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&rot_basis, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&rot_basis, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&rot_basis, 3), 0.0f, 0.0f, 0.0f, 1.0f);
    EnbVu0_CopyMat3x3Rows(&cam_inv_copy, &ctx_view->cam_mat_a0);
    EnbVu0_MulMatrices(&combined, &rot_basis, &cam_inv_copy);
    EnbVu0_CopyMat44(&ctx_view->work_mat_1a0, &combined);
}

/* 0x001E8000 */
s32 EnbMapObjActor_GetStateFlagSlot14(const void *actor_raw) {
    const EnbMapObjActor *actor = actor_raw;
    return actor->slot_state_1c;
}

/* 0x001E8010 */
s32 EnbMapObjActor_GetStateFlagSlot13(const void *actor_raw) {
    const EnbMapObjActor *actor = actor_raw;
    return actor->slot_state_1c;
}

/* 0x001E8020 */
void EnbMapObjActor_ApplyTransform(void *actor_raw, const EnbMat44 *mat) {
    EnbMapObjActor *actor = actor_raw;
    EnbMat44 copy_a;
    EnbMat44 copy_b;

    sceVu0CopyMatrix(&copy_a, mat);
    sceVu0CopyMatrix(&copy_b, &copy_a);
    sceVu0CopyMatrix(&actor->world_mat_d0, &copy_b);
    sceVu0CopyMatrix(&actor->local_mat_90, mat);
    actor->dirty_110 = 0;
    EnbMapObjCtrl_UpdateWorldPose(actor);
}

/* 0x001E8090 */
void EnbMapObjActor_DestroyRenderTargets(void *actor_raw, void *render_ctx) {
    EnbMapObjActor *actor = actor_raw;
    EnbGhostScene_DestroyTargetPoolSlots(render_ctx, actor->light_pool_slot_20);
}

/* 0x001E80A0 */
void EnbMapObjActor_StepRenderTargets(void *actor_raw, void *render_ctx) {
    EnbMapObjActor *actor = actor_raw;
    EnbMapObjRenderUnitView *unit = (EnbMapObjRenderUnitView *)actor->unit_view.unit_obj_30;

    EnbGhostScene_RenderTargetPool(
        render_ctx,
        actor->light_pool_slot_20,
        unit->render_flags_b8,
        &actor->world_mat_d0);
    EnbGhostActor_StepSlot19(actor, render_ctx);
}

/* 0x001E80F0 */
s32 EnbMapObjActor_QuerySlotBitState(const void *actor_raw, s32 bit_index) {
    const EnbMapObjActor *actor = actor_raw;
    const EnbMapObjOpsCtrlData *ctrl = actor->ctrl;
    u32 mask = 1U << ((u32)bit_index & 0xFFU);

    if ((ctrl->slot_mask & mask) != 0U) {
        return ctrl->query_state;
    }
    return -1;
}

/* 0x001E8120 */
s32 EnbMapObjActor_DispatchSubSlot24(void *actor_raw, void *query_arg, void *query_out) {
    EnbMapObjActor *actor = actor_raw;
    EnbMapObjActor *sub = actor->sub_120;

    if (sub == NULL) {
        return 0;
    }
    if (actor->vtable->can_dispatch_slot5c(actor) == 0) {
        return 0;
    }
    return sub->vtable->dispatch_slot24(sub, query_arg, query_out);
}

/* 0x001E81A0 */
s32 EnbMapObjActor_DispatchSubSlot20(void *actor_raw, void *query_arg, void *query_out) {
    EnbMapObjActor *actor = actor_raw;
    EnbMapObjActor *sub = actor->sub_120;

    if (sub == NULL) {
        return 0;
    }
    if (actor->vtable->can_dispatch_slot5c(actor) == 0) {
        return 0;
    }
    return sub->vtable->dispatch_slot20(sub, query_arg, query_out);
}

/* 0x001E8220 */
s32 EnbWorld_RaycastSubRegion(void *actor, f32 *out_t, const void *ray_origin, f32 inv_dist) {
    EnbMapObjActor *map_actor = actor;
    const EnbSegment3f *seg = ray_origin;
    const EnbMapObjOpsCtrlData *ctrl = map_actor->ctrl;
    EnbMat44 inv_mat;
    EnbVec4f center;
    EnbSegment3f scaled_seg;
    f32 hit_ratio;
    s32 hit;

    EnbMapObjActor_BuildBasisAndCenter(map_actor, &inv_mat, &center);

    if (ctrl->active_flag != 0) {
        if (EnbMapObjActor_CheckYawCone(ctrl, &inv_mat, &center, &seg->start) == 0) {
            return 0;
        }
        if (ctrl->radius != 0.0f) {
            hit = EnbMapObjActor_TestCylinderSegment(ctrl, &center, seg, (EnbVec2f *)out_t);
        } else {
            if (map_actor->sub_120 == NULL) {
                return 0;
            }
            hit = map_actor->sub_120->vtable->raycast_slot1c(map_actor->sub_120, out_t, seg);
        }
    } else {
        if (map_actor->sub_120 == NULL) {
            return 0;
        }
        hit = map_actor->sub_120->vtable->raycast_slot1c(map_actor->sub_120, out_t, seg);
    }

    if (hit == 0) {
        return 0;
    }

    scaled_seg = *seg;
    scaled_seg.delta.x *= *out_t;
    scaled_seg.delta.y *= *out_t;
    scaled_seg.delta.z *= *out_t;
    scaled_seg.delta_w = 1.0f;

    hit_ratio = sqrtf(
        scaled_seg.delta.x * scaled_seg.delta.x +
        scaled_seg.delta.y * scaled_seg.delta.y +
        scaled_seg.delta.z * scaled_seg.delta.z) * inv_dist;
    return (hit_ratio <= ctrl->max_ratio) ? 1 : 0;
}

/* 0x001E8800 */
void *EnbMapObjVec3_Normalize(void *vec_raw) {
    EnbVec3f *vec = vec_raw;
    f32 len = sqrtf(vec->x * vec->x + vec->y * vec->y + vec->z * vec->z);

    if (len > 0.0f) {
        f32 inv = 1.0f / len;
        vec->x *= inv;
        vec->y *= inv;
        vec->z *= inv;
    }
    return vec_raw;
}

/* 0x001E8870 */
void *EnbMapObjMat44_GetRow2Ptr(void *mat_raw) {
    EnbMat44 *mat = mat_raw;
    return &mat->m[2][0];
}

/* 0x001E8880 */
s32 EnbMapObjActor_SweepSubRegion(void *actor_raw, void *out_hit_raw, const void *seg_raw) {
    EnbMapObjActor *actor = actor_raw;
    const EnbSegment3f *seg = seg_raw;
    const EnbMapObjOpsCtrlData *ctrl = actor->ctrl;
    EnbMat44 inv_mat;
    EnbVec4f center;
    EnbSegment3f seg_copy;
    f32 xz_len;

    EnbMapObjActor_BuildBasisAndCenter(actor, &inv_mat, &center);
    seg_copy = *seg;

    xz_len = sqrtf(seg_copy.delta.x * seg_copy.delta.x + seg_copy.delta.z * seg_copy.delta.z);
    if (xz_len <= 0.0f) {
        return 0;
    }
    if (xz_len > ctrl->max_range) {
        f32 scale = ctrl->max_range / xz_len;
        seg_copy.delta.x *= scale;
        seg_copy.delta.y *= scale;
        seg_copy.delta.z *= scale;
        seg_copy.delta_w = 1.0f;
    }

    if (ctrl->active_flag != 0) {
        if (EnbMapObjActor_CheckYawCone(ctrl, &inv_mat, &center, &seg_copy.start) == 0) {
            return 0;
        }
        if (ctrl->radius != 0.0f) {
            f32 limit = ctrl->max_range + ctrl->radius;
            f32 dx = seg_copy.start.x - center.x;
            f32 dz = seg_copy.start.z - center.z;
            if (dz < -limit || dx < -limit || dz > limit || dx > limit) {
                return 0;
            }
            if ((dx * dx + dz * dz) > (limit * limit)) {
                return 0;
            }
            return EnbMapObjActor_TestCylinderSegment(ctrl, &center, &seg_copy, out_hit_raw);
        }
    }

    if (actor->sub_120 == NULL) {
        return 0;
    }
    return actor->sub_120->vtable->raycast_slot1c(actor->sub_120, out_hit_raw, &seg_copy);
}

/* 0x001E8E70 */
s32 EnbMapObjActor_ForwardSubRaycast(void *actor_raw, void *out_hit_raw, const void *seg_raw) {
    EnbMapObjActor *actor = actor_raw;
    EnbMapObjActor *sub = actor->sub_120;

    if (sub == NULL) {
        return 0;
    }
    return sub->vtable->raycast_slot1c(sub, out_hit_raw, seg_raw);
}

/* 0x001E8EA0 */
void EnbMapObjActor_ApplyPosRotTransform(void *actor_raw, const void *pose_raw) {
    const EnbGhostSubNodeCPoseInput *pose = pose_raw;
    EnbGhostRenderMatrixPair mat_pair;

    EnbMat44_ConstructSelf(&mat_pair.local_mtx);
    EnbMat44_ConstructSelf(&mat_pair.world_mtx);
    EnbGhostActor_BuildTransformMatPair(&mat_pair, &pose->pos, &pose->rot);
    EnbMapObjActor_ApplyTransform(actor_raw, &mat_pair.world_mtx);
}

/* 0x001E8F00 */
void EnbMapObjActor_SubmitModel(void *actor_raw, void *render_ctx) {
    EnbMapObjActor *actor = actor_raw;
    EnbMapObjRenderCtxView *ctx_view = render_ctx;
    u32 scope_token = 0U;

    EnbProfileScope_Enter(&scope_token, 0xAU);
    if ((ctx_view->render_target->flags_5d8 & 1U) != 0U) {
        EnbMapObjActor_BuildWorldWorkMatrix(ctx_view, &actor->world_mat_d0);
        ctx_view->light_array = actor->light_pool_slot_20;
        if (actor->light_list_70 != NULL) {
            ctx_view->light_list = actor->light_list_70;
        }
    }

    EnbMapObjActor_BuildWorldWorkMatrix(ctx_view, &actor->world_mat_d0);
    ctx_view->light_array = actor->light_pool_slot_20;
    EnbModelMatrixSlot_SubmitVmdSlot(&actor->mat_slot, 4, ctx_view);
    EnbProfileScope_Exit(&scope_token, -1);
}

/* 0x001E9150 */
void EnbMapObjActor_SubmitDrawQueue(void *actor_raw, void *render_ctx) {
    EnbMapObjActor *actor = actor_raw;
    EnbMapObjRenderCtxView *ctx_view = render_ctx;
    EnbMat44 inv_mat;
    EnbVec4f center;
    const u8 *mode_table;
    u8 draw_mode;

    EnbMapObjActor_BuildBasisAndCenter(actor, &inv_mat, &center);
    mode_table = &gEnbDebug_MapDrawMode;
    draw_mode = mode_table[actor->ctrl->active_flag];

    if (draw_mode == 0U) {
        EnbVmdCtrlObject *slot0;
        s32 use_direct = 0;

        if ((actor->state_flags_08 & 1U) == 0U) {
            return;
        }
        slot0 = EnbModelMatrixSlot_GetVmdSlot(&actor->mat_slot, 0);
        if (slot0 != NULL && slot0->vmd_data != NULL) {
            const EnbMapObjVmdRoot *root = (const EnbMapObjVmdRoot *)slot0->vmd_data;
            const EnbMapObjVmdBounds *bounds = root->header_00->bounds_38;
            if (bounds->min_proj_z_08 > 0.0f) {
                EnbVec4f world_pos;
                EnbVec4f view_pos;

                world_pos.x = actor->world_mat_d0.m[3][0];
                world_pos.y = actor->world_mat_d0.m[3][1];
                world_pos.z = actor->world_mat_d0.m[3][2];
                world_pos.w = 1.0f;
                EnbMapObjActor_TransformPoint(&view_pos, &ctx_view->screen_proj_60, &world_pos);
                if (view_pos.z <= bounds->min_proj_z_08) {
                    return;
                }
            }
            if (actor->ctrl->active_flag != 0 && bounds->cull_flag_04 != 0U) {
                use_direct = 1;
            }
        }

        if (actor->ctrl->active_flag == 0) {
            if (gEnbGp_State_304 == 1U) {
                EnbDrawZOrderTable_EnqueueProjected(
                    ctx_view->zorder_table_190,
                    3,
                    actor->payload_04,
                    (const EnbVec4f *)&actor->world_mat_d0.m[3][0]);
            }
            if (actor->unit_view.unit_obj_30 != NULL &&
                EnbModelMatrixSlot_GetVmdSlot(&actor->mat_slot, 1) != NULL &&
                gEnbGp_State_307 == 1U) {
                EnbDrawZOrderTable_EnqueueProjected(
                    ctx_view->zorder_table_190,
                    6,
                    actor->payload_124,
                    (const EnbVec4f *)&actor->world_mat_d0.m[3][0]);
            }
            if (gEnbGp_State_306 == 1U) {
                EnbDrawZOrderTable_EnqueueProjected(
                    ctx_view->zorder_table_190,
                    4,
                    actor->payload_148,
                    (const EnbVec4f *)&actor->world_mat_d0.m[3][0]);
            }
        } else {
            if (gEnbGp_State_305 == 1U) {
                if (use_direct != 0) {
                    EnbDrawZOrderTable_EnqueueDirect(
                        ctx_view->zorder_table_190,
                        3,
                        actor->payload_04,
                        (s32)(sptr)slot0->vmd_data);
                } else {
                    EnbDrawZOrderTable_EnqueueProjected(
                        ctx_view->zorder_table_190,
                        3,
                        actor->payload_04,
                        (const EnbVec4f *)&actor->world_mat_d0.m[3][0]);
                }
            }
            if (gEnbGp_State_306 == 1U) {
                EnbDrawZOrderTable_EnqueueProjected(
                    ctx_view->zorder_table_190,
                    4,
                    actor->payload_148,
                    (const EnbVec4f *)&actor->world_mat_d0.m[3][0]);
            }
        }
    } else if (draw_mode == 1U) {
        if (actor->sub_120 != NULL && gEnbGp_State_310 == 1U) {
            EnbDrawZOrderTable_EnqueueProjected(
                ctx_view->zorder_table_190,
                0xA,
                actor->sub_120->payload_04,
                (const EnbVec4f *)&actor->world_mat_d0.m[3][0]);
        }
    } else if (draw_mode == 2U) {
        if (actor->ctrl->active_flag != 0) {
            if (actor->ctrl->radius != 0.0f) {
                s32 debug_color = (s32)0x80FF0000U;
                EnbVec4f light_pos = center;
                EnbGhostScene_AddEnvLightSlotA(
                    ctx_view,
                    &light_pos,
                    &debug_color,
                    actor->ctrl->radius,
                    actor->ctrl->half_height);
            } else if (actor->sub_120 != NULL && gEnbGp_State_310 == 1U) {
                EnbDrawZOrderTable_EnqueueProjected(
                    ctx_view->zorder_table_190,
                    0xA,
                    actor->sub_120->payload_04,
                    (const EnbVec4f *)&actor->world_mat_d0.m[3][0]);
            }
        }
    } else if (draw_mode == 3U) {
        EnbVec4f cone_pos = center;
        f32 angle_span = actor->ctrl->max_angle - actor->ctrl->min_angle;
        f32 full_circle = 360.0f * kEnbMath_DegToRadF32;

        if (angle_span < 0.0f) {
            angle_span = -angle_span;
        }
        if (angle_span < full_circle) {
            EnbMat44 cone_mat;
            s32 cone_color = (s32)0x80FFFF00U;
            f32 min_ang = actor->ctrl->min_angle;
            f32 max_ang = actor->ctrl->max_angle;

            sceVu0CopyMatrix(&cone_mat, &inv_mat);
            cone_mat.m[3][0] = cone_pos.x;
            cone_mat.m[3][1] = cone_pos.y - (0.5f * actor->ctrl->half_height);
            cone_mat.m[3][2] = cone_pos.z;
            cone_mat.m[3][3] = 1.0f;
            EnbGhostScene_AddEnvPointLight(
                ctx_view,
                &cone_mat,
                &min_ang,
                &max_ang,
                &cone_color,
                actor->ctrl->max_range,
                0.1f);
        } else {
            s32 range_color = (s32)0x80FFFF00U;
            EnbGhostScene_AddEnvLightSlotA(
                ctx_view,
                &cone_pos,
                &range_color,
                actor->ctrl->max_range,
                0.1f);
        }
    }
}

/* 0x001E9720 */
void EnbGhostSubNodeC_NoOp(void *node_raw) {
    (void)node_raw;
}

/* 0x001E9730 */
void EnbGhostSubNodeC_SubmitReflModel(void *node_raw, void *render_ctx) {
    EnbGhostSubNodeC *node = node_raw;
    EnbMapObjRenderCtxView *ctx_view = render_ctx;

    if (gEnbVmd_ReflAllPassFlag != 0 && gEnbVmd_DrawReflModelFlag != 0) {
        EnbMapObjActor *actor = node->actor;
        EnbMapObjActor_BuildWorldWorkMatrix(ctx_view, &actor->world_mat_d0);
        ctx_view->light_array = actor->light_pool_slot_20;
        EnbModelMatrixSlot_SubmitVmdSlot(&actor->mat_slot, 1, ctx_view);
    }
}
