/* Echo Night - Beyond MI3 hierarchical skeletal animation node and player runtime. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "math/vec_ops.h"
#include "actor/mi3_player.h"

#define ENB_MI3_FLAG_PAUSED      0x01U
#define ENB_MI3_FLAG_EULER_XZY   0x02U
#define ENB_MI3_FLAG_LOCK_MATRIX 0x04U
#define ENB_MI3_FLAG_LOCK_MOTION 0x80U
#define ENB_MI3_MAX_FRAME_BITS   0x7F7FFFFFU

static void enb_ensure_mi3_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbMi3_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static f32 enb_wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    f32 turns = (f32)(s32)(angle / two_pi);
    f32 wrapped = angle - (two_pi * turns);

    if (wrapped > pi) {
        wrapped -= two_pi;
    } else if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

static void enb_scale_matrix_axes(EnbMat44 *mat, const EnbVec3f *scale) {
    mat->m[0][0] *= scale->x;
    mat->m[0][1] *= scale->x;
    mat->m[0][2] *= scale->x;
    mat->m[1][0] *= scale->y;
    mat->m[1][1] *= scale->y;
    mat->m[1][2] *= scale->y;
    mat->m[2][0] *= scale->z;
    mat->m[2][1] *= scale->z;
    mat->m[2][2] *= scale->z;
}

/* Compute linear blend progress clamped to [0, 1] once elapsed reaches duration. */
f32 EnbMi3_CalcLinearBlendAlpha(f32 elapsed, f32 duration) {
    if (duration <= elapsed) {
        return 1.0f;
    }
    return elapsed / duration;
}

/* Subtract rhs from lhs component-wise into out. */
void EnbMi3_SubVec3(EnbVec3f *out, const EnbVec3f *lhs, const EnbVec3f *rhs) {
    f32 dx = lhs->x - rhs->x;
    f32 dy = lhs->y - rhs->y;
    f32 dz = lhs->z - rhs->z;

    out->x = dx;
    out->y = dy;
    out->z = dz;
}

/* Reset an MI3 node's transform, track player, hierarchy links, and blend callback. */
void EnbMi3Obj_Reset(EnbMi3Obj *obj) {
    obj->group_mask = 1U;
    obj->flags = 0U;
    obj->pos.x = 0.0f;
    obj->pos.y = 0.0f;
    obj->pos.z = 0.0f;
    obj->rot.x = 0.0f;
    obj->rot.y = 0.0f;
    obj->rot.z = 0.0f;
    obj->scale.x = 1.0f;
    obj->scale.y = 1.0f;
    obj->scale.z = 1.0f;
    sceVu0UnitMatrix(obj->local_matrix.m);
    obj->anim_player.cur_frame = 0.0f;
    obj->anim_player.start_frame = 0.0f;
    obj->anim_player.end_frame = 0.0f;
    obj->anim_player.total_frames = 0;
    obj->anim_player.node_index = -1;
    obj->anim_player.motion_ptr = NULL;
    obj->anim_player.node_track_ptr = NULL;
    obj->anim_player.cur_keyframe = NULL;
    obj->anim_player.loop_flag = 0U;
    obj->blend_timer = 0.0f;
    obj->bind_target = NULL;
    obj->parent = NULL;
    obj->first_child = NULL;
    obj->next_sibling = NULL;
    obj->blend_curve_fn = EnbMi3_CalcLinearBlendAlpha;
}

/* Non-virtual reset wrapper called by MI3 node lifecycle methods. */
void EnbMi3Obj_ResetBase(EnbMi3Obj *obj) {
    EnbMi3Obj_Reset(obj);
}

/* Construct an MI3 node, bind its vtable, and reset all state fields. */
EnbMi3Obj *EnbMi3Obj_Construct(EnbMi3Obj *obj) {
    obj->vtable = &kEnbMiBase_Vtable;
    obj->vtable = &kEnbMi3Obj_Vtable;
    obj->pos_w = 1.0f;
    obj->scale_w = 1.0f;
    obj->anim_player.cur_frame = 0.0f;
    obj->anim_player.start_frame = 0.0f;
    obj->anim_player.end_frame = 0.0f;
    obj->anim_player.total_frames = 0;
    obj->anim_player.node_index = -1;
    obj->anim_player.motion_ptr = NULL;
    obj->anim_player.node_track_ptr = NULL;
    obj->anim_player.cur_keyframe = NULL;
    obj->anim_player.loop_flag = 0U;
    EnbMi3Obj_Reset(obj);
    return obj;
}

/* Free an MI3 node buffer back into arena slot 0 (array destructor callback). */
void EnbMi3Obj_DeleteThunk(void *obj) {
    enb_ensure_mi3_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, obj);
}

/* Destroy an MI3 node and optionally release its backing allocation. */
void *EnbMi3Obj_Destroy(void *self_raw, s16 delete_flag) {
    EnbMi3Obj *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = &kEnbMi3Obj_Vtable;
        EnbMi3Obj_ResetBase(obj);
        obj->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_ensure_mi3_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, obj);
        }
    }
    return obj;
}

/* Destroy base MI object state and optionally release its backing allocation. */
void *EnbMi3Obj_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbMi3Obj *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_ensure_mi3_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, obj);
        }
    }
    return obj;
}

/* Rebuild an MI3 node's 4x4 local matrix from its Euler rotation, scale, and position. */
void EnbMi3Obj_UpdateLocalMatrix(EnbMi3Obj *obj) {
    if ((obj->flags & ENB_MI3_FLAG_LOCK_MATRIX) == 0U) {
        EnbMat44 unit_mat;

        sceVu0UnitMatrix(unit_mat.m);
        if ((obj->flags & ENB_MI3_FLAG_EULER_XZY) != 0U) {
            EnbMat44 rot_x;
            EnbMat44 rot_y;
            EnbMat44 rot_z;

            sceVu0RotMatrixX(rot_x.m, unit_mat.m, obj->rot.x);
            sceVu0RotMatrixY(rot_y.m, unit_mat.m, obj->rot.y);
            sceVu0RotMatrixZ(rot_z.m, unit_mat.m, obj->rot.z);
            sceVu0MulMatrix(obj->local_matrix.m, rot_x.m, rot_z.m);
            sceVu0MulMatrix(obj->local_matrix.m, obj->local_matrix.m, rot_y.m);
        } else {
            sceVu0RotMatrixX(obj->local_matrix.m, unit_mat.m, enb_wrap_angle_pi(obj->rot.x));
            sceVu0RotMatrixZ(obj->local_matrix.m, obj->local_matrix.m, enb_wrap_angle_pi(obj->rot.z));
            sceVu0RotMatrixY(obj->local_matrix.m, obj->local_matrix.m, enb_wrap_angle_pi(obj->rot.y));
        }
        enb_scale_matrix_axes(&obj->local_matrix, &obj->scale);
    }

    obj->local_matrix.m[3][0] = obj->pos.x;
    obj->local_matrix.m[3][1] = obj->pos.y;
    obj->local_matrix.m[3][2] = obj->pos.z;
    obj->local_matrix.m[3][3] = 1.0f;
}

/* Advance an MI3 node's track player, blend pose if active, and update its local matrix. */
void EnbMi3Obj_Update(EnbMi3Obj *obj, f32 dt) {
    f32 blend_alpha;

    if (obj->blend_timer <= dt) {
        blend_alpha = 1.0f;
    } else {
        blend_alpha = obj->blend_curve_fn(dt, obj->blend_timer);
    }

    EnbMi2TrackPlayer_Advance(&obj->anim_player, dt);
    obj->blend_timer -= dt;
    if (obj->blend_timer < 0.0f) {
        obj->blend_timer = 0.0f;
    }

    if (blend_alpha < 1.0f) {
        EnbVec3f target_pos;
        EnbVec3f target_rot;
        EnbVec3f target_scale;
        EnbVec3f delta_rot;
        EnbVec3f scaled_rot;
        f32 alpha_buf;
        f32 scaled_x;
        f32 scaled_y;
        f32 scaled_z;
        f32 assign_x;
        f32 assign_y;
        f32 assign_z;

        EnbMi2TrackPlayer_EvalPose(&obj->anim_player, &target_pos, &target_rot, &target_scale);
        obj->pos.x += (target_pos.x - obj->pos.x) * blend_alpha;
        obj->pos.y += (target_pos.y - obj->pos.y) * blend_alpha;
        obj->pos.z += (target_pos.z - obj->pos.z) * blend_alpha;

        EnbMi3_SubVec3(&delta_rot, &target_rot, &obj->rot);
        alpha_buf = blend_alpha;
        scaled_z = EnbFloat_ScalePtrVal(&delta_rot.z, EnbFloat_ReadPtr(&alpha_buf));
        scaled_y = EnbFloat_ScalePtrVal(&delta_rot.y, EnbFloat_ReadPtr(&alpha_buf));
        scaled_x = EnbFloat_ScalePtrVal(&delta_rot.x, EnbFloat_ReadPtr(&alpha_buf));
        EnbVec3_SetFromPtrs(
            &scaled_rot,
            EnbFloat_AssignPtr(&assign_x, &scaled_x),
            EnbFloat_AssignPtr(&assign_y, &scaled_y),
            EnbFloat_AssignPtr(&assign_z, &scaled_z));
        obj->rot.x += scaled_rot.x;
        obj->rot.y += scaled_rot.y;
        obj->rot.z += scaled_rot.z;

        obj->scale.x += (target_scale.x - obj->scale.x) * blend_alpha;
        obj->scale.y += (target_scale.y - obj->scale.y) * blend_alpha;
        obj->scale.z += (target_scale.z - obj->scale.z) * blend_alpha;
    } else {
        EnbMi2TrackPlayer_EvalPose(&obj->anim_player, &obj->pos, &obj->rot, &obj->scale);
    }

    EnbMi3Obj_UpdateLocalMatrix(obj);
}

/* Start a motion clip on an MI3 node if its group mask and flags permit playback. */
s32 EnbMi3Obj_StartMotion(
    EnbMi3Obj *obj,
    const EnbMi2MotionRef *motion_ref,
    const EnbMi3PlayDesc *play_desc,
    f32 blend_override) {
    f32 prev_frame;

    if ((obj->group_mask & play_desc->group_mask) == 0U) {
        return 0;
    }
    if ((obj->flags & ENB_MI3_FLAG_PAUSED) != 0U || (obj->flags & ENB_MI3_FLAG_LOCK_MOTION) != 0U) {
        return 0;
    }

    prev_frame = obj->anim_player.cur_frame;
    EnbMi2TrackPlayer_StartClip(
        &obj->anim_player,
        motion_ref,
        play_desc->start_frame,
        play_desc->end_frame,
        play_desc->loop_flag);
    if (blend_override < 0.0f) {
        EnbMi2TrackPlayer_Seek(&obj->anim_player, prev_frame);
    }

    obj->blend_timer = play_desc->blend_time;
    obj->time_scale = 1.0f;
    obj->rot.x = enb_wrap_angle_pi(obj->rot.x);
    obj->rot.y = enb_wrap_angle_pi(obj->rot.y);
    obj->rot.z = enb_wrap_angle_pi(obj->rot.z);
    return 1;
}

/* Append node to the tail of head's sibling list and inherit parent if unset. */
s32 EnbMi3Obj_AppendSibling(EnbMi3Obj *head, EnbMi3Obj *node) {
    EnbMi3Obj *cur = head;

    while (cur->next_sibling != NULL) {
        cur = cur->next_sibling;
    }
    cur->next_sibling = node;
    if (node->parent == NULL) {
        node->parent = cur->parent;
    }
    return 1;
}

/* Attach child to parent's child list, appending as a sibling if children already exist. */
s32 EnbMi3Obj_AddChild(EnbMi3Obj *parent, EnbMi3Obj *child) {
    if (parent->first_child == NULL) {
        parent->first_child = child;
        child->parent = parent;
        return 1;
    }
    return EnbMi3Obj_AppendSibling(parent->first_child, child);
}

/* Bind an MI3 node to a track index, evaluate its rest pose, and attach its target matrix. */
s32 EnbMi3Obj_BindTrackAndTarget(EnbMi3Obj *obj, const EnbMi3BindDesc *desc) {
    EnbMi3Obj_ResetBase(obj);
    EnbMi2TrackPlayer_Init(&obj->anim_player, desc->node_index);
    EnbMi2TrackPlayer_StartClip(
        &obj->anim_player,
        desc->motion_ref,
        0.0f,
        EnbBits_U32ToF32(ENB_MI3_MAX_FRAME_BITS),
        0U);
    EnbMi2TrackPlayer_Seek(&obj->anim_player, 0.0f);
    EnbMi2TrackPlayer_EvalPose(&obj->anim_player, &obj->pos, &obj->rot, &obj->scale);

    sceVu0UnitMatrix(obj->local_matrix.m);
    sceVu0RotMatrixX(obj->local_matrix.m, obj->local_matrix.m, enb_wrap_angle_pi(obj->rot.x));
    sceVu0RotMatrixZ(obj->local_matrix.m, obj->local_matrix.m, enb_wrap_angle_pi(obj->rot.z));
    sceVu0RotMatrixY(obj->local_matrix.m, obj->local_matrix.m, enb_wrap_angle_pi(obj->rot.y));
    obj->local_matrix.m[3][0] = obj->pos.x;
    obj->local_matrix.m[3][1] = obj->pos.y;
    obj->local_matrix.m[3][2] = obj->pos.z;
    obj->local_matrix.m[3][3] = 1.0f;
    obj->time_scale = 1.0f;
    obj->bind_target = desc->bind_target;
    obj->group_mask = desc->group_mask;
    return 1;
}

/* Zero-initialize an MI3 player's node array and motion binding fields. */
void EnbMi3Player_Construct(EnbMi3Player *player) {
    player->obj_count = 0;
    player->objs = NULL;
    player->motion_slot = NULL;
    player->alloc_count = 0;
    player->target_matrices = NULL;
}

/* Set the playback time scale for all MI3 nodes matching group_mask. */
void EnbMi3Player_SetGroupTimeScale(EnbMi3Player *player, u32 group_mask, f32 time_scale) {
    s32 i;

    for (i = 0; i < player->obj_count; i++) {
        if ((player->objs[i].group_mask & group_mask) != 0U) {
            player->objs[i].time_scale = time_scale;
        }
    }
}

/* Return 1 if every active MI3 node matching group_mask has finished blending and playback. */
s32 EnbMi3Player_IsGroupFinished(const EnbMi3Player *player, u32 group_mask) {
    s32 i;

    for (i = 0; i < player->obj_count; i++) {
        const EnbMi3Obj *obj = &player->objs[i];

        if ((obj->group_mask & group_mask) == 0U) {
            continue;
        }
        if ((obj->flags & ENB_MI3_FLAG_PAUSED) != 0U) {
            continue;
        }
        if (obj->blend_timer > 0.0f || obj->anim_player.cur_frame < obj->anim_player.end_frame) {
            return 0;
        }
    }
    return 1;
}

/* Advance all active MI3 nodes by dt scaled by each node's time_scale. */
void EnbMi3Player_UpdateAll(EnbMi3Player *player, f32 dt) {
    s32 i;

    for (i = 0; i < player->obj_count; i++) {
        EnbMi3Obj *obj = &player->objs[i];

        if ((obj->flags & ENB_MI3_FLAG_PAUSED) == 0U) {
            EnbMi3Obj_Update(obj, dt * obj->time_scale);
        }
    }
}

/* Populate a motion reference from an MI2 motion slot by clip index. */
EnbMi2MotionRef *EnbMi2MotionSlot_GetMotion(EnbMi2MotionRef *out_ref, const EnbMi2MotionSlot *slot, u32 clip_index) {
    return EnbMi2MotionRef_Init(out_ref, slot->motions[clip_index], slot->mi2_header->shared_data);
}

/* Start a motion clip across all MI3 nodes in the player; returns 1 if every node accepted it. */
s32 EnbMi3Player_StartMotion(EnbMi3Player *player, const EnbMi3PlayDesc *play_desc, f32 blend_override) {
    u32 motion_count;
    EnbMi2MotionRef motion_ref;
    s32 all_ok;
    s32 i;

    if (player->motion_slot == NULL) {
        return 0;
    }

    motion_count = (player->motion_slot->mi2_header != NULL)
        ? player->motion_slot->mi2_header->motion_count
        : 0U;
    if (play_desc->clip_index >= motion_count) {
        return 0;
    }

    EnbMi2MotionSlot_GetMotion(&motion_ref, player->motion_slot, play_desc->clip_index);
    all_ok = 1;
    for (i = 0; i < player->obj_count; i++) {
        if (EnbMi3Obj_StartMotion(&player->objs[i], &motion_ref, play_desc, blend_override) == 0) {
            all_ok = 0;
        }
    }
    return all_ok;
}

/* Destroy the MI3 node array owned by player and reset player fields. */
void EnbMi3Player_Release(EnbMi3Player *player) {
    if (player->objs != NULL) {
        CRT____destroy_new_array3(player->objs, EnbMi3Obj_DeleteThunk, EnbMi3Obj_Destroy, 0);
        player->objs = NULL;
    }
    EnbMi3Player_Construct(player);
}

/* Allocate MI3 nodes for an MI2 animation file, bind target matrices, and build the node tree. */
s32 EnbMi3Player_Init(
    EnbMi3Player *player,
    EnbMi2AniFile *ani_file,
    EnbMat44 *target_matrices,
    s32 obj_count) {
    u32 motion_count;
    EnbMi2MotionRef motion_ref;
    void *raw_buf;
    s32 i;

    EnbMi3Player_Release(player);
    player->alloc_count = obj_count;
    player->target_matrices = target_matrices;
    player->motion_slot = &ani_file->motion_slot;

    motion_count = (player->motion_slot->mi2_header != NULL)
        ? player->motion_slot->mi2_header->motion_count
        : 0U;
    if (motion_count == 0U) {
        return 1;
    }

    EnbMi2MotionSlot_GetMotion(&motion_ref, player->motion_slot, 0U);
    player->obj_count = obj_count;

    enb_ensure_mi3_arena();
    raw_buf = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena,
        0U,
        (s32)((u32)obj_count * (u32)sizeof(EnbMi3Obj) + (u32)sizeof(EnbNewArrayHeader)),
        kEnbStr_CMi3Obj);
    player->objs = CRT____construct_new_array(
        raw_buf,
        EnbMi3Obj_Construct,
        EnbMi3Obj_Destroy,
        sizeof(EnbMi3Obj),
        obj_count);

    for (i = 0; i < player->obj_count; i++) {
        EnbMi3BindDesc bind_desc;

        bind_desc.motion_ref = &motion_ref;
        bind_desc.node_index = i;
        bind_desc.bind_target = &target_matrices[i];
        bind_desc.reserved_0c = 0U;
        bind_desc.group_mask = (ani_file->group_masks != NULL) ? ani_file->group_masks[i] : 1U;
        bind_desc.reserved_14 = 0U;

        EnbMi3Obj_BindTrackAndTarget(&player->objs[i], &bind_desc);
        if (i > 0) {
            s32 parent_idx = EnbMi2Node_FindParentIndex(&motion_ref.nodes[i]);

            if (parent_idx < 0) {
                EnbMi3Obj_AppendSibling(player->objs, &player->objs[i]);
            } else {
                EnbMi3Obj_AddChild(&player->objs[parent_idx], &player->objs[i]);
            }
        }
    }
    return 1;
}
