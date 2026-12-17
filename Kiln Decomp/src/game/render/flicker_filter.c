#include "render/flicker_filter.h"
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

static void enb_flicker_ensure_memory_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_353);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static s32 enb_flicker_read_bss_s32(const u8 *buf) {
    s32 val = 0;

    CRT__memcpy(&val, buf, sizeof(val));
    return val;
}

static f32 enb_flicker_read_bss_f32(const u8 *buf) {
    f32 val = 0.0f;

    CRT__memcpy(&val, buf, sizeof(val));
    return val;
}

static f32 enb_flicker_read_rodata_f32(const u32 *tbl) {
    f32 val = 0.0f;

    CRT__memcpy(&val, tbl, sizeof(val));
    return val;
}

static const char *enb_flicker_pass_ro_str(const u32 *tbl) {
    const void *raw = tbl;

    return raw;
}

static f32 enb_flicker_wrap_angle_pi(f32 angle) {
    s32 wraps = (s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * (f32)wraps);

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static f32 enb_flicker_sqrt_f32(f32 value) {
    f32 res = 0.0f;

    if (value > 0.0f) {
        s32 i;

        res = value * 0.5f;
        if (res <= 0.0f) {
            res = 1.0f;
        }
        for (i = 0; i < 6; i++) {
            res = 0.5f * (res + (value / res));
        }
    }
    return res;
}

static void enb_flicker_mul_mat_vec4(EnbVec4f *out, const EnbMat44 *mat, const EnbVec4f *vec) {
    out->x = (mat->m[0][0] * vec->x) + (mat->m[1][0] * vec->y) + (mat->m[2][0] * vec->z) + (mat->m[3][0] * vec->w);
    out->y = (mat->m[0][1] * vec->x) + (mat->m[1][1] * vec->y) + (mat->m[2][1] * vec->z) + (mat->m[3][1] * vec->w);
    out->z = (mat->m[0][2] * vec->x) + (mat->m[1][2] * vec->y) + (mat->m[2][2] * vec->z) + (mat->m[3][2] * vec->w);
    out->w = (mat->m[0][3] * vec->x) + (mat->m[1][3] * vec->y) + (mat->m[2][3] * vec->z) + (mat->m[3][3] * vec->w);
}

static u64 enb_flicker_build_tex0_from_viewport(const EnbDrawViewport *viewport) {
    const EnbDrawDispEnvPair *disp = viewport->disp_env_pair;
    const EnbDrawDispEnv *env = (viewport->active_field_idx == 0) ? &disp->field_even : &disp->field_odd;
    u32 fbp = (u32)(env->frame_reg & 0x1FFULL);
    s32 signed_val = (s32)(fbp << 11);
    u32 tbp0 = (u32)(signed_val >> 6);

    return (u64)tbp0 | ((u64)6U << 32) | 0x68020000ULL;
}

static void enb_flicker_push_gs_setup_packet(
    EnbGifStreamCursor *cursor,
    u64 tex0_val,
    u64 tex1_val,
    u64 test_val,
    u64 alpha_val,
    u64 clamp_val) {
    void *cursor_raw = cursor;
    u32 ret_tag[2];
    u64 cnt_tag;
    u64 reg_copy;

    DmaPacket_WriteRetTag(ret_tag, 7U);
    DmaPacket_WriteCntTag(&cnt_tag, 7U);
    GifPacket_PushQuad(cursor_raw, ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(cursor, 1U, 6);

    reg_copy = 0ULL;
    EnbGsTexFlushReg_Copy(&reg_copy, &reg_copy);
    EnbFlickerGs_PushTexFlush(cursor, &reg_copy);

    EnbGsTex1Reg_Copy(&reg_copy, &tex1_val);
    EnbFlickerGs_PushTex1_1(cursor, &reg_copy);

    EnbGsTex0Reg_Copy(&reg_copy, &tex0_val);
    EnbFlickerGs_PushTex0_1(cursor, &reg_copy);

    EnbGsTestReg_Copy(&reg_copy, &test_val);
    EnbFlickerGs_PushTest1(cursor, &reg_copy);

    EnbGsAlphaReg_Copy(&reg_copy, &alpha_val);
    EnbFlickerGs_PushAlpha1(cursor, &reg_copy);

    EnbGsClampReg_Copy(&reg_copy, &clamp_val);
    EnbFlickerGs_PushClamp1(cursor, &reg_copy);
}

static void enb_flicker_push_scanline_strip(
    const EnbDrawViewport *viewport,
    EnbGifStreamCursor *cursor,
    const EnbRect4i *dst_rect,
    s32 u0,
    s32 u1,
    s32 v_coord) {
    void *cursor_raw = cursor;
    u32 rgba_bits = (1U << 31) | 0x00808080U;
    u32 rgba_out = 0U;
    EnbRgbaByteColor rgba_color;
    u32 ret_tag[2];
    u64 cnt_tag;
    u64 prim_words[2];
    const void *prim_raw = prim_words;
    s32 sx0;
    s32 sy0;
    s32 sx1;
    s32 sy1;

    DmaPacket_WriteRetTag(ret_tag, 6U);
    DmaPacket_WriteCntTag(&cnt_tag, 6U);
    GifPacket_PushQuad(cursor_raw, ret_tag, &cnt_tag);
    prim_words[0] = ((u64)0x116ULL << 47) | ((u64)1ULL << 46) | ((u64)1ULL << 58) | ((u64)5ULL << 60) | 1ULL;
    prim_words[1] = 0x351ULL;
    EnbGifStream_PushQuadword(cursor_raw, prim_raw);

    EnbWordValue_Assign(&rgba_out, &rgba_bits);
    CRT__memcpy(&rgba_color, &rgba_out, sizeof(rgba_color));
    EnbQuadStreamWriter_PushRgba(cursor_raw, &rgba_color);

    EnbGifStream_PushQuadPair32(cursor, u0, v_coord);
    sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x) + EnbRect4i_GetX0(dst_rect);
    sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y) + EnbRect4i_GetY0(dst_rect);
    EnbQuadWriter_PushTriple(cursor_raw, (u32)sx0, (u32)sy0, 0xFFFFFFFFU);

    EnbGifStream_PushQuadPair32(cursor, u1, v_coord);
    sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x) + EnbRect4i_GetX1(dst_rect);
    sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y) + EnbRect4i_GetY1(dst_rect);
    EnbQuadWriter_PushTriple(cursor_raw, (u32)sx1, (u32)sy1, 0xFFFFFFFFU);
}

static void enb_flicker_draw_offset_overlay(
    EnbDrawViewport *viewport,
    const EnbRect4i *offset_rect,
    u32 rgba_bits,
    s32 prim_code) {
    if (kEnbRoData_Table_510[0] == 0U) {
        void *vp_raw = viewport;
        EnbGifStreamCursor *cursor = EnbRenderContext_GetGifCursor(vp_raw);
        void *cursor_raw = cursor;
        u32 ret_tag[2];
        u64 cnt_tag;
        u64 gif_tag[2];
        const void *gif_tag_raw = gif_tag;
        u32 rgba_out = 0U;
        EnbRgbaByteColor rgba_color;
        s32 x0;
        s32 y0;
        s32 x1;
        s32 y1;

        DmaPacket_WriteRetTag(ret_tag, 6U);
        DmaPacket_WriteCntTag(&cnt_tag, 6U);
        GifPacket_PushQuad(cursor_raw, ret_tag, &cnt_tag);
        gif_tag[0] = ((u64)(u32)prim_code << 47) | ((u64)1ULL << 46) | ((u64)1ULL << 58) | ((u64)5ULL << 60) | 1ULL;
        gif_tag[1] = 0x351ULL;
        EnbGifStream_PushQuadword(cursor_raw, gif_tag_raw);

        EnbWordValue_Assign(&rgba_out, &rgba_bits);
        CRT__memcpy(&rgba_color, &rgba_out, sizeof(rgba_color));
        EnbQuadStreamWriter_PushRgba(cursor_raw, &rgba_color);

        EnbGifStream_PushQuadPair32(cursor, 0x2000, 0x1C00);
        x0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x) + EnbRect4i_GetX0(offset_rect);
        y0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y) + EnbRect4i_GetY0(offset_rect);
        EnbQuadWriter_PushTriple(cursor_raw, (u32)x0, (u32)y0, 0xFFFFFFFFU);

        EnbGifStream_PushQuadPair32(cursor, 0, 0);
        x1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x) + EnbRect4i_GetX1(offset_rect);
        y1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y) + EnbRect4i_GetY1(offset_rect);
        EnbQuadWriter_PushTriple(cursor_raw, (u32)x1, (u32)y1, 0xFFFFFFFFU);
    } else {
        EnbPoint2i uv_start;
        EnbPoint2i uv_end;
        u8 rgba_bytes[4];

        uv_start.x = 0x2000;
        uv_start.y = 0x1C00;
        uv_end.x = 0;
        uv_end.y = 0;
        CRT__memcpy(rgba_bytes, &rgba_bits, sizeof(rgba_bytes));
        EnbScreenQuad_DrawTexturedGrid(viewport, offset_rect, &uv_start, &uv_end, rgba_bytes, -1, 1U, 0x20, 0x1C0);
    }
}

/* 0x001D5AF0 */
void EnbFlickerFilter5_Apply(void *filter_raw, EnbDrawViewport *viewport) {
    u64 tex0_reg;
    s32 cur_vfield;
    s32 last_vfield;
    EnbMat44 *view_mat = &viewport->camera.view_mat;
    EnbMat44 prev_view_mat;

    (void)filter_raw;
    if (gEnbBss_Buffer_349 == 0U && enb_flicker_read_bss_s32(gEnbBss_Buffer_345) == 0) {
        return;
    }

    viewport->is_initialized = 0U;
    tex0_reg = enb_flicker_build_tex0_from_viewport(viewport);
    enb_flicker_push_gs_setup_packet(
        viewport->gif_cursor,
        tex0_reg,
        0x60ULL,
        0x33001ULL,
        ((u64)kEnbRoData_Table_518[0] << 32) | 0x64ULL,
        ((u64)0x6FCULL << 32) | 0x7FC00AULL);

    cur_vfield = gEnbDraw_LastSyncVField;
    kEnbRoData_Table_522[0] = (u32)cur_vfield;
    if (gEnbBss_Buffer_350 == 0) {
        gEnbBss_Buffer_350 = 1;
    }

    last_vfield = (s32)kEnbRoData_Table_523[0];
    if (cur_vfield == last_vfield) {
        EnbVec4f ref_pt;
        EnbVec4f proj_delta;
        EnbVec4f fwd_cur;
        EnbVec4f fwd_prev;
        EnbVec4f unit_z;
        f32 trans_x;
        f32 trans_y;
        f32 pitch_cur;
        f32 yaw_cur;
        f32 pitch_prev;
        f32 yaw_prev;
        f32 dpitch;
        f32 dyaw;
        f32 shift_x;
        f32 shift_y;

        CRT__memcpy(&ref_pt, gEnbBss_Buffer_352, sizeof(EnbVec3f));
        ref_pt.w = 1.0f;
        enb_flicker_mul_mat_vec4(&proj_delta, &viewport->camera.cam_mat, &ref_pt);

        trans_x = 16.0f * (proj_delta.x * enb_flicker_read_rodata_f32(kEnbRoData_Table_519));
        trans_y = 16.0f * (proj_delta.y * enb_flicker_read_bss_f32(gEnbBss_Buffer_346));

        unit_z.x = 0.0f;
        unit_z.y = 0.0f;
        unit_z.z = 1.0f;
        unit_z.w = 0.0f;
        enb_flicker_mul_mat_vec4(&fwd_cur, view_mat, &unit_z);
        CRT__memcpy(&prev_view_mat, gEnbBss_Buffer_351, sizeof(prev_view_mat));
        enb_flicker_mul_mat_vec4(&fwd_prev, &prev_view_mat, &unit_z);

        pitch_cur = enb_flicker_wrap_angle_pi(
            (f32)Crt_InternalHelper_763(-fwd_cur.y, enb_flicker_sqrt_f32((fwd_cur.x * fwd_cur.x) + (fwd_cur.z * fwd_cur.z))));
        yaw_cur = enb_flicker_wrap_angle_pi((f32)Crt_InternalHelper_763(fwd_cur.x, fwd_cur.z));
        pitch_prev = enb_flicker_wrap_angle_pi(
            (f32)Crt_InternalHelper_763(-fwd_prev.y, enb_flicker_sqrt_f32((fwd_prev.x * fwd_prev.x) + (fwd_prev.z * fwd_prev.z))));
        yaw_prev = enb_flicker_wrap_angle_pi((f32)Crt_InternalHelper_763(fwd_prev.x, fwd_prev.z));

        dpitch = enb_flicker_wrap_angle_pi(pitch_cur - pitch_prev);
        dyaw = enb_flicker_wrap_angle_pi(yaw_cur - yaw_prev);
        shift_x = trans_x + (16.0f * (dpitch * enb_flicker_read_rodata_f32(kEnbRoData_Table_520)));
        shift_y = trans_y + (16.0f * (dyaw * enb_flicker_read_rodata_f32(kEnbRoData_Table_521)));

        if (shift_x != 0.0f || shift_y != 0.0f) {
            s32 vfield_sum = (s32)kEnbRoData_Table_522[0] + enb_flicker_read_bss_s32(gEnbBss_Buffer_347);
            s32 y_start = vfield_sum & 1;
            s32 shift_x_px = (s32)shift_x;
            s32 shift_y_doubled = ((s32)shift_y) * 2;
            s32 y_end;
            s32 y_step;
            s32 u0;
            s32 u1;
            s32 v_cur;
            s32 v_step;
            const EnbScreenTexDesc *tex_desc = viewport->tex_stack_top;

            if (vfield_sum < 0 && y_start != 0) {
                y_start -= 2;
            }

            tex0_reg = enb_flicker_build_tex0_from_viewport(viewport);
            enb_flicker_push_gs_setup_packet(
                viewport->gif_cursor,
                tex0_reg,
                0ULL,
                0x33001ULL,
                ((u64)0x80ULL << 32) | 0x64ULL,
                ((u64)0x6FCULL << 32) | 0x7FC00AULL);

            if (shift_y_doubled < 0) {
                y_end = y_start;
                while (y_end < 0x1BF) {
                    y_end += 2;
                }
                y_step = 2;
            } else {
                y_end = y_start;
                while (y_start < 0x1BF) {
                    y_start += 2;
                }
                y_step = -2;
            }

            if (y_start != y_end) {
                s32 y = y_start;

                u0 = (tex_desc->viewport_rect.x0 + shift_x_px) << 4;
                u1 = (tex_desc->viewport_rect.x1 + shift_x_px) << 4;
                v_cur = y << 4;
                v_step = y_step << 4;

                while (y != y_end) {
                    s32 dst_y = y + shift_y_doubled;

                    if (dst_y >= 0 && dst_y < 0x1BF) {
                        EnbRect4i strip_rect;

                        strip_rect.y0 = dst_y << 4;
                        strip_rect.y1 = (dst_y + 1) << 4;
                        if (shift_x_px < 0) {
                            strip_rect.x0 = u0;
                            strip_rect.x1 = u1;
                            enb_flicker_push_scanline_strip(viewport, viewport->gif_cursor, &strip_rect, 0, 0x2000, v_cur);
                        } else {
                            strip_rect.x0 = u1;
                            strip_rect.x1 = u0;
                            enb_flicker_push_scanline_strip(viewport, viewport->gif_cursor, &strip_rect, 0x2000, 0, v_cur);
                        }
                    }
                    y += y_step;
                    v_cur += v_step;
                }
            }
        }
    }

    sceVu0CopyMatrix(gEnbBss_Buffer_351, view_mat);
    kEnbRoData_Table_523[0] = kEnbRoData_Table_522[0];
}

/* 0x001D67C0 */
void EnbFlickerGs_PushClamp1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x08ULL;
    cursor->write_ptr += 2;
}

/* 0x001D67F0 */
void EnbFlickerGs_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x42ULL;
    cursor->write_ptr += 2;
}

/* 0x001D6820 */
void EnbFlickerGs_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x47ULL;
    cursor->write_ptr += 2;
}

/* 0x001D6850 */
void EnbFlickerGs_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x06ULL;
    cursor->write_ptr += 2;
}

/* 0x001D6880 */
void EnbFlickerGs_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x14ULL;
    cursor->write_ptr += 2;
}

/* 0x001D68B0 */
void EnbFlickerGs_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x3FULL;
    cursor->write_ptr += 2;
}

/* 0x001D68E0 */
void *EnbFlickerFilter5_Destroy(void *self_raw, s16 delete_flag) {
    EnbFlickerFilter5Obj *self = self_raw;

    if (self != NULL) {
        self->vtable = &kEnbDrawBase_Vtable;
        self->sub_vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_flicker_ensure_memory_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self);
        }
    }
    return self;
}

/* 0x001D69B0 */
void *EnbFlickerFilter5_Construct(void *self_raw) {
    EnbFlickerFilter5Obj *self = self_raw;

    self->vtable = gEnbData_Table_339;
    self->sub_vtable = gEnbData_Table_340;
    return self;
}

/* 0x001D7C20 */
void EnbFlickerFilterPass_Apply(void *filter_raw, EnbDrawViewport *viewport) {
    u64 tex0_reg;
    const EnbScreenTexDesc *tex_desc;
    EnbRect4i base_rect;
    EnbRect4i pass_rects[4];
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 dx;
    s32 dy;
    u32 rgba_bits = (1U << 31) | 0x00808080U;

    (void)filter_raw;
    if (gEnbBss_Buffer_348 == 0) {
        u8 tag_scope[4];
        EnbTweakerFolder *folder;

        EnbMemTracker_TagPtr(tag_scope, enb_flicker_pass_ro_str(kEnbRoData_Table_2157));
        folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, enb_flicker_pass_ro_str(kEnbRoData_Table_2158));
        EnbFlickerDebug_BuildMenu(NULL, folder);
        gEnbBss_Buffer_348 = 1;
        EnbMemTracker_DetachScope(tag_scope, -1);
    }

    if (kEnbRoData_Table_511[0] == 0U) {
        return;
    }

    tex0_reg = enb_flicker_build_tex0_from_viewport(viewport);
    enb_flicker_push_gs_setup_packet(
        viewport->gif_cursor,
        tex0_reg,
        0x60ULL,
        0x33001ULL,
        ((u64)kEnbRoData_Table_518[0] << 32) | 0x64ULL,
        ((u64)0x6FCULL << 32) | 0x7FC00AULL);

    tex_desc = viewport->tex_stack_top;
    x0 = tex_desc->viewport_rect.x0 << 4;
    y0 = tex_desc->viewport_rect.y0 << 4;
    x1 = tex_desc->viewport_rect.x1 << 4;
    y1 = tex_desc->viewport_rect.y1 << 4;

    base_rect.x0 = x0;
    base_rect.y0 = y0;
    base_rect.x1 = x1;
    base_rect.y1 = y1;

    dx = enb_flicker_read_bss_s32(gEnbBss_Buffer_341);
    dy = (s32)kEnbRoData_Table_514[0];
    pass_rects[0].x0 = x0 + dx;
    pass_rects[0].y0 = y0 + dy;
    pass_rects[0].x1 = x1 + dx;
    pass_rects[0].y1 = y1 + dy;

    dx = enb_flicker_read_bss_s32(gEnbBss_Buffer_342);
    dy = (s32)kEnbRoData_Table_515[0];
    pass_rects[1].x0 = x0 + dx;
    pass_rects[1].y0 = y0 + dy;
    pass_rects[1].x1 = x1 + dx;
    pass_rects[1].y1 = y1 + dy;

    dx = (s32)kEnbRoData_Table_516[0];
    dy = enb_flicker_read_bss_s32(gEnbBss_Buffer_343);
    pass_rects[2].x0 = x0 + dx;
    pass_rects[2].y0 = y0 + dy;
    pass_rects[2].x1 = x1 + dx;
    pass_rects[2].y1 = y1 + dy;

    dx = (s32)kEnbRoData_Table_517[0];
    dy = enb_flicker_read_bss_s32(gEnbBss_Buffer_344);
    pass_rects[3].x0 = x0 + dx;
    pass_rects[3].y0 = y0 + dy;
    pass_rects[3].x1 = x1 + dx;
    pass_rects[3].y1 = y1 + dy;

    if (enb_flicker_read_bss_s32(gEnbBss_Buffer_340) != 0) {
        enb_flicker_draw_offset_overlay(viewport, &base_rect, rgba_bits, 0x156);
    }
    if (kEnbRoData_Table_512[0] != 0U) {
        enb_flicker_draw_offset_overlay(viewport, &pass_rects[0], rgba_bits, 0x156);
    }
    if (kEnbRoData_Table_513[0] != 0U) {
        enb_flicker_draw_offset_overlay(viewport, &pass_rects[1], rgba_bits, 0x156);
    }
    if (enb_flicker_read_bss_s32(gEnbBss_Buffer_338) != 0) {
        enb_flicker_draw_offset_overlay(viewport, &pass_rects[2], rgba_bits, 0x156);
    }
    if (enb_flicker_read_bss_s32(gEnbBss_Buffer_339) != 0) {
        enb_flicker_draw_offset_overlay(viewport, &pass_rects[3], rgba_bits, 0x156);
    }
}

/* 0x001D87C0 */
void *EnbFlickerFilterPass_Destroy(void *self_raw, s16 delete_flag) {
    EnbFlickerFilterPassObj *self = self_raw;

    if (self != NULL) {
        self->vtable = &kEnbDrawBase_Vtable;
        self->sub_vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_flicker_ensure_memory_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self);
        }
    }
    return self;
}

/* 0x001D8890 */
void *EnbFlickerFilterPass_Construct(void *self_raw) {
    EnbFlickerFilterPassObj *self = self_raw;

    self->vtable = gEnbData_Table_341;
    self->sub_vtable = gEnbData_Table_342;
    return self;
}

/* 0x001D88D0 */
void *EnbFlickerFilterPass_DestroyThunk(void *self_raw, s16 delete_flag) {
    u8 *byte_ptr = self_raw;

    return EnbFlickerFilterPass_Destroy(byte_ptr - 4, delete_flag);
}

/* 0x001D88E0 */
void *EnbFlickerFilter5_DestroyThunk(void *self_raw, s16 delete_flag) {
    u8 *byte_ptr = self_raw;

    return EnbFlickerFilter5_Destroy(byte_ptr - 4, delete_flag);
}
