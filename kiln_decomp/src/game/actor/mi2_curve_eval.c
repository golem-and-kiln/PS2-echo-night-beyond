/* MI2 motion relocation, hierarchy lookup, Hermite splines, and track playback. */

#include "actor/mi2_curve_eval.h"
#include "game_protos.h"
#include "globals.h"

#define ENB_MI2_RELOCATED_MAGIC 0x77777777U
#define ENB_MI2_FLT_MAX_BITS 0x7F7FFFFFU

static void *enb_mi2_reloc_ptr(u8 *base, const void *rel_or_ptr) {
    union {
        const void *ptr;
        uptr addr;
    } raw_u;

    if (rel_or_ptr == NULL) {
        return NULL;
    }
    raw_u.ptr = rel_or_ptr;
    return &base[raw_u.addr];
}

static f32 enb_mi2_read_flt_max(void) {
    union {
        u32 bits;
        f32 fval;
    } u;

    u.bits = ENB_MI2_FLT_MAX_BITS;
    return u.fval;
}

static void enb_mi2_eval_pose_common(
    const EnbMi2TrackPlayer *player,
    EnbVec3f *out_pos,
    EnbVec3f *out_rot,
    EnbVec3f *out_scale) {
    const EnbMi2Keyframe *cur = player->cur_keyframe;
    const EnbMi2Keyframe *next = &cur[1];
    const EnbVec3f *keys = player->keyframe_data;
    f32 t = (player->cur_frame - (f32)cur->frame_time) / (f32)cur->duration;

    if (out_pos != NULL) {
        EnbMi2_EvalHermiteVec3f(
            t,
            out_pos,
            &keys[cur->pos_val_idx],
            &keys[next->pos_val_idx],
            &keys[cur->pos_tan_out],
            &keys[next->pos_tan_in]);
    }
    if (out_rot != NULL) {
        EnbVec3f tmp_rot;

        EnbMi2_EvalHermiteVec3f(
            t,
            &tmp_rot,
            &keys[cur->rot_val_idx],
            &keys[next->rot_val_idx],
            &keys[cur->rot_tan_out],
            &keys[next->rot_tan_in]);
        *out_rot = tmp_rot;
    }
    if (out_scale != NULL) {
        const EnbVec3f *s0 = &keys[cur->scale_val_idx];
        const EnbVec3f *s1 = &keys[next->scale_val_idx];

        out_scale->x = s0->x + (t * (s1->x - s0->x));
        out_scale->y = s0->y + (t * (s1->y - s0->y));
        out_scale->z = s0->z + (t * (s1->z - s0->z));
    }
}

/* 0x001855E0 */
void EnbMi2MotionBank_BindAndRelocate(EnbMi2MotionSlot *slot, void *raw_bank) {
    u8 *bank_bytes = raw_bank;
    EnbMi2MotionFileHeader *hdr = raw_bank;
    void *motions_base = &bank_bytes[sizeof(EnbMi2MotionFileHeader)];
    u32 i;

    slot->mi2_header = hdr;
    slot->motions = motions_base;
    if (hdr->relocated_magic == ENB_MI2_RELOCATED_MAGIC) {
        return;
    }

    for (i = 0U; i < hdr->motion_count; i++) {
        EnbMi2MotionHeader *motion;

        if (slot->motions[i] != NULL) {
            slot->motions[i] = enb_mi2_reloc_ptr(bank_bytes, slot->motions[i]);
        }
        motion = slot->motions[i];
        if (motion->relocated_flag == 0U) {
            void *motion_raw = motion;
            u8 *motion_bytes = motion_raw;
            void *nodes_raw = &motion[1];
            EnbMi2NodeDesc *nodes = nodes_raw;
            s32 j;

            for (j = 0; j < (s32)motion->obj_count; j++) {
                if (nodes[j].pos_keys != NULL) {
                    nodes[j].pos_keys = enb_mi2_reloc_ptr(motion_bytes, nodes[j].pos_keys);
                }
                if (nodes[j].first_child != NULL) {
                    nodes[j].first_child = enb_mi2_reloc_ptr(motion_bytes, nodes[j].first_child);
                }
                if (nodes[j].next_sibling != NULL) {
                    nodes[j].next_sibling = enb_mi2_reloc_ptr(motion_bytes, nodes[j].next_sibling);
                }
            }
            motion->relocated_flag = 1U;
        }
    }

    hdr->shared_data = enb_mi2_reloc_ptr(bank_bytes, hdr->shared_data);
    hdr->relocated_magic = ENB_MI2_RELOCATED_MAGIC;
}

/* 0x00185720 */
s32 EnbMi2Node_FindParentIndex(const EnbMi2NodeDesc *node) {
    const EnbMi2NodeDesc *scan = &node[-(s32)node->parent_delta];

    while (scan != node) {
        if (scan->first_child == node) {
            return (s32)scan->parent_delta;
        }
        if (scan->next_sibling == node) {
            return EnbMi2Node_FindParentIndex(scan);
        }
        scan++;
    }
    return -1;
}

/* 0x00185900 */
void EnbMi2_EvalHermiteVec3f(
    f32 t,
    EnbVec3f *out_vec,
    const EnbVec3f *p0,
    const EnbVec3f *p1,
    const EnbVec3f *m0,
    const EnbVec3f *m1) {
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 three_t2 = 3.0f * t2;
    f32 h00 = 1.0f + ((2.0f * t3) - three_t2);
    f32 h10 = (-2.0f * t3) + three_t2;
    f32 h01 = t + (t3 - (2.0f * t2));
    f32 h11 = t3 - t2;

    out_vec->x = (h00 * p0->x) + (h10 * p1->x) + (h01 * m0->x) + (h11 * m1->x);
    out_vec->y = (h00 * p0->y) + (h10 * p1->y) + (h01 * m0->y) + (h11 * m1->y);
    out_vec->z = (h00 * p0->z) + (h10 * p1->z) + (h01 * m0->z) + (h11 * m1->z);
}

/* 0x00185A70 */
f32 EnbMi2TrackPlayer_EvalScalarChannel(
    EnbMi2TrackPlayer *player,
    f32 *out_val,
    s32 channel_a,
    s32 channel_b) {
    const EnbMi2Keyframe *key = player->cur_keyframe;
    const EnbVec3f *keys = player->keyframe_data;

    (void)channel_a;
    (void)channel_b;
    if (out_val != NULL) {
        *out_val = keys[key->pos_val_idx].x;
        return *out_val;
    }
    return keys[key->pos_val_idx].x;
}

/* 0x00185B20 */
void EnbMi2TrackPlayer_EvalPose(
    const EnbMi2TrackPlayer *player,
    EnbVec3f *out_pos,
    EnbVec3f *out_rot,
    EnbVec3f *out_scale) {
    enb_mi2_eval_pose_common(player, out_pos, out_rot, out_scale);
}

/* 0x00185DD0 */
void EnbMi2TrackPlayer_EvalPoseDirect(
    const EnbMi2TrackPlayer *player,
    EnbVec3f *out_pos,
    EnbVec3f *out_rot,
    EnbVec3f *out_scale) {
    enb_mi2_eval_pose_common(player, out_pos, out_rot, out_scale);
}

/* 0x00186060 */
s32 EnbMi2TrackPlayer_StepNextKey(EnbMi2TrackPlayer *player, s32 forward_dir) {
    const EnbMi2NodeDesc *node = player->node_track_ptr;
    EnbMi2Keyframe *keys = node->pos_keys;
    EnbMi2Keyframe *cur_key = player->cur_keyframe;
    s32 cur_idx = (s32)(cur_key - keys);
    s32 next_idx = cur_idx + forward_dir;
    s32 key_count = (s32)(u16)node->flags;

    if (next_idx < key_count) {
        s32 next_frame = (s32)keys[next_idx].frame_time;

        if (player->total_frames < next_frame) {
            return 0;
        }
        player->cur_frame = (f32)next_frame;
        player->cur_keyframe = &keys[next_idx];
        return 1;
    }

    if (player->loop_flag != 0U) {
        s32 wrap_idx = next_idx % key_count;
        EnbMi2Keyframe *wrap_key = &keys[wrap_idx];

        player->cur_keyframe = wrap_key;
        player->cur_frame = (f32)wrap_key->frame_time;
        return 1;
    }

    player->cur_keyframe = &keys[key_count - 1];
    player->cur_frame = (f32)player->total_frames;
    return 0;
}

/* 0x00186180 */
s32 EnbMi2TrackPlayer_Advance(EnbMi2TrackPlayer *player, f32 dt) {
    EnbMi2Keyframe *cur_key;

    player->cur_frame += dt;
    if (player->motion_ptr == NULL) {
        return 0;
    }

    if (player->cur_frame >= player->end_frame) {
        if (player->loop_flag != 0U) {
            player->cur_frame = player->start_frame + (player->cur_frame - player->end_frame);
            player->cur_keyframe = player->node_track_ptr->pos_keys;
        } else {
            player->cur_frame = player->end_frame;
        }
    }

    cur_key = player->cur_keyframe;
    while (player->cur_frame >= (f32)cur_key[1].frame_time) {
        f32 total_f = (f32)player->total_frames;

        if (player->cur_frame >= total_f) {
            player->cur_frame = total_f;
            return 0;
        }
        cur_key++;
        player->cur_keyframe = cur_key;
    }
    return 1;
}

/* 0x00186270 */
void EnbMi2TrackPlayer_Seek(EnbMi2TrackPlayer *player, f32 frame) {
    f32 total_f = (f32)player->total_frames;

    player->cur_frame = (frame <= total_f) ? frame : total_f;
    if (player->motion_ptr != NULL) {
        const EnbMi2NodeDesc *node = player->node_track_ptr;
        EnbMi2Keyframe *key = node->pos_keys;
        s32 max_steps = (s32)(u16)node->flags - 1;
        s32 i;

        for (i = 0; i < max_steps; i++) {
            if (player->cur_frame <= (f32)key[1].frame_time) {
                break;
            }
            key++;
        }
        player->cur_keyframe = key;
    }
}

/* 0x00186320 */
void EnbMi2TrackPlayer_StartClip(
    EnbMi2TrackPlayer *player,
    const EnbMi2MotionRef *motion_ref,
    f32 start_frame,
    f32 end_frame,
    u8 loop_flag) {
    EnbMi2MotionHeader *motion = motion_ref->motion;

    player->total_frames = (motion != NULL) ? motion->frame_count : 0;
    if (end_frame == enb_mi2_read_flt_max()) {
        end_frame = (f32)player->total_frames;
    } else {
        player->start_frame = start_frame;
    }
    player->end_frame = end_frame;
    player->motion_ptr = motion;
    player->node_track_ptr = &motion_ref->nodes[player->node_index];
    player->keyframe_data = motion_ref->shared_data;
    player->loop_flag = loop_flag;
    EnbMi2TrackPlayer_Seek(player, start_frame);
}

/* 0x00186390 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_Init(EnbMi2TrackPlayer *player, s32 node_index) {
    player->cur_frame = 0.0f;
    player->start_frame = 0.0f;
    player->end_frame = 0.0f;
    player->total_frames = 0;
    player->motion_ptr = NULL;
    player->node_track_ptr = NULL;
    player->cur_keyframe = NULL;
    player->loop_flag = 0U;
    player->node_index = node_index;
    return player;
}

/* 0x001863C0 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_Copy(EnbMi2TrackPlayer *dst, const EnbMi2TrackPlayer *src) {
    *dst = *src;
    return dst;
}

/* 0x00186420 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_StartClipFromZero(
    EnbMi2TrackPlayer *player,
    const EnbMi2MotionRef *motion_ref,
    s32 node_index,
    u8 loop_flag) {
    EnbMi2MotionHeader *motion = motion_ref->motion;

    player->node_index = node_index;
    player->total_frames = (motion != NULL) ? motion->frame_count : 0;
    player->start_frame = 0.0f;
    player->end_frame = (f32)player->total_frames;
    player->motion_ptr = motion;
    player->node_track_ptr = &motion_ref->nodes[player->node_index];
    player->keyframe_data = motion_ref->shared_data;
    player->loop_flag = loop_flag;
    EnbMi2TrackPlayer_Seek(player, 0.0f);
    return player;
}

/* 0x001864B0 */
EnbMi2TrackPlayer *EnbMi2TrackPlayer_StartClipWithNode(
    EnbMi2TrackPlayer *player,
    const EnbMi2MotionRef *motion_ref,
    s32 node_index,
    f32 start_frame,
    f32 end_frame,
    u8 loop_flag) {
    player->node_index = node_index;
    EnbMi2TrackPlayer_StartClip(player, motion_ref, start_frame, end_frame, loop_flag);
    return player;
}
