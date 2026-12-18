#include "field/map_obj_anim_group.h"
#include "game_protos.h"
#include "globals.h"
#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_map_obj_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_576);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static u8 *enb_map_obj_part_at(u8 *parts_base, s32 idx) {
    return parts_base + ((s32)idx * 0x30);
}

static s32 enb_map_obj_part_get_id(const u8 *part_bytes) {
    const u8 *const *ctrl_slot = (const void *)(part_bytes + 0x8);
    const u8 *ctrl = *ctrl_slot;
    const u8 *const *desc_slot = (const void *)(ctrl + 0x2C);
    const u8 *desc = *desc_slot;
    const s16 *id_ptr = (const void *)(desc + 0x24);

    return (s32)(*id_ptr);
}

static s32 enb_map_obj_uv_slot_active(const u8 *uv_desc) {
    const f32 *u_rate = (const void *)(uv_desc + 0x14);
    const f32 *v_rate = (const void *)(uv_desc + 0x18);
    const f32 *alpha_rate = (const void *)(uv_desc + 0x1C);
    const f32 *step_rate = (const void *)(uv_desc + 0x20);
    const s16 *flag_ptr = (const void *)(uv_desc + 0x26);

    if (*u_rate != 0.0f || *v_rate != 0.0f || *alpha_rate != 0.0f || *step_rate != 0.0f) {
        return 1;
    }
    return (*flag_ptr != 0) ? 1 : 0;
}

static f32 enb_map_obj_wrap_cycle(f32 cur, f32 dt, f32 period) {
    f32 total = cur + dt;
    f32 abs_period = (period < 0.0f) ? -period : period;
    s32 cycles = (s32)(total / abs_period);

    return total - (abs_period * (f32)cycles);
}

/* 0x00221330 */
s32 EnbMapObjAnimGroup_IsFinished(void *group_raw, s32 part_id) {
    u8 *group_bytes = group_raw;
    s32 *count_ptr = (void *)(group_bytes + 0x8);
    s32 count = *count_ptr;
    u8 **parts_slot = (void *)(group_bytes + 0x4);
    u8 *parts_base = *parts_slot;
    s32 idx;

    for (idx = 1; idx < count; idx++) {
        u8 *part = enb_map_obj_part_at(parts_base, idx);
        if (enb_map_obj_part_get_id(part) == part_id) {
            const f32 *duration = (const void *)(part + 0x20);
            const f32 *elapsed = (const void *)(part + 0x24);
            if (*duration != 0.0f && *elapsed < *duration) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

/* 0x002213D0 */
void EnbMapObjAnimGroup_PlayClip(void *group_raw, s32 part_id, f32 blend_ratio, f32 speed_scale) {
    u8 *group_bytes = group_raw;
    s32 *count_ptr = (void *)(group_bytes + 0x8);
    s32 count = *count_ptr;
    u8 **parts_slot = (void *)(group_bytes + 0x4);
    u8 *parts_base = *parts_slot;
    s32 idx;

    for (idx = 1; idx < count; idx++) {
        u8 *part = enb_map_obj_part_at(parts_base, idx);
        if (enb_map_obj_part_get_id(part) == part_id) {
            u32 *elapsed_u = (void *)(part + 0x24);
            f32 *duration_f = (void *)(part + 0x20);
            f32 *end_f = (void *)(part + 0x2C);
            f32 *cur_f = (void *)(part + 0x1C);
            f32 *start_f = (void *)(part + 0x28);

            *elapsed_u = 0U;
            *duration_f = speed_scale;
            *end_f = blend_ratio;
            *start_f = *cur_f;
        }
    }
}

/* 0x00221430 */
void EnbMapObjAnimGroup_PlayClipWithDelay(void *group_raw, s32 part_id, s32 delay_frames) {
    u8 *group_bytes = group_raw;
    s32 *count_ptr = (void *)(group_bytes + 0x8);
    s32 count = *count_ptr;
    u8 **parts_slot = (void *)(group_bytes + 0x4);
    u8 *parts_base = *parts_slot;
    f32 frames_f = (f32)delay_frames;
    s32 idx;

    for (idx = 1; idx < count; idx++) {
        u8 *part = enb_map_obj_part_at(parts_base, idx);
        u8 **ctrl_slot = (void *)(part + 0x8);
        u8 *ctrl = *ctrl_slot;
        u8 **desc_slot = (void *)(ctrl + 0x2C);
        u8 *desc = *desc_slot;
        s16 *id_ptr = (void *)(desc + 0x24);

        if ((s32)(*id_ptr) == part_id) {
            const f32 *step_u = (const void *)(desc + 0x1C);
            f32 *cur_u = (void *)(part + 0xC);
            f32 *cur_v = (void *)(part + 0x10);

            *cur_u = frames_f * (*step_u);
            *cur_v = 0.0f;
            while (*cur_u >= 1.0f) {
                const f32 *step_v = (const void *)(desc + 0x20);
                *cur_v += *step_v;
                *cur_u -= 1.0f;
            }
        }
    }
}

/* 0x002214E0 */
void EnbMapObjAnimGroup_SetAllVisible(void *group_raw, s32 visible_flag) {
    u8 *group_bytes = group_raw;
    s32 *count_ptr = (void *)(group_bytes + 0x8);
    s32 count = *count_ptr;
    u8 **parts_slot = (void *)(group_bytes + 0x4);
    u8 *parts_base = *parts_slot;
    s32 idx;

    for (idx = 1; idx < count; idx++) {
        u8 *part = enb_map_obj_part_at(parts_base, idx);
        part[0x4] = (u8)visible_flag;
    }
}

/* 0x002215C0 */
void EnbMapObjAnimGroup_SetPartVisible(void *group_raw, s32 part_id, s32 visible_flag) {
    u8 *group_bytes = group_raw;
    s32 *count_ptr = (void *)(group_bytes + 0x8);
    s32 count = *count_ptr;
    u8 **parts_slot = (void *)(group_bytes + 0x4);
    u8 *parts_base = *parts_slot;
    s32 idx;

    for (idx = 1; idx < count; idx++) {
        u8 *part = enb_map_obj_part_at(parts_base, idx);
        if (enb_map_obj_part_get_id(part) == part_id) {
            part[0x4] = (u8)visible_flag;
        }
    }
}

/* 0x00221610 */
void EnbGhostSubObj_UpdateDt(void *sub_obj_raw, f32 dt) {
    u8 *group_bytes = sub_obj_raw;
    s32 *count_ptr = (void *)(group_bytes + 0x8);
    s32 count = *count_ptr;
    u8 **parts_slot = (void *)(group_bytes + 0x4);
    u8 *parts_base = *parts_slot;
    s32 idx;

    for (idx = 1; idx < count; idx++) {
        EnbMapObjAnimPart_StepUvScroll(enb_map_obj_part_at(parts_base, idx), dt);
    }
}

/* 0x00221690 */
s32 EnbMapObjAnimGroup_BuildFromModel(void *group_raw, void *model_res_raw) {
    u8 *group_bytes = group_raw;
    u8 *res_outer = model_res_raw;
    u8 **hdr_slot = (void *)res_outer;
    u8 *hdr = *hdr_slot;
    s16 *mat_count_ptr = (void *)(hdr + 0xC);
    s32 mat_count = (s32)(*mat_count_ptr);
    s32 *alloc_count = (void *)(group_bytes + 0x10);
    s32 idx;
    s32 part_idx;

    *alloc_count = 1;
    for (idx = 0; idx < mat_count; idx++) {
        u8 **tbl_slot = (void *)(hdr + 0x14);
        u8 *entry = (*tbl_slot) + (idx * 0x40);
        u8 **uv_slot = (void *)(entry + 0x2C);
        u8 *uv_desc = *uv_slot;

        if (uv_desc != NULL && enb_map_obj_uv_slot_active(uv_desc) != 0) {
            *alloc_count += 1;
        }
    }

    EnbMapObjTrackArrayBox_Alloc(group_bytes + 0x4, *alloc_count, kEnbStr_TMemory_d_28, *alloc_count);

    part_idx = 1;
    for (idx = 0; idx < mat_count; idx++) {
        u8 **tbl_slot = (void *)(hdr + 0x14);
        u8 *entry = (*tbl_slot) + (idx * 0x40);
        u8 **uv_slot = (void *)(entry + 0x2C);
        u8 *uv_desc = *uv_slot;

        if (uv_desc != NULL && enb_map_obj_uv_slot_active(uv_desc) != 0) {
            u8 **parts_slot = (void *)(group_bytes + 0x4);
            u8 *part = enb_map_obj_part_at(*parts_slot, part_idx);
            void **track_ctrl = (void *)(part + 0x8);
            f32 *w_c = (void *)(part + 0xC);
            f32 *w_10 = (void *)(part + 0x10);
            f32 *w_14 = (void *)(part + 0x14);
            f32 *w_18 = (void *)(part + 0x18);
            f32 *w_1c = (void *)(part + 0x1C);
            f32 *w_20 = (void *)(part + 0x20);
            f32 *w_24 = (void *)(part + 0x24);
            f32 *w_28 = (void *)(part + 0x28);
            f32 *w_2c = (void *)(part + 0x2C);

            *track_ctrl = entry;
            *w_c = 0.0f;
            *w_10 = 0.0f;
            *w_14 = 0.0f;
            *w_18 = 0.0f;
            *w_1c = 1.0f;
            *w_20 = 0.0f;
            *w_24 = 0.0f;
            *w_28 = 1.0f;
            *w_2c = 1.0f;
            part_idx += 1;
        }
    }
    return 1;
}

/* 0x00221860 */
s32 EnbMapObjTrackArrayBox_Alloc(void *box_raw, s32 count, const char *fmt, ...) {
    u8 *box = box_raw;
    void **buf_slot = (void *)(box + 0x0);
    s32 *cap_slot = (void *)(box + 0x4);
    char tag_buf[32];
    char *nul_slot;
    va_list args;

    if (box[0x8] != 0U) {
        CRT____destroy_new_array3(*buf_slot, EnbMapObjAnimPart_Destroy, EnbMi3Obj_DeleteThunk, 0);
        box[0x8] = 0U;
    }

    *buf_slot = NULL;
    *cap_slot = 0;

    if (count > 0) {
        s32 byte_size;
        void *mem;

        if (kEnbStr_Empty[0] != '\0') {
            CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
            nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
        }
        *nul_slot = '\0';

        if (fmt != NULL) {
            va_start(args, fmt);
            SCE__vsnprintf(tag_buf, 0x20, fmt, args);
            va_end(args);
            nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
        }
        *nul_slot = '\0';

        enb_map_obj_ensure_arena();
        byte_size = (count * 0x30) + 0x10;
        mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, byte_size, tag_buf);
        *buf_slot = CRT____construct_new_array(
            mem,
            EnbMapObjAnimPart_Construct,
            EnbMapObjAnimPart_Destroy,
            0x30,
            count);
        *cap_slot = count;
        box[0x8] = 1U;
    }
    return (*buf_slot != NULL) ? 1 : 0;
}

/* 0x00221A40 */
void *EnbMapObjAnimGroup_Destroy(void *self_raw, s16 delete_flag) {
    u8 *self_bytes = self_raw;

    if (self_bytes != NULL) {
        const void **vt0 = (void *)self_bytes;
        u8 *box = self_bytes + 0x4;

        *vt0 = gEnbData_Table_487;
        if (box != NULL) {
            void **buf_slot = (void *)(self_bytes + 0x4);
            s32 *cap_slot = (void *)(self_bytes + 0x8);

            if (self_bytes[0xC] != 0U) {
                CRT____destroy_new_array3(*buf_slot, EnbMapObjAnimPart_Destroy, EnbMi3Obj_DeleteThunk, 0);
                self_bytes[0xC] = 0U;
            }
            *buf_slot = NULL;
            *cap_slot = 0;
        }
        *vt0 = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_map_obj_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self_bytes);
        }
    }
    return self_bytes;
}

/* 0x00221B40 */
void *EnbMapObjScalarFadeSlot_Init(void *slot_raw) {
    u8 *slot = slot_raw;
    const void **vt0 = (void *)slot;
    u32 *w_4 = (void *)(slot + 0x4);
    u32 *w_8 = (void *)(slot + 0x8);

    *vt0 = &kEnbMiBase_Vtable;
    *vt0 = gEnbData_Table_487;
    *w_4 = 0U;
    *w_8 = 0U;
    slot[0xC] = 0U;
    return slot;
}

/* 0x00221B70 */
void EnbMapObjScalarFadeSlot_Step(void *slot_raw, f32 dt) {
    u8 *slot = slot_raw;
    f32 *cur_val = (void *)(slot + 0x1C);
    f32 *duration = (void *)(slot + 0x20);
    f32 *elapsed = (void *)(slot + 0x24);
    const f32 *start_val = (const void *)(slot + 0x28);
    const f32 *end_val = (const void *)(slot + 0x2C);
    f32 ratio;
    f32 next_val;

    if (*duration == 0.0f) {
        *cur_val = *end_val;
        return;
    }

    *elapsed += dt;
    if (*elapsed > *duration) {
        *elapsed = *duration;
    }
    ratio = (*duration == 0.0f) ? 1.0f : (*elapsed / *duration);
    next_val = *start_val + (ratio * (*end_val - *start_val));
    if (next_val < 0.0f) {
        next_val = 0.0f;
    } else if (next_val > 1.0f) {
        next_val = 1.0f;
    }
    *cur_val = next_val;
}

/* 0x00221C50 */
void EnbMapObjAnimPart_StepUvScroll(void *part_raw, f32 dt) {
    u8 *part = part_raw;
    u8 **ctrl_slot = (void *)(part + 0x8);
    u8 *ctrl = *ctrl_slot;
    u8 **desc_slot;
    u8 *desc;
    s32 *flip_mode;

    if (ctrl == NULL) {
        return;
    }
    EnbMapObjScalarFadeSlot_Step(part, dt);
    if (part[0x4] == 0U) {
        return;
    }

    ctrl = *ctrl_slot;
    desc_slot = (void *)(ctrl + 0x2C);
    desc = *desc_slot;
    flip_mode = (void *)(desc + 0x2C);

    if (*flip_mode > 0) {
        const f32 *step_u = (const void *)(desc + 0x1C);
        f32 *u_pos = (void *)(part + 0xC);
        f32 *v_pos = (void *)(part + 0x10);

        *u_pos += *step_u;
        *v_pos = 0.0f;
        if (*u_pos == 1.0f) {
            const f32 *step_v = (const void *)(desc + 0x20);
            *v_pos += *step_v;
            *u_pos = 0.0f;
        }
        if (*v_pos == 1.0f) {
            *v_pos = 0.0f;
        }
    } else {
        const f32 *u_period = (const void *)(desc + 0x14);
        f32 *u_time = (void *)(part + 0x14);
        f32 *u_pos = (void *)(part + 0xC);
        f32 *v_time = (void *)(part + 0x18);
        f32 *v_pos = (void *)(part + 0x10);
        const f32 *v_period;

        if (*u_period != 0.0f) {
            u8 *cur_ctrl = *ctrl_slot;
            u8 **cur_desc_slot = (void *)(cur_ctrl + 0x2C);
            const u8 *cur_desc = *cur_desc_slot;
            const f32 *cur_u_period = (const void *)(cur_desc + 0x14);

            *u_time = enb_map_obj_wrap_cycle(*u_time, dt, *u_period);
            *u_pos = *u_time / (*cur_u_period);
        }
        {
            u8 *cur_ctrl = *ctrl_slot;
            u8 **cur_desc_slot = (void *)(cur_ctrl + 0x2C);
            const u8 *cur_desc = *cur_desc_slot;
            v_period = (const void *)(cur_desc + 0x18);
            if (*v_period != 0.0f) {
                *v_time = enb_map_obj_wrap_cycle(*v_time, dt, *v_period);
                *v_pos = *v_time / (*v_period);
            }
        }
    }
}

/* 0x00221E40 */
void *EnbMapObjAnimPart_Destroy(void *self_raw, s16 delete_flag) {
    u8 *part = self_raw;

    if (part != NULL) {
        const void **vt0 = (void *)part;

        *vt0 = gEnbData_Table_488;
        *vt0 = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_map_obj_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, part);
        }
    }
    return part;
}

/* 0x00221EF0 */
void *EnbMapObjAnimPart_Construct(void *part_raw) {
    u8 *part = part_raw;
    const void **vt0 = (void *)part;
    u32 *w_8 = (void *)(part + 0x8);
    u32 *w_c = (void *)(part + 0xC);
    u32 *w_10 = (void *)(part + 0x10);
    f32 *f_1c = (void *)(part + 0x1C);

    *vt0 = &kEnbMiBase_Vtable;
    *vt0 = gEnbData_Table_488;
    part[0x4] = 0U;
    *w_8 = 0U;
    *f_1c = 1.0f;
    *w_c = 0U;
    *w_10 = 0U;
    return part;
}
