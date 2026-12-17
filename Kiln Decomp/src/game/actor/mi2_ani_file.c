/* Echo Night - Beyond MI2 animation file chunk binding and clip lookup (EN3_AniFile.cpp). */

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
#include "math/scalar_utils.h"
#include "actor/mi3_player.h"
#include "actor/mi2_ani_file.h"

#define ENB_MI2_ASSERT_MISMATCH_LINE 0x14E

static void *enb_reloc_offset_ptr(void *base_raw, const void *offset_as_ptr) {
    u8 *base = base_raw;
    uptr offset = (uptr)offset_as_ptr;
    void *resolved = base + offset;
    return resolved;
}

/* Reset transient chunk pointers and counts on an MI2 animation file object. */
void EnbMi2AniFile_ResetChunkRefs(EnbMi2AniFile *ani_file) {
    ani_file->chunk_container = NULL;
    ani_file->group_masks = NULL;
    ani_file->group_mask_count = 0;
    ani_file->clip_entries = NULL;
    ani_file->clip_count = 0;
}

/* Clear chunk pointers and counts during MI2 animation file teardown. */
void EnbMi2AniFile_ClearChunkRefs(EnbMi2AniFile *ani_file) {
    ani_file->chunk_container = NULL;
    ani_file->group_masks = NULL;
    ani_file->group_mask_count = 0;
    ani_file->clip_entries = NULL;
    ani_file->clip_count = 0;
}

/* Bind PLPM chunk table data to the MI2 animation file. */
s32 EnbMi2AniFile_BindPlpmChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter) {
    const EnbMi2ChunkDesc *chunk = iter->cur;

    ani_file->plpm_table = chunk->data;
    ani_file->plpm_count = chunk->entry_count;
    return 1;
}

/* Relocate and bind CIM chunk table data to the MI2 animation file. */
s32 EnbMi2AniFile_BindCimChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter) {
    EnbMi2CimChunkData *cim_data = iter->cur->data;

    ani_file->cim_count = 0;
    EnbMi2MotionChunk_Relocate(cim_data);
    ani_file->cim_count = cim_data->count;
    ani_file->cim_table = cim_data->entries;
    return 1;
}

/* Bind OGPR clip descriptor table data to the MI2 animation file. */
s32 EnbMi2AniFile_BindOgprChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter) {
    const EnbMi2ChunkDesc *chunk = iter->cur;

    ani_file->clip_entries = chunk->data;
    ani_file->clip_count = chunk->entry_count;
    return 1;
}

/* Bind JCON per-object group mask table data to the MI2 animation file. */
s32 EnbMi2AniFile_BindJconChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter) {
    const EnbMi2ChunkDesc *chunk = iter->cur;

    ani_file->group_masks = chunk->data;
    ani_file->group_mask_count = chunk->entry_count;
    return 1;
}

/* Bind MANA motion bank and verify consistent object count across all MI2 clips. */
s32 EnbMi2AniFile_BindManaChunk(EnbMi2AniFile *ani_file, const EnbMi2ChunkIter *iter) {
    s32 expected_obj_count;
    u32 clip_idx;
    u32 motion_count;

    gEnbMi2_LoadedBankCount++;
    EnbMi2MotionBank_BindAndRelocate(&ani_file->motion_slot, iter->cur->data);
    expected_obj_count = ani_file->motion_slot.motions[0]->obj_count;

    clip_idx = 0U;
    for (;;) {
        EnbMi2MotionRef motion_ref;
        s32 cur_obj_count;

        motion_count = (ani_file->motion_slot.mi2_header != NULL)
            ? ani_file->motion_slot.mi2_header->motion_count
            : 0U;
        if (clip_idx >= motion_count) {
            break;
        }

        EnbMi2MotionSlot_GetMotion(&motion_ref, &ani_file->motion_slot, clip_idx);
        cur_obj_count = (motion_ref.motion != NULL) ? (s32)motion_ref.motion->obj_count : 0;
        if (cur_obj_count != expected_obj_count && gEnbAniFile_AssertObjMismatchFlag != 0U) {
            s32 prompt_res = EnbDebug_AssertPrompt(
                kEnbStr_EN3_AniFile_cpp,
                ENB_MI2_ASSERT_MISMATCH_LINE,
                kEnbStr_Mi2ObjCountMismatch,
                clip_idx,
                cur_obj_count,
                expected_obj_count);
            gEnbAniFile_AssertObjMismatchFlag = ((prompt_res & 0xFF) == 1) ? 1U : 0U;
        }
        clip_idx++;
    }
    return 1;
}

/* Relocate non-zero relative offsets in a MANA chunk table in place. */
s32 EnbMi2Chunk_RelocateOffsetTable(const EnbMi2ChunkIter *iter) {
    EnbMi2ChunkDesc *chunk = iter->cur;
    u32 *entries = chunk->data;
    s32 count = chunk->entry_count;
    uptr base_addr = (uptr)chunk->data;
    s32 i;

    for (i = 0; i < count; i++) {
        if (entries[i] != 0U) {
            entries[i] += (u32)base_addr;
        }
    }
    return 1;
}

/* Binary-search sorted MI2 clip entries by clip identifier. */
const EnbMi2ClipEntry *EnbMi2AniFile_FindClipEntry(const EnbMi2AniFile *ani_file, s32 clip_id) {
    s32 last_idx = ani_file->clip_count - 1;
    s32 high = *EnbMath_MinS32Ptr(&clip_id, &last_idx);
    s32 low = 0;
    const EnbMi2ClipEntry *entry;

    if (high < 0) {
        return NULL;
    }

    entry = EnbMi2ClipTable_GetAt(&ani_file->clip_entries, high);
    if (entry->clip_id == clip_id) {
        return entry;
    }

    while (low < high) {
        s32 mid = (low + high) / 2;

        if (EnbMi2ClipTable_GetAt(&ani_file->clip_entries, mid)->clip_id < clip_id) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }

    entry = EnbMi2ClipTable_GetAt(&ani_file->clip_entries, low);
    if (entry->clip_id == clip_id) {
        return entry;
    }
    return NULL;
}

/* Relocate an MI2 chunk container's table/payload offsets and run per-chunk relocators. */
void EnbMi2ChunkContainer_Relocate(EnbMi2ChunkContainer *container) {
    EnbMi2ChunkIter iter;
    s32 i;

    if ((container->flags & 1U) != 0U) {
        return;
    }

    if (container->chunks != NULL) {
        container->chunks = enb_reloc_offset_ptr(container, container->chunks);
    }
    for (i = 0; i < container->chunk_count; i++) {
        if (container->chunks[i].data != NULL) {
            container->chunks[i].data = enb_reloc_offset_ptr(container, container->chunks[i].data);
        }
    }

    iter.begin = container->chunks;
    iter.end = container->chunks + container->chunk_count;
    iter.cur = iter.begin;

    while (iter.cur < iter.end) {
        u32 fourcc = iter.cur->fourcc;
        u32 matched = 0U;
        u32 j;

        for (j = 0U; j < 5U; j++) {
            if (fourcc == kEnbMi2Chunk_Handlers[j].fourcc) {
                matched = (u32)kEnbMi2Chunk_Handlers[j].relocate_fn(&iter) & 0xFFU;
                break;
            }
        }
        if (matched == 0U) {
            return;
        }
        if (iter.cur != NULL) {
            iter.cur++;
        }
    }

    container->flags |= 1U;
}
