#ifndef RENDER_POLYG_TRAIL_EXEC_H
#define RENDER_POLYG_TRAIL_EXEC_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPolygTrailEmitterVtable {
    u32 rtti_slots[2];
    void *slot_02;
    void *slot_03;
    void (*submit_batches)(void *host_raw, s32 node_count, s32 mesh_count, void *node_list);
    void (*begin_frame)(void *host_raw);
    void (*draw_node)(void *host_raw, void *node_raw);
    void (*draw_mesh_batch)(void *host_raw, void *batch_raw, void *mesh_raw);
    void (*set_node_array)(void *host_raw, void *node_array);
    void (*set_cam_matrix)(void *host_raw, const void *mat_raw);
    void (*set_char_matrix)(void *host_raw, const void *mat_raw);
    void (*on_loop_restart)(void *host_raw);
} EnbPolygTrailEmitterVtable;

typedef struct EnbPolygTrailEmitterHost {
    const EnbPolygTrailEmitterVtable *vtable;
    u8 active_flag;
    u8 host_bytes[3];
    s32 char_slot_index;
} EnbPolygTrailEmitterHost;

typedef struct EnbPolygTrailExecWork {
    u8 header_bytes[0x40];
    void *data_base;
    void *work_base;
    void *scratch_base;
    void *scratch_cursor;
    s32 work_offset;
    s32 total_bytes;
    s32 used_bytes;
    s32 alloc_bytes;
    f32 tick_sec;
    u32 exec_flags;
    u32 loop_flags;
    u32 emitter_mask;
    u8 noise_workspace[0x10E4];
    s32 scene_hdr;
    s32 track_base;
    s32 stream_base;
    s32 active_emitter_ptr;
    s32 node_table_ptr;
    s32 mesh_table_ptr;
    s32 batch_table_ptr;
    s32 batch_cursor;
    s32 key_count_a;
    s32 key_count_b;
    s32 key_count_c;
    s32 key_count_d;
    s32 total_frames;
    s32 frame_idx;
    s32 accum_units;
    s32 key_ticks;
    f32 total_duration;
    f32 cur_time_a;
    f32 frame_duration;
    f32 cur_time_b;
    void *batch_head;
    void *batch_tail;
    s32 batch_count;
    s32 sub_count;
    void *scratch_head;
    void *scratch_tail;
    s32 scratch_count;
    s32 pending_flag;
    s32 sync_total;
    void *active_node_list;
    void *active_mesh_list;
    void *active_batch_cursor;
    void *active_mesh_cursor;
    void *prev_emitter_ptr;
    void *cur_emitter_ptr;
    void *active_emitter_out;
    void *cur_node_head;
    void *cur_batch_head;
} EnbPolygTrailExecWork;

/* 0x00222C60 */ s32 EnbPolygTrail_FindKeyframeSpan(void *exec_raw, void *out_mat_raw, const void *angles_raw);
/* 0x00222F40 */ s32 EnbPolygTrail_SampleTransform(void *exec_raw, const void *parent_mat_raw, const void *node_desc_raw, void *out_array_raw);
/* 0x00223420 */ s32 EnbPolygTrail_EvalColorKey(void *exec_raw, void *out_slot_raw, const void *key_list_raw, s32 key_count);
/* 0x00223600 */ f32 EnbPolygTrail_LerpScalarKeyframe(void *exec_raw, const void *key_table_raw, s32 key_count);
/* 0x00223710 */ void *EnbPolygTrail_FindActiveEmitterKey(void *exec_raw, void *key_table_raw);
/* 0x00223810 */ s32 EnbPolygTrail_EvalNoiseVec(void *exec_raw, void *out_trs_raw, const void *noise_desc_raw);
/* 0x00223A70 */ const void *EnbPolygTrail_FindKeyframePair(void *exec_raw, f32 *out_alpha, const void *key_list_raw, s32 key_count);
/* 0x00223B70 */ f32 EnbPolygTrail_StepPlayback(void *exec_raw, s32 *out_looped, f32 dt);
/* 0x00224730 */ s32 EnbPolygTrail_RebuildWorkspace(void *exec_raw, s32 mode);
/* 0x002250F0 */ s32 EnbPolygTrail_ResetSliceAndBuild(void *exec_raw, s32 track_ptr, s32 work_buf);
/* 0x00225150 */ void EnbPolygTrail_SetBlendWeight(void *exec_raw, f32 weight);
/* 0x00225160 */ s32 EnbPolygTrail_ConfigureSliceRange(void *exec_raw, s32 work_buf, s32 work_size);
/* 0x002251B0 */ s32 EnbPolygTrail_ClearTrackKeys(void *exec_raw);
/* 0x002251C0 */ s32 EnbPolygTrail_InitState(void *exec_raw);

#endif /* RENDER_POLYG_TRAIL_EXEC_H */
