#include "actor/sfx_model_render.h"
#include "audio/sfx_bank_loader.h"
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
#include <string.h>

static void enb_sfx_model_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_332);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_sfx_model_from_sub(void *sub_self_raw) {
    u8 *bytes = sub_self_raw;
    return bytes - 4;
}

static const EnbMat44 *enb_sfx_model_ctx_const_mat_at(const EnbRenderContext *ctx, u32 byte_offset) {
    const void *ctx_raw = ctx;
    const u8 *bytes = ctx_raw;
    const void *mat_raw = bytes + byte_offset;
    return mat_raw;
}

static EnbMat44 *enb_sfx_model_ctx_mat_at(EnbRenderContext *ctx, u32 byte_offset) {
    void *ctx_raw = ctx;
    u8 *bytes = ctx_raw;
    void *mat_raw = bytes + byte_offset;
    return mat_raw;
}

static f32 enb_sfx_model_wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    s32 turns = (s32)(angle / two_pi);
    f32 rem = angle - (two_pi * (f32)turns);

    if (rem > pi) {
        rem -= two_pi;
    } else if (rem < -pi) {
        rem += two_pi;
    }
    return rem;
}

static void enb_sfx_model_mul_mat44(EnbMat44 *out_mat, const EnbMat44 *lhs, const EnbMat44 *rhs) {
    EnbMat44 res;
    s32 col;
    s32 row;

    for (col = 0; col < 4; col++) {
        for (row = 0; row < 4; row++) {
            res.m[col][row] = (lhs->m[0][row] * rhs->m[col][0]) +
                              (lhs->m[1][row] * rhs->m[col][1]) +
                              (lhs->m[2][row] * rhs->m[col][2]) +
                              (lhs->m[3][row] * rhs->m[col][3]);
        }
    }
    *out_mat = res;
}

static void enb_sfx_model_transform_vec4(EnbVec4f *vec, const EnbMat44 *mat) {
    EnbVec4f in = *vec;

    vec->x = (mat->m[0][0] * in.x) + (mat->m[1][0] * in.y) + (mat->m[2][0] * in.z) + (mat->m[3][0] * in.w);
    vec->y = (mat->m[0][1] * in.x) + (mat->m[1][1] * in.y) + (mat->m[2][1] * in.z) + (mat->m[3][1] * in.w);
    vec->z = (mat->m[0][2] * in.x) + (mat->m[1][2] * in.y) + (mat->m[2][2] * in.z) + (mat->m[3][2] * in.w);
    vec->w = (mat->m[0][3] * in.x) + (mat->m[1][3] * in.y) + (mat->m[2][3] * in.z) + (mat->m[3][3] * in.w);
}

/* 0x001D1720 */
void EnbSfxModelRender_Draw(void *self_raw, void *render_ctx_raw) {
    EnbSfxModelRender *model = self_raw;
    EnbRenderContext *ctx = render_ctx_raw;
    EnbMat44 *model_mat = model->model_slot.mats;
    EnbMat44 mul_mat;
    EnbMat44 local_mat;
    EnbMat44 normal_mat;
    EnbMat44 env_mat;

    EnbVu0_CopyMat44(&ctx->view_matrix, model_mat);
    {
        EnbMat44 *work_mat = EnbDrawViewport_GetWorkMatrixPtr(ctx);
        EnbVu0_MulMatrices(&mul_mat, &ctx->view_matrix, work_mat);
    }
    EnbVu0_CopyMat44(enb_sfx_model_ctx_mat_at(ctx, 0x160U), &mul_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&mul_mat));

    EnbVu0_ApplyTransformToMat(&local_mat, model_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&local_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&local_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&local_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&local_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);

    EnbVu0_CopyMat3x3Rows(&normal_mat, enb_sfx_model_ctx_const_mat_at(ctx, 0xA0U));
    EnbVu0_MulMatrices(&env_mat, &local_mat, &normal_mat);
    EnbVu0_CopyMat44(enb_sfx_model_ctx_mat_at(ctx, 0x1A0U), &env_mat);

    model->model_slot.vtable->render_tinted(&model->model_slot, ctx, model->rgba);
}

/* 0x001D1850 */
void EnbSfxModelRender_InitTrackTargets(EnbSfxModelRender *model, EnbSfxTrackTargetObj *target) {
    EnbMat44 *model_mat = model->model_slot.mats;
    target->vtable->init_targets(target, model->desc_48->param_04, &model->sub_vtable, &model_mat->m[3][0]);
}

/* 0x001D1880 */
void EnbSfxModelRender_Update(void *self_raw, const void *state_raw, f32 dt) {
    EnbSfxModelRender *model = self_raw;
    const EnbVec4f *pos_in = state_raw;
    const EnbVec4f *rot_in = pos_in + 2;
    s32 count = model->track_list.array.count;
    f32 *rot_arr = &model->rot.x;
    f32 *vel_arr = &model->rot_vel.x;
    EnbMat44 local_mat;
    EnbMat44 parent_mat;
    EnbMat44 combined_mat;
    s32 i;

    if (count > 0) {
        s32 frame;
        s32 keep = 0;

        model->track_list.time += 60.0f * dt;
        frame = (s32)model->track_list.time;
        for (i = 0; i < count; i++) {
            EnbSfxTrackEval *eval = model->track_list.array.items[i];
            if (eval->vtable->sample(eval, frame) != 0) {
                model->track_list.array.items[keep] = eval;
                keep++;
            }
        }
        if (keep < model->track_list.array.count) {
            model->track_list.array.count = keep;
        }
    }

    for (i = 0; i < 3; i++) {
        f32 next_angle = rot_arr[i] + ((vel_arr[i] * dt) * kEnbMath_DegToRadF32);
        rot_arr[i] = enb_sfx_model_wrap_angle_pi(next_angle);
    }

    sceVu0RotMatrixZ(local_mat.m, kEnbStr_EmptySceneName, model->rot.z);
    sceVu0RotMatrixX(local_mat.m, local_mat.m, model->rot.x);
    sceVu0RotMatrixY(local_mat.m, local_mat.m, model->rot.y);

    local_mat.m[0][0] *= model->scale.x;
    local_mat.m[0][1] *= model->scale.x;
    local_mat.m[0][2] *= model->scale.x;

    local_mat.m[1][0] *= model->scale.y;
    local_mat.m[1][1] *= model->scale.y;
    local_mat.m[1][2] *= model->scale.y;

    local_mat.m[2][0] *= model->scale.z;
    local_mat.m[2][1] *= model->scale.z;
    local_mat.m[2][2] *= model->scale.z;

    sceVu0RotMatrixZ(parent_mat.m, kEnbStr_EmptySceneName, rot_in->z);
    sceVu0RotMatrixX(parent_mat.m, parent_mat.m, rot_in->x);
    sceVu0RotMatrixY(parent_mat.m, parent_mat.m, rot_in->y);
    parent_mat.m[3][0] = pos_in->x;
    parent_mat.m[3][1] = pos_in->y;
    parent_mat.m[3][2] = pos_in->z;
    parent_mat.m[3][3] = 1.0f;

    enb_sfx_model_mul_mat44(&combined_mat, &parent_mat, &local_mat);
    model->model_slot.vtable->set_matrix(&model->model_slot, &combined_mat);
}

/* 0x001D1C00 */
s32 EnbSfxModelRender_BindDesc(void *self_raw, const void *arg_raw) {
    EnbSfxModelRender *model = self_raw;
    const EnbSfxEffectBindArg *arg = arg_raw;
    const EnbSfxDescTrackArray *render_desc = arg->effect_desc->render_desc.ptr;
    const EnbSfxRendererDesc *cfg = render_desc->ref_04.ptr;
    const EnbSfxTrackHeader *const *tracks = render_desc->items.ptr;
    void *model_entry;

    model->track_rot_vel.target_ptr = &model->rot_vel;
    model->track_rot_vel.track = tracks[0];
    model->track_list.array.items[model->track_list.array.count++] = &model->track_rot_vel;

    model->track_scale.target_ptr = &model->scale;
    model->track_scale.track = tracks[1];
    model->track_list.array.items[model->track_list.array.count++] = &model->track_scale;

    model->track_rgb.target_ptr = model->rgba;
    model->track_rgb.track = tracks[2];
    model->track_list.array.items[model->track_list.array.count++] = &model->track_rgb;

    model->track_alpha.target_ptr = &model->rgba[3];
    model->track_alpha.track = tracks[3];
    model->track_list.array.items[model->track_list.array.count++] = &model->track_alpha;

    model->desc_48 = cfg;
    model_entry = EnbSfxDataBank_GetModelPtr(gEnbWorld_SceneTrailMgr, (u32)cfg->type);
    if (model_entry == NULL) {
        return 0;
    }
    return model->model_slot.vtable->bind_model(&model->model_slot, model_entry);
}

/* 0x001D1D40 */
void EnbSfxModelSlot_RenderTinted(void *self_raw, void *render_ctx, const void *rgba) {
    EnbSfxModelSlot *slot = self_raw;
    EnbSfxModelUnitView *unit = slot->unit;

    if (unit != NULL) {
        unit->vmd_slot_970.vtable->render_tinted(
            &unit->vmd_slot_970,
            render_ctx,
            slot->mats,
            slot->mat_count,
            rgba);
    }
}

/* 0x001D1D80 */
void EnbSfxModelUnit_PrepareSlots(void *unit_raw, const EnbSceneModelLoadDesc *load_desc) {
    EnbSfxModelUnitView *unit = unit_raw;
    void *vmd_ctrl_raw = &unit->vmd_slot_970;

    EnbSceneModelUnit_LoadFromIni(unit_raw, load_desc);
    EnbVmd_DryRunWithOptions(vmd_ctrl_raw, &unit->vmd_data_b8, unit->render_opts_78, 0);
}

/* 0x001D1DF0 */
void EnbSfxVmdObj_RenderTinted(void *self_raw, EnbRenderContext *render_ctx, void *bone_mats, s32 mat_count, const void *rgba_raw) {
    EnbSfxVmdObj *vmd = self_raw;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    const u8 *rgba = rgba_raw;
    const EnbSfxVmdLightEntry *const *lights;
    EnbVec4f scaled_center;
    EnbVec4f shadow_pos;
    EnbMat44 dir_mat;
    EnbMat44 spec_flag_mat;
    EnbMat44 diff_mat;
    EnbMat44 spec_mat;
    s32 i;
    s32 j;
    const f32 inv_128 = 1.0f / 128.0f;

    if (vmd->vmd_data == NULL) {
        return;
    }

    if ((s32)vmd->tex_group_addr != gEnbVmd_LastUploadedTexGroup) {
        cursor->write_ptr[0] = 0x50000000ULL | (((u64)vmd->tex_group_addr) << 32);
        cursor->write_ptr[1] = 0ULL;
        cursor->write_ptr += 2;
        gEnbVmd_LastUploadedTexGroup = (s32)vmd->tex_group_addr;
    }

    cursor->write_ptr[0] = 0x50000000ULL | (((u64)(u32)(uintptr_t)kEnbRoData_Table) << 32);
    cursor->write_ptr[1] = 0ULL;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x50000000ULL | (((u64)vmd->dma_prog_addr) << 32);
    cursor->write_ptr[1] = 0ULL;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x10000003ULL;
    cursor->write_ptr[1] = (u64)0x6C03003BULL << 32;
    cursor->write_ptr += 2;

    {
        void *f_raw = cursor->write_ptr;
        f32 *fp = f_raw;
        fp[0] = 1.0f;
        fp[1] = 1.0f;
        fp[2] = 1.0f;
        fp[3] = 1.0f;
        cursor->write_ptr += 2;
    }

    {
        void *u_raw = cursor->write_ptr;
        u32 *up = u_raw;
        up[0] = 1U;
        up[1] = 0U;
        up[2] = 0U;
        up[3] = 0U;
        cursor->write_ptr += 2;
    }

    (void)EnbRender_CalcFogProjScale(render_ctx);

    {
        void *u_raw = cursor->write_ptr;
        u32 *up = u_raw;
        up[0] = 0U;
        up[1] = 0U;
        up[2] = 0U;
        up[3] = 0U;
        cursor->write_ptr += 2;
    }

    cursor->write_ptr[0] = 0x10000001ULL;
    cursor->write_ptr[1] = (u64)0x6C01003BULL << 32;
    cursor->write_ptr += 2;

    {
        void *f_raw = cursor->write_ptr;
        f32 *fp = f_raw;
        fp[0] = (f32)rgba[0] * inv_128;
        fp[1] = (f32)rgba[1] * inv_128;
        fp[2] = (f32)rgba[2] * inv_128;
        fp[3] = (f32)rgba[3] * inv_128;
        cursor->write_ptr += 2;
    }

    {
        EnbVec3f packed_out;
        const s16 *packed_src = vmd->vmd_data->header->mesh_meta;
        EnbVmd_ScalePackedVec3i(vmd->vmd_data, &packed_out, packed_src);
        scaled_center.x = packed_out.x;
        scaled_center.y = packed_out.y;
        scaled_center.z = packed_out.z;
        scaled_center.w = 1.0f;
    }
    enb_sfx_model_transform_vec4(&scaled_center, &render_ctx->view_matrix);

    shadow_pos.x = scaled_center.x;
    shadow_pos.y = scaled_center.y;
    shadow_pos.z = scaled_center.z;
    shadow_pos.w = 1.0f;
    lights = EnbShadow_ProjectPassVolume(
        render_ctx->render_target,
        &shadow_pos,
        &render_ctx->proj_matrix,
        0.0f);

    if ((gEnbBss_Buffer_320 & 0xFF) == 0) {
        gEnbBss_Buffer_320 = 1;
    }
    if ((gEnbBss_Buffer_326 & 0xFF) == 0) {
        gEnbBss_Buffer_326 = 1;
    }
    gEnbBss_Buffer_322 = 0;
    gEnbBss_Buffer_323 = 0;
    gEnbBss_Buffer_324 = 0;
    gEnbBss_Buffer_325 = 0;

    dir_mat.m[3][0] = 0.0f;
    dir_mat.m[3][1] = 0.0f;
    dir_mat.m[3][2] = 0.0f;
    dir_mat.m[3][3] = 0.0f;
    CRT__memset(&spec_flag_mat, 0, sizeof(spec_flag_mat));
    CRT__memset(&diff_mat, 0, sizeof(diff_mat));
    CRT__memset(&spec_mat, 0, sizeof(spec_mat));

    for (i = 0; i < 4; i++) {
        const EnbSfxVmdLightEntry *entry = (lights != NULL) ? lights[i] : NULL;

        if (entry == NULL) {
            break;
        }

        dir_mat.m[0][i] = entry->dir.x;
        dir_mat.m[1][i] = entry->dir.y;
        dir_mat.m[2][i] = entry->dir.z;
        dir_mat.m[3][i] = 0.0f;

        {
            void *flag_raw = spec_flag_mat.m[i];
            u32 *flag_words = flag_raw;
            flag_words[0] = 0U;
            flag_words[1] = 0U;
            flag_words[2] = 0U;
            flag_words[3] = 1U;
        }

        diff_mat.m[i][0] = entry->diffuse.x;
        diff_mat.m[i][1] = entry->diffuse.y;
        diff_mat.m[i][2] = entry->diffuse.z;

        if (gEnbVmd_EnableSpecLighting != 0) {
            spec_mat.m[i][0] = entry->specular.x;
            spec_mat.m[i][1] = entry->specular.y;
            spec_mat.m[i][2] = entry->specular.z;
        } else {
            spec_mat.m[i][0] = 0.0f;
            spec_mat.m[i][1] = 0.0f;
            spec_mat.m[i][2] = 0.0f;
        }
    }

    for (j = i; j < 4; j++) {
        dir_mat.m[0][j] = 0.0f;
        dir_mat.m[1][j] = 0.0f;
        dir_mat.m[2][j] = 0.0f;

        {
            void *flag_raw = spec_flag_mat.m[j];
            u32 *flag_words = flag_raw;
            flag_words[0] = 0U;
            flag_words[1] = 0U;
            flag_words[2] = 0U;
            flag_words[3] = 0U;
        }

        diff_mat.m[j][0] = 0.0f;
        diff_mat.m[j][1] = 0.0f;
        diff_mat.m[j][2] = 0.0f;

        spec_mat.m[j][0] = 0.0f;
        spec_mat.m[j][1] = 0.0f;
        spec_mat.m[j][2] = 0.0f;
    }

    cursor->write_ptr[0] = 0x1000000BULL;
    cursor->write_ptr[1] = (u64)(0x6C0B0000U | vmd->vu1_light_addr) << 32;
    cursor->write_ptr += 2;

    CRT__memcpy(cursor->write_ptr, dir_mat.m, 0x30U);
    cursor->write_ptr += 6;

    sceVu0CopyMatrix(cursor->write_ptr, spec_flag_mat.m);
    cursor->write_ptr += 8;

    sceVu0CopyMatrix(cursor->write_ptr, diff_mat.m);
    cursor->write_ptr += 8;

    if (memcmp(dir_mat.m, gEnbBss_Buffer_321, 0x40U) != 0) {
        sceVu0CopyMatrix(gEnbBss_Buffer_321, dir_mat.m);
    }
    if (memcmp(diff_mat.m, gEnbBss_Buffer_327, 0x40U) == 0) {
        sceVu0CopyMatrix(gEnbBss_Buffer_327, diff_mat.m);
    }

    vmd->vtable->prepare_dma(vmd, render_ctx, cursor);
    {
        void *vmd_ctrl_raw = vmd;
        EnbVmd_RenderSubmeshPass(vmd_ctrl_raw, render_ctx, bone_mats, mat_count);
    }

    cursor = render_ctx->gif_cursor;
    cursor->write_ptr[0] = 0x10000000ULL;
    cursor->write_ptr[1] = (u64)0x15000000ULL << 32;
    cursor->write_ptr += 2;
}

/* 0x001D27B0 */
void *EnbSfxModelSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxModelSlot *slot = self_raw;

    if (slot != NULL) {
        const void *vt_slot = gEnbData_Table_335;
        const void *vt_sub = kEnbSceneLoaderSubObj_Vtable;
        const void *vt_base = &kEnbMiBase_Vtable;

        slot->vtable = vt_slot;
        slot->vtable = vt_sub;
        slot->vtable->cleanup(slot);
        slot->vtable = vt_base;

        if (delete_flag > 0) {
            enb_sfx_model_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, slot);
        }
    }
    return slot;
}

/* 0x001D2AC0 */
void *EnbSfxModelSlot_Construct(void *slot_raw) {
    EnbSfxModelSlot *slot = slot_raw;
    const void *vt_base = &kEnbMiBase_Vtable;
    const void *vt_sub = kEnbSceneLoaderSubObj_Vtable;
    const void *vt_slot = gEnbData_Table_335;

    slot->vtable = vt_base;
    slot->vtable = vt_sub;
    EnbSceneLoaderSubObj_InitZero(slot);
    slot->vtable = vt_slot;
    return slot;
}

/* 0x001D2CA0 */
void *EnbSfxModelRender_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxModelRender *model = self_raw;

    if (model != NULL) {
        const void *vt_model = gEnbData_Table_333;
        const void *sub_model = gEnbData_Table_334;
        const void *vt_list = gEnbData_Table_332;
        const void *vt_list_base = gEnbData_Table_318;
        const void *vt_slot = gEnbData_Table_335;
        const void *vt_sub = kEnbSceneLoaderSubObj_Vtable;
        const void *vt_slot_base = &kEnbMiBase_Vtable;
        const void *vt_base = gEnbData_Table_330;
        const void *sub_base = gEnbData_Table_331;
        const void *sub_draw = kEnbDrawBase_Vtable;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;

        model->vtable = vt_model;
        model->sub_vtable = sub_model;

        model->track_list.array.vtable = vt_list;
        model->track_list.array.vtable = vt_list_base;

        model->model_slot.vtable = vt_slot;
        model->model_slot.vtable = vt_sub;
        model->model_slot.vtable->cleanup(&model->model_slot);
        model->model_slot.vtable = vt_slot_base;

        model->vtable = vt_base;
        model->sub_vtable = sub_base;
        model->sub_vtable = sub_draw;
        model->vtable = vt_root;

        if (delete_flag > 0) {
            enb_sfx_model_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, model);
        }
    }
    return model;
}

/* 0x001D2E40 */
void EnbSfxModelSlot_RenderWhite(void *self_raw, void *render_ctx) {
    EnbSfxModelSlot *slot = self_raw;
    u32 white_rgba = 0x80FFFFFFU;
    slot->vtable->render_tinted(slot, render_ctx, &white_rgba);
}

/* 0x001D2E70 */
void EnbSfxVmdObj_RenderWhite(void *self_raw, EnbRenderContext *render_ctx, void *bone_mats, s32 mat_count) {
    EnbSfxVmdObj *vmd = self_raw;
    u32 white_rgba = 0x80FFFFFFU;
    vmd->vtable->render_tinted(vmd, render_ctx, bone_mats, mat_count, &white_rgba);
}

/* 0x001D37D0 */
void EnbSfxModelRender_DrawThunk(void *sub_self_raw, void *render_ctx_raw) {
    EnbSfxModelRender_Draw(enb_sfx_model_from_sub(sub_self_raw), render_ctx_raw);
}

/* 0x001D37E0 */
void *EnbSfxModelRender_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbSfxModelRender_Destroy(enb_sfx_model_from_sub(sub_self_raw), delete_flag);
}
