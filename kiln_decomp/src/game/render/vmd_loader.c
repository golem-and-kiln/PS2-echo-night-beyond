/* VMD model header relocation, bind-pose matrix construction, and magic validation. */

#include "render/vmd_loader.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void *enb_vmd_unconst_ptr(const void *ptr) {
    union {
        const void *ro;
        void *rw;
    } cvt;

    cvt.ro = ptr;
    return cvt.rw;
}

static void *enb_vmd_reloc_slot(void *slot_raw, const void *base_ptr) {
    void **field_ptr = slot_raw;
    union {
        void *ptr;
        s32 offset;
    } cvt;

    cvt.ptr = *field_ptr;
    if (cvt.offset != 0) {
        *field_ptr = EnbPtr_AdvanceBytes(enb_vmd_unconst_ptr(base_ptr), cvt.offset);
    }
    return *field_ptr;
}

static f32 enb_vmd_wrap_angle_pi(f32 angle) {
    f32 q = (f32)(s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * q);

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static void enb_vmd_mul_mat44(EnbMat44 *dst, const EnbMat44 *a, const EnbMat44 *b) {
    s32 col;
    s32 row;

    for (col = 0; col < 4; col++) {
        f32 b0 = b->m[col][0];
        f32 b1 = b->m[col][1];
        f32 b2 = b->m[col][2];
        f32 b3 = b->m[col][3];

        for (row = 0; row < 4; row++) {
            dst->m[col][row] =
                (a->m[0][row] * b0) +
                (a->m[1][row] * b1) +
                (a->m[2][row] * b2) +
                (a->m[3][row] * b3);
        }
    }
}

static void enb_vmd_reloc_mesh_child(
    void *slot_raw,
    const void *base_ptr,
    EnbVmdRawMeshNode *child) {
    if (child == NULL) {
        return;
    }

    if (child->bounds_ptr != NULL) {
        EnbVmd_RelocateOffsetC(&child->bounds_ptr, base_ptr);
    }
    if (child->prim_head != NULL) {
        EnbVmd_RelocateOffsetB(&child->prim_head, base_ptr);
    }
    if (child->child_0c != NULL) {
        void *field_raw = &child->child_0c;
        EnbVmd_RelocateOffsetA(field_raw, base_ptr);
    }
    if (child->child_08 != NULL) {
        void *field_raw = &child->child_08;
        EnbVmd_RelocateOffsetA(field_raw, base_ptr);
    }
    if (child->child_08 != NULL) {
        EnbVmd_RelocateMeshNode(slot_raw, base_ptr, child->child_08);
    }
    if (child->child_0c != NULL) {
        EnbVmd_RelocateMeshNode(slot_raw, base_ptr, child->child_0c);
    }
}

static void enb_vmd_warn_missing_slot(
    u32 *warn_table,
    const u32 *fmt_table,
    const char *model_name) {
    void *flag_raw = warn_table;
    u8 *warn_flag = flag_raw;

    if (*warn_flag != 0U) {
        const void *fmt_raw = fmt_table;
        const char *fmt_str = fmt_raw;
        s32 keep = EnbDebug_AssertPrompt(
            kEnbStr_EN3_VmdFile_cpp,
            ENB_VMD_ASSERT_LINE,
            fmt_str,
            model_name + ENB_VMD_ASSERT_LINE);
        *warn_flag = (((u32)keep & 0xFFU) == 1U) ? 1U : 0U;
    }
}

/* 0x001CB030 */
f32 EnbVmd_GetMeshDepthOffset(const void *vmd_data, s16 bone_idx) {
    const EnbVmdModelRef *ref = vmd_data;

    return (f32)bone_idx * ref->inv_scale;
}

/* 0x001CB050 */
void EnbVmd_ScalePackedVec3i(const void *vmd_data, EnbVec3f *out_vec, const s16 *packed_vec) {
    const EnbVmdModelRef *ref = vmd_data;
    f32 scale = ref->inv_scale;

    out_vec->x = (f32)packed_vec[0] * scale;
    out_vec->y = (f32)packed_vec[1] * scale;
    out_vec->z = (f32)packed_vec[2] * scale;
}

/* 0x001CB0A0 */
void EnbVmd_BuildBoneMatrix(void *out_mat, const void *bone_data, const EnbMat44 *ident) {
    EnbMat44 *dst = out_mat;
    const EnbVmdRawMatNode *bone = bone_data;
    EnbMat44 unit_mat;
    EnbMat44 combined;
    EnbMat44 tmp_copy;
    f32 rx;
    f32 ry;
    f32 rz;
    s32 i;

    sceVu0UnitMatrix(&unit_mat);
    rx = enb_vmd_wrap_angle_pi(bone->rot_x);
    sceVu0RotMatrixX(dst, &unit_mat, rx);
    rz = enb_vmd_wrap_angle_pi(bone->rot_z);
    sceVu0RotMatrixZ(dst, dst, rz);
    ry = enb_vmd_wrap_angle_pi(bone->rot_y);
    sceVu0RotMatrixY(dst, dst, ry);

    for (i = 0; i < 3; i++) {
        dst->m[0][i] *= bone->scale.x;
        dst->m[1][i] *= bone->scale.y;
        dst->m[2][i] *= bone->scale.z;
    }

    dst->m[3][0] = bone->pos.x;
    dst->m[3][1] = bone->pos.y;
    dst->m[3][2] = bone->pos.z;
    dst->m[3][3] = 1.0f;

    enb_vmd_mul_mat44(&combined, ident, dst);
    sceVu0CopyMatrix(&tmp_copy, &combined);
    sceVu0CopyMatrix(dst, &tmp_copy);
}

/* 0x001CB3C0 */
void EnbModelRef_UpdateBindMatrices(void *slot_raw, EnbMat44 *mats, s32 count, void *param) {
    const EnbVmdModelRef *ref = slot_raw;
    const EnbVmdRawFileHeader *hdr = ref->header;
    s32 hdr_count;
    s32 n;
    s32 i;

    if (EnbVmd_IsValidModelMagic(hdr) == 0U) {
        return;
    }

    hdr_count = (s32)hdr->material_count;
    n = *EnbMath_MinS32Ptr(&hdr_count, &count);

    for (i = 0; i < n; i++) {
        const EnbVmdRawMatNode *node = &hdr->materials[i];
        const EnbMat44 *parent_mat = (node->parent_idx < 0) ? param : &mats[node->parent_idx];

        EnbVmd_BuildBoneMatrix(&mats[i], node, parent_mat);
    }
}

/* 0x001CB4F0 */
s32 EnbModelRef_Load(void *slot_raw, void *res_data) {
    EnbVmdModelRef *ref = slot_raw;
    const EnbVmdRawFileHeader *hdr = res_data;

    ref->header = res_data;
    if (EnbVmd_RelocateHeader(slot_raw, res_data) == 0U) {
        return 0;
    }

    ref->inv_scale = 1.0f / hdr->unit_scale;
    return 1;
}

/* 0x001CB560 */
s32 EnbVmd_RelocateMeshNode(void *slot_raw, const void *base_ptr, void *node_raw) {
    EnbVmdRawMeshNode *node = node_raw;

    enb_vmd_reloc_slot(&node->bounds_ptr, base_ptr);
    enb_vmd_reloc_slot(&node->prim_head, base_ptr);
    enb_vmd_reloc_slot(&node->child_0c, base_ptr);
    enb_vmd_reloc_slot(&node->child_08, base_ptr);

    enb_vmd_reloc_mesh_child(slot_raw, base_ptr, node->child_08);
    enb_vmd_reloc_mesh_child(slot_raw, base_ptr, node->child_0c);
    return 1;
}

/* 0x001CB750 */
void *EnbVmd_RelocateOffsetA(void **field_ptr, const void *base_ptr) {
    return enb_vmd_reloc_slot(field_ptr, base_ptr);
}

/* 0x001CB770 */
void *EnbVmd_RelocateOffsetB(void **field_ptr, const void *base_ptr) {
    return enb_vmd_reloc_slot(field_ptr, base_ptr);
}

/* 0x001CB790 */
void *EnbVmd_RelocateOffsetC(void **field_ptr, const void *base_ptr) {
    return enb_vmd_reloc_slot(field_ptr, base_ptr);
}

/* 0x001CB7B0 */
u8 EnbVmd_RelocateHeader(void *slot_raw, void *vmd_data) {
    const EnbVmdModelRef *ref = slot_raw;
    EnbVmdRawFileHeader *hdr = vmd_data;
    s32 next_id = 1;
    s32 i;

    if (EnbVmd_IsValidModelMagic(hdr) == 0U) {
        return 0U;
    }

    enb_vmd_reloc_slot(&hdr->model_name, vmd_data);
    enb_vmd_reloc_slot(&hdr->bones, vmd_data);
    enb_vmd_reloc_slot(&hdr->bone_names, vmd_data);
    enb_vmd_reloc_slot(&hdr->materials, vmd_data);
    enb_vmd_reloc_slot(&hdr->tex_entries, vmd_data);
    enb_vmd_reloc_slot(&hdr->mesh_meta, vmd_data);
    enb_vmd_reloc_slot(&hdr->extra_slots, vmd_data);
    enb_vmd_reloc_slot(&hdr->meshes, vmd_data);

    for (i = 0; i < (s32)hdr->extra_count; i++) {
        enb_vmd_reloc_slot(&hdr->extra_slots[i].data_ptr, vmd_data);
    }

    for (i = 0; i < (s32)hdr->bone_count; i++) {
        EnbVmdRawBoneSlot *bone = &hdr->bones[i];

        if (enb_vmd_reloc_slot(&bone->tex_name_ptr, vmd_data) == NULL) {
            if (ref->warn_flag != 0U) {
                enb_vmd_warn_missing_slot(kEnbRoData_Table_492, kEnbRoData_Table_2075, hdr->model_name);
            }
            bone->tex_name_ptr = hdr->extra_slots;
        }
        enb_vmd_reloc_slot(&bone->sub_data_ptr, vmd_data);
        enb_vmd_reloc_slot(&bone->blend_params, vmd_data);
        if (enb_vmd_reloc_slot(&bone->shader_id_ptr, vmd_data) != NULL && bone->blend_params != NULL) {
            const f32 *params = bone->blend_params;
            if (params[5] != 0.0f || params[6] != 0.0f || params[7] != 0.0f || params[8] != 0.0f) {
                *bone->shader_id_ptr = next_id;
                next_id += 1;
            }
        }
    }

    for (i = 0; i < (s32)hdr->tex_entry_count; i++) {
        EnbVmdRawTexEntry *tex = &hdr->tex_entries[i];

        enb_vmd_reloc_slot(&tex->sub_data_a, vmd_data);
        enb_vmd_reloc_slot(&tex->sub_data_b, vmd_data);
    }

    for (i = 0; i < (s32)hdr->material_count; i++) {
        EnbVmdRawMatNode *mat = &hdr->materials[i];
        EnbVmdRawPrimNode *prim;
        s32 prim_idx;

        enb_vmd_reloc_slot(&mat->name, vmd_data);
        enb_vmd_reloc_slot(&mat->bounds_3c, vmd_data);
        enb_vmd_reloc_slot(&mat->bounds_4c, vmd_data);
        enb_vmd_reloc_slot(&mat->prim_head, vmd_data);
        enb_vmd_reloc_slot(&mat->mesh_tree, vmd_data);
        enb_vmd_reloc_slot(&mat->param, vmd_data);

        if (mat->mesh_tree != NULL) {
            EnbVmd_RelocateMeshNode(slot_raw, vmd_data, mat->mesh_tree);
        }

        if (mat->prim_count > 0) {
            prim = mat->prim_head;
            for (prim_idx = 0; prim_idx < mat->prim_count; prim_idx++) {
                u32 sub_idx;

                enb_vmd_reloc_slot(&prim->bounds_ptr, vmd_data);
                enb_vmd_reloc_slot(&prim->sub_items, vmd_data);
                enb_vmd_reloc_slot(&prim->uv_data, vmd_data);
                enb_vmd_reloc_slot(&prim->norm_data, vmd_data);
                enb_vmd_reloc_slot(&prim->color_data, vmd_data);
                enb_vmd_reloc_slot(&prim->weight_data, vmd_data);
                enb_vmd_reloc_slot(&prim->extra_data, vmd_data);
                enb_vmd_reloc_slot(&prim->skin_data, vmd_data);
                enb_vmd_reloc_slot(&prim->next, vmd_data);

                if (enb_vmd_reloc_slot(&prim->tex_desc, vmd_data) == NULL && ref->warn_flag != 0U) {
                    enb_vmd_warn_missing_slot(kEnbRoData_Table_493, kEnbRoData_Table_2076, hdr->model_name);
                }
                enb_vmd_reloc_slot(&prim->run_next, vmd_data);

                for (sub_idx = 0U; sub_idx < (u32)prim->sub_count; sub_idx++) {
                    u16 flags = prim->sub_items[sub_idx].flags_06;
                    prim->sub_items[sub_idx].flags_06 =
                        (u16)((flags & 0xE000U) | (((flags & 0x1FFFU) << 2) & 0x1FFFU));
                }

                prim = prim->next;
            }
        }
    }

    return 1U;
}

/* 0x001CBEF0 */
u8 EnbVmd_IsValidModelMagic(const void *vmd_data) {
    const u32 *magic_ptr = vmd_data;
    u32 magic = *magic_ptr;

    if (magic == ENB_VMD_MAGIC_V1 || magic == ENB_VMD_MAGIC_V2 || magic == ENB_VMD_MAGIC_V3) {
        return 1U;
    }
    return 0U;
}
