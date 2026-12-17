#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "core/scene_misc_stubs.h"

static void *enb_misc_unconst_ptr(const void *ptr) {
    union {
        const void *ro;
        void *rw;
    } cvt;
    cvt.ro = ptr;
    return cvt.rw;
}

static void *enb_misc_s32_as_ptr(s32 val) {
    union {
        sptr i;
        void *p;
    } cvt;
    cvt.i = (sptr)val;
    return cvt.p;
}

static EnbVmdCtrlObject *enb_misc_select_fallback_vmd_slot(EnbSceneModelUnit *unit, s32 slot_id) {
    if (unit == NULL) {
        return NULL;
    }

    switch (slot_id) {
    case 0:
        return unit->active_vmd;
    case 1:
        return &unit->vmd_slots[1];
    case 2:
        return &unit->vmd_slots[2];
    case 3:
        return &unit->vmd_slots[3];
    case 4:
        if (unit->vmd_slots[4].vmd_data != NULL) {
            return &unit->vmd_slots[4];
        }
        return &unit->vmd_slots[5];
    case 5:
        return &unit->vmd_slots[5];
    case 6:
        return &unit->vmd_slots[7];
    default:
        return NULL;
    }
}

/* 0x00139460 */
void EnbTweakerFolder_DispatchS8PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddS8Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x00139480 */
void EnbTweakerFolder_DispatchU8PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddU8Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x001394A0 */
void EnbTweakerFolder_DispatchS16PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddS16Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x001394C0 */
void EnbTweakerFolder_DispatchU16PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddU16Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x001394E0 */
void EnbTweakerFolder_DispatchS32PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddS32Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x00139500 */
void EnbTweakerFolder_DispatchEnumPropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddS32Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x00139520 */
void EnbTweakerFolder_DispatchF32PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddF32Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x00139540 */
void EnbTweakerFolder_DispatchPtrF32PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw) {
    EnbTweakerFolder_AddPtrF32Prop(schema_raw, panel_raw, field_cursor, prop_raw);
}

/* 0x00149140 */
void EnbGhostActor_SetActiveTargetInfo(void *out_info_raw, const void *actor_raw) {
    EnbGhostTargetInfo *out_info = out_info_raw;
    const EnbGhostManipActor *actor = actor_raw;
    const EnbGhostManipVmdCtrl *vmd_ctrl = actor->vmd_ctrl;
    const EnbGhostManipRouteTable *route_tbl = actor->route_tbl;
    const EnbVec3f *node_pos = &vmd_ctrl->target_node->pos;

    out_info->pos.x = node_pos->x;
    out_info->pos.y = node_pos->y;
    out_info->pos.z = node_pos->z;
    out_info->pos.w = 1.0f;
    out_info->active = 1U;
    out_info->min_dist = route_tbl->min_dist;
    out_info->active_dist = route_tbl->active_dist;
    out_info->max_dist = route_tbl->max_dist;
}

/* 0x00149180 */
void EnbGhostActor_EvalConditionalTargetInfo(void *out_info_raw, void *actor_raw) {
    EnbGhostTargetInfo *out_info = out_info_raw;
    EnbGhostManipActor *actor = actor_raw;
    const EnbGhostManipVmdCtrl *vmd_ctrl = actor->vmd_ctrl;
    const EnbGhostManipRouteTable *route_tbl = actor->route_tbl;
    const EnbVec3f *node_pos = &vmd_ctrl->target_node->pos;
    u32 actor_id = (u32)actor->vtable->get_id(actor);
    u32 doc_key = ((actor_id & 0xFFFFU) << 16) | 4U;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;

    if (EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, doc_key, 0) != 0) {
        out_info->pos.x = 0.0f;
        out_info->pos.y = 0.0f;
        out_info->pos.z = 0.0f;
        out_info->pos.w = 1.0f;
        out_info->active = 0U;
        out_info->min_dist = 0.0f;
        out_info->active_dist = 0.0f;
        out_info->max_dist = 0.0f;
    } else {
        out_info->pos.x = node_pos->x;
        out_info->pos.y = node_pos->y;
        out_info->pos.z = node_pos->z;
        out_info->pos.w = 1.0f;
        out_info->active = 0U;
        out_info->min_dist = route_tbl->min_dist;
        out_info->active_dist = route_tbl->step_dist;
        out_info->max_dist = route_tbl->max_dist;
    }
}

/* 0x0014B000 */
void EnbFileCdvd_CommitReadBuffer(void *stream_raw, void *buf, s32 offset, s32 read_size, const char *alloc_tag) {
    EnbFileHostIoStream *stream = stream_raw;

    const void *vt_raw = &kEnbDebugToggleItem_Vtable;

    EnbMemoryArena_TagLastAlloc(buf, alloc_tag);
    if (offset != 0) {
        EnbHostIo_Seek(stream, offset, 0);
    }
    EnbHostIo_Read(stream, buf, read_size);
    FlushCache(0);
    EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 2, NULL);
    stream->vtable = vt_raw;
    stream->vtable->close(stream);
}

/* 0x00152F70 */
void EnbDrawRenderTarget_SubmitFallbackVmdSlot(
    void *render_target_raw,
    s32 slot_id,
    void *viewport_raw,
    const void *color_rgba,
    s32 flag) {
    EnbModelDrawTarget *target = render_target_raw;
    EnbVmdCtrlObject *vmd_ctrl = enb_misc_select_fallback_vmd_slot(target->unit, slot_id);

    if (vmd_ctrl != NULL) {
        EnbRenderContext *render_ctx = viewport_raw;
        vmd_ctrl->vtable->render(vmd_ctrl, render_ctx, enb_misc_unconst_ptr(color_rgba), enb_misc_s32_as_ptr(flag));
    }
}

/* 0x00153040 */
void EnbModelMatrixSlot_SubmitFallbackVmdSlot(void *slot_raw, s32 slot_id, void *viewport_raw) {
    EnbModelMatrixRenderSlot *slot = slot_raw;
    EnbSceneModelUnit *unit = slot->unit;
    EnbVmdCtrlObject *vmd_ctrl = enb_misc_select_fallback_vmd_slot(unit, slot_id);

    if (vmd_ctrl != NULL) {
        EnbRenderContext *render_ctx = viewport_raw;
        if (slot_id == 6 && unit->ani_file.chunk_container == NULL) {
            vmd_ctrl->vtable->render(vmd_ctrl, render_ctx, slot->alt_mats, enb_misc_s32_as_ptr(slot->alt_count));
        } else {
            vmd_ctrl->vtable->render(vmd_ctrl, render_ctx, slot->main_mats, enb_misc_s32_as_ptr(slot->main_count));
        }
    }
}

/* 0x00153110 */
void *EnbModelMatrixSlot_GetFallbackVmdSlot(void *slot_raw, s32 slot_id) {
    EnbModelMatrixRenderSlot *slot = slot_raw;

    return enb_misc_select_fallback_vmd_slot(slot->unit, slot_id);
}

/* 0x00153420 */
void *EnbSceneModelUnit_GetFallbackVmdSlot(void *unit_raw, s32 slot_id) {
    EnbSceneModelUnit *unit = unit_raw;

    return enb_misc_select_fallback_vmd_slot(unit, slot_id);
}

/* 0x00158AF0 */
void EnbMonitorQuad_EmitTexturedBody(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val) {
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    const EnbVec2f *uv_min = uv_min_raw;
    const EnbVec2f *uv_max = uv_max_raw;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    u64 *wp;
    u32 color = *rgba_word;
    u32 r = color & 0xFFU;
    u32 g = (color >> 8) & 0xFFU;
    u32 b = (color >> 16) & 0xFFU;
    u32 a = (color >> 24) & 0xFFU;
    u32 x0 = (u32)((viewport->gs_offset_x + rect->x0) << 4);
    u32 y0 = (u32)((viewport->gs_offset_y + rect->y0) << 4);
    u32 x1 = (u32)((viewport->gs_offset_x + rect->x1) << 4);
    u32 y1 = (u32)((viewport->gs_offset_y + rect->y1) << 4);

    wp = cursor->write_ptr;
    if (a < 0x80U) {
        wp[0] = (0x502B4000ULL << 32) | 0x8001ULL;
    } else {
        wp[0] = (0x500B4000ULL << 32) | 0x8001ULL;
    }
    wp[1] = 0x0000000000052521ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)g << 32) | (u64)r;
    wp[1] = ((u64)a << 32) | (u64)b;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)EnbBits_F32ToU32(uv_min->y) << 32) | (u64)EnbBits_F32ToU32(uv_min->x);
    wp[1] = (u64)0x3F800000U;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y0 << 32) | (u64)x0;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)EnbBits_F32ToU32(uv_max->y) << 32) | (u64)EnbBits_F32ToU32(uv_max->x);
    wp[1] = (u64)0x3F800000U;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y1 << 32) | (u64)x1;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;
}

/* 0x00159190 */
void EnbMonitorQuad_EmitClippedBody(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val) {
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    const EnbVec2i *uv_min = uv_min_raw;
    const EnbVec2i *uv_max = uv_max_raw;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    u64 *wp;
    u32 color = *rgba_word;
    u32 r = color & 0xFFU;
    u32 g = (color >> 8) & 0xFFU;
    u32 b = (color >> 16) & 0xFFU;
    u32 a = (color >> 24) & 0xFFU;
    u32 u0 = (u32)(uv_min->x << 4);
    u32 v0 = (u32)(uv_min->y << 4);
    u32 u1 = (u32)(uv_max->x << 4);
    u32 v1 = (u32)(uv_max->y << 4);
    u32 x0 = (u32)((viewport->gs_offset_x + rect->x0) << 4);
    u32 y0 = (u32)((viewport->gs_offset_y + rect->y0) << 4);
    u32 x1 = (u32)((viewport->gs_offset_x + rect->x1) << 4);
    u32 y1 = (u32)((viewport->gs_offset_y + rect->y1) << 4);

    wp = cursor->write_ptr;
    if (a < 0x80U) {
        wp[0] = (0x50AB4000ULL << 32) | 0x8001ULL;
    } else {
        wp[0] = (0x508B4000ULL << 32) | 0x8001ULL;
    }
    wp[1] = 0x0000000000053531ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)g << 32) | (u64)r;
    wp[1] = ((u64)a << 32) | (u64)b;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)v0 << 32) | (u64)u0;
    wp[1] = 0ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y0 << 32) | (u64)x0;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)v1 << 32) | (u64)u1;
    wp[1] = 0ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y1 << 32) | (u64)x1;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;
}

/* 0x0016EBB0 */
void EnbVmd_ApplyVu1RangeTypeC(void *ctrl_raw) {
    EnbVmdCtrlObject *ctrl = ctrl_raw;

    ctrl->vu1.vu1_tex_addr = 0xAAU;
    ctrl->vu1.vu1_tex_alt1_addr = 0xAFU;
    ctrl->vu1.vu1_tex_alt2_addr = 0xB9U;
    ctrl->vu1.vu1_tex_alt3_addr = 0xC3U;
    ctrl->vu1.vu1_tex_extra_addr = 0xCDU;
    ctrl->vu1.vu1_end_addr = 0xD1U;
}

/* 0x0017AC50 */
void EnbGhostScene_DestroyTargetPoolSlots(void *scene_raw, void *slot_raw) {
    EnbGhostSceneTargetPoolView *scene = scene_raw;

    EnbDrawTargetPool_DestroySlotArray(&scene->target_pool, slot_raw);
}

/* 0x00186550 */
EnbMi2MotionRef *EnbMi2MotionRef_Init(EnbMi2MotionRef *out_ref, EnbMi2MotionHeader *motion, void *shared_data) {
    void *nodes_raw = motion + 1;

    out_ref->motion = motion;
    out_ref->nodes = nodes_raw;
    out_ref->shared_data = shared_data;
    return out_ref;
}

/* 0x001872D0 */
s32 EnbMemStreamBuf_Seek(void *stream_buf, s32 pos) {
    EnbMemStreamBuf *buf = stream_buf;
    sptr buffered_read = (const u8 *)buf->cur_ptr - (const u8 *)buf->base_ptr;
    s32 delta = pos - buf->pos_08;

    if ((sptr)delta < -buffered_read || delta >= buf->avail_bytes) {
        buf->pos_08 = pos;
        buf->avail_bytes = 0;
        buf->cur_ptr = buf->base_ptr;
    } else {
        buf->pos_08 += delta;
        buf->cur_ptr = (u8 *)buf->cur_ptr + delta;
        buf->avail_bytes -= delta;
    }
    return 0;
}

/* 0x001BB7F0 */
void EnbGhostScene_DrawModel(
    void *vmd_ctrl,
    void *render_ctx,
    const void *pos_vec,
    const EnbMat44 *probe_mtx,
    const void *mi3_array,
    const void *tail_4e60) {
    EnbGhostDrawModelNode *node = vmd_ctrl;
    EnbGhostModelSysView *model_sys = render_ctx;
    EnbHitZOrderOwner *zorder_owner = render_ctx;
    const u32 *type_tag_ptr = node->model_330->vmd_b8->type_tag_38;
    void *pos_raw = &node->bone_mats_28->m[3][0];
    const EnbVec4f *pos_v4 = pos_raw;
    const void *ro_pos_raw = kEnbRoData_Table_438;
    const EnbVec3f *ro_pos = ro_pos_raw;
    void *cull_raw = enb_misc_unconst_ptr(tail_4e60);

    (void)pos_vec;
    node->world_mat_468 = probe_mtx;
    node->fog_state_46c = mi3_array;

    if (*type_tag_ptr == 5U) {
        if (gEnbGp_State_308 == 1U) {
            EnbDrawZOrderTable_EnqueueProjected(&model_sys->sub_2a20, 15, node, pos_v4);
        }
    } else {
        if (gEnbGp_State_305 == 1U) {
            EnbDrawZOrderTable_EnqueueProjected(&model_sys->zorder_main, 3, node, pos_v4);
        }
    }

    if (node->blend_mode_30 == 5U && gEnbGp_State_309 == 1U) {
        EnbDrawZOrderTable_EnqueueProjected(&model_sys->zorder_main, 8, node->sub_pass_a_380, pos_v4);
    }

    if (gEnbGp_State_306 == 1U) {
        EnbDrawZOrderTable_EnqueueProjected(&model_sys->zorder_main, 4, node->sub_pass_b_400, pos_v4);
    }

    EnbHitZOrder_EnqueueItem(&node->hit_entry_420, zorder_owner, 7, pos_raw, node, ro_pos, cull_raw);
}
