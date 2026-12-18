/* VMD model materials, parameter overrides, and GS/VIF packet emission. */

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
#include "render/vmd_materials.h"

static void enb_push_gif_qword(EnbGifStreamCursor *cursor, u64 low, u64 high) {
    u64 *wp = cursor->write_ptr;

    wp[0] = low;
    wp[1] = high;
    cursor->write_ptr = wp + 2;
}

static void enb_push_gif_u64(EnbGifStreamCursor *cursor, u64 value) {
    u64 *wp = cursor->write_ptr;

    wp[0] = value;
    cursor->write_ptr = wp + 1;
}

static void enb_push_gif_vec4f(EnbGifStreamCursor *cursor, const EnbVec4f *vec) {
    void *raw_dst = cursor->write_ptr;
    EnbVec4f *dst = raw_dst;

    *dst = *vec;
    cursor->write_ptr += 2;
}

static void enb_emit_vif_or_dma_header(
    EnbGifStreamCursor *cursor,
    u32 qwc,
    u32 vu1_addr,
    u8 use_dma_direct) {
    u64 dma_cnt = 0x10000000ULL | (u64)qwc;
    u32 vif_cmd;

    if (use_dma_direct == 0U) {
        vif_cmd = 0x6C00C000U | ((qwc & 0xFFU) << 16) | (vu1_addr & 0x3FFFU);
    } else {
        vif_cmd = 0x50000000U | (qwc & 0xFFFFU);
    }
    enb_push_gif_qword(cursor, dma_cnt, (u64)vif_cmd << 32);
}

/* 0x001628F0 */
void EnbVmdObject_NoOpSlot(void) {
}

/* 0x00162900 */
void EnbVmdRenderMode_SetDmaTableTag(u8 *out_mode, EnbGifStreamCursor *cursor, s8 mode_idx) {
    u64 addr = (u64)gEnbVmd_DmaMicroprogramTable[(s32)mode_idx];

    enb_push_gif_qword(cursor, (addr << 32) | 0x50000000ULL, 0ULL);
    *out_mode = (u8)mode_idx;
}

/* 0x00162950 */
void EnbVmdObject_GetMaterialMatrixByName(EnbVmdObject *obj, EnbMat44 *out_mat, const char *name) {
    EnbMat44 ident_mat;
    EnbVmdHeader *hdr = obj->vmd_data->header;
    s32 i;

    sceVu0UnitMatrix(&ident_mat);
    for (i = 0; i < hdr->material_count; i++) {
        if (strcmp(hdr->materials[i].name, name) == 0) {
            EnbVmd_BuildBoneMatrix(out_mat, &hdr->materials[i], &ident_mat);
            return;
        }
    }
}

/* 0x00162A20 */
EnbVmdMaterial *EnbVmdObject_FindMaterialByName(EnbVmdObject *obj, const char *name) {
    EnbVmdHeader *hdr = obj->vmd_data->header;
    s32 i;

    for (i = 0; i < hdr->material_count; i++) {
        if (strcmp(hdr->materials[i].name, name) == 0) {
            return &hdr->materials[i];
        }
    }
    return NULL;
}

/* 0x00162AD0 */
void EnbVmdObject_SetMaterialParam(EnbVmdObject *obj, const char *name, u8 mode, f32 value) {
    EnbVmdHeader *hdr = obj->vmd_data->header;
    s32 i;

    for (i = 0; i < hdr->material_count; i++) {
        if (strcmp(hdr->materials[i].name, name) == 0) {
            hdr->materials[i].param->mode = (s32)mode;
            hdr->materials[i].param->value = value;
            return;
        }
    }
}

/* 0x00162BA0 */
void EnbVmdObject_ResetAllMaterialParams(EnbVmdObject *obj, f32 value) {
    EnbVmdHeader *hdr = obj->vmd_data->header;
    s32 i;

    for (i = 0; i < hdr->material_count; i++) {
        hdr->materials[i].param->mode = 0;
        hdr->materials[i].param->value = value;
    }
}

/* 0x00162C00 */
void EnbVmdObject_Render(EnbVmdObject *obj, EnbRenderContext *ctx, void *model_pos, void *render_opts) {
    EnbGifStreamCursor *cursor = ctx->gif_cursor;
    EnbVmdHeader *hdr;
    u32 pass_kind;

    if (obj->vmd_data == NULL) {
        return;
    }
    hdr = obj->vmd_data->header;
    if (hdr->model_magic_ptr != NULL && *hdr->model_magic_ptr == 9U) {
        u64 addr = (u64)gEnbVmd_DmaMicroprogramTable[7];

        enb_push_gif_qword(cursor, (addr << 32) | 0x50000000ULL, 0ULL);
        *gEnbVmd_ActiveDmaModePtr = 7U;
    } else if (gEnbVmd_IgnoreRenderDebugPrompt != 0U) {
        s32 confirm = EnbDebug_AssertPrompt(
            kEnbStr_EN3_Vmd_cpp,
            0x191B,
            /* "%s描画しません" */
            "%s\x95\x60\x89\xe6\x82\xb5\x82\xdc\x82\xb9\x82\xf1",
            hdr->bone_names);
        gEnbVmd_IgnoreRenderDebugPrompt = ((u8)confirm != 0U) ? 1U : 0U;
    }

    if (gEnbVmd_UseBatchPassFlag != 0) {
        s32 i;

        for (i = 0; i < hdr->bone_count; i++) {
            EnbMat44 *dst_mat = obj->bone_matrices[i];
            void *bone_ptr = EnbPtr_AdvanceBytes(hdr->bones, i * 0x40);
            u32 bone_mat_words[18];

            bone_mat_words[0] = (u32)(uptr)dst_mat;
            bone_mat_words[1] = (u32)(uptr)dst_mat;
            bone_mat_words[2] = 0xFFFFFFF0U;
            bone_mat_words[3] = 0U;
            obj->vtable->apply_bone_matrix(obj, bone_mat_words, bone_ptr);
        }
    }

    obj->vtable->select_draw_mode(obj, ctx, model_pos, 2);
    obj->vtable->begin_draw(obj, ctx, ctx->gif_cursor);

    pass_kind = obj->render_flags & 0xFFFU;
    if (pass_kind == ENB_VMD_SUBCLASS_BATCH) {
        EnbVmd_EmitDrawBatches(obj, ctx, model_pos, render_opts, 0);
    } else if (pass_kind == ENB_VMD_SUBCLASS_SPLIT) {
        EnbVmd_EmitSplitBatches(obj, ctx, model_pos, render_opts, 0);
    }

    obj->vtable->end_draw(obj, ctx, ctx->gif_cursor);
}

/* 0x00162E90 */
void EnbVmdObject_SubmitMaterialPacket(
    EnbVmdObject *obj,
    void *unused_ctx,
    EnbGifStreamCursor *cursor,
    void *unused_opts,
    EnbVmdMaterial *mat) {
    u32 qwc = gEnbVmd_MaterialUnpackQwc;
    EnbVec4f scaled_colors[5];
    f32 scale = mat->param->value;
    s32 i;

    (void)unused_ctx;
    (void)unused_opts;
    enb_emit_vif_or_dma_header(cursor, qwc, obj->vu1_material_addr, 0U);

    for (i = 0; i < 5; i++) {
        scaled_colors[i] = gEnbVmd_MaterialTintColors[i];
        scaled_colors[i].w *= scale;
    }

    enb_push_gif_vec4f(cursor, &scaled_colors[0]);

    if (mat->param != NULL) {
        switch (mat->param->mode) {
        case ENB_VMD_MAT_PARAM_COLOR0:
            enb_push_gif_vec4f(cursor, &scaled_colors[1]);
            break;
        case ENB_VMD_MAT_PARAM_COLOR1:
            enb_push_gif_vec4f(cursor, &scaled_colors[0]);
            break;
        case ENB_VMD_MAT_PARAM_COLOR2:
            enb_push_gif_vec4f(cursor, &scaled_colors[4]);
            break;
        case ENB_VMD_MAT_PARAM_COLOR3:
            enb_push_gif_vec4f(cursor, &scaled_colors[2]);
            break;
        default:
            enb_push_gif_vec4f(cursor, &scaled_colors[3]);
            break;
        }
    } else {
        enb_push_gif_vec4f(cursor, &scaled_colors[3]);
    }
}

/* 0x00163050 */
void EnbVmdObject_BindMaterialGsPacket(
    EnbVmdObject *obj,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag) {
    EnbSceneResourceEntry *tex_slot = NULL;
    u32 qwc;

    if (mat->tex_name_ptr != NULL) {
        tex_slot = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *mat->tex_name_ptr, NULL);
    }

    qwc = (tex_slot != NULL) ? 7U : 0U;
    enb_emit_vif_or_dma_header(cursor, qwc + 1U, obj->vu1_tex_addr, prim_flag);
    enb_push_gif_qword(
        cursor,
        (u64)qwc | ((u64)slot_tag << 15) | (0x10000000ULL << 32),
        0x0EULL);

    if (tex_slot != NULL) {
        u64 tex0_val = tex_slot->tex0_reg;

        tex0_val = (tex0_val & ~(0xE1ULL << 56)) | (0x20ULL << 56);
        enb_push_gif_u64(cursor, 0ULL);
        enb_push_gif_u64(cursor, 0x3FULL);
        enb_push_gif_u64(cursor, tex_slot->tex1_or_pal_reg);
        enb_push_gif_u64(cursor, 0x14ULL);
        enb_push_gif_u64(cursor, tex0_val);
        enb_push_gif_u64(cursor, 0x06ULL);
        enb_push_gif_u64(cursor, 0x48ULL);
        enb_push_gif_u64(cursor, 0x42ULL);
        enb_push_gif_u64(cursor, 0x51001ULL);
        enb_push_gif_u64(cursor, 0x47ULL);
        enb_push_gif_u64(cursor, 0ULL);
        enb_push_gif_u64(cursor, 0x4AULL);
        enb_push_gif_u64(cursor, 0x5CULL);
        enb_push_gif_u64(cursor, 0ULL);
    }

    enb_emit_vif_or_dma_header(cursor, 5U, obj->vu1_tex_addr, prim_flag);
    enb_push_gif_qword(
        cursor,
        4ULL | ((u64)slot_tag << 15) | (0x10000000ULL << 32),
        0x0EULL);
    enb_push_gif_u64(cursor, 0x28ULL);
    enb_push_gif_u64(cursor, 0x42ULL);
    enb_push_gif_u64(cursor, 0x51001ULL);
    enb_push_gif_u64(cursor, 0x47ULL);
    enb_push_gif_u64(cursor, 0ULL);
    enb_push_gif_u64(cursor, 0x4AULL);
    enb_push_gif_u64(cursor, 0x0CULL);
    enb_push_gif_u64(cursor, 0ULL);
}

/* 0x00163430 */
void EnbVmdObject_EmitMaterialBlendPacket(
    EnbVmdObject *obj,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat) {
    EnbVec4f spec_vec;
    EnbVec4f tex_flag_vec;
    EnbVec4f fade_vec;
    EnbVec4f tint_vec;
    u32 tex_flag_words[4];

    enb_emit_vif_or_dma_header(cursor, 4U, obj->vu1_blend_addr, 0U);

    spec_vec.x = -mat->spec_weight_1c;
    spec_vec.y = 2.0f * mat->spec_weight_1c;
    spec_vec.z = 1.0f - mat->spec_weight_1c;
    spec_vec.w = mat->fade_factor_0c * mat->fade_factor_10;
    enb_push_gif_vec4f(cursor, &spec_vec);

    if (mat->tex_name_ptr != NULL && strcmp(*mat->tex_name_ptr, kEnbStr_tobira_tm2) == 0) {
        tex_flag_words[0] = 0U;
        tex_flag_words[1] = 0U;
        tex_flag_words[2] = 0U;
        tex_flag_words[3] = 0U;
    } else {
        tex_flag_words[0] = 1U;
        tex_flag_words[1] = 0U;
        tex_flag_words[2] = 0U;
        tex_flag_words[3] = 0U;
    }
    CRT__memcpy(&tex_flag_vec, tex_flag_words, sizeof(tex_flag_vec));
    enb_push_gif_vec4f(cursor, &tex_flag_vec);

    EnbVmd_EmitAlphaFadeVector(&fade_vec, mat);
    enb_push_gif_vec4f(cursor, &fade_vec);

    EnbVmd_EmitTintColorVector(&tint_vec, mat);
    enb_push_gif_vec4f(cursor, &tint_vec);
}
