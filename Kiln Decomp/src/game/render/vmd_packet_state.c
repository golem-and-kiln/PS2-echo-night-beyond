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
#include "render/vmd_ctrl_core.h"
#include "render/vmd_draw_passes.h"
#include "render/vmd_packet_state.h"
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

static void enb_vmd_ensure_arena_init(u32 *dtor_node) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, dtor_node);
        gEnbMemoryArena_Initialized = 1;
    }
}

static void enb_vmd_push_qword(EnbGifStreamCursor *cursor, u64 lo, u64 hi) {
    u64 *qptr = cursor->write_ptr;

    qptr[0] = lo;
    qptr[1] = hi;
    cursor->write_ptr = qptr + 2;
}

static void enb_vmd_push_u64(EnbGifStreamCursor *cursor, u64 val) {
    u64 *uptr = cursor->write_ptr;

    *uptr = val;
    cursor->write_ptr = uptr + 1;
}

static void enb_vmd_push_vif_cnt_hi(EnbGifStreamCursor *cursor, u32 qwc, u32 vif1_word) {
    enb_vmd_push_qword(cursor, 0x10000000ULL | (u64)qwc, ((u64)vif1_word) << 32);
}

static void enb_vmd_push_vif_ref_unpack(
    EnbGifStreamCursor *cursor,
    u32 byte_count,
    u32 guest_addr,
    u32 vu1_slot,
    u32 vif_opcode_flags) {
    u32 qwc = (byte_count + 15U) >> 4;
    u64 lo = 0x30000000ULL | (u64)qwc | (((u64)guest_addr) << 32);
    u64 hi = ((u64)(vif_opcode_flags | vu1_slot)) << 32;

    enb_vmd_push_qword(cursor, lo, hi);
}

static void enb_vmd_format_alloc_tag(char *out_tag, const char *fmt, va_list ap) {
    if (fmt != NULL) {
        CRT__strncpy(out_tag, kEnbStr_Empty, 0x1F);
        out_tag[0x1F] = '\0';
        SCE__vsnprintf(out_tag, 0x20, fmt, ap);
        out_tag[0x1F] = '\0';
    } else {
        out_tag[0] = '\0';
    }
}

static u64 enb_vmd_pack_gs_alpha_simple(const EnbVmdDrawMaterial *mat) {
    u32 lo_byte = (u32)(mat->gs_alpha_64 & 0xFFU);
    u32 a = lo_byte & 0x3U;
    u32 b = (lo_byte >> 2) & 0x3U;
    u32 c = (lo_byte >> 4) & 0x3U;
    u32 d = (lo_byte >> 6) & 0x3U;
    u32 fix = (u32)((((f32)mat->blend_alpha_byte) / 100.0f) * 128.0f);
    u64 packed = (u64)(a | (b << 2) | (c << 4) | (d << 6) | 0x20U);

    return packed | (((u64)fix) << 32);
}

void EnbVmd_EmitPrimVifDma(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, const EnbVmdVifStreamDesc *stream) {
    u32 vert_count = (stream->header_words[0] >> 24) & 0xFFU;
    u32 vu_base = ctrl->vu1.addr_88;
    u32 magic = ctrl->vmd_data->header->model_magic;
    u32 *hdr_dst;
    const u32 *hdr_src;
    u32 i;

    void *hdr_raw = cursor->write_ptr;

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C018000U | ctrl->vu1.addr_80);
    hdr_dst = hdr_raw;
    hdr_src = stream->header_words;
    for (i = 0U; i < 4U; i++) {
        hdr_dst[i] = hdr_src[i];
    }
    cursor->write_ptr += 2;

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C018000U | ctrl->vu1.addr_84);
    enb_vmd_push_qword(
        cursor,
        0x3000000000008000ULL | (u64)vert_count,
        0x412ULL);

    if (magic == 0x5U) {
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000101U);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->header_words[3],
            vu_base,
            0x6D008000U | (vert_count << 16));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000404U);
    } else if (magic == 0x9705U) {
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000103U);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->header_words[3],
            vu_base,
            0x6D008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->uv_addr,
            vu_base + 1U,
            0x65008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->norm_addr,
            vu_base + 2U,
            0x6E00C000U | (vert_count << 16));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000404U);
    } else if (magic == 0x97A5U) {
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000104U);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->header_words[3],
            vu_base,
            0x6D008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count * 3U,
            stream->uv_addr,
            vu_base + 1U,
            0x6A008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->norm_addr,
            vu_base + 2U,
            0x65008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->color_addr,
            vu_base + 3U,
            0x6E00C000U | (vert_count << 16));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000404U);
    } else if (magic == 0x60097A5U) {
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000105U);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->header_words[3],
            vu_base,
            0x6D008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count * 3U,
            stream->uv_addr,
            vu_base + 1U,
            0x6A008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->norm_addr,
            vu_base + 2U,
            0x65008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->color_addr,
            vu_base + 3U,
            0x6E00C000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count * 6U,
            stream->skin_addr,
            vu_base + 4U,
            0x69008000U | (vert_count << 16));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000404U);
    } else if (magic == 0x997A5U) {
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000106U);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->header_words[3],
            vu_base,
            0x6D008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count * 3U,
            stream->uv_addr,
            vu_base + 1U,
            0x6A008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->norm_addr,
            vu_base + 2U,
            0x65008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->color_addr,
            vu_base + 3U,
            0x6E00C000U | (vert_count << 16));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000206U);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->weight_addr,
            vu_base + 4U,
            0x6E008000U | (vert_count << 17));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000404U);
    } else if (magic == 0x9997A5U) {
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x0100010AU);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->header_words[3],
            vu_base,
            0x6D008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count * 3U,
            stream->uv_addr,
            vu_base + 1U,
            0x6A008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->norm_addr,
            vu_base + 2U,
            0x65008000U | (vert_count << 16));
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 2,
            stream->color_addr,
            vu_base + 3U,
            0x6E00C000U | (vert_count << 16));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x0100020AU);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 3,
            stream->weight_addr,
            vu_base + 4U,
            0x6E008000U | (vert_count << 17));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x0100040AU);
        enb_vmd_push_vif_ref_unpack(
            cursor,
            vert_count << 4,
            stream->extra_addr,
            vu_base + 6U,
            0x6E008000U | (vert_count << 18));
        enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x01000404U);
    } else {
        return;
    }

    enb_vmd_push_vif_cnt_hi(cursor, 0U, 0x17000000U);
    enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
}

void EnbVmd_EmitMeshSortPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdMesh *mesh, EnbVmdMeshPacket *mesh_pkt) {
    EnbSceneResourceDatabase *tex_bank = ctrl->render_opts_arg;
    EnbVmdMeshExt *mesh_ext;
    void *mesh_raw = mesh;
    EnbVmdSubmeshSpan span;
    const char *bones_base = ctrl->vmd_data->header->bones;
    EnbVmdPrimNode *cur_prim;
    EnbVmdTexQueue tex_queue;
    u8 any_fade_disable = 0U;

    mesh_ext = mesh_raw;
    EnbVmd_AllocSortPacketArray(&mesh_pkt->sort_packets, mesh_ext->prim_count, kEnbStr_CVmdPacket_m_aSortPacket);

    tex_queue.reserved_00 = (u32)(uintptr_t)&kEnbVmdSortBucket_Vtable;
    tex_queue.count = 0;

    EnbVmd_InitSubmeshSpan(&span, mesh);
    span.index = 0;
    cur_prim = span.cur_prim;
    for (span.index = 0; span.index < span.prim_count; span.index++) {
        EnbVmdDrawMaterial *mat = cur_prim->mat;
        EnbMat44 *bone_mat = NULL;

        if (mat != NULL) {
            const void *mat_raw = mat;
            const char *mat_bytes = mat_raw;
            ptrdiff_t diff = mat_bytes - bones_base;
            ptrdiff_t bone_idx = (diff >= 0) ? (diff >> 6) : ((diff + 63) >> 6);

            bone_mat = ctrl->bone_matrices[bone_idx];
            if (any_fade_disable != 0U || mat->fade_disable_flag != 0U) {
                any_fade_disable = 1U;
            } else {
                any_fade_disable = 0U;
            }
        }

        if (mat != NULL && mat->tex_name_ptr != NULL) {
            EnbSceneResourceEntry *tex_slot = EnbSceneResourceDatabase_FindByStem(tex_bank, *mat->tex_name_ptr, NULL);
            if (tex_slot != NULL) {
                s32 q_idx;
                s32 found = 0;

                for (q_idx = 0; q_idx < tex_queue.count; q_idx++) {
                    if (gEnbVmd_QueuedTexEntries[q_idx] == tex_slot) {
                        found = 1;
                        break;
                    }
                }
                if (found == 0) {
                    gEnbVmd_QueuedTexEntries[tex_queue.count] = tex_slot;
                    tex_queue.count++;
                }
            }
        }

        EnbVmdSortPacket_Init(
            &mesh_pkt->sort_packets[span.index],
            cursor,
            bone_mat,
            mat,
            (uintptr_t)any_fade_disable,
            cur_prim);

        ctrl->vtable->emit_mesh_draw(ctrl, cursor, cur_prim);
        cur_prim = cur_prim->next;
    }

    mesh_pkt->owned = any_fade_disable;
    if ((ctrl->render_flags & 0x10000U) == 0U) {
        mesh_pkt->dma_addr = (u32)(uintptr_t)cursor->write_ptr;
        EnbVmd_ResolveHudTexOverrides(&tex_queue, cursor);
    }
    tex_queue.reserved_00 = (u32)(uintptr_t)&kEnbMiBase_Vtable;
}

void *EnbVmdMeshPacket_Destroy(void *self_raw, s16 delete_flag) {
    EnbVmdMeshPacket *pkt = self_raw;

    if (pkt != NULL) {
        const void *mi_vt = &kEnbMiBase_Vtable;
        pkt->vtable = mi_vt;
        if (delete_flag > 0) {
            enb_vmd_ensure_arena_init(gEnbVmd_TweakerComboDtorNode);
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, pkt);
        }
    }
    return pkt;
}

s32 EnbVmd_AllocSortPacketArray(void *arr_raw, s32 count, const char *fmt, ...) {
    EnbVmdDynArray *arr = arr_raw;
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        CRT____destroy_new_array3(arr->data, EnbVmdSortPacket_DtorElem, EnbMi3Obj_DeleteThunk, 0);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->count = 0;

    if (count > 0) {
        void *raw_buf;
        s32 alloc_bytes;

        va_start(ap, fmt);
        enb_vmd_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        enb_vmd_ensure_arena_init(gEnbVmd_TweakerComboDtorNode);
        alloc_bytes = count * 0x2C + 0x10;
        raw_buf = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, alloc_bytes, tag_buf);
        arr->data = CRT____construct_new_array(
            raw_buf,
            EnbVmdSortPacket_InitElem,
            EnbVmdSortPacket_DtorElem,
            0x2C,
            count);
        arr->count = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

void EnbVmd_FlushBucketedSortPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdMesh *mesh, EnbVmdMeshPacket *mesh_pkt) {
    EnbParticlePoolController pool;
    EnbVmdSubmeshSpan span;
    EnbVmdPrimNode *cur_prim;
    s32 bucket_idx;

    pool.reserved_words[1] = (u32)(uintptr_t)cursor->write_ptr;
    EnbParticlePoolController_Init(&pool, (u32)(uintptr_t)ctrl, 0U, 0U);

    EnbVmd_InitSubmeshSpan(&span, mesh);
    cur_prim = span.cur_prim;
    for (span.index = 0; span.index < span.prim_count; span.index++) {
        EnbParticlePool_InsertSortPacket(&pool, &mesh_pkt->sort_packets[span.index], 0.0f);
        cur_prim = cur_prim->next;
    }

    EnbParticlePool_BuildSortBuckets(&pool);

    for (bucket_idx = 0; bucket_idx < 16; bucket_idx++) {
        EnbVmdSortPacket *pkt = (EnbVmdSortPacket *)(uintptr_t)gEnbParticlePool_BucketHeads[bucket_idx];

        while (pkt != NULL) {
            EnbVmdDrawMaterial *mat = pkt->model_pos;
            EnbMaterialBlendData *blend_data = (mat != NULL) ? mat->blend_data : NULL;

            if (blend_data != NULL) {
                enb_vmd_push_qword(cursor, 0x50000000ULL | (((u64)(uintptr_t)pkt->owner_obj) << 32), 0ULL);
            }
            enb_vmd_push_qword(cursor, 0x50000000ULL | (((u64)(uintptr_t)pkt->packet_ptr) << 32), 0ULL);
            pkt = pkt->next_14;
        }
    }

    enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
    EnbParticlePool_Destroy(&pool, -1);
}

void EnbVmd_CollectMeshPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor) {
    EnbVmdHeader *hdr = ctrl->vmd_data->header;
    s32 i;

    EnbVmd_AllocMeshPacketArray(&ctrl->mesh_packets, hdr->material_count, kEnbStr_CVmdPacket_m_aVmdObjectP);

    hdr = ctrl->vmd_data->header;
    for (i = 0; i < hdr->material_count; i++) {
        EnbVmdMaterial *mat = &hdr->materials[i];
        EnbVmdMeshPacket *pkt = &ctrl->mesh_packets[i];

        ctrl->vtable->build_mesh_packets(ctrl, cursor, mat, pkt);
        if ((ctrl->render_flags & 0xFFFU) == 1U) {
            ctrl->vtable->emit_sort_packets(ctrl, cursor, mat, pkt);
        }
    }
}

s32 EnbVmd_AllocMeshPacketArray(void *arr_raw, s32 count, const char *fmt, ...) {
    EnbVmdDynArray *arr = arr_raw;
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        CRT____destroy_new_array3(arr->data, EnbVmdMeshPacket_DestroyElem, EnbMi3Obj_DeleteThunk, 0);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->count = 0;

    if (count > 0) {
        void *raw_buf;
        s32 alloc_bytes;

        va_start(ap, fmt);
        enb_vmd_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        enb_vmd_ensure_arena_init(gEnbVmd_TweakerComboDtorNode);
        alloc_bytes = count * 0x1C + 0x10;
        raw_buf = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, alloc_bytes, tag_buf);
        arr->data = CRT____construct_new_array(
            raw_buf,
            EnbVmdMeshPacket_Construct,
            EnbVmdMeshPacket_DestroyElem,
            0x1C,
            count);
        arr->count = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

void *EnbVmdMeshPacket_Construct(void *self_raw) {
    EnbVmdMeshPacket *pkt = self_raw;
    const void *vt = &kEnbVmdSortHead_Vtable;

    pkt->vtable = vt;
    pkt->sort_packets = NULL;
    pkt->sort_count = 0;
    pkt->owned = 0U;
    return pkt;
}

void EnbVmd_EmitMaterialBlendParams(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat) {
    EnbVec4f fresnel_vec;
    EnbVec4f spec_vec;
    EnbVec4f fade_vec;
    EnbVec4f tint_vec;
    f32 spec_x = 0.0f;
    u8 gs_mode_byte = (u8)((mat->gs_alpha_64 >> 32) & 0xFFU);

    enb_vmd_push_vif_cnt_hi(cursor, 4U, 0x6C04C000U | ctrl->vu1.vu1_tex_addr);

    fresnel_vec.x = -mat->spec_weight_1c;
    fresnel_vec.y = 2.0f * mat->spec_weight_1c;
    fresnel_vec.z = 1.0f - mat->spec_weight_1c;
    fresnel_vec.w = mat->fade_factor_0c * mat->fade_factor_10;
    CRT__memcpy(cursor->write_ptr, &fresnel_vec, sizeof(fresnel_vec));
    cursor->write_ptr += 2;

    CRT__memcpy(&spec_x, mat->reserved_00, sizeof(spec_x));
    spec_vec.x = spec_x;
    if (gEnbVmd_EnableSpecLighting > 0) {
        spec_vec.y = (mat->fade_factor_10 <= 0.0f)
            ? gEnbVmd_EnvAlphaBias
            : EnbBits_S32ToF32(kEnbVmd_SpecConstNegOne);
    } else {
        spec_vec.y = gEnbVmd_EnvAlphaBias;
    }
    spec_vec.z = (mat->reserved_29[1] != 0U) ? 1.0f : 0.0f;
    spec_vec.w = (gs_mode_byte < 0xFAU)
        ? ((f32)mat->blend_alpha_byte / 100.0f)
        : ((f32)mat->blend_alpha_byte / 100.0f);
    CRT__memcpy(cursor->write_ptr, &spec_vec, sizeof(spec_vec));
    cursor->write_ptr += 2;

    EnbVmd_EmitAlphaFadeVector(&fade_vec, mat);
    CRT__memcpy(cursor->write_ptr, &fade_vec, sizeof(fade_vec));
    cursor->write_ptr += 2;

    EnbVmd_EmitTintColorVector(&tint_vec, mat);
    CRT__memcpy(cursor->write_ptr, &tint_vec, sizeof(tint_vec));
    cursor->write_ptr += 2;
}

void EnbVmd_BindMaterialGsPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat, u8 slot_tag, u8 prim_flag) {
    u64 gif_hi = (u64)prim_flag << 15;
    u64 fba_val;
    u64 prim_val;

    if (mat->tex_name_ptr == NULL) {
        return;
    }

    if (mat->blend_data != NULL && mat->blend_data->active_flag == 1) {
        enb_vmd_push_vif_cnt_hi(cursor, 4U, 0x6C04C000U | ctrl->vu1.vu1_tex_extra_addr);
    } else {
        enb_vmd_push_qword(cursor, 0x10000004ULL, 0x50000004ULL << 32);
    }

    enb_vmd_push_qword(cursor, 0x1000000000000003ULL | gif_hi, 0xEULL);
    enb_vmd_push_qword(cursor, 0x44ULL, 0x42ULL);

    if (gEnbVmd_Aa1ZTestOff != 0) {
        enb_vmd_push_qword(cursor, 0x33801ULL, 0x47ULL);
    } else {
        enb_vmd_push_qword(cursor, 0x50807ULL, 0x47ULL);
    }

    if (gEnbVmd_FogOverrideFlag != 0U) {
        fba_val = (gEnbVmd_ReflMapBlurFlag > 0) ? 1ULL : 0ULL;
    } else {
        fba_val = (mat->blend_data != NULL && mat->blend_data->mat_vec_08 != NULL) ? 1ULL : 0ULL;
    }
    enb_vmd_push_qword(cursor, fba_val, 0x4AULL);

    prim_val = 0x3CULL;
    if (mat->blend_data != NULL && mat->blend_data->env_mat_10 == NULL) {
        prim_val &= ~0x20ULL;
    }
    if (gEnbVmd_Aa1Mode == 1 || (mat->blend_data != NULL && mat->blend_data->fade_count != 0)) {
        prim_val |= 0x80ULL;
    }
    enb_vmd_push_qword(cursor, prim_val, 0ULL);
    (void)slot_tag;
}

void EnbVmd_BindMaterialGsSimple(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat, u8 slot_tag, u8 prim_flag) {
    EnbSceneResourceDatabase *tex_bank = ctrl->render_opts_arg;
    u64 gif_hi = (u64)prim_flag << 15;

    if (mat->tex_name_ptr != NULL) {
        EnbSceneResourceEntry *tex_slot = EnbSceneResourceDatabase_FindByStem(tex_bank, *mat->tex_name_ptr, NULL);
        u32 nloop = (tex_slot != NULL) ? 7U : 0U;
        s32 is_event_sfx = 0;
        u64 alpha_val;
        u64 test_val;
        u64 fba_val;
        u64 prim_val;

        if (prim_flag == 0U) {
            enb_vmd_push_vif_cnt_hi(cursor, nloop + 1U, 0x6C00C000U | ((nloop + 1U) << 16) | ctrl->vu1.vu1_tex_alt1_addr);
        } else {
            u64 tag_hi = 0x50000000ULL | (u64)(nloop + 1U);
            enb_vmd_push_qword(cursor, 0x10000000ULL | (u64)(nloop + 1U), tag_hi << 32);
        }

        enb_vmd_push_qword(cursor, 0x1000000000000000ULL | gif_hi | (u64)nloop, 0xEULL);

        if (tex_slot != NULL) {
            u64 tex0_val = (tex_slot->tex0_reg & ~(0xE1ULL << 56)) | (0x20ULL << 56);

            enb_vmd_push_u64(cursor, 0ULL);
            enb_vmd_push_u64(cursor, 0x3FULL);
            enb_vmd_push_u64(cursor, tex_slot->tex1_or_pal_reg);
            enb_vmd_push_u64(cursor, 0x14ULL);
            enb_vmd_push_u64(cursor, tex0_val);
            enb_vmd_push_u64(cursor, 0x6ULL);

            is_event_sfx = (strcmp(tex_slot->name, gEnbVmd_HudTexName_EventSfx) == 0) ? 1 : 0;
            if ((mat->blend_data != NULL && mat->blend_data->active_flag == 1) || is_event_sfx != 0) {
                alpha_val = mat->gs_alpha_64;
            } else {
                alpha_val = enb_vmd_pack_gs_alpha_simple(mat);
            }
            enb_vmd_push_u64(cursor, alpha_val);
            enb_vmd_push_u64(cursor, 0x42ULL);

            if (is_event_sfx != 0) {
                test_val = (mat->fade_disable_flag != 0U) ? 0x3000FULL : 0x30000ULL;
            } else {
                test_val = (mat->fade_disable_flag != 0U) ? 0x5000FULL : 0x50000ULL;
            }
            enb_vmd_push_u64(cursor, test_val);
            enb_vmd_push_u64(cursor, 0x47ULL);

            if (gEnbVmd_FogOverrideFlag != 0U) {
                fba_val = (gEnbVmd_ReflMapBlurFlag > 0) ? 1ULL : 0ULL;
            } else {
                fba_val = (mat->blend_data != NULL && mat->blend_data->mat_vec_08 != NULL) ? 1ULL : 0ULL;
            }
            enb_vmd_push_u64(cursor, fba_val);
            enb_vmd_push_u64(cursor, 0x4AULL);

            prim_val = 0x3CULL;
            if (mat->blend_data != NULL && mat->blend_data->env_mat_10 == NULL) {
                prim_val &= ~0x20ULL;
            }
            if (mat->fade_disable_flag != 0U) {
                prim_val |= 0x40ULL;
            }
            enb_vmd_push_u64(cursor, prim_val);
            enb_vmd_push_u64(cursor, 0ULL);
        }
    } else {
        if (prim_flag == 0U) {
            enb_vmd_push_vif_cnt_hi(cursor, 5U, 0x6C05C000U | ctrl->vu1.vu1_tex_alt1_addr);
        } else {
            enb_vmd_push_qword(cursor, 0x10000005ULL, 0x50000005ULL << 32);
        }

        enb_vmd_push_qword(cursor, 0x1000000000000004ULL | gif_hi, 0xEULL);
        enb_vmd_push_u64(cursor, 0x28ULL);
        enb_vmd_push_u64(cursor, 0x42ULL);
        enb_vmd_push_u64(cursor, (mat->fade_disable_flag != 0U) ? 0x5000EULL : 0x50000ULL);
        enb_vmd_push_u64(cursor, 0x47ULL);
        enb_vmd_push_u64(cursor, 0ULL);
        enb_vmd_push_u64(cursor, 0x4AULL);
        enb_vmd_push_u64(cursor, 0x4CULL);
        enb_vmd_push_u64(cursor, 0ULL);
    }

    ctrl->vtable->emit_prim_gs_tail(ctrl, cursor, mat, slot_tag, prim_flag);
}

void EnbVmd_SubmitMaterialPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat) {
    ctrl->vtable->bind_material_gs(ctrl, cursor, mat, 1U, 0U);
    ctrl->vtable->emit_material_blend(ctrl, cursor, mat);
}

void EnbVmd_EmitBoneTransformVectors(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor) {
    EnbVmdHeader *hdr = ctrl->vmd_data->header;
    s32 i;

    (void)cursor;
    for (i = 0; i < hdr->bone_count; i++) {
        void *bone_ptr = EnbPtr_AdvanceBytes(hdr->bones, i * 0x40);
        EnbVmdPacketCursor bone_cursor;

        void *bone_mat_raw = ctrl->bone_matrices[i];
        bone_cursor.base_ptr = ctrl->bone_matrices[i];
        bone_cursor.write_ptr = bone_mat_raw;
        bone_cursor.limit_ptr = (u64 *)(uintptr_t)0xFFFFFFF0U;
        bone_cursor.owned = 0U;
        ctrl->vtable->apply_bone_matrix(ctrl, &bone_cursor, bone_ptr);
    }
}

void EnbVmd_PrepareBoneMatrixTable(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor) {
    EnbVmdHeader *hdr = ctrl->vmd_data->header;
    s32 i;

    EnbVmd_AllocBonePtrArray(&ctrl->bone_matrices, hdr->bone_count, kEnbStr_CVmdPacket_m_apMaterialP);

    hdr = ctrl->vmd_data->header;
    for (i = 0; i < hdr->bone_count; i++) {
        void *bone_ptr = EnbPtr_AdvanceBytes(hdr->bones, i * 0x40);

        void *cur_write_raw = cursor->write_ptr;
        ctrl->bone_matrices[i] = cur_write_raw;
        ctrl->vtable->apply_bone_matrix(ctrl, cursor, bone_ptr);
        enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
    }
}

s32 EnbVmd_AllocBonePtrArray(void *arr_raw, s32 count, const char *fmt, ...) {
    EnbVmdDynArray *arr = arr_raw;
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        EnbMemoryArena_Delete(arr->data);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->count = 0;

    if (count > 0) {
        u32 alloc_bytes = (u32)count * (u32)sizeof(EnbMat44 *);

        va_start(ap, fmt);
        enb_vmd_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        arr->data = EnbMemoryArena_OpNew(alloc_bytes, tag_buf);
        arr->count = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

void EnbVmd_PreloadMeshTextures(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor) {
    EnbSceneResourceDatabase *tex_bank = ctrl->render_opts_arg;
    EnbVmdHeader *hdr;
    void *hdr_raw;
    const EnbVmdHeaderExt *hdr_ext;
    s16 tex_count;
    s16 i;

    ctrl->render_state_20 = (u32)(uintptr_t)cursor->write_ptr;
    if ((ctrl->render_flags & 0x4000U) == 0U) {
        hdr = ctrl->vmd_data->header;
        hdr_raw = hdr;
        hdr_ext = hdr_raw;
        tex_count = (s16)(hdr->mesh_count >> 16);

        for (i = 0; i < tex_count; i++) {
            EnbSceneResourceEntry *tex_slot = EnbSceneResourceDatabase_FindByStem(
                tex_bank,
                hdr_ext->tex_entries[i].name,
                NULL);

            if (tex_slot == NULL) {
                continue;
            }
            if (strcmp(tex_slot->name, gEnbVmd_HudTexName_Monitor) == 0) {
                tex_slot->tex0_reg = kEnbVmd_HudTex0_Monitor;
            } else if (strcmp(tex_slot->name, gEnbVmd_HudTexName_Heart) == 0) {
                tex_slot->tex0_reg = kEnbVmd_HudTex0_Heart;
            } else if (strcmp(tex_slot->name, gEnbVmd_HudTexName_Battery) == 0) {
                tex_slot->tex0_reg = kEnbVmd_HudTex0_Battery;
            } else if (strcmp(tex_slot->name, gEnbVmd_HudTexName_Flash) == 0) {
                tex_slot->tex0_reg = kEnbVmd_HudTex0_Flash;
            } else if (strcmp(tex_slot->name, gEnbVmd_HudTexName_EventSfx) == 0) {
                tex_slot->tex0_reg = kEnbVmd_HudTex0_EventSfx;
            } else {
                EnbGsTex_UploadImageAndClut(cursor, &tex_slot->raw_data_ptr, 0U);
            }
        }
    }

    enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
}

void EnbVmd_EmitEnvSetupPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor) {
    f32 scale_div = 0.0f;
    f32 inv_scale;
    u32 inv_bits;

    ctrl->dma_prog_addr = (u32)(uintptr_t)cursor->write_ptr;

    CRT__memcpy(&scale_div, ctrl->vmd_data->header->reserved_20, sizeof(scale_div));
    inv_scale = 1.0f / scale_div;
    inv_bits = EnbBits_F32ToU32(inv_scale);

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_08);
    enb_vmd_push_qword(
        cursor,
        ((u64)inv_bits) | (0x3C010204ULL << 32),
        0ULL);

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_0c);
    enb_vmd_push_qword(
        cursor,
        ((u64)ctrl->vu1.vu1_tex_addr) | (((u64)ctrl->vu1.vu1_tex_alt1_addr) << 32),
        ((u64)ctrl->vu1.vu1_tex_alt2_addr) | (((u64)ctrl->vu1.vu1_end_addr) << 32));

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_10);
    enb_vmd_push_qword(
        cursor,
        ((u64)ctrl->vu1.vu1_tex_alt3_addr) | (((u64)ctrl->vu1.vu1_tex_extra_addr) << 32),
        ((u64)ctrl->vu1.vu1_tail_addr));

    enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
}
