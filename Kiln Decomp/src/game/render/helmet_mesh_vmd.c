/* Helmet battery/visor overlay mesh, GS clear/resolve passes, and VMD manager. */

#include <string.h>

#include "render/helmet_mesh_vmd.h"
#include "globals.h"
#include "game_protos.h"
#include "types/field.h"
#include "types/menu.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#define ENB_HELMET_ALPHA_50_GRAY   ((0x80U << 24) | 0x00808080U)
#define ENB_HELMET_DMA_CNT_TAG(q)  (0x10000000ULL | (u64)(q))
#define ENB_HELMET_VIF_DIRECT(q)   (0x5000000000000000ULL | ((u64)(q) << 32))
#define ENB_HELMET_GIF_AD_TAG(n)   (0x1000000000008000ULL | (u64)(n))
#define ENB_HELMET_GIF_SPRITE_TAG  0x3003400000008001ULL
#define ENB_HELMET_GS_TEST_1       0x47ULL
#define ENB_HELMET_GS_FRAME_1      0x4CULL

static f32 enb_helmet_read_f32(const void *p) {
    f32 val;
    memcpy(&val, p, sizeof(val));
    return val;
}

static s32 enb_helmet_read_s32(const void *p) {
    s32 val;
    memcpy(&val, p, sizeof(val));
    return val;
}

static void enb_helmet_write_s32(void *p, s32 val) {
    memcpy(p, &val, sizeof(val));
}

static const char *enb_helmet_read_cstr_ptr(const void *slot) {
    u32 raw_addr = 0U;
    memcpy(&raw_addr, slot, sizeof(raw_addr));
    return (const char *)(uptr)raw_addr;
}

static void enb_helmet_ensure_arena(void *atexit_node) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, atexit_node);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_helmet_init_panel(EnbHelmetPanelViewport *panel) {
    EnbGhostWorldRegionNode_Construct(panel);
    memcpy(&panel->vtable_word, gEnbData_Table_147, sizeof(panel->vtable_word));
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)panel->channel_desc);
    EnbInlineByteStream_Init((EnbInlineByteStream *)panel->inline_stream);
    EnbGhostRegionTable7c_Construct(panel->region_table);
    EnbGhostCamAuxRect_Init(panel->aux_rect);
    EnbDrawViewport_Construct(panel);
}

static void enb_helmet_init_tween_slot(EnbHelmetTweenSlot *tween) {
    tween->vtable = (const EnbHelmetTweenVtable *)&kEnbMiBase_Vtable;
    tween->vtable = (const EnbHelmetTweenVtable *)kEnbGhostRegionNode_Vtable;
    EnbMenuTween_Init(tween);
}

static void enb_helmet_add_combo_item(EnbTweakerFolder *folder, const char *fmt, s32 *target_val) {
    EnbTweakerComboBox *combo;

    enb_helmet_ensure_arena(gEnbBss_Buffer_938);
    combo = (EnbTweakerComboBox *)EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 3U, (s32)sizeof(EnbTweakerComboBox), kEnbStr_ComboBox_3);
    if (combo != NULL) {
        s32 idx = -1;

        EnbTweakerIntItem_Init(combo, fmt, &combo->selected_idx, 0, 1, 1, 1);
        combo->base.vtable = kEnbTweakerComboS32_Vtable;
        combo->target_ptr = target_val;
        combo->options = kEnbVmdOpt_OffOn;

        if (combo->base.max_val >= 0) {
            s32 cur = *target_val;
            s32 i;
            for (i = 0; i <= combo->base.max_val; i++) {
                if (combo->options[i].value == cur) {
                    idx = i;
                    break;
                }
            }
        }
        combo->selected_idx = idx;
    }

    folder->vtable->add_item(folder, combo, 1);
}

static void enb_helmet_add_int_item(EnbTweakerFolder *folder, const char *fmt, s32 *target_val) {
    EnbTweakerIntItem *item;

    enb_helmet_ensure_arena(gEnbBss_Buffer_938);
    item = (EnbTweakerIntItem *)EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 3U, (s32)sizeof(EnbTweakerIntItem), kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, fmt, target_val, 0, 0x280, 1, 0);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_helmet_add_float_item(EnbTweakerFolder *folder, const char *fmt, f32 *target_val, f32 max_val) {
    EnbTweakerFloatItem *item;

    enb_helmet_ensure_arena(gEnbBss_Buffer_938);
    item = (EnbTweakerFloatItem *)EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 3U, (s32)sizeof(EnbTweakerFloatItem), kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, fmt, target_val, 1, 0.0f, max_val, 0.01f);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_helmet_push_temp_target(EnbDrawViewport *vp, s32 width, s32 height, s32 cbp) {
    EnbScreenTexDesc tex_desc;

    memset(&tex_desc, 0, sizeof(tex_desc));
    tex_desc.origin_pos.w = 1.0f;
    EnbScreenTexDesc_Init(&tex_desc, 0x1ECU, 0x3A, width, height, 0x3A0001ECULL);
    (void)cbp;

    --vp->tex_stack_top;
    *vp->tex_stack_top = tex_desc;
    EnbDrawViewport_PushRenderTarget(&tex_desc, vp, 0);
    EnbDrawViewport_UpdateProjection(vp, (f32)width / 512.0f, (f32)height / 448.0f, 1.0f);
}

static void enb_helmet_pop_temp_target(EnbDrawViewport *vp) {
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *active_desc;
    EnbVec4f fog_vec;

    EnbScreenTexDesc_PopCopy(&popped, &vp->tex_stack_top);
    active_desc = EnbScreenTexDescPtr_Deref(&vp->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(vp, active_desc, 0);
    active_desc = EnbScreenTexDescPtr_Deref(&vp->tex_stack_top);
    EnbVec4_CopyFromVec3(&fog_vec, (const EnbVec3f *)EnbScreenTexDesc_GetOriginPtr(active_desc));
    EnbDrawViewport_UpdateProjVec(vp, &fog_vec);
}

static u64 enb_helmet_pack_gs_xy(s32 x, s32 y) {
    return ((u64)(u32)(x << 4)) | (((u64)(u32)(y << 4)) << 32);
}

static void enb_helmet_emit_clear_quad(EnbGifStreamCursor *cursor, s32 width, s32 height) {
    u64 *wp = cursor->write_ptr;

    wp[0] = ENB_HELMET_DMA_CNT_TAG(6U);
    wp[1] = ENB_HELMET_VIF_DIRECT(6U);
    wp[2] = 0x1000000000000001ULL;
    wp[3] = 0x0EULL;
    wp[4] = 0x0000000000031003ULL;
    wp[5] = ENB_HELMET_GS_TEST_1;
    wp[6] = ENB_HELMET_GIF_SPRITE_TAG;
    wp[7] = 0x551ULL;
    wp[8] = 0ULL;
    wp[9] = 0ULL;
    wp[10] = enb_helmet_pack_gs_xy(0x800 - (width / 2), 0x800 - (height / 2));
    wp[11] = 0ULL;
    wp[12] = enb_helmet_pack_gs_xy(0x800 + (width / 2), 0x800 + (height / 2));
    wp[13] = 0ULL;
    cursor->write_ptr = wp + 14;
}

static void enb_helmet_emit_alpha_fix_quad(EnbDrawViewport *vp, s32 width, s32 height) {
    EnbGifStreamCursor *cursor = vp->gif_cursor;
    u64 *wp = cursor->write_ptr;
    u64 tex0 = vp->tex_stack_top->tex0;
    u64 frame_base = (tex0 & 0x1FFULL) | (((tex0 >> 16) & 0x3FULL) << 16) | (((tex0 >> 24) & 0x3FULL) << 24);
    u64 frame_alpha_only = frame_base | (0x00FFFFFFULL << 32);

    wp[0] = ENB_HELMET_DMA_CNT_TAG(7U);
    wp[1] = ENB_HELMET_VIF_DIRECT(7U);
    wp[2] = ENB_HELMET_GIF_AD_TAG(2U);
    wp[3] = 0x0EULL;
    wp[4] = 0x0000000000031001ULL;
    wp[5] = ENB_HELMET_GS_TEST_1;
    wp[6] = frame_alpha_only;
    wp[7] = ENB_HELMET_GS_FRAME_1;
    wp[8] = ENB_HELMET_GIF_SPRITE_TAG;
    wp[9] = 0x551ULL;
    wp[10] = 0ULL;
    wp[11] = (u64)0x80U << 32;
    wp[12] = enb_helmet_pack_gs_xy(0x800 - (width / 2), 0x800 - (height / 2));
    wp[13] = 0ULL;
    wp[14] = enb_helmet_pack_gs_xy(0x800 + (width / 2), 0x800 + (height / 2));
    wp[15] = 0ULL;

    wp[16] = ENB_HELMET_DMA_CNT_TAG(2U);
    wp[17] = ENB_HELMET_VIF_DIRECT(2U);
    wp[18] = ENB_HELMET_GIF_AD_TAG(1U);
    wp[19] = 0x0EULL;
    wp[20] = frame_base;
    wp[21] = ENB_HELMET_GS_FRAME_1;
    cursor->write_ptr = wp + 22;
}

static void enb_helmet_apply_panel_gs_offset(EnbDrawViewport *vp, s32 base_x, s32 pos_x, s32 pos_y, s32 half_w, s32 half_h) {
    if (enb_helmet_read_s32(kEnbRoData_Table_1411) != 0) {
        vp->gs_offset_x = base_x + ((0x800 - (half_w / 2)) - pos_x);
        vp->gs_offset_y = (0x800 - (half_h / 2)) - pos_y;
    }
}

static void enb_helmet_copy_vec3_scale(EnbHelmetQuadNode *node, const void *src_vec3) {
    memcpy(&node->scale_x, src_vec3, sizeof(f32) * 3U);
}

static void enb_helmet_start_tween(EnbHelmetTweenSlot *tween, const void *dur_ptr, const void *ptmf_ptr, u8 *active_flag) {
    EnbMenuTween_Init(tween);
    tween->start_rgba = 0U;
    tween->end_rgba = ENB_HELMET_ALPHA_50_GRAY;
    tween->flags = (u8)((tween->flags & 0xFBU) | 0x04U);
    tween->duration = enb_helmet_read_f32(dur_ptr);
    memcpy(tween->ptmf_words, ptmf_ptr, sizeof(tween->ptmf_words));
    EnbMenuTween_SetLoopMode(tween, 1U);
    *active_flag = 1U;
}

static EnbHelmetQuadNode *enb_helmet_get_slot_node(void *ptr_array_raw, s32 idx) {
    void **slot_ptr = (void **)EnbPtrArray_IndexU32(ptr_array_raw, idx);

    if (*slot_ptr != NULL) {
        slot_ptr = (void **)EnbPtrArray_IndexU32(ptr_array_raw, idx);
        return (EnbHelmetQuadNode *)(*slot_ptr);
    }
    return (EnbHelmetQuadNode *)gEnbBss_Buffer_451;
}

/* 0x0026ECE0 */
void *EnbHelmetMesh_Construct(void *mesh_raw) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)mesh_raw;

    mesh->vtable = gEnbData_Table_436;
    enb_helmet_init_panel(&mesh->panel_a);
    enb_helmet_init_panel(&mesh->panel_b);
    enb_helmet_init_tween_slot(&mesh->tween_a);
    enb_helmet_init_tween_slot(&mesh->tween_b);
    enb_helmet_init_tween_slot(&mesh->tween_c);

    mesh->mode = 3;
    mesh->state_timer = 0.0f;
    mesh->reserved_ab0 = 0U;
    mesh->is_resetting = 0U;
    mesh->prev_charge_frac = 0.0f;
    mesh->pending_mode_apply = 0U;
    return mesh;
}

/* 0x0026EE20 */
void EnbHelmetMesh_BuildTweakerPanel(void *mesh_raw, void *panel_raw) {
    EnbTweakerFolder *folder = (EnbTweakerFolder *)panel_raw;

    (void)mesh_raw;
    enb_helmet_add_combo_item(folder, (const char *)kEnbRoData_Table_2841, (s32 *)(uptr)kEnbRoData_Table_1411);
    enb_helmet_add_combo_item(folder, (const char *)kEnbRoData_Table_2842, (s32 *)(void *)gEnbBss_Buffer_917);
    enb_helmet_add_combo_item(folder, (const char *)kEnbRoData_Table_2843, (s32 *)(uptr)kEnbRoData_Table_1412);
    enb_helmet_add_combo_item(folder, (const char *)kEnbRoData_Table_2844, (s32 *)(void *)gEnbBss_Buffer_916);
    enb_helmet_add_int_item(folder, (const char *)kEnbRoData_Table_2845, (s32 *)(uptr)kEnbRoData_Table_1413);
    enb_helmet_add_int_item(folder, (const char *)kEnbRoData_Table_2846, (s32 *)(void *)gEnbBss_Buffer_918);
    enb_helmet_add_float_item(folder, (const char *)kEnbRoData_Table_2847, (f32 *)(uptr)kEnbRoData_Table_1414, 60.0f);
    enb_helmet_add_float_item(folder, (const char *)kEnbRoData_Table_2848, (f32 *)(uptr)kEnbRoData_Table_1417, 60.0f);
    enb_helmet_add_float_item(folder, (const char *)kEnbRoData_Table_2849, (f32 *)(uptr)kEnbRoData_Table_1415, 10.0f);
    enb_helmet_add_float_item(folder, (const char *)kEnbRoData_Table_2850, (f32 *)(uptr)kEnbRoData_Table_1416, 10.0f);
}

/* 0x0026F6D0 */
void EnbHelmetMesh_Render(void *mesh_raw, void *viewport_raw) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)mesh_raw;
    EnbDrawViewport *vp = (EnbDrawViewport *)viewport_raw;
    EnbHelmetQuadNode *root_node = enb_helmet_get_slot_node(mesh->panel_a.ptr_array, 0);
    s32 root_x = root_node->pos_x;
    s32 root_y = root_node->pos_y;
    s32 root_w = root_node->width;
    s32 root_h = root_node->height;

    if (enb_helmet_read_s32(kEnbRoData_Table_1411) != 0) {
        gEnbBss_Buffer_919 = 0x100;
        gEnbBss_Buffer_920 = 0x20;
        gEnbBss_Buffer_925 = 8;
        gEnbBss_Buffer_926 = 5;
        gEnbBss_Buffer_927 = 4;
        (void)EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U);
        (void)EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
        (void)EnbGs_CalcColorBufferSize((u32)gEnbBss_Buffer_919, (u32)gEnbBss_Buffer_920, 0U);
        gEnbBss_Buffer_922 = 0;
        gEnbBss_Buffer_924 = 0x3A;
        gEnbBss_Buffer_921 = 0x1D8;
        gEnbBss_Buffer_923 = 0x1EC;

        enb_helmet_push_temp_target(vp, gEnbBss_Buffer_919, gEnbBss_Buffer_920, gEnbBss_Buffer_921);
        enb_helmet_emit_clear_quad(vp->gif_cursor, gEnbBss_Buffer_919, gEnbBss_Buffer_920);
    }

    if (enb_helmet_read_s32(gEnbBss_Buffer_917) == 0) {
        enb_helmet_apply_panel_gs_offset(vp, enb_helmet_read_s32(kEnbRoData_Table_1413), root_x, root_y, root_w, root_h);
        EnbDebugQuad_DrawBox(&mesh->panel_a, vp, 0);
    }

    if (enb_helmet_read_s32(kEnbRoData_Table_1411) != 0) {
        if (enb_helmet_read_s32(kEnbRoData_Table_1412) != 0) {
            enb_helmet_emit_alpha_fix_quad(vp, gEnbBss_Buffer_919, gEnbBss_Buffer_920);
        }
        enb_helmet_pop_temp_target(vp);

        gEnbBss_Buffer_928 = 0x100;
        gEnbBss_Buffer_929 = 0x80;
        gEnbBss_Buffer_934 = 8;
        gEnbBss_Buffer_935 = 7;
        gEnbBss_Buffer_936 = 4;
        (void)EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U);
        (void)EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
        (void)EnbGs_CalcColorBufferSize((u32)gEnbBss_Buffer_928, (u32)gEnbBss_Buffer_929, 0U);
        gEnbBss_Buffer_931 = 0;
        gEnbBss_Buffer_933 = 0x3A;
        gEnbBss_Buffer_930 = 0x1C8;
        gEnbBss_Buffer_932 = 0x1EC;

        enb_helmet_push_temp_target(vp, gEnbBss_Buffer_928, gEnbBss_Buffer_929, gEnbBss_Buffer_930);
        enb_helmet_emit_clear_quad(vp->gif_cursor, gEnbBss_Buffer_928, gEnbBss_Buffer_929);
    }

    if (mesh->is_resetting != 0U) {
        enb_helmet_apply_panel_gs_offset(vp, enb_helmet_read_s32(gEnbBss_Buffer_918), root_x, root_y, root_w, root_h);
        EnbDebugQuad_DrawBox(&mesh->panel_b, vp, 1);
    }

    if (enb_helmet_read_s32(kEnbRoData_Table_1411) != 0) {
        if (enb_helmet_read_s32(kEnbRoData_Table_1412) != 0) {
            enb_helmet_emit_alpha_fix_quad(vp, gEnbBss_Buffer_928, gEnbBss_Buffer_929);
        }
        enb_helmet_pop_temp_target(vp);
    }

    if (gEnbBss_Buffer_937 == 0) {
        u32 tracker_scope = 0U;
        EnbTweakerFolder *root_folder = (EnbTweakerFolder *)gEnbMenu_VmdDebugRootPtr;
        const char *label = (const char *)kEnbRoData_Table_2851;
        void *sub_folder;

        EnbMemTracker_TagPtr(&tracker_scope, label);
        sub_folder = EnbTweakerFolder_Create(root_folder, label);
        EnbHelmetMesh_BuildTweakerPanel(mesh, sub_folder);
        gEnbBss_Buffer_937 = 1;
        EnbMemTracker_DetachScope(&tracker_scope, -1);
    }

    if (enb_helmet_read_s32(gEnbBss_Buffer_916) != 0) {
        EnbVramViewer_Render((EnbVramViewer *)gEnbGp_State_76, (EnbRenderContext *)vp);
    }
}

/* 0x002706D0 */
void EnbHelmetMesh_ApplyEffectState(void *mesh_raw, s32 mode) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)mesh_raw;
    EnbHelmetQuadNode *target_node;
    f32 zero_vec[3];

    enb_helmet_write_s32(gEnbBss_Buffer_917, 0);
    memcpy(zero_vec, gEnbGp_State_41, sizeof(zero_vec));
    enb_helmet_copy_vec3_scale(mesh->quad_nodes[0], zero_vec);
    enb_helmet_copy_vec3_scale(mesh->quad_nodes[1], zero_vec);
    enb_helmet_copy_vec3_scale(mesh->quad_nodes[2], zero_vec);
    enb_helmet_copy_vec3_scale(mesh->quad_nodes[4], zero_vec);

    target_node = mesh->quad_nodes[mode];
    if (target_node != NULL) {
        enb_helmet_copy_vec3_scale(target_node, kEnbRoData_Table_1409);
        target_node->rgba = ENB_HELMET_ALPHA_50_GRAY;
    }

    if (mode == 1) {
        enb_helmet_start_tween(&mesh->tween_a, kEnbRoData_Table_1415, kEnbRoData_Table_1419, &mesh->tween_a.active);
    } else if (mode == 0) {
        enb_helmet_start_tween(&mesh->tween_b, kEnbRoData_Table_1416, kEnbRoData_Table_1420, &mesh->tween_b.active);
    }

    if (mode == 4) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x1C, 1.0f);
    } else if (mode == 2) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x1B, 1.0f);
    }

    mesh->state_timer = 0.0f;
    mesh->prev_charge_frac = 0.0f;
}

/* 0x002709A0 */
void EnbHelmetMesh_ResetState(void *mesh_raw, s32 mode) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)mesh_raw;

    if (mode != -1) {
        mesh->pending_mode_apply = 1U;
        mesh->mode = mode;
    }

    enb_helmet_start_tween(&mesh->tween_c, kEnbRoData_Table_1417, kEnbRoData_Table_1418, &mesh->tween_c.active);
    mesh->is_resetting = 1U;
    EnbHelmetMesh_ApplyEffectState(mesh, 4);
    mesh->saved_timer = mesh->state_timer;
    EnbMenuFade_Start(mesh->panel_b.region_table, &mesh->panel_b, 1U << 31);
    EnbTitlePanel_SetSlotsActive(&mesh->panel_b, 1U);
}

/* 0x00270A90 */
void EnbHelmetMesh_SetMode(void *mesh_raw, s32 mode) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)mesh_raw;

    EnbHelmetMesh_ApplyEffectState(mesh, mode);
    mesh->mode = mode;
    mesh->pending_mode_apply = 0U;
}

/* 0x00270AD0 */
void EnbHelmetMesh_Step(void *mesh_raw, f32 dt) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)mesh_raw;

    if (enb_helmet_read_s32(gEnbBss_Buffer_917) != 0) {
        return;
    }

    if (mesh->is_resetting != 0U) {
        mesh->state_timer += dt;
        if (mesh->state_timer >= enb_helmet_read_f32(kEnbRoData_Table_1417)) {
            if (mesh->pending_mode_apply != 0U) {
                EnbHelmetMesh_ApplyEffectState(mesh, mesh->mode);
            }
            mesh->is_resetting = 0U;
            enb_helmet_copy_vec3_scale(mesh->quad_nodes[4], gEnbGp_State_41);
            mesh->state_timer = mesh->saved_timer;
            return;
        }

        {
            u32 base_rgba = ENB_HELMET_ALPHA_50_GRAY;
            if (mesh->tween_c.active != 0U) {
                u32 tw_rgba = 0U;
                const s32 *min_p = (const s32 *)(const void *)kEnbRoData_Table_1422;
                const s32 *max_p = (const s32 *)(const void *)kEnbRoData_Table_1421;
                s32 c0;
                s32 c1;
                s32 c2;
                s32 c3;
                u8 r0;
                u8 r1;
                u8 r2;
                u8 r3;

                mesh->tween_c.vtable->step(&mesh->tween_c);
                mesh->tween_c.vtable->get_color(&mesh->tween_c, &tw_rgba);

                c0 = (s32)((base_rgba >> 24) & 0xFFU) + (s32)((tw_rgba >> 24) & 0xFFU);
                c1 = (s32)((base_rgba >> 16) & 0xFFU) + (s32)((tw_rgba >> 16) & 0xFFU);
                c2 = (s32)((base_rgba >> 8) & 0xFFU) + (s32)((tw_rgba >> 8) & 0xFFU);
                c3 = (s32)(base_rgba & 0xFFU) + (s32)(tw_rgba & 0xFFU);

                r0 = (u8)*EnbMath_ClampS32Ptr(min_p, &c0, max_p);
                r1 = (u8)*EnbMath_ClampS32Ptr(min_p, &c1, max_p);
                r2 = (u8)*EnbMath_ClampS32Ptr(min_p, &c2, max_p);
                r3 = (u8)*EnbMath_ClampS32Ptr(min_p, &c3, max_p);
                mesh->quad_nodes[4]->rgba = ((u32)r0 << 24) | ((u32)r1 << 16) | ((u32)r2 << 8) | (u32)r3;
            } else {
                mesh->quad_nodes[4]->rgba = base_rgba;
            }
        }
    } else {
        if (mesh->mode == 3) {
            return;
        }
        mesh->state_timer += dt;
        if (mesh->state_timer >= enb_helmet_read_f32(kEnbRoData_Table_1414)) {
            enb_helmet_write_s32(gEnbBss_Buffer_917, 1);
            mesh->state_timer = 0.0f;
            return;
        }

        if (mesh->mode == 1) {
            u32 rgba = 0U;
            f32 frac;

            mesh->tween_a.vtable->step(&mesh->tween_a);
            mesh->tween_a.vtable->get_color(&mesh->tween_a, &rgba);
            mesh->quad_nodes[1]->rgba = rgba;

            frac = mesh->tween_a.cur_val / mesh->tween_a.duration;
            if ((mesh->prev_charge_frac <= 0.5f) && (frac > 0.5f)) {
                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x1B, 1.0f);
            }
            mesh->prev_charge_frac = frac;
        } else if (mesh->mode == 0) {
            u32 rgba = 0U;

            mesh->tween_b.vtable->step(&mesh->tween_b);
            mesh->tween_b.vtable->get_color(&mesh->tween_b, &rgba);
            mesh->quad_nodes[0]->rgba = rgba;
        }
    }

    if (gEnbGp_State_110 == 0) {
        EnbDebugRect_Reset(gEnbGp_State_111);
        gEnbGp_State_110 = 1;
    }
    EnbTitleViewport_StepUpdate(&mesh->panel_b, gEnbGp_State_111, dt);
}

/* 0x00270E70 */
void EnbWorldGraphC_ReleaseNodes(void *graph_c) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)graph_c;

    EnbSceneResList_Cleanup(&mesh->panel_a);
    mesh->mode = 3;
    mesh->state_timer = 0.0f;
    mesh->reserved_ab0 = 0U;
    mesh->is_resetting = 0U;
    mesh->prev_charge_frac = 0.0f;
    mesh->pending_mode_apply = 0U;
}

/* 0x00270EC0 */
void EnbHelmetMesh_LoadAsset(void *mesh_raw) {
    EnbHelmetMeshState *mesh = (EnbHelmetMeshState *)mesh_raw;
    char path_a[0x110];
    char path_b[0x110];
    char path_anm[0x110];

    EnbSceneResList_LoadFromPath(&mesh->panel_a, EnbPathStatic_Format(path_a, 1, enb_helmet_read_cstr_ptr(kEnbStr_Pw)), 0);
    EnbSceneResList_LoadFromPath(&mesh->panel_b, EnbPathStatic_Format(path_b, 1, enb_helmet_read_cstr_ptr(kEnbStr_pw)), 0);
    EnbDrawViewport_ProjInit(mesh->panel_b.region_table);
    EnbMenuLayout_LoadIni(mesh->panel_b.region_table, EnbPathStatic_Format(path_anm, 1, enb_helmet_read_cstr_ptr(kEnbRoData_Table_1410)));

    mesh->quad_nodes[0] = enb_helmet_get_slot_node(mesh->panel_a.ptr_array, 3);
    mesh->quad_nodes[1] = enb_helmet_get_slot_node(mesh->panel_a.ptr_array, 2);
    mesh->quad_nodes[2] = enb_helmet_get_slot_node(mesh->panel_a.ptr_array, 1);
    mesh->quad_nodes[3] = NULL;
    mesh->quad_nodes[4] = enb_helmet_get_slot_node(mesh->panel_a.ptr_array, 0);

    EnbHelmetMesh_ApplyEffectState(mesh, 3);
    mesh->mode = 3;
    mesh->pending_mode_apply = 0U;
}

/* 0x00271060 */
void *EnbVmdMgr_Init(void *vmd_mgr) {
    EnbVmdMgrState *mgr = (EnbVmdMgrState *)vmd_mgr;

    EnbDrawZOrderAux_Reset(&mgr->sub);
    CRT__memset(mgr->flags, 0, sizeof(mgr->flags));
    return vmd_mgr;
}

/* 0x002710A0 */
void *EnbVmdMgr_Destroy(void *vmd_mgr, s16 delete_flag) {
    EnbVmdMgrState *mgr = (EnbVmdMgrState *)vmd_mgr;

    if (mgr != NULL) {
        mgr->vtable = gEnbData_Table_613;
        mgr->sub.vtable = kEnbGhostLightRig_Vtable;
        EnbDrawViewportBase_Destroy(mgr->sub.zorder_table, -1);
        CRT____destroy_arr(mgr->sub.entries, (void *)(uptr)EnbGhostPathChain_Destroy, 0x28, 0xFF);
        EnbGhostUiSlot_Destroy(&mgr->sub, 0);

        mgr->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_helmet_ensure_arena(gEnbBss_Buffer_939);
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, mgr);
        }
    }
    return mgr;
}

/* 0x002711A0 */
void *EnbVmdMgr_Construct(void *vmd_mgr) {
    EnbVmdMgrState *mgr = (EnbVmdMgrState *)vmd_mgr;

    mgr->vtable = &kEnbMiBase_Vtable;
    mgr->vtable = gEnbData_Table_613;
    mgr->sub.vtable = kEnbDrawBase_Vtable;
    mgr->sub.vtable = kEnbGhostLightRig_Vtable;
    CRT____construct_array(
        mgr->sub.entries,
        (void *)(uptr)EnbGhostPathChain_Construct,
        (void *)(uptr)EnbGhostPathChain_Destroy,
        0x28,
        0xFF
    );
    EnbDrawZOrderTable_Construct(mgr->sub.zorder_table);
    return mgr;
}

/* 0x00271230 */
void EnbVmd_SubmitHudOverlayTextures(u8 *hud_flags, EnbRenderContext *ctx, u8 hud_slot) {
    EnbGifStreamCursor *cursor = ctx->gif_cursor;

    if (hud_flags[hud_slot] != 0U) {
        return;
    }

    if (hud_slot == 0U) {
        EnbSceneSlotRecord *rec_a = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 3);
        EnbSceneSlotRecord *rec_b;

        EnbGsTex_UploadImageAndClut(cursor, &rec_a->slot_bytes[0x08], 1U);
        rec_b = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 4);
        EnbGsTex_UploadImageAndClut(cursor, &rec_b->slot_bytes[0x08], 1U);
    } else if (hud_slot == 1U) {
        EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 12);
        EnbGsTex_UploadImageAndClut(cursor, &rec->slot_bytes[0x08], 1U);
    }

    hud_flags[hud_slot] = 1U;
}
