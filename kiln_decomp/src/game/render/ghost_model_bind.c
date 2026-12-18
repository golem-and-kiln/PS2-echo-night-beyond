#include "render/ghost_model_bind.h"
#include "player/player_stress_fx.h"
#include "game_protos.h"
#include "globals.h"
#include <math.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_ghost_bind_reset_fields(EnbGhostModelBindWork *bind) {
    bind->active_flag = 0;
    bind->blur_timer = 0.0f;
    bind->cam_offset = 0.0f;
    bind->blur_vel = 0.0f;
    bind->blur_sign = 0.0f;
    bind->smooth_x.flags &= (u8)(~1U);
    bind->smooth_x.vel = 0.0f;
    bind->smooth_y.flags &= (u8)(~1U);
    bind->smooth_y.vel = 0.0f;
    bind->unit = NULL;
    bind->blur_obj = NULL;
    bind->alpha_cur = 0.0f;
    bind->blend_scale = 0.0f;
    bind->override_active = 0;
    bind->alpha_target = 0.0f;
}

static void enb_mat44_mul_columns(EnbMat44 *dst, const EnbMat44 *lhs, const EnbMat44 *rhs) {
    s32 row;
    s32 col;
    for (row = 0; row < 4; row++) {
        for (col = 0; col < 4; col++) {
            dst->m[row][col] = lhs->m[0][col] * rhs->m[row][0] +
                               lhs->m[1][col] * rhs->m[row][1] +
                               lhs->m[2][col] * rhs->m[row][2] +
                               lhs->m[3][col] * rhs->m[row][3];
        }
    }
}

/* 0x00215ED0 */
void *EnbGhostModelBind_GetLabel(void *unused_raw) {
    (void)unused_raw;
    return (void *)(uptr)kEnbStr_Text_33;
}

/* 0x00215EE0 */
void EnbGhostModelBind_Reset(void *bind_raw) {
    enb_ghost_bind_reset_fields((EnbGhostModelBindWork *)bind_raw);
}

/* 0x00215F40 */
void EnbGhostModelBind_ResetView(void *bind_raw) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)bind_raw;
    bind->blur_timer = 0.0f;
    bind->smooth_x.flags &= (u8)(~1U);
    bind->smooth_x.vel = 0.0f;
    bind->smooth_y.flags &= (u8)(~1U);
    bind->smooth_y.vel = 0.0f;
    bind->override_active = 0;
}

/* 0x00215F80 */
void EnbGhostModelBind_SetBlurAlpha(void *bind_raw, f32 alpha) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)bind_raw;
    const EnbGhostModelBindEnvRoot *env = (const EnbGhostModelBindEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    f32 min_alpha = env->inner->sub_b4->alpha_min;
    bind->blend_scale = min_alpha + alpha * (1.0f - min_alpha);
}

/* 0x00215FB0 */
void EnbGhostModelBind_StartBlurEffect(void *bind_raw, f32 alpha) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)bind_raw;
    const EnbGhostModelBindEnvRoot *env = (const EnbGhostModelBindEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    const EnbGhostModelBindEnvSub24 *sub_24 = env->inner->sub_24;
    const EnbGhostModelBindEnvSubB4 *sub_b4 = env->inner->sub_b4;
    f32 dir_val = sub_24->blur_dir;
    f32 min_alpha;

    bind->blur_vel = sub_24->blur_rate;
    bind->blur_sign = *EnbMath_ClampF32Ptr((const f32 *)(const void *)kEnbRoData_Table_889, &dir_val,
                                           (const f32 *)(const void *)kEnbRoData_Table_890);
    bind->blur_timer = sub_b4->blur_hold_sec;
    bind->pulse_active = 1;
    bind->pulse_timer = 0.0f;
    bind->override_active = 1;

    min_alpha = sub_b4->alpha_min;
    bind->blend_scale = min_alpha + alpha * (1.0f - min_alpha);
}

/* 0x00216080 */
void EnbRenderUnit_PostDraw(void *unit_raw, void *viewport_raw) {
    EnbGhostModelBindUnit *unit = (EnbGhostModelBindUnit *)unit_raw;
    (void)viewport_raw;
    if (unit->post_obj != NULL && unit->map_obj != NULL) {
        unit->post_obj->vtable->post_draw(unit->post_obj);
    }
}

/* 0x002160C0 */
void EnbRenderUnit_CopyCamMatrix(void *out_mat, void *unit_raw) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)unit_raw;
    float (*identity_mat)[4] = (float (*)[4])(void *)(uptr)kEnbStr_EmptySceneName;
    EnbMat44 entrance_mat;
    EnbMat44 rot_x;
    EnbMat44 rot_y;
    EnbMat44 rot_xy;
    EnbMat44 combined_mat;
    f32 dir_x;
    f32 dir_y;
    f32 dir_z;
    f32 len;

    if (bind->unit == NULL) {
        sceVu0CopyMatrix((float (*)[4])out_mat, identity_mat);
        return;
    }

    EnbMapObj_GetEntranceTransform(&entrance_mat, bind->unit);
    dir_x = entrance_mat.m[0][0];
    dir_y = entrance_mat.m[0][1];
    dir_z = entrance_mat.m[0][2];
    len = sqrtf(dir_x * dir_x + dir_y * dir_y + dir_z * dir_z);
    if (len > 0.0f) {
        dir_x /= len;
        dir_y /= len;
        dir_z /= len;
    }

    entrance_mat.m[3][0] += dir_x * bind->cam_offset;
    entrance_mat.m[3][1] += dir_y * bind->cam_offset;
    entrance_mat.m[3][2] += dir_z * bind->cam_offset;

    sceVu0RotMatrixX(rot_x.m, identity_mat, bind->smooth_x.value * bind->blend_scale);
    sceVu0RotMatrixY(rot_y.m, identity_mat, bind->smooth_y.value * bind->blend_scale);
    enb_mat44_mul_columns(&rot_xy, &rot_y, &rot_x);
    enb_mat44_mul_columns(&combined_mat, &entrance_mat, &rot_xy);
    sceVu0CopyMatrix((float (*)[4])out_mat, combined_mat.m);
}

/* 0x00216360 */
void EnbGhostModelBind_InitSmoothers(void *bind_raw) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)bind_raw;
    bind->active_flag = 0;
    bind->blur_timer = 0.0f;
    bind->cam_offset = 0.0f;
    bind->blur_vel = 0.0f;
    bind->blur_sign = 0.0f;
    EnbCamAxisSmoother_Init(&bind->smooth_x);
    EnbCamAxisSmoother_Init(&bind->smooth_y);
    bind->alpha_cur = 0.0f;
    bind->alpha_target = 0.0f;
    bind->override_active = 0;
}

/* 0x002163B0 */
void EnbGhostModelBind_Step(void *bind_raw, f32 dt) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)bind_raw;
    const EnbGhostModelBindEnvRoot *env = (const EnbGhostModelBindEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    const EnbGhostModelBindEnvInner *inner;
    f32 target_alpha;
    f32 step_diff;
    f32 scaled_vel;

    if (bind->unit == NULL) {
        return;
    }

    inner = env->inner;
    if (bind->override_active != 0) {
        target_alpha = inner->sub_24->blur_alpha_target;
    } else {
        f32 norm_stress = EnbPlayerStress_GetNormalized(&bind->unit->stress_value);
        const EnbGhostModelBindEnvSub74 *sub_74 = inner->sub_74;
        if (sub_74->square_alpha != 0) {
            norm_stress *= norm_stress;
        }
        target_alpha = sub_74->blur_alpha_min + norm_stress * (sub_74->blur_alpha_max - sub_74->blur_alpha_min);
    }

    bind->alpha_target = target_alpha;
    bind->alpha_cur += 0.1f * (target_alpha - bind->alpha_cur);
    step_diff = bind->alpha_target - bind->alpha_cur;
    if (fabsf(step_diff) <= 0.01f) {
        bind->alpha_cur = bind->alpha_target;
    }

    if (bind->blur_timer > 0.0f) {
        bind->blur_timer -= dt;
        if (bind->blur_timer <= 0.0f) {
            bind->blur_timer = 0.0f;
            EnbCamAxisSmoother_Arm(&bind->smooth_x);
            EnbCamAxisSmoother_Arm(&bind->smooth_y);
        }
    }

    scaled_vel = bind->blur_vel * (-bind->blur_sign);
    bind->blur_vel = scaled_vel;
    bind->cam_offset = scaled_vel;
    EnbCamAxisSmoother_Step(&bind->smooth_x, dt);
    EnbCamAxisSmoother_Step(&bind->smooth_y, dt);

    bind->pulse_timer += dt;
    if (bind->pulse_timer >= inner->sub_b4->blur_pulse_sec) {
        bind->pulse_active = 0;
    }

    if (bind->blur_obj != NULL && bind->unit != NULL) {
        const EnbGhostModelBindColorRig *color_rig = bind->unit->color_rig;
        const EnbGhostModelBindEnvSub74 *sub_74 = inner->sub_74;
        const EnbGhostModelBindEnvSub64 *sub_64 = inner->sub_64;
        s32 out_r = color_rig->peak_r;
        s32 out_g = color_rig->peak_g;
        f32 raw_ratio = (bind->unit->stress_value - sub_64->default_turn_rate) /
                        (sub_74->stress_denom - sub_64->default_turn_rate);
        f32 ratio = *EnbMath_ClampF32Ptr((const f32 *)(const void *)kEnbRoData_Table_895, &raw_ratio,
                                         (const f32 *)(const void *)kEnbRoData_Table_896);
        f32 bias = sub_74->blur_bias;
        f32 biased = ratio + bias;
        f32 weight = *EnbMath_ClampF32Ptr(&bias, &biased, (const f32 *)(const void *)kEnbRoData_Table_897);
        s32 tmp_r;
        s32 tmp_g;

        if (sub_74->square_color != 0) {
            weight *= weight;
        }

        tmp_r = (s32)((f32)out_r * weight);
        out_r = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_902, &tmp_r,
                                     (const s32 *)(const void *)kEnbRoData_Table_901);
        tmp_g = (s32)((f32)out_g * weight);
        out_g = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_900, &tmp_g,
                                     (const s32 *)(const void *)kEnbRoData_Table_899);

        if (bind->pulse_active != 0) {
            f32 pulse_dur = inner->sub_b4->blur_pulse_sec;
            f32 pulse_w;
            if (pulse_dur <= 0.0f) {
                pulse_w = 1.0f;
            } else {
                f32 sin_w = sinf((180.0f * (bind->pulse_timer / pulse_dur)) * kEnbMath_DegToRadF32);
                pulse_w = *EnbMath_ClampF32Ptr((const f32 *)(const void *)kEnbRoData_Table_891, &sin_w,
                                               (const f32 *)(const void *)kEnbRoData_Table_892);
            }

            tmp_r = out_r + (s32)(pulse_w * (f32)(color_rig->end_r - out_r));
            out_r = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_906, &tmp_r,
                                         (const s32 *)(const void *)kEnbRoData_Table_905);
            tmp_g = out_g + (s32)(pulse_w * (f32)(color_rig->end_g - out_g));
            out_g = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_904, &tmp_g,
                                         (const s32 *)(const void *)kEnbRoData_Table_903);
        }

        bind->blur_obj->cur_r = bind->blur_obj->base_r;
        bind->blur_obj->cur_g = bind->blur_obj->base_g;
        bind->blur_obj->target_r = out_r;
        bind->blur_obj->target_g = out_g;
        bind->blur_obj->timer_08 = 0;
        bind->blur_obj->scale_0c = 1.0f;
        EnbValuePairLerp_Step((EnbValuePairLerpState *)bind->blur_obj, 0.0f);
    }

    bind->saved_alpha = bind->alpha_cur;
}

/* 0x00216860 */
void EnbGhostModelBind_Cleanup(void *bind_raw) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)bind_raw;
    EnbGhostModelBindUnit *unit = bind->unit;

    if (unit != NULL) {
        s32 i;
        for (i = 0; i < unit->bind_list.count; i++) {
            if (unit->bind_list.items[i] == bind) {
                EnbPtrList_RemoveAt(&unit->bind_list, i);
                break;
            }
        }
    }

    if (bind->blur_obj != NULL) {
        bind->blur_obj->vtable->destroy(bind->blur_obj, 1);
    }

    enb_ghost_bind_reset_fields(bind);
}

/* 0x00216970 */
void EnbGhostModelBind_AttachToUnit(void *bind_raw, void *unit_raw) {
    EnbGhostModelBindWork *bind = (EnbGhostModelBindWork *)bind_raw;
    EnbGhostModelBindUnit *unit = (EnbGhostModelBindUnit *)unit_raw;
    const EnbGhostModelBindEnvRoot *env = (const EnbGhostModelBindEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    void *blur_mem;

    EnbGhostModelBind_Cleanup(bind);
    bind->unit = unit;

    if (unit->bind_list.count < unit->bind_list.capacity) {
        unit->bind_list.items[unit->bind_list.count] = bind;
        unit->bind_list.count++;
    }

    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void (*)(void))(void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_538);
        gEnbMemoryArena_Initialized = 1;
    }

    blur_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x2C,
                                                (const char *)(const void *)kEnbRoData_Table_2425);
    if (blur_mem != NULL) {
        blur_mem = EnbGhostBlur_Construct((EnbGhostBlurState *)blur_mem);
    }
    bind->blur_obj = (EnbGhostModelBindBlurObj *)blur_mem;

    bind->smooth_x.cfg = env->inner->sub_b4;
    bind->smooth_y.cfg = env->inner->sub_b4;
}

/* 0x00216A70 */
void EnbGhostModelBind_DrawBlurPass(const void *state_raw, void *viewport_raw) {
    const EnbGhostModelBindBlurState *state = (const EnbGhostModelBindBlurState *)state_raw;
    EnbDrawViewport *viewport = (EnbDrawViewport *)viewport_raw;
    s32 scaled_alpha = (s32)(128.0f * state->intensity);
    s32 alpha_i = *EnbMath_ClampS32Ptr((const s32 *)(const void *)kEnbRoData_Table_893, &scaled_alpha,
                                       (const s32 *)(const void *)kEnbRoData_Table_894);
    EnbScreenTexDesc *prev_top;
    EnbScreenTexDesc *new_top;
    EnbGifStreamCursor *gif_cursor;
    EnbGifStreamCursor *stream;
    const EnbGhostModelBindDispEntry *disp_entries;
    const EnbGhostModelBindDispEntry *disp_entry;
    u64 dma_ret;
    u64 dma_cnt;
    u64 zbuf_word;
    u64 zbuf_copy;
    u64 tbp;
    u64 tbw;
    u64 psm;
    u64 tex0_val;
    EnbScreenTexDesc popped_desc;
    EnbVec4f origin_vec;
    u64 *wp;

    if (alpha_i == 0) {
        return;
    }

    prev_top = viewport->tex_stack_top;
    viewport->tex_stack_top = prev_top - 1;
    new_top = viewport->tex_stack_top;
    *new_top = *prev_top;
    new_top->origin_pos.w = 1.0f;

    EnbDrawViewport_PushRenderTarget(new_top, viewport, 0);
    gif_cursor = EnbRenderContext_GetGifCursor((EnbRenderContext *)viewport);

    DmaPacket_WriteRetTag((u32 *)&dma_ret, 2U);
    DmaPacket_WriteCntTag(&dma_cnt, 2U);
    GifPacket_PushQuad((EnbPacketCursor *)gif_cursor, (const u32 *)&dma_ret, &dma_cnt);
    EnbGifStream_PushAdTag(gif_cursor, 1U, 1);

    EnbScreenTexDesc_CopyZbufWord(&zbuf_word, EnbDrawViewport_GetCurrentTexDesc(viewport));
    zbuf_copy = zbuf_word | (1ULL << 32);
    EnbRenderGif_PushAdWord(gif_cursor, &zbuf_copy);

    stream = viewport->gif_cursor;
    wp = stream->write_ptr;
    wp[0] = 0x0000000010000004ULL;
    wp[1] = 0x5000000400000000ULL;
    wp[2] = 0x1000000000000003ULL;
    wp[3] = 0x000000000000000EULL;
    wp[4] = 0ULL;
    wp[5] = 0x3FULL;
    wp[6] = 0ULL;
    wp[7] = 0x14ULL;

    disp_entries = (const EnbGhostModelBindDispEntry *)viewport->disp_env_pair;
    disp_entry = &disp_entries[viewport->active_field_idx];
    tbp = (u64)(u32)((((s32)(disp_entry->display_lo & 0x1FFU) << 13) + 0xFF) >> 8);
    tbw = (u64)((u32)(disp_entry->display_hi_bytes[1] & 0x7FU) >> 1);
    psm = (u64)((disp_entry->display_lo >> 15) & 0x1FU);
    tex0_val = 0x0000000E64000000ULL | (psm << 20) | (tbw << 14) | tbp;

    wp[8] = tex0_val;
    wp[9] = 0x06ULL;

    wp[10] = 0x0000000010000004ULL;
    wp[11] = 0x5000000400000000ULL;
    wp[12] = 0x1000000300000003ULL;
    wp[13] = 0x000000000000000EULL;
    wp[14] = 0x0000000000030000ULL;
    wp[15] = 0x47ULL;
    wp[16] = ((u64)(u32)alpha_i << 32) | 0x64ULL;
    wp[17] = 0x42ULL;
    wp[18] = 5ULL;
    wp[19] = 8ULL;

    wp[20] = 0x0000000010000006ULL;
    wp[21] = 0x5000000600000000ULL;
    wp[22] = 0x50AB400000008001ULL;
    wp[23] = 0x0000000000053531ULL;
    wp[24] = 0x0000008000000080ULL;
    wp[25] = 0x0000004000000080ULL;
    wp[26] = 0ULL;
    wp[27] = 0ULL;
    wp[28] = 0x0000720000006C00ULL;
    wp[29] = 0ULL;
    wp[30] = 0x00001C0000002000ULL;
    wp[31] = 0ULL;
    wp[32] = 0x00008DF000008BF0ULL;
    wp[33] = 0ULL;

    wp[34] = 0x0000000010000003ULL;
    wp[35] = 0x5000000300000000ULL;
    wp[36] = 0x1000000300008002ULL;
    wp[37] = 0x000000000000000EULL;
    wp[38] = 0x0000000000070000ULL;
    wp[39] = 0x47ULL;
    wp[40] = 0x44ULL;
    wp[41] = 0x42ULL;
    stream->write_ptr = wp + 42;

    EnbDrawViewport_PushRenderTargetSwapped(viewport, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);
    EnbScreenTexDesc_PopCopy(&popped_desc, &viewport->tex_stack_top);
    EnbVec4_CopyFromVec3(&origin_vec,
                         (const EnbVec3f *)(const void *)EnbScreenTexDesc_GetOriginPtr(
                             EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top)));
    EnbDrawViewport_UpdateProjVec(viewport, &origin_vec);
}

/* 0x00217090 */
void EnbRenderGif_PushAdWord(EnbGifStreamCursor *cursor, const void *qword_ptr) {
    u64 val = *(const u64 *)qword_ptr;
    u64 *wp = cursor->write_ptr;
    wp[0] = val;
    wp[1] = 0x4EULL;
    cursor->write_ptr = wp + 2;
}

/* 0x002170C0 */
void EnbPlayerStressState_ClearFlags(void *state_raw) {
    EnbGhostModelBindStressFlag *state = (EnbGhostModelBindStressFlag *)state_raw;
    state->active_flag = 0;
    state->status_word = 0;
}

/* 0x002170D0 */
void EnbGhostBlurSub_Reset(void *sub_raw) {
    EnbGhostBlurSubState *sub = (EnbGhostBlurSubState *)sub_raw;
    sub->mode_word = 0;
    sub->state_word = 0;
    sub->param_word = 0;
}

/* 0x002170E0 */
void *EnbPtrList_RemoveAt(void *list_raw, s32 index) {
    EnbGhostModelBindPtrList *list = (EnbGhostModelBindPtrList *)list_raw;
    s32 i;

    if (list->count <= 0) {
        return &list->items[list->count];
    }

    list->count--;
    for (i = index; i < list->count; i++) {
        list->items[i] = list->items[i + 1];
    }
    return &list->items[index];
}

/* 0x00217160 */
void EnbPlayerTurnLerp_ResetDefault(void *lerp_raw) {
    EnbGhostModelBindTurnLerp *lerp = (EnbGhostModelBindTurnLerp *)lerp_raw;
    const EnbGhostModelBindEnvRoot *env = (const EnbGhostModelBindEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    lerp->yaw_target = env->inner->sub_64->default_turn_rate;
    lerp->yaw_cur = 0.0f;
    lerp->remaining_time = 0.0f;
    lerp->flags &= (u8)(~3U);
    lerp->state_word = 0;
    lerp->duration = 0.0f;
}

/* 0x002171C0 */
void EnbPlayerTurnLerp_ResetAngle(void *lerp_raw, f32 angle) {
    EnbGhostModelBindTurnLerp *lerp = (EnbGhostModelBindTurnLerp *)lerp_raw;
    const EnbGhostModelBindEnvRoot *env = (const EnbGhostModelBindEnvRoot *)gEnbScene_DefaultEnvRootPtr;
    lerp->pitch_target = angle;
    lerp->pitch_cur = angle;
    lerp->yaw_target = env->inner->sub_64->default_turn_rate;
    lerp->yaw_cur = 0.0f;
    lerp->remaining_time = 0.0f;
    lerp->flags &= (u8)(~2U);
    lerp->duration = 0.0f;
}
