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
#include "menu/vmd_debug_tweaker.h"
#include "render/vmd_ctrl_core.h"
#include <stddef.h>
#include <string.h>

static void enb_vmd_set_vu1_tex_range_a(EnbVmdVu1Layout *vu1, u32 tail_addr, u32 end_addr) {
    vu1->vu1_tex_addr = 0xECU;
    vu1->vu1_tex_alt1_addr = 0xF1U;
    vu1->vu1_tex_alt2_addr = 0xFBU;
    vu1->vu1_tex_alt3_addr = 0x105U;
    vu1->vu1_tex_extra_addr = 0x10FU;
    vu1->vu1_tail_addr = tail_addr;
    vu1->vu1_end_addr = end_addr;
}

static void enb_vmd_set_vu1_tex_range_b(EnbVmdVu1Layout *vu1) {
    vu1->vu1_tex_addr = 0x110U;
    vu1->vu1_tex_alt1_addr = 0x115U;
    vu1->vu1_tex_alt2_addr = 0x11FU;
    vu1->vu1_tex_alt3_addr = 0x129U;
    vu1->vu1_tex_extra_addr = 0x133U;
    vu1->vu1_end_addr = 0x137U;
}

static void enb_vmd_set_vu1_tex_range_c(EnbVmdVu1Layout *vu1) {
    vu1->vu1_tex_addr = 0xAAU;
    vu1->vu1_tex_alt1_addr = 0xAFU;
    vu1->vu1_tex_alt2_addr = 0xB9U;
    vu1->vu1_tex_alt3_addr = 0xC3U;
    vu1->vu1_tex_extra_addr = 0xCDU;
    vu1->vu1_end_addr = 0xD1U;
}

static void enb_vmd_transform_mat44_vec4(EnbVec4f *vec, const EnbMat44 *mat) {
    f32 x = vec->x;
    f32 y = vec->y;
    f32 z = vec->z;
    f32 w = vec->w;

    vec->x = mat->m[0][0] * x + mat->m[1][0] * y + mat->m[2][0] * z + mat->m[3][0] * w;
    vec->y = mat->m[0][1] * x + mat->m[1][1] * y + mat->m[2][1] * z + mat->m[3][1] * w;
    vec->z = mat->m[0][2] * x + mat->m[1][2] * y + mat->m[2][2] * z + mat->m[3][2] * w;
    vec->w = mat->m[0][3] * x + mat->m[1][3] * y + mat->m[2][3] * z + mat->m[3][3] * w;
}

s32 EnbVmd_BuildGifPacketDryRun(void *obj, void *model_pos, void *render_opts, s32 max_bytes) {
    EnbVmdCtrlObject *ctrl = obj;
    EnbVmdData *vmd_data = model_pos;
    EnbVmdHeader *hdr;
    u32 pass_bits = 1U;
    u32 magic;
    s32 buf_size = max_bytes;
    u32 pkt_scope = 0U;
    u32 aligned_size;

    if (gEnbVmd_DebugMenuInitFlag == 0) {
        u32 menu_scope = 0U;
        EnbTweakerFolder *model_folder;

        EnbMemTracker_TagPtr(&menu_scope, kEnbStr_VmdDbg_FolderModelDraw);
        model_folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, kEnbStr_VmdDbg_FolderModelDraw);
        EnbMenu_VmdTweaker_Build(ctrl, model_folder);
        gEnbVmd_DebugMenuInitFlag = 1;
        EnbMemTracker_DetachScope(&menu_scope, -1);
    }

    if (EnbVmd_IsValidModelMagic(vmd_data->header) == 0U) {
        return 0;
    }

    if (ctrl->owned_bones != 0U) {
        EnbMemoryArena_Delete(ctrl->bone_matrices);
        ctrl->owned_bones = 0U;
    }
    ctrl->bone_matrices = NULL;
    ctrl->bone_count = 0;

    if (ctrl->owned_mesh_packets != 0U) {
        CRT____destroy_new_array3(
            ctrl->mesh_packets,
            EnbVmdMeshPacket_DestroyElem,
            EnbMi3Obj_DeleteThunk,
            0);
        ctrl->owned_mesh_packets = 0U;
    }
    ctrl->mesh_packets = NULL;
    EnbOwnedMemBuf_Clear(&ctrl->scratch_buf_38);
    ctrl->mesh_packet_count = 0;

    ctrl->vtable->reset_state(ctrl);

    if (buf_size < 0) {
        buf_size = ctrl->vtable->calc_packet_size(ctrl, vmd_data, render_opts, 0x80000);
    }

    hdr = vmd_data->header;
    magic = hdr->model_magic;
    if (magic == 0x9705U) {
        enb_vmd_set_vu1_tex_range_a(&ctrl->vu1, 0x10FU, 0x113U);
        pass_bits = 0x8002U;
    } else if (magic == 0x9997A5U) {
        pass_bits = 0x8002U;
    } else if (magic == 0x997A5U) {
        ctrl->vu1.vu1_tex_addr = 0x110U;
        ctrl->vu1.vu1_tex_alt1_addr = 0x114U;
        ctrl->vu1.vu1_tex_alt2_addr = 0x122U;
        ctrl->vu1.vu1_end_addr = 0x12DU;
        pass_bits = 0x8002U;
    } else if (magic == 0x60097A5U || magic == 0x97A5U) {
        pass_bits = 1U;
    } else if (magic == 0x5U) {
        enb_vmd_set_vu1_tex_range_a(&ctrl->vu1, 0x10FU, 0x113U);
        pass_bits = 0x2001U;
    }

    hdr = vmd_data->header;
    if (hdr->model_magic_ptr != NULL && hdr->model_magic != 0x5U) {
        u32 sub_mode = *hdr->model_magic_ptr;
        switch (sub_mode) {
            case 1U:
                pass_bits = 0xA002U;
                if (hdr->model_magic == 0x97A5U) {
                    enb_vmd_set_vu1_tex_range_a(&ctrl->vu1, 0x10FU, 0x113U);
                    pass_bits = 0x2001U;
                } else if (hdr->model_magic == 0x9705U) {
                    enb_vmd_set_vu1_tex_range_a(&ctrl->vu1, 0x10FU, 0x113U);
                } else if (hdr->model_magic == 0x997A5U) {
                    enb_vmd_set_vu1_tex_range_a(&ctrl->vu1, 0x10EU, 0x118U);
                    ctrl->vu1.vu1_tex_extra_addr = 0x10EU;
                    pass_bits |= 0x4000U;
                }
                break;
            case 2U:
                pass_bits = 0xA002U;
                if (hdr->model_magic == 0x97A5U) {
                    enb_vmd_set_vu1_tex_range_b(&ctrl->vu1);
                    pass_bits = 0x2001U;
                } else if (hdr->model_magic == 0x9705U) {
                    enb_vmd_set_vu1_tex_range_b(&ctrl->vu1);
                } else if (hdr->model_magic == 0x9997A5U) {
                    enb_vmd_set_vu1_tex_range_b(&ctrl->vu1);
                    ctrl->vu1.vu1_tail_addr = 0x13DU;
                    ctrl->vu1.vu1_end_addr = 0x147U;
                    pass_bits |= 0x4000U;
                }
                break;
            case 3U:
                ctrl->vu1.vu1_tex_addr = 0xAAU;
                ctrl->vu1.vu1_tex_alt1_addr = 0xAFU;
                ctrl->vu1.vu1_tex_alt2_addr = 0xB9U;
                ctrl->vu1.vu1_tex_alt3_addr = 0xC3U;
                ctrl->vu1.vu1_tex_extra_addr = 0xCDU;
                ctrl->vu1.vu1_tail_addr = 0xCDU;
                ctrl->vu1.vu1_end_addr = 0xD7U;
                ctrl->vu1.vu1_fog_light_addr = 0x3EU;
                ctrl->vu1.addr_28 = 0xFAU;
                pass_bits = 0x2001U;
                break;
            case 6U:
                if (ctrl->pass_mode == 0xFU) {
                    enb_vmd_set_vu1_tex_range_b(&ctrl->vu1);
                    pass_bits = 0x2001U;
                } else {
                    char path_buf[0x100];
                    EnbName32 water_name;
                    s32 max_len = 0xB;
                    const s32 *clamped_len;
                    const char *stem;
                    void *extra_raw = hdr->model_magic_ptr;
                    const EnbVmdModelExtra *extra = extra_raw;

                    pass_bits = 1U;
                    stem = EnbPath_GetFileName(EnbPathStatic_Format(path_buf, 0, extra->model_path));
                    EnbName32_FormatArg(&water_name, stem);
                    clamped_len = EnbMath_MinS32Ptr(&kEnbVmd_MaxWaterNameLen, &max_len);
                    water_name.text[*clamped_len] = '\0';
                    if (strcmp(water_name.text, kEnbStr_o_119_water) == 0) {
                        pass_bits = 0x10A002U;
                    }
                    ctrl->vu1.vu1_tex_addr = 0x8EU;
                    ctrl->vu1.vu1_tex_alt1_addr = 0x93U;
                    ctrl->vu1.vu1_tex_alt2_addr = 0x9DU;
                    ctrl->vu1.vu1_tex_alt3_addr = 0xA6U;
                    ctrl->vu1.vu1_tex_extra_addr = 0xB0U;
                    ctrl->vu1.vu1_end_addr = 0xB6U;
                    ctrl->vu1.addr_00 = 0x40U;
                    ctrl->vu1.vu1_fog_light_addr = 0x17U;
                }
                break;
            case 7U:
                enb_vmd_set_vu1_tex_range_c(&ctrl->vu1);
                pass_bits = 1U;
                break;
            case 8U:
                enb_vmd_set_vu1_tex_range_c(&ctrl->vu1);
                pass_bits = 1U;
                break;
            case 9U:
                enb_vmd_set_vu1_tex_range_a(&ctrl->vu1, 0x10FU, 0x113U);
                pass_bits = 1U;
                break;
            case 10U:
                ctrl->vu1.vu1_tex_addr = 0xAAU;
                ctrl->vu1.vu1_tex_alt1_addr = 0xAFU;
                ctrl->vu1.vu1_tex_alt2_addr = 0xB9U;
                ctrl->vu1.vu1_tex_alt3_addr = 0xC3U;
                ctrl->vu1.vu1_tex_extra_addr = 0xCDU;
                ctrl->vu1.vu1_tail_addr = 0xCDU;
                ctrl->vu1.vu1_end_addr = 0xD7U;
                ctrl->vu1.addr_28 = 0xFAU;
                pass_bits = 1U;
                break;
            default:
                break;
        }
    }

    ctrl->vmd_data = vmd_data;
    ctrl->render_opts_arg = render_opts;
    ctrl->render_flags |= pass_bits;

    EnbMemTracker_TagPtr(&pkt_scope, kEnbStr_VmdPresetPacket);
    EnbOwnedMemBuf_ReallocFormatted(&ctrl->scratch_buf_38, buf_size, kEnbStr_VmdPacketBuffer);

    aligned_size = (ctrl->scratch_buf_38.size >> 4) << 4;
    ctrl->packet_cursor.base_ptr = ctrl->scratch_buf_38.data;
    ctrl->packet_cursor.write_ptr = ctrl->scratch_buf_38.data;
    ctrl->packet_cursor.limit_ptr = EnbPtr_AdvanceBytes(ctrl->scratch_buf_38.data, (s32)aligned_size);

    ctrl->vtable->init_mesh_masks(ctrl, &ctrl->packet_cursor);
    ctrl->vtable->build_mesh_mask(ctrl, &ctrl->packet_cursor);
    ctrl->vtable->collect_render_masks(ctrl, &ctrl->packet_cursor);
    ctrl->vtable->emit_all_batches(ctrl, &ctrl->packet_cursor);

    EnbMemTracker_DetachScope(&pkt_scope, -1);
    ctrl->dirty_10c = 0U;
    return 1;
}

s32 EnbVmd_CalcPacketSizeForCtrl(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts) {
    EnbHeapScopeGuard heap_guard;
    const u64 *base_q;
    s32 diff_bytes;
    s32 qwords;

    EnbHeapScopeGuard_Init(&heap_guard, 4, 1);
    if (EnbVmd_BuildGifPacketDryRun(ctrl, model_pos, render_opts, 0x80000) == 0) {
        EnbHeapScopeGuard_Destroy(&heap_guard, -1);
        return 0;
    }

    base_q = ctrl->packet_cursor.base_ptr;
    diff_bytes = (s32)((ctrl->packet_cursor.write_ptr - base_q) * (ptrdiff_t)sizeof(u64));
    qwords = (diff_bytes >= 0) ? (diff_bytes >> 4) : ((diff_bytes + 15) >> 4);
    EnbHeapScopeGuard_Destroy(&heap_guard, -1);
    return qwords << 4;
}

s32 EnbVmdTempObject_CalcPacketSize(void *unused_obj, void *model_pos, void *render_opts) {
    EnbHeapScopeGuard outer_guard;
    EnbHeapScopeGuard inner_guard;
    EnbVmdCtrlObject dry_obj;
    s32 result_bytes = 0;
    const void *dry_vtable = &kEnbVmdTempObject_Vtable;
    const void *mesh_vt = &kEnbPrintOwnedBufSub_Vtable;

    (void)unused_obj;
    EnbHeapScopeGuard_Init(&outer_guard, 4, 1);

    CRT__memset(&dry_obj, 0, sizeof(dry_obj));
    dry_obj.vtable = dry_vtable;
    dry_obj.scratch_buf_38.vtable = mesh_vt;
    EnbVmd_InitDefaultRenderOpts(&dry_obj.vu1);
    dry_obj.dry_run_flag = 1U;
    dry_obj.vtable->reset_state(&dry_obj);

    EnbHeapScopeGuard_Init(&inner_guard, 4, 1);
    if (EnbVmd_BuildGifPacketDryRun(&dry_obj, model_pos, render_opts, 0x80000) != 0) {
        const u64 *base_q = dry_obj.packet_cursor.base_ptr;
        s32 diff_bytes = (s32)((dry_obj.packet_cursor.write_ptr - base_q) * (ptrdiff_t)sizeof(u64));
        s32 qwords = (diff_bytes >= 0) ? (diff_bytes >> 4) : ((diff_bytes + 15) >> 4);
        result_bytes = qwords << 4;
    }
    EnbHeapScopeGuard_Destroy(&inner_guard, -1);

    EnbVmdMeshPktList_Destroy(&dry_obj.mesh_packets, -1);
    EnbPrintOwnedBufSub_Destroy(&dry_obj.scratch_buf_38, -1);
    EnbVmdMeshPktArray_Destroy(&dry_obj.bone_matrices, -1);
    EnbMi3Obj_BaseDestroy(&dry_obj, 0);

    EnbHeapScopeGuard_Destroy(&outer_guard, -1);
    return result_bytes;
}

s32 EnbVmd_DryRunWithOptions(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts, s32 max_bytes) {
    (void)max_bytes;
    return EnbVmd_BuildGifPacketDryRun(ctrl, model_pos, render_opts, -1);
}

void *EnbVmdCtrl_CleanupOwned(EnbVmdCtrlObject *ctrl) {
    if (ctrl->owned_bones != 0U) {
        EnbMemoryArena_Delete(ctrl->bone_matrices);
        ctrl->owned_bones = 0U;
    }
    ctrl->bone_matrices = NULL;
    ctrl->bone_count = 0;

    if (ctrl->owned_mesh_packets != 0U) {
        CRT____destroy_new_array3(
            ctrl->mesh_packets,
            EnbVmdMeshPacket_DestroyElem,
            EnbMi3Obj_DeleteThunk,
            0);
        ctrl->owned_mesh_packets = 0U;
    }
    ctrl->mesh_packets = NULL;
    EnbOwnedMemBuf_Clear(&ctrl->scratch_buf_38);
    ctrl->mesh_packet_count = 0;

    ctrl->vtable->reset_state(ctrl);
    return ctrl;
}

void EnbVmdTempObject_ResetState(void *self) {
    EnbVmdCtrlObject *ctrl = self;

    ctrl->vmd_data = NULL;
    ctrl->render_opts_arg = NULL;
    ctrl->render_flags = 0U;
}

void EnbVmd_EmitTintColorVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat) {
    if (mat->alpha_ptr != NULL) {
        out_vec->y = *mat->alpha_ptr;
    } else {
        out_vec->y = 0.0f;
    }

    out_vec->z = gEnbVmd_Aa1NormalClip;
    out_vec->w = gEnbVmd_Aa1VertexClip;
    out_vec->x = gEnbVmd_TintColorScale;

    if (mat->fade_disable_flag == 0U) {
        if (gEnbVmd_Aa1Mode == 2) {
            out_vec->x = gEnbVmd_TintColorScale;
        } else if (gEnbVmd_Aa1Mode == 1) {
            out_vec->x = EnbBits_S32ToF32(kEnbVmd_TintConstOne);
        } else if (mat->blend_data != NULL) {
            out_vec->x = mat->blend_data->fade_scale;
        } else {
            out_vec->x = gEnbVmd_TintColorScale;
        }
    }
}

void EnbVmd_EmitAlphaFadeVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat) {
    EnbMaterialBlendData *blend_data = mat->blend_data;

    if (blend_data != NULL && blend_data->active_flag == 1) {
        out_vec->x = (blend_data->fade_count > 0)
            ? EnbBits_S32ToF32(kEnbVmd_FadeConstOne)
            : EnbBits_S32ToF32(kEnbVmd_FadeConstZero);
        out_vec->y = EnbBits_S32ToF32(kEnbVmd_FadeConst65535);
        out_vec->z = 0.0f;
        out_vec->w = 1.0f;
        return;
    }

    if (blend_data == NULL) {
        out_vec->x = 0.0f;
        out_vec->y = EnbBits_S32ToF32(kEnbVmd_FadeConstZero);
        out_vec->z = 0.0f;
        out_vec->w = 0.0f;
        return;
    }

    if (gEnbVmd_FogOverrideFlag != 0U) {
        f32 scale_w = ((f32)gEnbVmd_FogOverrideCount / 100.0f) * kEnbVmd_AlphaClampScale;
        f32 scale_z = -((f32)gEnbVmd_FresnelStrength / 10.0f) * scale_w;

        out_vec->x = 0.0f;
        out_vec->y = (gEnbVmd_FogOverrideCount > 0)
            ? EnbBits_S32ToF32(kEnbVmd_FadeConstOne)
            : EnbBits_S32ToF32(kEnbVmd_FadeConstZero);
        out_vec->z = scale_z;
        out_vec->w = scale_w;
    } else {
        s32 blend_alpha_i = 0;
        f32 fade_bits = (blend_data->fade_count > 0)
            ? EnbBits_S32ToF32(kEnbVmd_FadeConstOne)
            : EnbBits_S32ToF32(kEnbVmd_FadeConstZero);
        f32 scale_w = ((f32)blend_data->fade_count / 100.0f) * kEnbVmd_AlphaClampScale;
        f32 scale_z;

        CRT__memcpy(&blend_alpha_i, blend_data->reserved_00, sizeof(blend_alpha_i));
        scale_z = -((f32)blend_alpha_i / 10.0f) * scale_w;
        out_vec->x = fade_bits;
        out_vec->y = fade_bits;
        out_vec->z = scale_z;
        out_vec->w = scale_w;
    }
}

void EnbVmd_EmitSpecularColorVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat) {
    f32 spec_x = 0.0f;
    u8 gs_mode_byte = (u8)((mat->gs_alpha_64 >> 32) & 0xFFU);

    CRT__memcpy(&spec_x, mat->reserved_00, sizeof(spec_x));
    out_vec->x = spec_x;

    if (gEnbVmd_EnableSpecLighting > 0) {
        if (mat->fade_factor_10 <= 0.0f) {
            out_vec->y = gEnbVmd_EnvAlphaBias;
        } else {
            out_vec->y = EnbBits_S32ToF32(kEnbVmd_SpecConstNegOne);
        }
    } else {
        out_vec->y = gEnbVmd_EnvAlphaBias;
    }

    out_vec->z = (mat->reserved_29[1] != 0U) ? 1.0f : 0.0f;

    if (gs_mode_byte < 0xFAU) {
        out_vec->w = (f32)mat->blend_alpha_byte / 100.0f;
    } else {
        out_vec->w = (f32)mat->blend_alpha_byte / 100.0f;
    }
}

void EnbVmd_EmitFresnelParamsVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat) {
    out_vec->x = -mat->spec_weight_1c;
    out_vec->y = 2.0f * mat->spec_weight_1c;
    out_vec->z = 1.0f - mat->spec_weight_1c;
    out_vec->w = mat->fade_factor_0c * mat->fade_factor_10;
}

void EnbVmd_TransformScreenFadeVector(EnbVec4f *out_vec, const EnbRenderContext *render_ctx, const EnbVmdData *vmd_data) {
    EnbMat44 mat_proj;
    EnbMat44 mat_view;
    EnbVec4f pos_vec;
    EnbVec3f scaled_center;

    mat_proj = render_ctx->proj_matrix;
    mat_view = render_ctx->view_matrix;

    pos_vec.w = 1.0f;
    EnbVmd_ScalePackedVec3i(vmd_data, &scaled_center, vmd_data->header->mesh_meta);
    pos_vec.x = scaled_center.x;
    pos_vec.y = scaled_center.y;
    pos_vec.z = scaled_center.z;

    enb_vmd_transform_mat44_vec4(&pos_vec, &mat_view);
    enb_vmd_transform_mat44_vec4(&pos_vec, &mat_proj);

    out_vec->x = 0.0f;
    out_vec->y = 0.0f;
    out_vec->z = 0.0f;
    out_vec->w = 0.0f;

    if (pos_vec.z >= 2.0f) {
        out_vec->z = 1.0f;
    } else if (pos_vec.z <= 1.0f) {
        out_vec->z = 0.0f;
    } else {
        out_vec->z = pos_vec.z - 1.0f;
    }
    out_vec->w = -out_vec->z;
}

void EnbVmd_InitDefaultRenderOpts(void *opts_out) {
    EnbVmdVu1Layout *vu1 = opts_out;

    vu1->addr_00 = 0xCU;
    vu1->addr_04 = 0x2CU;
    vu1->addr_08 = 0x2DU;
    vu1->addr_0c = 0x2EU;
    vu1->addr_10 = 0x1DU;
    vu1->addr_14 = 0x27U;
    vu1->addr_1c = 0x1EU;
    vu1->addr_18 = 0x28U;
    vu1->addr_20 = 0x2AU;
    vu1->addr_24 = 0x26U;
    vu1->vu1_fog_mat_addr = 0x22U;
    vu1->vu1_fog_near_addr = 0x21U;
    vu1->vu1_fog_color_addr = 0x20U;
    vu1->addr_28 = 0x14U;
    vu1->vu1_fog_flags_addr = 0x1CU;
    vu1->vu1_env_vecs_addr = 0x50U;
    vu1->addr_48 = 0x51U;
    vu1->addr_40 = 0x52U;
    vu1->vu1_fog_far_addr = 0x56U;
    vu1->vu1_fog_light_addr = 0x57U;
    vu1->addr_54 = 0x58U;
    vu1->vu1_fog_proj_addr = 0x59U;
    vu1->vu1_material_addr = 0x2FU;
    vu1->addr_5c = 0x2FU;
    vu1->addr_60 = 0x32U;
    vu1->addr_64 = 0x32U;
    vu1->addr_68 = 0x36U;
    vu1->addr_6c = 0x3AU;
    vu1->addr_70 = 0x3FU;
    vu1->addr_74 = 0x40U;
    vu1->addr_78 = 0x60U;
    vu1->addr_7c = 0x60U;
    vu1->addr_80 = 0U;
    vu1->addr_84 = 1U;
    vu1->addr_88 = 2U;
    vu1->vu1_tex_addr = 0x142U;
    vu1->vu1_tex_alt1_addr = 0x146U;
    vu1->vu1_tex_alt2_addr = 0x154U;
    vu1->vu1_end_addr = 0x15FU;
    vu1->vu1_stride_words = vu1->addr_70 - vu1->vu1_material_addr;
}

void EnbVmd_ResolveHudTexOverrides(const EnbVmdTexQueue *tex_queue, EnbGifStreamCursor *cursor) {
    u32 saw_group[16];
    s32 i;
    u64 *qptr;

    CRT__memset(saw_group, 0, sizeof(saw_group));

    for (i = 0; i < tex_queue->count; i++) {
        EnbVmdQueuedTexEntry *entry = gEnbVmd_QueuedTexEntries[i];
        EnbVmdTexGroupRef *group_ref = entry->tex_group_ref;

        if (group_ref != NULL) {
            u32 group_id = *group_ref->group_id_ptr;

            if (group_id >= 16U && gEnbVmd_AssertTexGroupOverflow != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_Vmd_cpp,
                    0xB1,
                    kEnbStr_VmdTexGroupIdTooLarge);
                gEnbVmd_AssertTexGroupOverflow = (keep != 0) ? 1U : 0U;
            }

            if (i == 0) {
                saw_group[group_id] = 1U;
            } else if (saw_group[group_id] == 0U) {
                if (gEnbVmd_AssertTexGroupSplit != 0U) {
                    s32 keep = EnbDebug_AssertPrompt(
                        kEnbStr_EN3_Vmd_cpp,
                        0xBE,
                        kEnbStr_VmdTexGroupSplitFmt,
                        entry->name);
                    gEnbVmd_AssertTexGroupSplit = (keep != 0) ? 1U : 0U;
                }
            } else {
                saw_group[group_id] = 1U;
            }
        }

        if (strcmp(entry->name, gEnbVmd_HudTexName_Monitor) == 0) {
            CRT__memcpy(&entry->tex_desc.tex0, &kEnbVmd_HudTex0_Monitor, 8);
        } else if (strcmp(entry->name, gEnbVmd_HudTexName_Heart) == 0) {
            CRT__memcpy(&entry->tex_desc.tex0, &kEnbVmd_HudTex0_Heart, 8);
        } else if (strcmp(entry->name, gEnbVmd_HudTexName_Battery) == 0) {
            CRT__memcpy(&entry->tex_desc.tex0, &kEnbVmd_HudTex0_Battery, 8);
        } else if (strcmp(entry->name, gEnbVmd_HudTexName_Flash) == 0) {
            CRT__memcpy(&entry->tex_desc.tex0, &kEnbVmd_HudTex0_Flash, 8);
        } else if (strcmp(entry->name, gEnbVmd_HudTexName_EventSfx) == 0) {
            CRT__memcpy(&entry->tex_desc.tex0, &kEnbVmd_HudTex0_EventSfx, 8);
        } else {
            EnbGsTex_UploadImageAndClut(cursor, &entry->tex_desc, 1U);
        }
    }

    qptr = cursor->write_ptr;
    qptr[0] = 0x60000000ULL;
    qptr[1] = 0ULL;
    cursor->write_ptr = qptr + 2;
}

void *EnbVmdDmaMode_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL) {
        gEnbVmd_ActiveDmaModePtr = NULL;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}
