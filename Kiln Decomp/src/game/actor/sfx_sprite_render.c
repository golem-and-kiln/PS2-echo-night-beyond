#include "actor/sfx_sprite_render.h"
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

static void enb_sfx_sprite_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_332);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_sfx_sprite_from_sub(void *sub_self_raw) {
    u8 *bytes = sub_self_raw;
    return bytes - 4;
}

static void enb_sfx_mul_mat44_vu0(EnbMat44 *out_mat, const EnbMat44 *lhs, const EnbMat44 *rhs) {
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

static void enb_sfx_project_vec4_to_i4(const EnbMat44 *mat, EnbVec4i *out_xyzw, const EnbVec4f *in_pos) {
    f32 vx = (mat->m[0][0] * in_pos->x) + (mat->m[1][0] * in_pos->y) + (mat->m[2][0] * in_pos->z) + (mat->m[3][0] * in_pos->w);
    f32 vy = (mat->m[0][1] * in_pos->x) + (mat->m[1][1] * in_pos->y) + (mat->m[2][1] * in_pos->z) + (mat->m[3][1] * in_pos->w);
    f32 vz = (mat->m[0][2] * in_pos->x) + (mat->m[1][2] * in_pos->y) + (mat->m[2][2] * in_pos->z) + (mat->m[3][2] * in_pos->w);
    f32 vw = (mat->m[0][3] * in_pos->x) + (mat->m[1][3] * in_pos->y) + (mat->m[2][3] * in_pos->z) + (mat->m[3][3] * in_pos->w);
    f32 q = 1.0f / vw;

    out_xyzw->x = (s32)((vx * q) * 16.0f);
    out_xyzw->y = (s32)((vy * q) * 16.0f);
    out_xyzw->z = (s32)((vz * q) * 16.0f);
    out_xyzw->w = (s32)((vw * q) * 16.0f);
}

static const EnbMat44 *enb_sfx_ctx_const_mat_at(const EnbRenderContext *ctx, u32 byte_offset) {
    const void *ctx_raw = ctx;
    const u8 *bytes = ctx_raw;
    const void *mat_raw = bytes + byte_offset;
    return mat_raw;
}

static EnbMat44 *enb_sfx_ctx_mat_at(EnbRenderContext *ctx, u32 byte_offset) {
    void *ctx_raw = ctx;
    u8 *bytes = ctx_raw;
    void *mat_raw = bytes + byte_offset;
    return mat_raw;
}

static f32 enb_sfx_wrap_angle_pi(f32 angle) {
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

static void enb_sfx_push_gif_reg_tag(EnbGifStreamCursor *cursor, const u64 *reg_val, u64 reg_id) {
    *cursor->write_ptr++ = *reg_val;
    *cursor->write_ptr++ = reg_id;
}

/* 0x001D08F0 */
void *EnbSfxSpriteRender_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxSpriteRender *sprite = self_raw;

    if (sprite != NULL) {
        const void *vt_sprite = gEnbData_Table_322;
        const void *sub_sprite = gEnbData_Table_323;
        const void *vt_list = gEnbData_Table_332;
        const void *vt_list_base = gEnbData_Table_318;
        const void *vt_base = gEnbData_Table_330;
        const void *sub_base = gEnbData_Table_331;
        const void *sub_draw = kEnbDrawBase_Vtable;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;

        sprite->vtable = vt_sprite;
        sprite->sub_vtable = sub_sprite;
        sprite->track_list.array.vtable = vt_list;
        sprite->track_list.array.vtable = vt_list_base;
        sprite->vtable = vt_base;
        sprite->sub_vtable = sub_base;
        sprite->sub_vtable = sub_draw;
        sprite->vtable = vt_root;

        if (delete_flag > 0) {
            enb_sfx_sprite_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, sprite);
        }
    }
    return sprite;
}

/* 0x001D0A10 */
void EnbSfxSpriteRender_ResetRot(EnbSfxSpriteRender *sprite) {
    sprite->rot_z = 0.0f;
    sprite->rot_vel = 0.0f;
}

/* 0x001D0A20 */
void EnbSfxSpriteRender_Draw(void *self_raw, void *render_ctx_raw) {
    EnbSfxSpriteRender *sprite = self_raw;
    EnbRenderContext *ctx = render_ctx_raw;
    void *quad_verts_raw = kEnbRoData_Table_2109;
    EnbVec4f *quad_verts = quad_verts_raw;
    void *quad_uvs_raw = kEnbRoData_Table_2125;
    EnbVec2f *quad_uvs = quad_uvs_raw;
    void *screen_verts_raw = gEnbBss_Buffer_331;
    EnbVec4i *screen_verts = screen_verts_raw;
    EnbMat44 billboard_mat;
    EnbMat44 rot_z_mat;
    EnbMat44 mul_mat;
    EnbMat44 mvp_mat;
    EnbMat44 local_mat;
    EnbMat44 normal_mat;
    EnbMat44 env_mat;
    s32 i;

    if (sprite->tex_res == NULL) {
        return;
    }

    if ((gEnbBss_Buffer_328 & 0xFF) == 0) {
        quad_verts[0].x = -0.5f;
        quad_verts[0].y = -0.5f;
        quad_verts[0].z = 0.0f;
        quad_verts[0].w = 1.0f;

        quad_verts[1].x = 0.5f;
        quad_verts[1].y = -0.5f;
        quad_verts[1].z = 0.0f;
        quad_verts[1].w = 1.0f;

        quad_verts[2].x = -0.5f;
        quad_verts[2].y = 0.5f;
        quad_verts[2].z = 0.0f;
        quad_verts[2].w = 1.0f;

        quad_verts[3].x = 0.5f;
        quad_verts[3].y = 0.5f;
        quad_verts[3].z = 0.0f;
        quad_verts[3].w = 1.0f;
        gEnbBss_Buffer_328 = 1;
    }

    if ((gEnbBss_Buffer_329 & 0xFF) == 0) {
        quad_uvs[0].x = 0.0f;
        quad_uvs[0].y = 0.0f;
        quad_uvs[1].x = 1.0f;
        quad_uvs[1].y = 0.0f;
        quad_uvs[2].x = 0.0f;
        quad_uvs[2].y = 1.0f;
        quad_uvs[3].x = 1.0f;
        quad_uvs[3].y = 1.0f;
        gEnbBss_Buffer_329 = 1;
    }

    if ((gEnbBss_Buffer_330 & 0xFF) == 0) {
        gEnbBss_Buffer_330 = 1;
    }

    EnbVu0_CopyMat44(&billboard_mat, enb_sfx_ctx_const_mat_at(ctx, 0x20U));
    if (sprite->rot_z != 0.0f) {
        sceVu0RotMatrixZ(rot_z_mat.m, kEnbStr_EmptySceneName, sprite->rot_z);
        enb_sfx_mul_mat44_vu0(&mul_mat, &billboard_mat, &rot_z_mat);
        EnbVu0_CopyMat44(&billboard_mat, &mul_mat);
    }

    billboard_mat.m[3][0] = sprite->pos.x;
    billboard_mat.m[3][1] = sprite->pos.y;
    billboard_mat.m[3][2] = sprite->pos.z;
    billboard_mat.m[3][3] = 1.0f;

    billboard_mat.m[0][0] *= sprite->scale_x;
    billboard_mat.m[0][1] *= sprite->scale_x;
    billboard_mat.m[0][2] *= sprite->scale_x;

    billboard_mat.m[1][0] *= sprite->scale_y;
    billboard_mat.m[1][1] *= sprite->scale_y;
    billboard_mat.m[1][2] *= sprite->scale_y;

    EnbVu0_CopyMat44(&ctx->view_matrix, &billboard_mat);
    {
        EnbMat44 *work_mat = EnbDrawViewport_GetWorkMatrixPtr(ctx);
        EnbVu0_MulMatrices(&mvp_mat, &ctx->view_matrix, work_mat);
    }
    EnbVu0_CopyMat44(enb_sfx_ctx_mat_at(ctx, 0x160U), &mvp_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&mvp_mat));

    EnbVu0_ApplyTransformToMat(&local_mat, &billboard_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&local_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&local_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&local_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&local_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);

    EnbVu0_CopyMat3x3Rows(&normal_mat, enb_sfx_ctx_const_mat_at(ctx, 0xA0U));
    EnbVu0_MulMatrices(&env_mat, &local_mat, &normal_mat);
    EnbVu0_CopyMat44(enb_sfx_ctx_mat_at(ctx, 0x1A0U), &env_mat);

    EnbSfxVu0_TransformProjectVert3(ctx, screen_verts, quad_verts);
    EnbSfxVu0_TransformProjectVert(ctx, &screen_verts[3], &quad_verts[3]);

    for (i = 0; i < 4; i++) {
        u32 xy_mask = ((u32)screen_verts[i].x | (u32)screen_verts[i].y) & 0xFFFF0000U;
        if (screen_verts[i].z < 0 || screen_verts[i].z >= 0x1000000 || xy_mask != 0U) {
            return;
        }
    }

    {
        EnbSceneResourceEntry *tex_entry = EnbSceneResourceDatabase_GetEntry(sprite->tex_res, 0U);
        void *tex_binding_raw = tex_entry;
        void *viewport_raw = ctx;
        EnbGifStreamCursor *cursor = ctx->gif_cursor;
        void *pkt_cursor_raw = cursor;
        u32 vif_word = 0U;
        u64 dma_word = 0ULL;
        u64 reg_tmp = 0ULL;
        u64 test1_val = 0x50000ULL;
        u64 alpha1_val = 0x44ULL;
        u64 zbuf_val = 0ULL;

        EnbDrawViewport_UploadAndBindTex(viewport_raw, tex_binding_raw);

        DmaPacket_WriteRetTag(&vif_word, 2U);
        DmaPacket_WriteCntTag(&dma_word, 2U);
        GifPacket_PushQuad(pkt_cursor_raw, &vif_word, &dma_word);
        EnbGifStream_PushAdTag(cursor, 1U, 1);
        EnbSfxGif_PushTest1(cursor, EnbGsTestReg_Copy(&reg_tmp, &test1_val));

        gEnbVmd_LastUploadedTexGroup = 0;

        DmaPacket_WriteRetTag(&vif_word, 2U);
        DmaPacket_WriteCntTag(&dma_word, 2U);
        GifPacket_PushQuad(pkt_cursor_raw, &vif_word, &dma_word);
        EnbGifStream_PushAdTag(cursor, 1U, 1);
        EnbSfxGif_PushAlpha1(cursor, EnbGsAlphaReg_Copy(&reg_tmp, &alpha1_val));

        cursor = EnbRenderContext_GetGifCursor(ctx);
        pkt_cursor_raw = cursor;
        DmaPacket_WriteRetTag(&vif_word, 2U);
        DmaPacket_WriteCntTag(&dma_word, 2U);
        GifPacket_PushQuad(pkt_cursor_raw, &vif_word, &dma_word);
        EnbGifStream_PushAdTag(cursor, 1U, 1);
        EnbScreenTexDesc_CopyZbufWord(&zbuf_val, EnbDrawViewport_GetCurrentTexDesc(ctx));
        zbuf_val |= (1ULL << 32);
        EnbSfxGif_PushZbuf1(cursor, EnbGsZbufReg_CopyWord(&reg_tmp, &zbuf_val));

        cursor = ctx->gif_cursor;
        {
            u32 *wp32;
            u64 *wp64 = cursor->write_ptr;

            wp64[0] = 0x1000000BULL;
            wp64[1] = 0x5000000BULL << 32;
            wp64 += 2;

            wp64[0] = 0x1000000000000001ULL;
            wp64[1] = 0x1ULL;
            wp64 += 2;

            {
                void *wp_void = wp64;
                wp32 = wp_void;
            }
            wp32[0] = sprite->rgba[0];
            wp32[1] = sprite->rgba[1];
            wp32[2] = sprite->rgba[2];
            wp32[3] = sprite->rgba[3];
            wp64 += 2;

            wp64[0] = 0x202A400000008004ULL;
            wp64[1] = 0x42ULL;
            wp64 += 2;

            for (i = 0; i < 4; i++) {
                f32 u_val = quad_uvs[i].x;
                f32 v_val = quad_uvs[i].y;
                u32 q_bits = 0x3F800000U;
                u32 u_bits = 0U;
                u32 v_bits = 0U;
                void *vert_void = wp64;

                CRT__memcpy(&u_bits, &u_val, sizeof(u_bits));
                CRT__memcpy(&v_bits, &v_val, sizeof(v_bits));
                wp32 = vert_void;
                wp32[0] = u_bits;
                wp32[1] = v_bits;
                wp32[2] = q_bits;
                wp64 += 2;

                vert_void = wp64;
                wp32 = vert_void;
                wp32[0] = (u32)screen_verts[i].x;
                wp32[1] = (u32)screen_verts[i].y;
                wp32[2] = (u32)screen_verts[i].z;
                wp32[3] = 0xFF0U;
                wp64 += 2;
            }
            cursor->write_ptr = wp64;
        }

        cursor = EnbRenderContext_GetGifCursor(ctx);
        pkt_cursor_raw = cursor;
        DmaPacket_WriteRetTag(&vif_word, 2U);
        DmaPacket_WriteCntTag(&dma_word, 2U);
        GifPacket_PushQuad(pkt_cursor_raw, &vif_word, &dma_word);
        EnbGifStream_PushAdTag(cursor, 1U, 1);
        EnbScreenTexDesc_CopyZbufWord(&zbuf_val, EnbDrawViewport_GetCurrentTexDesc(ctx));
        zbuf_val &= ~(1ULL << 32);
        EnbSfxGif_PushZbuf1(cursor, EnbGsZbufReg_CopyWord(&reg_tmp, &zbuf_val));
    }
}

/* 0x001D11C0 */
void EnbSfxGif_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_sfx_push_gif_reg_tag(cursor, reg_val, 0x4EULL);
}

/* 0x001D11F0 */
void EnbSfxGif_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_sfx_push_gif_reg_tag(cursor, reg_val, 0x42ULL);
}

/* 0x001D1220 */
void EnbSfxGif_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_sfx_push_gif_reg_tag(cursor, reg_val, 0x47ULL);
}

/* 0x001D1250 */
s32 EnbSfxVu0_TransformProjectVert(EnbRenderContext *render_ctx, EnbVec4i *out_xyzw, const EnbVec4f *in_pos) {
    const EnbMat44 *mat = enb_sfx_ctx_const_mat_at(render_ctx, 0x160U);
    enb_sfx_project_vec4_to_i4(mat, out_xyzw, in_pos);
    return 1;
}

/* 0x001D12D0 */
void EnbSfxVu0_TransformProjectVert3(EnbRenderContext *render_ctx, EnbVec4i *out_verts, const EnbVec4f *in_verts) {
    const EnbMat44 *mat = enb_sfx_ctx_const_mat_at(render_ctx, 0x160U);
    s32 i;

    for (i = 0; i < 3; i++) {
        enb_sfx_project_vec4_to_i4(mat, &out_verts[i], &in_verts[i]);
    }
}

/* 0x001D13A0 */
void EnbSfxSpriteRender_InitTrackTargets(EnbSfxSpriteRender *sprite, EnbSfxTrackTargetObj *target) {
    target->vtable->init_targets(target, sprite->desc_34->param_04, &sprite->sub_vtable, &sprite->pos);
}

/* 0x001D13D0 */
void EnbSfxSpriteRender_Update(void *self_raw, const void *pos_raw, f32 dt) {
    EnbSfxSpriteRender *sprite = self_raw;
    const EnbVec3f *pos_in = pos_raw;
    s32 count = sprite->track_list.array.count;
    f32 next_rot;

    if (count > 0) {
        s32 frame;
        s32 i;
        s32 keep = 0;

        sprite->track_list.time += 60.0f * dt;
        frame = (s32)sprite->track_list.time;
        for (i = 0; i < count; i++) {
            EnbSfxTrackEval *eval = sprite->track_list.array.items[i];
            if (eval->vtable->sample(eval, frame) != 0) {
                sprite->track_list.array.items[keep] = eval;
                keep++;
            }
        }
        if (keep < sprite->track_list.array.count) {
            sprite->track_list.array.count = keep;
        }
    }

    next_rot = sprite->rot_z + ((sprite->rot_vel * dt) * kEnbMath_DegToRadF32);
    sprite->rot_z = enb_sfx_wrap_angle_pi(next_rot);
    sprite->pos.x = pos_in->x;
    sprite->pos.y = pos_in->y;
    sprite->pos.z = pos_in->z;
    sprite->pos.w = 1.0f;
}

/* 0x001D15D0 */
s32 EnbSfxSpriteRender_BindDesc(void *self_raw, const void *arg_raw) {
    EnbSfxSpriteRender *sprite = self_raw;
    const EnbSfxEffectBindArg *arg = arg_raw;
    const EnbSfxDescTrackArray *render_desc = arg->effect_desc->render_desc.ptr;
    const EnbSfxRendererDesc *cfg = render_desc->ref_04.ptr;
    const EnbSfxTrackHeader *const *tracks = render_desc->items.ptr;

    sprite->desc_34 = cfg;
    {
        void *tex_res_raw = EnbSfxDataBank_GetTexPtr(gEnbWorld_SceneTrailMgr, (u32)cfg->type);
        sprite->tex_res = tex_res_raw;
    }

    sprite->track_rot_vel.target_ptr = &sprite->rot_vel;
    sprite->track_rot_vel.track = tracks[0];
    sprite->track_list.array.items[sprite->track_list.array.count++] = &sprite->track_rot_vel;

    sprite->track_scale.target_ptr = &sprite->scale_x;
    sprite->track_scale.track = tracks[1];
    sprite->track_list.array.items[sprite->track_list.array.count++] = &sprite->track_scale;

    sprite->track_rgb.target_ptr = sprite->rgba;
    sprite->track_rgb.track = tracks[2];
    sprite->track_list.array.items[sprite->track_list.array.count++] = &sprite->track_rgb;

    sprite->track_alpha.target_ptr = &sprite->rgba[3];
    sprite->track_alpha.track = tracks[3];
    sprite->track_list.array.items[sprite->track_list.array.count++] = &sprite->track_alpha;

    sprite->rgba[0] = 0x80U;
    sprite->rgba[1] = 0x80U;
    sprite->rgba[2] = 0x80U;
    sprite->rgba[3] = 0x80U;
    sprite->rot_z = arg->rot.z;
    return 1;
}

/* 0x001D2E10 */
void EnbSfxSpriteRender_DrawWhite(void *self_raw, void *render_ctx) {
    EnbSfxModelSlot *slot = self_raw;
    u32 white_rgba = 0x80FFFFFFU;
    slot->vtable->render_tinted(slot, render_ctx, &white_rgba);
}

/* 0x001D3820 */
void EnbSfxSpriteRender_DrawThunk(void *sub_self_raw, void *render_ctx_raw) {
    EnbSfxSpriteRender_Draw(enb_sfx_sprite_from_sub(sub_self_raw), render_ctx_raw);
}

/* 0x001D3830 */
void *EnbSfxSpriteRender_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbSfxSpriteRender_Destroy(enb_sfx_sprite_from_sub(sub_self_raw), delete_flag);
}

/* 0x001D2890 */
void *EnbSfxRenderBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxRenderBase *obj = self_raw;

    if (obj != NULL) {
        const void *vt_base = gEnbData_Table_330;
        const void *sub_base = gEnbData_Table_331;
        const void *sub_draw = kEnbDrawBase_Vtable;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;

        obj->vtable = vt_base;
        obj->sub_vtable = sub_base;
        obj->sub_vtable = sub_draw;
        obj->vtable = vt_root;

        if (delete_flag > 0) {
            enb_sfx_sprite_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, obj);
        }
    }
    return obj;
}

/* 0x001D2B30 */
void *EnbSfxRenderBase_Construct(void *self_raw) {
    EnbSfxRenderBase *obj = self_raw;
    const void *vt_root = kEnbGhostVmdSlotA_Vtable;
    const void *sub_draw = kEnbDrawBase_Vtable;
    const void *vt_base = gEnbData_Table_330;
    const void *sub_base = gEnbData_Table_331;

    obj->vtable = vt_root;
    obj->sub_vtable = sub_draw;
    obj->vtable = vt_base;
    obj->sub_vtable = sub_base;
    return obj;
}

/* 0x001D2B70 */
void *EnbSfxNoDraw_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxRenderBase *obj = self_raw;

    if (obj != NULL) {
        const void *vt_nodraw = gEnbData_Table_328;
        const void *sub_nodraw = gEnbData_Table_329;
        const void *vt_base = gEnbData_Table_330;
        const void *sub_base = gEnbData_Table_331;
        const void *sub_draw = kEnbDrawBase_Vtable;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;

        obj->vtable = vt_nodraw;
        obj->sub_vtable = sub_nodraw;
        obj->vtable = vt_base;
        obj->sub_vtable = sub_base;
        obj->sub_vtable = sub_draw;
        obj->vtable = vt_root;

        if (delete_flag > 0) {
            enb_sfx_sprite_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, obj);
        }
    }
    return obj;
}

/* 0x001D37F0 */
void *EnbSfxRenderBase_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbSfxRenderBase_Destroy(enb_sfx_sprite_from_sub(sub_self_raw), delete_flag);
}

/* 0x001D3810 */
void *EnbSfxNoDraw_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbSfxNoDraw_Destroy(enb_sfx_sprite_from_sub(sub_self_raw), delete_flag);
}
