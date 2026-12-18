/* MI2 chunk binding, CIM motion relocation, and EnbAnimCtrl skeletal playback helpers. */

#include <stdarg.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "actor/mi2_anim_ctrl.h"

#define ENB_MI2_FLT_MAX 340282346638528859811704183484516925440.0f

typedef s32 (*EnbMi2BindChunkFn)(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter);

static void *enb_get_array_raw_header(void *items_ptr) {
    EnbNewArrayHeader *hdr = items_ptr;
    return hdr - 1;
}

static void *enb_reloc_ptr(void *base_raw, const void *offset_as_ptr) {
    u8 *base = base_raw;
    uptr offset = (uptr)offset_as_ptr;
    return (offset != 0U) ? (base + offset) : NULL;
}

static void enb_anim_ctrl_clear_matrices(EnbAnimCtrl *ctrl) {
    if (ctrl->matrix_array.owned != 0U) {
        if (ctrl->matrix_array.matrices != NULL) {
            EnbMemoryArena_Delete(enb_get_array_raw_header(ctrl->matrix_array.matrices));
        }
        ctrl->matrix_array.owned = 0U;
    }
    ctrl->matrix_array.matrices = NULL;
    ctrl->matrix_array.count = 0;
}

/* 0x001300F0 */
s32 EnbMi2AniFile_BindChunks(EnbMi2AniFile *ani_file, EnbMi2ChunkContainer *container) {
    static const EnbMi2BindChunkFn kBindFns[5] = {
        EnbMi2AniFile_BindOgprChunk,
        EnbMi2AniFile_BindCimChunk,
        EnbMi2AniFile_BindPlpmChunk,
        EnbMi2AniFile_BindJconChunk,
        EnbMi2AniFile_BindManaChunk
    };
    EnbMi2ChunkIter iter;

    ani_file->chunk_container = NULL;
    ani_file->group_masks = NULL;
    ani_file->group_mask_count = 0;
    ani_file->clip_entries = NULL;
    ani_file->clip_count = 0;
    ani_file->chunk_container = container;
    EnbMi2ChunkContainer_Relocate(container);

    if (ani_file->chunk_container != NULL) {
        iter.begin = ani_file->chunk_container->chunks;
        iter.end = ani_file->chunk_container->chunks + ani_file->chunk_container->chunk_count;
        iter.cur = iter.begin;
    } else {
        iter.begin = NULL;
        iter.end = NULL;
        iter.cur = NULL;
    }

    while (iter.cur < iter.end) {
        u32 fourcc = iter.cur->fourcc;
        s32 bound = 0;
        u32 i;

        for (i = 0U; i < 5U; ++i) {
            if (fourcc == kEnbMi2Chunk_Handlers[i].fourcc) {
                bound = kBindFns[i](ani_file, &iter);
                break;
            }
        }
        if (bound == 0) {
            return 0;
        }
        if (iter.cur != NULL) {
            iter.cur++;
        }
    }
    return 1;
}

/* 0x00130230 */
s32 EnbMi2Chunk_NoopRelocate(const EnbMi2ChunkIter *iter) {
    (void)iter;
    return 1;
}

/* 0x00130240 */
void EnbMi2MotionChunk_Relocate(EnbMi2CimChunkData *cim_data) {
    EnbMi2MotionChunkEntry **entry_table;
    s32 i;

    if (cim_data == NULL || cim_data->relocated_flag != 0U) {
        return;
    }

    if (cim_data->entries != NULL) {
        cim_data->entries = enb_reloc_ptr(cim_data, cim_data->entries);
    }

    entry_table = cim_data->entries;
    for (i = 0; i < cim_data->count; ++i) {
        EnbMi2MotionChunkEntry *entry;
        s32 j;

        if (entry_table[i] != NULL) {
            entry_table[i] = enb_reloc_ptr(cim_data, entry_table[i]);
        }
        entry = entry_table[i];
        if (entry->items != NULL) {
            entry->items = enb_reloc_ptr(cim_data, entry->items);
        }
        for (j = 0; j < entry->item_count; ++j) {
            if (entry->items[j].payload != NULL) {
                entry->items[j].payload = enb_reloc_ptr(cim_data, entry->items[j].payload);
            }
        }
    }
    cim_data->relocated_flag = 1U;
}

/* 0x00130340 */
const EnbMi2ClipEntry *EnbMi2ClipTable_GetAt(EnbMi2ClipEntry *const *table_ptr, s32 index) {
    return *table_ptr + index;
}

/* 0x00130380 */
f32 EnbAnimCtrl_EvalKeyFrameOrDuration(const EnbAnimCtrl *ctrl, const EnbMi2MotionRef *motion_ref, const void *key_spec_raw) {
    const u32 *key_words = key_spec_raw;
    u8 is_frame = (u8)(key_words[0] & 0xFFU);
    f32 target_val;
    EnbMi2TrackPlayer player;
    s32 node_index;
    f32 eval_val;

    (void)ctrl;
    memcpy(&target_val, &key_words[1], sizeof(target_val));

    if (is_frame == 0U) {
        if (target_val == ENB_MI2_FLT_MAX) {
            return (motion_ref->motion != NULL) ? (f32)motion_ref->motion->frame_count : 0.0f;
        }
        return target_val;
    }

    node_index = (motion_ref->motion != NULL) ? ((s32)motion_ref->motion->obj_count - 1) : -1;
    EnbMi2TrackPlayer_Init(&player, node_index);
    EnbMi2TrackPlayer_StartClip(&player, motion_ref, 0.0f, ENB_MI2_FLT_MAX, 0U);

    for (;;) {
        eval_val = EnbMi2TrackPlayer_EvalScalarChannel(&player, &eval_val, 0, 0);
        {
            f32 abs_val = (eval_val < 0.0f) ? -eval_val : eval_val;
            if (abs_val >= 1.0f && ((s32)eval_val == (s32)target_val)) {
                return player.cur_frame;
            }
        }
        if (EnbMi2TrackPlayer_StepNextKey(&player, 1) == 0) {
            return 0.0f;
        }
    }
}

/* 0x001304F0 */
void *EnbAnimCtrl_FindAttachedTarget(const EnbAnimCtrl *ctrl, s32 bit_index) {
    u32 mask;
    s32 i;

    if (ctrl->ani_file == NULL) {
        return NULL;
    }
    mask = 1U << (u32)bit_index;
    for (i = 0; i < ctrl->mi3_player.obj_count; ++i) {
        if ((ctrl->mi3_player.objs[i].group_mask & mask) != 0U) {
            return ctrl->mi3_player.objs[i].bind_target;
        }
    }
    return NULL;
}

/* 0x00130590 */
s32 EnbAnimCtrl_IsClipFinished(const EnbAnimCtrl *ctrl, s32 clip_id) {
    const EnbMi2ClipEntry *clip;

    if (ctrl->ani_file == NULL) {
        return 0;
    }
    clip = EnbMi2AniFile_FindClipEntry(ctrl->ani_file, clip_id);
    if (clip == NULL) {
        return 0;
    }
    return (EnbMi3Player_IsGroupFinished(&ctrl->mi3_player, clip->group_mask) == 0) ? 1 : 0;
}

/* 0x00130600 */
s32 EnbAnimCtrl_IsAllFinished(const EnbAnimCtrl *ctrl) {
    if (ctrl->ani_file == NULL) {
        return 0;
    }
    return (EnbMi3Player_IsGroupFinished(&ctrl->mi3_player, 0xFFFFFFFFU) == 0) ? 1 : 0;
}

/* 0x00130640 */
s32 EnbAnimCtrl_BuildPlayDesc(const EnbAnimCtrl *ctrl, EnbMi3PlayDesc *out_desc, s32 clip_id) {
    const EnbMi2ClipEntry *clip;
    EnbMi2MotionRef motion_ref;
    s32 motion_idx;

    if (ctrl->ani_file == NULL) {
        return 0;
    }
    clip = EnbMi2AniFile_FindClipEntry(ctrl->ani_file, clip_id);
    if (clip == NULL) {
        return 0;
    }

    motion_idx = (s32)clip->motion_index;
    EnbAnimCtrl_ResolveMotionRef(&motion_ref, &ctrl->mi3_player, motion_idx);
    out_desc->start_frame = EnbAnimCtrl_EvalKeyFrameOrDuration(ctrl, &motion_ref, clip->start_key);
    out_desc->end_frame = EnbAnimCtrl_EvalKeyFrameOrDuration(ctrl, &motion_ref, clip->end_key);
    out_desc->clip_index = (u32)motion_idx;
    out_desc->group_mask = clip->group_mask;
    out_desc->blend_time = clip->blend_time;
    out_desc->loop_flag = (clip->loop_flag != 0) ? 1U : 0U;
    return 1;
}

/* 0x00130710 */
void EnbAnimCtrl_ResolveMotionRef(EnbMi2MotionRef *out_ref, const EnbMi3Player *player, s32 motion_index) {
    if (player->motion_slot != NULL) {
        EnbMi2MotionRef resolved_ref;
        EnbMi2MotionSlot_GetMotion(&resolved_ref, player->motion_slot, (u32)motion_index);
        *out_ref = resolved_ref;
    } else {
        out_ref->motion = NULL;
        out_ref->nodes = NULL;
        out_ref->shared_data = NULL;
    }
}

/* 0x00130780 */
s32 EnbAnimCtrl_PlayClipBlend(EnbAnimCtrl *ctrl, s32 clip_id, f32 blend_ratio, f32 speed_scale) {
    EnbMi3PlayDesc desc;
    f32 frame;

    desc.clip_index = 0xFFFFFFFFU;
    if (EnbAnimCtrl_BuildPlayDesc(ctrl, &desc, clip_id) == 0) {
        return 0;
    }
    frame = desc.start_frame + blend_ratio * (desc.end_frame - desc.start_frame);
    desc.start_frame = frame;
    desc.end_frame = frame;
    desc.blend_time *= speed_scale;
    EnbMi3Player_StartMotion(&ctrl->mi3_player, &desc, 0.0f);
    return 1;
}

/* 0x00130830 */
s32 EnbAnimCtrl_PlayClipScaled(EnbAnimCtrl *ctrl, s32 clip_id, f32 speed_scale) {
    EnbMi3PlayDesc desc;

    desc.clip_index = 0xFFFFFFFFU;
    if (EnbAnimCtrl_BuildPlayDesc(ctrl, &desc, clip_id) == 0) {
        return 0;
    }
    desc.blend_time *= speed_scale;
    EnbMi3Player_StartMotion(&ctrl->mi3_player, &desc, 0.0f);
    return 1;
}

/* 0x001308B0 */
s32 EnbAnimCtrl_PlayClip(EnbAnimCtrl *ctrl, s32 clip_id, f32 blend_override) {
    EnbMi3PlayDesc desc;

    desc.clip_index = 0xFFFFFFFFU;
    if (EnbAnimCtrl_BuildPlayDesc(ctrl, &desc, clip_id) == 0) {
        return 0;
    }
    EnbMi3Player_StartMotion(&ctrl->mi3_player, &desc, blend_override);
    return 1;
}

/* 0x00130920 */
void EnbAnimCtrl_CopyMatrices(EnbAnimCtrl *ctrl, const EnbMat44 *src_matrices, s32 max_count) {
    s32 count = *EnbMath_ClampS32Ptr(&kEnbAnimCtrl_ClampMinZero, &max_count, &ctrl->matrix_array.count);
    s32 i;

    for (i = 0; i < count; ++i) {
        sceVu0CopyMatrix(ctrl->matrix_array.matrices + i, src_matrices + i);
    }
}

/* 0x001309D0 */
void EnbAnimCtrl_Release(EnbAnimCtrl *ctrl) {
    EnbMi3Player_Release(&ctrl->mi3_player);
    enb_anim_ctrl_clear_matrices(ctrl);
    ctrl->ani_file = NULL;
}

/* 0x00130A30 */
s32 EnbAnimCtrl_InitWithMatrices(EnbAnimCtrl *ctrl, EnbMi2AniFile *ani_file, EnbMat44 *matrices, s32 matrix_count) {
    s32 model_obj_count;

    EnbMi3Player_Release(&ctrl->mi3_player);
    enb_anim_ctrl_clear_matrices(ctrl);
    ctrl->ani_file = NULL;

    model_obj_count = (s32)ani_file->motion_slot.motions[0]->obj_count;
    if (matrix_count < model_obj_count) {
        if (gEnbAnimCtrl_WarnJointMismatch != 0U) {
            s32 keep_warn = EnbDebug_AssertPrompt(
                kEnbStr_EN3_AnimCtrl_cpp,
                45,
                kEnbStr_AnimCtrlJointMismatch,
                matrix_count,
                model_obj_count
            );
            gEnbAnimCtrl_WarnJointMismatch = (keep_warn != 0) ? 1U : 0U;
        }
        return 0;
    }

    ctrl->ani_file = ani_file;
    enb_anim_ctrl_clear_matrices(ctrl);
    ctrl->matrix_array.matrices = matrices;
    ctrl->matrix_array.count = matrix_count;
    ctrl->matrix_array.owned = 0U;
    return EnbMi3Player_Init(&ctrl->mi3_player, ani_file, ctrl->matrix_array.matrices, ctrl->matrix_array.count);
}

/* 0x00130B70 */
s32 EnbAnimCtrl_InitOwned(EnbAnimCtrl *ctrl, EnbMi2AniFile *ani_file) {
    s32 model_obj_count;

    EnbMi3Player_Release(&ctrl->mi3_player);
    enb_anim_ctrl_clear_matrices(ctrl);
    ctrl->ani_file = ani_file;
    model_obj_count = (s32)ani_file->motion_slot.motions[0]->obj_count;
    EnbMatrixArray_Alloc(&ctrl->matrix_array, model_obj_count, kEnbStr_CAnimCtrl_aMatrix);
    return EnbMi3Player_Init(&ctrl->mi3_player, ani_file, ctrl->matrix_array.matrices, ctrl->matrix_array.count);
}

/* 0x00130C10 */
s32 EnbMatrixArray_Alloc(EnbMatrixArray *arr, s32 count, const char *tag_fmt, ...) {
    va_list args;

    if (arr->owned != 0U) {
        if (arr->matrices != NULL) {
            EnbMemoryArena_Delete(enb_get_array_raw_header(arr->matrices));
        }
        arr->owned = 0U;
    }
    arr->matrices = NULL;
    arr->count = 0;

    if (count > 0) {
        char tag_buf[32];
        void *raw_mem;

        if (kEnbStr_Empty[0] != '\0') {
            char *end_ptr;
            CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
            end_ptr = Crt_InternalHelper_091(tag_buf, 0x1F);
            *end_ptr = '\0';
        } else {
            char *end_ptr = Crt_InternalHelper_091(tag_buf, 0);
            *end_ptr = '\0';
        }

        if (tag_fmt != NULL) {
            char *end_ptr;
            va_start(args, tag_fmt);
            SCE__vsnprintf(tag_buf, 0x20, tag_fmt, args);
            va_end(args);
            end_ptr = Crt_InternalHelper_091(tag_buf, 0x1F);
            *end_ptr = '\0';
        } else {
            char *end_ptr = Crt_InternalHelper_091(tag_buf, 0);
            *end_ptr = '\0';
        }

        raw_mem = EnbMemoryArena_OpNew((u32)((count << 6) + 0x10), tag_buf);
        arr->matrices = CRT____construct_new_array(raw_mem, EnbMat44_ConstructSelf, NULL, 0x40, count);
        arr->count = count;
        arr->owned = 1U;
    }
    return (arr->matrices != NULL) ? 1 : 0;
}

/* 0x00130D80 */
void *EnbMat44_ConstructSelf(void *mtx_raw) {
    return mtx_raw;
}
