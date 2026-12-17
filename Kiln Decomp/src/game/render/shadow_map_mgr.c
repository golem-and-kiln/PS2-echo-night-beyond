/* Shadow map manager, caster slot array, frustum projection, and GS pass setup. */

#include "render/shadow_map_mgr.h"
#include "globals.h"
#include "game_protos.h"
#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbShadowGs_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val);
extern void EnbShadowGs_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val);
extern void EnbShadowGs_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *reg_val);
extern void EnbShadowGs_PushFrame1(EnbGifStreamCursor *cursor, const u64 *reg_val);

static s32 enb_shadow_read_s32(const void *ptr) {
    const s32 *val_ptr = ptr;
    return *val_ptr;
}

static f32 enb_shadow_read_f32(const void *ptr) {
    const f32 *val_ptr = ptr;
    return *val_ptr;
}

static void enb_shadow_push_dma_cnt_ret(EnbGifStreamCursor *gif_cursor, u16 qwc) {
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    void *gif_raw = gif_cursor;
    EnbPacketCursor *pkt_cursor = gif_raw;

    DmaPacket_WriteRetTag(&ret_tag, qwc);
    DmaPacket_WriteCntTag(&cnt_tag, (u32)qwc);
    GifPacket_PushQuad(pkt_cursor, &ret_tag, &cnt_tag);
}

static void enb_shadow_push_vif_matrix(EnbGifStreamCursor *gif_cursor, u32 vif_cmd, const EnbMat44 *mat) {
    u64 *wp = gif_cursor->write_ptr;
    void *wp_raw = wp;
    u32 *words = wp_raw;

    wp[0] = 0x10000004ULL;
    words[2] = 0U;
    words[3] = vif_cmd;
    gif_cursor->write_ptr = wp + 2;

    sceVu0CopyMatrix(gif_cursor->write_ptr, mat);
    gif_cursor->write_ptr += 8;
}

static s32 enb_shadow_div64_ceil(s32 width) {
    s32 rem = width & 0x3F;
    s32 q;

    if (width < 0 && rem != 0) {
        rem -= 0x40;
    }
    q = (width >= 0) ? (width >> 6) : ((width + 0x3F) >> 6);
    return q + ((rem != 0) ? 1 : 0);
}

/* 0x001DC940 */
void EnbShadowMapMng_Render(void *mng_raw, void *viewport_raw) {
    EnbShadowMapMngView *mng = mng_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    EnbGifStreamCursor *gif_cursor;
    EnbScreenTexDesc tex_desc;
    EnbScreenTexDesc *pushed;
    EnbScreenTexDesc popped;
    EnbRect4i clear_rect;
    EnbRgbaByteColor src_rgba;
    EnbRgbaByteColor dst_rgba;
    void *src_rgba_raw = &src_rgba;
    void *dst_rgba_raw = &dst_rgba;
    EnbGifTag prim_tag;
    void *tag_raw = &prim_tag;
    EnbQuadWordBlock *tag_quad = tag_raw;
    EnbVec4f proj_vec;
    s32 width;
    s32 height;
    s32 tbp;
    s32 psm;
    s32 z_misc;
    u64 clut_or_misc;
    s32 sx0;
    s32 sx1;
    s32 sy0;
    s32 sy1;
    s32 i;
    void *gif_raw;
    EnbQuadStreamWriter *qwriter;
    EnbQuadWriterCursor *twriter;

    if (enb_shadow_read_s32(gEnbBss_Buffer_362) == 0) {
        return;
    }

    gif_cursor = viewport->gif_cursor;
    gif_raw = gif_cursor;
    qwriter = gif_raw;
    twriter = gif_raw;

    tbp = (s32)kEnbRoData_Table_524[0];
    psm = gEnbBss_Buffer_354;
    width = (s32)kEnbRoData_Table_525[0];
    height = (s32)kEnbRoData_Table_526[0];
    z_misc = gEnbBss_Buffer_356;
    clut_or_misc = (u64)(u32)z_misc | ((u64)(u32)tbp << 24);

    tex_desc.origin_pos.w = 1.0f;
    EnbScreenTexDesc_Init(&tex_desc, kEnbRoData_Table_527[0], psm, width, height, clut_or_misc);

    viewport->tex_stack_top -= 1;
    pushed = viewport->tex_stack_top;
    *pushed = tex_desc;
    pushed->origin_pos.w = 1.0f;
    EnbDrawViewport_PushRenderTarget(&tex_desc, viewport_raw, 0);

    EnbShadowMapMng_BeginPassAndScissor(&mng->frustum_20, viewport_raw, gif_cursor);
    EnbShadowFrustum_BuildAndPush(&mng->frustum_20, viewport_raw, gif_cursor);

    for (i = 0; i < mng->count_10; i++) {
        EnbShadowMapMng_DrawCasterSlot(&mng->array_04.slots[i], viewport_raw, gif_cursor, &mng->frustum_20);
    }

    clear_rect.x0 = 0;
    clear_rect.y0 = 0;
    clear_rect.x1 = width - 1;
    clear_rect.y1 = height - 1;
    src_rgba.red = 0x80U;
    src_rgba.green = 0U;
    src_rgba.blue = 0U;
    src_rgba.alpha = 0U;

    enb_shadow_push_dma_cnt_ret(gif_cursor, 7U);
    gif_cursor = viewport->gif_cursor;
    gif_raw = gif_cursor;
    qwriter = gif_raw;
    twriter = gif_raw;

    EnbGifTag_Pack6RegPrim(&prim_tag, 1U, 1, (src_rgba.alpha >= 0x80U) ? 0x02 : 0x42, 1U, 5U, 1U, 5U, 5U, 5U);
    EnbGifStream_PushQuadword(qwriter, tag_quad);

    sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&clear_rect));
    sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&clear_rect));
    sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&clear_rect));
    sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&clear_rect));

    EnbWordValue_Assign(dst_rgba_raw, src_rgba_raw);
    EnbQuadStreamWriter_PushRgba(qwriter, &dst_rgba);
    EnbQuadWriter_PushTriple(twriter, (u32)sx0, (u32)sy0, 0x7FFF0U);
    EnbQuadWriter_PushTriple(twriter, (u32)sx1, (u32)sy0, 0x7FFF0U);
    EnbQuadWriter_PushTriple(twriter, (u32)sx1, (u32)sy1, 0x7FFF0U);
    EnbQuadWriter_PushTriple(twriter, (u32)sx0, (u32)sy1, 0x7FFF0U);
    EnbQuadWriter_PushTriple(twriter, (u32)sx0, (u32)sy0, 0x7FFF0U);

    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport_raw, EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top), 0);

    {
        EnbScreenTexDesc *cur_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
        const void *orig_raw = EnbScreenTexDesc_GetOriginPtr(cur_desc);

        EnbVec4_CopyFromVec3(&proj_vec, orig_raw);
        EnbDrawViewport_UpdateProjVec(viewport_raw, &proj_vec);
    }

    if (enb_shadow_read_s32(gEnbBss_Buffer_359) != 0) {
        EnbVramViewer_Render(gEnbGp_State_76, viewport_raw);
    }
}

/* 0x001DCD20 */
s32 EnbShadowMapMng_AddCaster(void *mng_raw, void *caster_raw, const EnbVec3f *pos) {
    EnbShadowMapMngView *mng = mng_raw;
    EnbShadowCasterSlot *slot;

    if (mng->count_10 >= ENB_SHADOW_CASTER_MAX) {
        return 0;
    }

    slot = &mng->array_04.slots[mng->count_10];
    slot->payload_04 = caster_raw;
    slot->pos_10.x = pos->x;
    slot->pos_10.y = pos->y;
    slot->pos_10.z = pos->z;
    slot->pos_10.w = 1.0f;
    mng->count_10 += 1;
    return 1;
}

/* 0x001DCD90 */
void EnbGhostCamera_Reset(void *cam_extra) {
    EnbShadowMapMngView *mng = cam_extra;

    CRT__memset(mng->array_04.slots, 0, (size_t)mng->array_04.capacity * sizeof(EnbShadowCasterSlot));
    mng->count_10 = 0;
}

/* 0x001DCE50 */
void *EnbGhostLayoutTail_Destroy(void *self_raw, s16 delete_flag) {
    EnbShadowMapMngView *mng = self_raw;

    if (mng != NULL) {
        mng->vtable = gEnbData_Table_348;
        mng->frustum_20.vtable = gEnbData_Table_351;
        if (mng->array_04.owned != 0U) {
            CRT____destroy_new_array(mng->array_04.slots, EnbShadowCasterSlot_Destroy);
            mng->array_04.owned = 0U;
        }
        mng->array_04.slots = NULL;
        mng->array_04.capacity = 0;
        mng->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(mng);
        }
    }
    return mng;
}

/* 0x001DCF10 */
void *EnbDrawCameraExtra_Construct(void *extra_obj) {
    EnbShadowMapMngView *mng = extra_obj;

    mng->vtable = kEnbDrawBase_Vtable;
    mng->vtable = gEnbData_Table_348;
    mng->array_04.slots = NULL;
    mng->array_04.capacity = 0;
    mng->array_04.owned = 0U;
    mng->frustum_20.vtable = gEnbData_Table_351;
    EnbShadowCasterArray_Alloc(&mng->array_04, ENB_SHADOW_CASTER_MAX, kEnbStr_CShadowMapMng_m_aShadowM);
    mng->active_14 = 0;
    CRT__memset(mng->array_04.slots, 0, (size_t)mng->array_04.capacity * sizeof(EnbShadowCasterSlot));
    mng->count_10 = 0;
    return mng;
}

/* 0x001DCFA0 */
s32 EnbShadowCasterArray_Alloc(void *array_raw, s32 count, const char *fmt, ...) {
    EnbShadowCasterArray *arr = array_raw;
    va_list args;

    va_start(args, fmt);
    if (arr->owned != 0U) {
        CRT____destroy_new_array(arr->slots, EnbShadowCasterSlot_Destroy);
        arr->owned = 0U;
    }
    arr->slots = NULL;

    if (count <= 0) {
        arr->capacity = 0;
    } else {
        char tag_buf[32];
        const char *empty_str = kEnbStr_Empty;
        char *nul_slot;
        void *raw_mem;

        if (empty_str != NULL) {
            CRT__strncpy(tag_buf, empty_str, 0x1F);
            nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
            *nul_slot = '\0';
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 0x20, fmt, args);
            nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
            *nul_slot = '\0';
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        raw_mem = EnbMemoryArena_OpNew((u32)((size_t)count * sizeof(EnbShadowCasterSlot) + sizeof(EnbNewArrayHeader)), tag_buf);
        arr->slots = CRT____construct_new_array(
            raw_mem,
            EnbShadowCasterSlot_Construct,
            EnbShadowCasterSlot_Destroy,
            (u32)sizeof(EnbShadowCasterSlot),
            count);
        arr->capacity = count;
        arr->owned = 1U;
    }
    va_end(args);

    return (arr->slots != NULL) ? 1 : 0;
}

/* 0x001DD100 */
void EnbShadowMapMng_DrawCasterSlot(void *slot_raw, void *viewport_raw, void *cursor_raw, void *frustum_raw) {
    EnbShadowDrawItemView draw_item;

    (void)frustum_raw;
    draw_item.vtable = gEnbData_Table_350;
    EnbShadowMapMng_DrawCasterThunk(&draw_item, viewport_raw, slot_raw, cursor_raw);
    draw_item.vtable = gEnbData_Table_350;
}

/* 0x001DD150 */
void *EnbShadowCasterSlot_Destroy(void *slot_raw, s16 delete_flag) {
    EnbShadowCasterSlot *slot = slot_raw;

    if (slot != NULL) {
        slot->vtable = gEnbData_Table_349;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(slot);
        }
    }
    return slot;
}

/* 0x001DD1A0 */
void *EnbShadowCasterSlot_Construct(void *slot_raw) {
    EnbShadowCasterSlot *slot = slot_raw;

    slot->vtable = gEnbData_Table_349;
    slot->pos_10.w = 1.0f;
    return slot;
}

/* 0x001DD1C0 */
void EnbShadowMapMng_DrawCasterThunk(void *item_raw, void *viewport_raw, void *slot_raw, void *cursor_raw) {
    EnbDrawViewportView *viewport = viewport_raw;
    EnbShadowCasterSlot *slot = slot_raw;
    EnbShadowCasterPayload *payload = slot->payload_04;

    (void)item_raw;
    (void)cursor_raw;
    EnbShadowCaster_SubmitDraw(
        NULL,
        viewport_raw,
        viewport->gif_cursor,
        payload->vmd_node,
        payload->bone_mats,
        payload->mat_count);
}

/* 0x001DD1D0 */
void *EnbShadowDrawItem_Destroy(void *item_raw, s16 delete_flag) {
    EnbShadowDrawItemView *item = item_raw;

    if (item != NULL) {
        item->vtable = gEnbData_Table_350;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(item);
        }
    }
    return item;
}

/* 0x001DD220 */
void EnbShadowFrustum_BuildAndPush(void *frustum_raw, void *viewport_raw, void *cursor_raw) {
    EnbShadowFrustumView *frustum = frustum_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    EnbGifStreamCursor *gif_cursor = cursor_raw;
    EnbShadowTargetPoolView *target_pool = viewport->render_target_ptr;
    f32 fov_rad;
    f32 tan_half;
    f32 screen_dist;
    f32 aspect;
    f32 z_scale;
    f32 z_near;
    f32 z_far;

    sceVu0CopyMatrix(&frustum->inv_view_mat, &target_pool->cam_inv_mat_420);

    fov_rad = EnbBits_U32ToF32(kEnbRoData_Table_535[0]) * kEnbMath_DegToRadF32;
    tan_half = CRT__tanf(0.5f * fov_rad);
    screen_dist = (0.5f * (f32)(s32)kEnbRoData_Table_525[0]) / tan_half;
    aspect = EnbBits_U32ToF32(kEnbRoData_Table_536[0]);
    z_scale = enb_shadow_read_f32(gEnbBss_Buffer_361);
    z_near = EnbBits_U32ToF32(kEnbRoData_Table_533[0]);
    z_far = EnbBits_U32ToF32(kEnbRoData_Table_534[0]);

    sceVu0ViewScreenMatrix(
        &frustum->proj_mat,
        screen_dist,
        aspect,
        z_scale,
        2048.0f,
        2048.0f,
        0.0f,
        65535.0f,
        z_near,
        z_far);
    sceVu0MulMatrix(&frustum->view_proj_mat, &frustum->proj_mat, &frustum->inv_view_mat);

    enb_shadow_push_vif_matrix(gif_cursor, 0x6C040000U, &frustum->inv_view_mat);
    enb_shadow_push_vif_matrix(gif_cursor, 0x6C040004U, &frustum->proj_mat);
    enb_shadow_push_vif_matrix(gif_cursor, 0x6C040008U, &frustum->view_proj_mat);
}

/* 0x001DD3E0 */
void EnbShadowCaster_SubmitDraw(
    void *unused_ctx,
    void *viewport_raw,
    void *gif_cursor_raw,
    void *caster_node_raw,
    void *bone_mats_raw,
    s32 mat_count) {
    EnbShadowCasterNode *caster_node = caster_node_raw;
    EnbGifStreamCursor *gif_cursor = gif_cursor_raw;
    const EnbShadowCasterSub *sub;
    void *wp_raw;
    u64 *wp_u64;
    u32 *wp_u32;
    EnbVec4f *wp_vec;
    s32 min_z;
    f32 near_z;
    f32 far_z;

    (void)unused_ctx;
    sub = caster_node->sub_04;
    if (sub == NULL || sub->vtable->magic_id_24 != 0x97A5U) {
        return;
    }

    EnbVmdRenderMode_SetDmaTableTag(gEnbVmd_ActiveDmaModePtr, gif_cursor, 0x0F);

    wp_raw = gif_cursor->write_ptr;
    wp_u64 = wp_raw;
    wp_u32 = wp_raw;
    wp_u64[0] = 0x10000001ULL;
    wp_u32[2] = 0U;
    wp_u32[3] = 0x6C010082U;
    gif_cursor->write_ptr += 2;

    min_z = gEnbVmd_ShadowMinZ;
    near_z = gEnbVmd_ShadowNearDist;
    far_z = gEnbVmd_ShadowFarDist;

    wp_raw = gif_cursor->write_ptr;
    wp_vec = wp_raw;
    wp_vec->x = far_z;
    wp_vec->y = (f32)(gEnbVmd_ShadowMaxZ - min_z) / (far_z - near_z);
    wp_vec->z = (f32)min_z;
    wp_vec->w = (f32)min_z;
    gif_cursor->write_ptr += 2;

    EnbVmd_DrawWithCallbacks(caster_node_raw, viewport_raw, bone_mats_raw, mat_count, 0U);
}

/* 0x001DD540 */
void EnbShadowMapMng_BeginPassAndScissor(void *frustum_raw, void *viewport_raw, void *gif_cursor_raw) {
    EnbDrawViewportView *viewport = viewport_raw;
    EnbGifStreamCursor *gif_cursor = viewport->gif_cursor;
    s32 width = (s32)kEnbRoData_Table_525[0];
    s32 bw = enb_shadow_div64_ceil(width);
    s32 z_misc;
    u64 alpha_val;
    u64 test_val;
    u64 zbuf_val;
    u64 frame_val;
    u64 tmp_reg;
    EnbRect4i tex_rect;
    const void *vp_raw;
    const EnbRect4i *vp_rect;
    s32 vp_x0;
    s32 vp_x1;
    s32 tex_x0;
    s32 tex_x1;
    s32 x0;
    s32 x1;
    s32 vp_y0;
    s32 vp_y1;
    s32 sx0;
    s32 sx1;
    s32 sy0;
    s32 sy1;
    EnbRgbaByteColor clear_rgba;
    u64 rgbaq_reg = 0ULL;
    s32 n_strips;
    s32 diff;
    s32 ad_qwc;
    EnbGifTag tag;
    void *tag_raw = &tag;
    EnbQuadWordBlock *tag_quad = tag_raw;
    void *gif_raw;
    EnbQuadStreamWriter *qwriter;
    EnbQuadWriterCursor *twriter;
    s32 cur_x;

    (void)frustum_raw;
    (void)gif_cursor_raw;
    gEnbBss_Buffer_355 = bw;

    z_misc = gEnbBss_Buffer_356;
    alpha_val = 0x64ULL | (0x80ULL << 32);
    test_val = 0x30000ULL;
    zbuf_val = (u64)(u32)z_misc | ((u64)kEnbRoData_Table_524[0] << 24);
    frame_val = (u64)kEnbRoData_Table_527[0] | ((u64)(u32)bw << 16) | ((u64)kEnbRoData_Table_524[0] << 24);

    enb_shadow_push_dma_cnt_ret(gif_cursor, 5U);
    EnbGifStream_PushAdTag(gif_cursor, 1U, 4);
    EnbShadowGs_PushFrame1(gif_cursor, EnbGsFrameReg_CopyWord(&tmp_reg, &frame_val));
    EnbShadowGs_PushZbuf1(gif_cursor, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_val));
    EnbShadowGs_PushTest1(gif_cursor, EnbGsTestReg_Copy(&tmp_reg, &test_val));
    EnbShadowGs_PushAlpha1(gif_cursor, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_val));

    tex_rect = viewport->tex_stack_top->viewport_rect;
    clear_rgba.red = 0U;
    clear_rgba.green = 0U;
    clear_rgba.blue = 0U;
    clear_rgba.alpha = 0U;

    gif_cursor = viewport->gif_cursor;
    gif_raw = gif_cursor;
    qwriter = gif_raw;
    twriter = gif_raw;

    tex_x0 = EnbRect4i_GetX0(&tex_rect);
    vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    vp_rect = vp_raw;
    vp_x0 = EnbRect4i_GetX0(vp_rect);
    x0 = *EnbMath_MaxS32Ptr(&vp_x0, &tex_x0);

    tex_x1 = EnbRect4i_GetX1(&tex_rect);
    vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    vp_rect = vp_raw;
    vp_x1 = EnbRect4i_GetX1(vp_rect);
    x1 = *EnbMath_MinS32Ptr(&vp_x1, &tex_x1);

    vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    vp_rect = vp_raw;
    vp_y0 = EnbRect4i_GetY0(vp_rect);

    vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    vp_rect = vp_raw;
    vp_y1 = EnbRect4i_GetY1(vp_rect);

    sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&tex_rect));
    sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&tex_rect));
    sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&tex_rect));
    sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&tex_rect));

    EnbGifStream_PushRgbaqPacket(
        gif_cursor,
        EnbGsRgbaqReg_Pack(&rgbaq_reg, clear_rgba.red, clear_rgba.green, clear_rgba.blue, clear_rgba.alpha, 0));

    diff = ((x1 + 0x3F) & ~0x3F) - (x0 & ~0x3F);
    n_strips = (diff >= 0) ? (diff >> 6) : ((diff + 0x3F) >> 6);
    ad_qwc = n_strips * 3 + 1;

    enb_shadow_push_dma_cnt_ret(gif_cursor, (u16)ad_qwc);
    EnbGifTag_Pack3RegPrim(&tag, 1U, n_strips, (clear_rgba.alpha < 0x80U) ? 0x46 : 0x06, 0x0EU, 0x05U, 0x05U);
    EnbGifStream_PushQuadword(qwriter, tag_quad);

    cur_x = x0;
    while (cur_x < x1) {
        s32 strip_x1 = ((cur_x + 0x40) & ~0x3F) - 1;
        u64 scax = ((u64)(u32)cur_x) |
                   ((u64)(u32)(strip_x1 & 0xFFFF) << 16) |
                   ((u64)(u32)vp_y0 << 32) |
                   ((u64)(u32)((vp_y1 - 1) & 0xFFFF) << 48);

        EnbGifStream_PushRegAd(gif_cursor, 0x40, scax);
        EnbQuadWriter_PushTriple(twriter, (u32)sx0, (u32)sy0, 0U);
        EnbQuadWriter_PushTriple(twriter, (u32)sx1, (u32)sy1, 0U);
        cur_x = strip_x1 + 1;
    }

    {
        EnbScreenTexDesc *cur_tex = EnbDrawViewport_GetCurrentTexDesc(viewport_raw);
        const void *vp_src_raw = EnbScreenTexDesc_GetViewportRect(cur_tex);
        const EnbQuadWordBlock *vp_src = vp_src_raw;
        EnbRect4i restore_rect;
        void *restore_raw = &restore_rect;
        EnbQuadWordBlock *restore_dst = restore_raw;
        u64 sc_reg = 0ULL;

        EnbQuadWordBlock_Copy(restore_dst, vp_src);
        EnbGifStream_PushScissor1Packet(
            gif_cursor,
            EnbGsScissorReg_Pack(
                &sc_reg,
                EnbRect4i_GetX0(&restore_rect),
                EnbRect4i_GetX1(&restore_rect) - 1,
                EnbRect4i_GetY0(&restore_rect),
                EnbRect4i_GetY1(&restore_rect) - 1));
    }
}

/* 0x001DDA00 */
void *EnbShadowFrustum_Destroy(void *frustum_raw, s16 delete_flag) {
    EnbShadowFrustumView *frustum = frustum_raw;

    if (frustum != NULL) {
        frustum->vtable = gEnbData_Table_351;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(frustum);
        }
    }
    return frustum;
}
