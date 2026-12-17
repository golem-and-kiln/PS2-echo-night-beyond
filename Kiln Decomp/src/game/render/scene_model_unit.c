/* Scene model unit resource loader, VMD slot dispatcher, VRAM estimator, and INI buffer hooks. */

#include <string.h>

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
#include "field/hit_model_load.h"
#include "render/scene_model_unit.h"

static void enb_model_set_buf_vtable(EnbOwnedMemBuf *buf, const void *vtable_raw) {
    buf->vtable = vtable_raw;
}

static void enb_model_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbSceneModel_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static EnbVmdCtrlObject *enb_model_unit_select_vmd_slot(EnbSceneModelUnit *unit, s32 slot_id) {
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
        /* Fall through to secondary slot when primary slot has no VMD data (merged 0x00152F70/0x00153040/0x00153110/0x00153420). */
        return &unit->vmd_slots[5];
    case 5:
        return &unit->vmd_slots[5];
    case 6:
        return &unit->vmd_slots[7];
    default:
        return NULL;
    }
}

static void *enb_model_get_array_raw_header(void *items_ptr) {
    EnbNewArrayHeader *hdr = items_ptr;
    return hdr - 1;
}

static void enb_model_ini_teardown(EnbIniTextParser *parser, EnbOwnedMemBuf *tail_buf) {
    const void *vt_buf = kEnbReverbIniBuf_Vtable;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    parser->stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_Vtable;
    if (tail_buf != NULL) {
        tail_buf->vtable = vt_buf;
        EnbOwnedMemBuf_Clear(tail_buf);
        tail_buf->vtable = vt_link;
        EnbOwnedMemBuf_Clear(tail_buf);
    }
    parser->stream.byte_queue.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbByteQueueStorage_Reset(&parser->stream.byte_queue);
}

static void *enb_unconst_ptr(const void *ptr) {
    union {
        const void *ro;
        void *rw;
    } cvt;
    cvt.ro = ptr;
    return cvt.rw;
}

static void *enb_s32_as_ptr(s32 val) {
    union {
        sptr i;
        void *p;
    } cvt;
    cvt.i = (sptr)val;
    return cvt.p;
}

void EnbDrawRenderTarget_SubmitSlot(void *render_target, s32 slot_id, void *viewport_raw, const void *color_rgba, s32 flag) {
    EnbModelDrawTarget *target = render_target;
    EnbVmdCtrlObject *vmd_ctrl = enb_model_unit_select_vmd_slot(target->unit, slot_id);

    if (vmd_ctrl != NULL) {
        EnbRenderContext *render_ctx = viewport_raw;
        vmd_ctrl->vtable->render(vmd_ctrl, render_ctx, enb_unconst_ptr(color_rgba), enb_s32_as_ptr(flag));
    }
}

void EnbModelMatrixSlot_SubmitVmdSlot(EnbModelMatrixRenderSlot *slot, s32 slot_id, void *viewport_raw) {
    EnbSceneModelUnit *unit = slot->unit;
    EnbVmdCtrlObject *vmd_ctrl = enb_model_unit_select_vmd_slot(unit, slot_id);

    if (vmd_ctrl != NULL) {
        EnbRenderContext *render_ctx = viewport_raw;
        if (slot_id == 6 && unit->ani_file.chunk_container == NULL) {
            vmd_ctrl->vtable->render(vmd_ctrl, render_ctx, slot->alt_mats, enb_s32_as_ptr(slot->alt_count));
        } else {
            vmd_ctrl->vtable->render(vmd_ctrl, render_ctx, slot->main_mats, enb_s32_as_ptr(slot->main_count));
        }
    }
}

EnbVmdCtrlObject *EnbModelMatrixSlot_GetVmdSlot(EnbModelMatrixRenderSlot *slot, s32 slot_id) {
    return enb_model_unit_select_vmd_slot(slot->unit, slot_id);
}

void EnbSceneLoaderSubObj_InitZero(void *sub_raw) {
    EnbSceneModelSubObj *sub = sub_raw;
    sub->unit = NULL;
    sub->main_count = 0;
    sub->main_mats = NULL;
    sub->alt_count = 0;
    sub->alt_mats = NULL;
}

void EnbSceneLoaderSubObj_ResetTransforms(EnbSceneModelSubObj *sub, void *param) {
    EnbSceneModelUnit *unit = sub->unit;

    if (unit == NULL) {
        return;
    }

    EnbModelRef_UpdateBindMatrices(&unit->model_main, sub->main_mats, sub->main_count, param);
    if (unit->ani_file.chunk_container == NULL) {
        EnbModelRef_UpdateBindMatrices(&unit->model_shadow, sub->alt_mats, sub->alt_count, param);
    }
}

void EnbSceneLoaderSubObj_Cleanup(void *sub_raw) {
    EnbSceneModelSubObj *sub = sub_raw;

    if (sub->main_mats != NULL) {
        EnbMemoryArena_Delete(enb_model_get_array_raw_header(sub->main_mats));
    }
    if (sub->alt_mats != NULL) {
        EnbMemoryArena_Delete(enb_model_get_array_raw_header(sub->alt_mats));
    }
    sub->unit = NULL;
    sub->main_count = 0;
    sub->main_mats = NULL;
    sub->alt_count = 0;
    sub->alt_mats = NULL;
}

s32 EnbSceneLoaderSubObj_BindUnit(EnbSceneModelSubObj *sub, EnbSceneModelUnit *unit) {
    EnbMat44 unused_mat;
    s32 count;
    void *raw_buf;

    sub->vtable->cleanup(sub);
    sub->unit = unit;

    sceVu0UnitMatrix(unused_mat.m);
    count = (s32)unit->model_main.res->node_count;
    sub->main_count = count;
    raw_buf = EnbMemoryArena_OpNew((u32)(count * 0x40 + 0x10), kEnbStr_m_aMatrix);
    sub->main_mats = CRT____construct_new_array(raw_buf, EnbMat44_ConstructSelf, 0, 0x40, count);
    sub->vtable->init_pose(sub, kEnbStr_EmptySceneName);

    if (unit->ani_file.chunk_container == NULL) {
        EnbMat44 unused_shadow_mat;
        sceVu0UnitMatrix(unused_shadow_mat.m);
        count = (s32)unit->model_shadow.res->node_count;
        sub->alt_count = count;
        raw_buf = EnbMemoryArena_OpNew((u32)(count * 0x40 + 0x10), kEnbStr_m_aMatrix);
        sub->alt_mats = CRT____construct_new_array(raw_buf, EnbMat44_ConstructSelf, 0, 0x40, count);
        sub->vtable->init_pose(sub, kEnbStr_EmptySceneName);
    }
    return 1;
}

EnbVmdCtrlObject *EnbSceneModelUnit_GetVmdSlot(EnbSceneModelUnit *unit, s32 slot_id) {
    return enb_model_unit_select_vmd_slot(unit, slot_id);
}

s32 EnbSceneModelUnit_CalcVramPages(void) {
    s32 total = EnbGs_CalcDepthBufferSize(512, 448, 0x3A);

    total += EnbGs_CalcColorBufferSize(512, 448, 0) * 2;
    total += EnbGs_CalcColorBufferSize(320, 224, 0);
    total += EnbGs_CalcDepthBufferSize(320, 256, 0x3A);
    return (total + 255) / 256;
}

void EnbSceneDataLoader_BaseCleanup(void *self_raw) {
    EnbSceneModelUnit *unit = self_raw;
    const void *empty_res_raw = &gEnbModel_EmptyResSentinel;
    s32 i;

    unit->model_main.res = empty_res_raw;
    unit->model_ref.res = empty_res_raw;
    unit->model_opt.res = empty_res_raw;
    unit->model_shadow.res = empty_res_raw;

    EnbMi2AniFile_ClearChunkRefs(&unit->ani_file);
    unit->hit_model = &gEnbHit_DefaultEmptyHeader;
    EnbTextureBank_Clear(&unit->tex_bank);

    EnbOwnedMemBuf_Clear(&unit->buf_34);
    EnbOwnedMemBuf_Clear(&unit->buf_24);
    EnbOwnedMemBuf_Clear(&unit->buf_04);
    EnbOwnedMemBuf_Clear(&unit->buf_14);

    for (i = 0; i < 6; i++) {
        EnbVmdCtrl_CleanupOwned(&unit->vmd_slots[i]);
    }
    EnbVmdCtrl_CleanupOwned(&unit->vmd_slots[7]);
    EnbVmdCtrl_CleanupOwned(&unit->vmd_slots[6]);
}

void EnbSceneModelUnit_PrepareDrawSlots(EnbSceneModelUnit *unit) {
    const EnbModelResData *main_res = unit->model_main.res;
    const u32 *main_tag = main_res->type_tag_ptr;
    u8 did_primary = 0U;

    if (main_tag != NULL && (*main_tag == 5U || *main_tag == 11U)) {
        return;
    }

    if (main_tag != NULL && *main_tag == 9U) {
        EnbVmd_DryRunWithOptions(&unit->vmd_slots[6], &unit->model_main, &unit->tex_bank, 0);
        unit->active_vmd = &unit->vmd_slots[6];
        did_primary = 1U;
    }

    main_res = unit->model_main.res;
    main_tag = main_res->type_tag_ptr;
    if (main_tag != NULL) {
        u32 tag_val = *main_tag;
        if (tag_val == 1U || tag_val == 2U || tag_val == 3U || tag_val == 6U || tag_val == 10U) {
            if (tag_val == 2U && gEnbModel_WarnVmdVersion2 != 0U) {
                s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Mdl_cpp, 0xBF, kEnbStr_ModelWarnProgUnsupported, main_res->name);
                gEnbModel_WarnVmdVersion2 = ((u32)keep & 0xFFU) == 1U ? 1U : 0U;
            }
            EnbVmd_DryRunWithOptions(&unit->vmd_slots[4], &unit->model_main, &unit->tex_bank, 0);
            unit->active_vmd = &unit->vmd_slots[4];
            if (*unit->model_main.res->type_tag_ptr != 10U) {
                did_primary = 1U;
            }
        }
    }

    if (did_primary == 0U) {
        EnbVmd_DryRunWithOptions(&unit->vmd_slots[0], &unit->model_main, &unit->tex_bank, 0);
        unit->active_vmd = &unit->vmd_slots[0];
    }

    EnbVmd_DryRunWithOptions(&unit->vmd_slots[2], &unit->model_opt, &unit->tex_bank, 0);
    EnbVmd_DryRunWithOptions(&unit->vmd_slots[1], &unit->model_ref, &unit->tex_bank, 0);
    EnbVmd_DryRunWithOptions(&unit->vmd_slots[5], &unit->model_shadow, &unit->tex_bank, 0);

    unit->vmd_slots[1].dry_run_flag = 0U;
    unit->vmd_slots[5].dry_run_flag = 0U;
    unit->vmd_slots[5].pass_mode = 0xDU;

    if (unit->model_shadow.res != NULL) {
        const EnbModelResData *shadow_res = unit->model_shadow.res;
        if (shadow_res->magic_24 == 0x97A5U && gEnbModel_WarnShadowOldFmt != 0U) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Mdl_cpp, 0xEC, kEnbStr_ShadowModelOldFmt, shadow_res->name);
            gEnbModel_WarnShadowOldFmt = ((u32)keep & 0xFFU) == 1U ? 1U : 0U;
        }
        unit->vmd_slots[7].pass_mode = 0xFU;
        EnbVmd_DryRunWithOptions(&unit->vmd_slots[7], &unit->model_shadow, &unit->tex_bank, 0);
        unit->vmd_slots[7].dry_run_flag = 0U;
    }
}

void EnbSceneModelUnit_LoadFromIni(EnbSceneModelUnit *unit, const EnbSceneModelLoadDesc *load_desc) {
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    const void *fs_vt_raw = fs->vtable;
    const EnbFileSystemExVtable *fs_vt = fs_vt_raw;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;
    const void *vt_buf = kEnbReverbIniBuf_Vtable;
    EnbSceneModelPath256 path_copy;
    EnbSceneModelPath256 cap_path;
    EnbIniTextParser parser;
    char tmp_path[560];
    char tag_buf[16];
    const char *ini_val;

    unit->vtable->cleanup(unit);
    EnbFilePath_FormatSafe(path_copy.model_path, load_desc->model_path);
    path_copy.load_flags = load_desc->load_flags;

    parser.stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbTextStreamStorage_Reset(&parser.stream.text_stream);
    parser.stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_Vtable;

    parser.tail_buf.vtable = vt_link;
    parser.tail_buf.data = NULL;
    parser.tail_buf.size = 0U;
    parser.tail_buf.owned = 0U;
    parser.tail_buf.vtable = vt_buf;
    EnbIniTextParser_ResetCursor(&parser);
    parser.stream.text_stream.vtable_word = (u32)(uptr)gEnbIniParser_ModelLoadVtable;

    EnbFileIni_LoadFromActiveFs(&parser, path_copy.model_path);

    if (EnbFileIni_GetDataNum(&parser, gEnbModelIni_SectionModel) > 0) {
        const char *fmt_path;
        EnbBndNode *iter_node;
        EnbBndNode *node;
        s32 model_idx = 0;

        ini_val = EnbFileIni_GetDataEntryStr(&parser, gEnbModelIni_SectionModel, 0);
        fmt_path = EnbPathStatic_Format(tmp_path, 1, ini_val);
        fs_vt->load_file(fs, &unit->buf_04, fmt_path, 1);

        EnbFileMetaTree_InitDummy(&iter_node);
        EnbFileMetaTree_BindAndRelocate(&iter_node, unit->buf_04.data);
        for (node = iter_node; node != NULL; node = node->next) {
            const void *node_raw = node;
            const EnbBndNamedNode *named_node = node_raw;
            const char *node_tag = (named_node->tag_name != NULL) ? (named_node->tag_name + 1) : NULL;

            EnbTaskList_FormatName16(tag_buf, kEnbStr_MODEL);
            if (node_tag != NULL && strcmp(tag_buf, node_tag) == 0) {
                if (model_idx == 0) {
                    const EnbModelResData *res;
                    EnbModelRef_Load(&unit->model_main, node->file_data);
                    res = unit->model_main.res;
                    if (res->type_tag_ptr == NULL || *res->type_tag_ptr == 0U) {
                        if (gEnbModel_WarnDeprecatedDrawProg != 0U) {
                            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Mdl_cpp, 0x44, kEnbStr_ModelAskUseMdlTool, res->name);
                            gEnbModel_WarnDeprecatedDrawProg = ((u32)keep & 0xFFU) == 1U ? 1U : 0U;
                        }
                    }
                } else if (model_idx == 1) {
                    EnbModelRef_Load(&unit->model_opt, node->file_data);
                }
                model_idx++;
            } else {
                EnbTaskList_FormatName16(tag_buf, kEnbStr_REF_MODEL);
                if (node_tag != NULL && strcmp(tag_buf, node_tag) == 0) {
                    EnbModelRef_Load(&unit->model_ref, node->file_data);
                } else {
                    EnbTaskList_FormatName16(tag_buf, kEnbStr_SHADOW_MODEL);
                    if (node_tag != NULL && strcmp(tag_buf, node_tag) == 0) {
                        unit->model_shadow.warn_flag = 0U;
                        EnbModelRef_Load(&unit->model_shadow, node->file_data);
                    }
                }
            }
        }
    }

    if (EnbFileIni_GetDataNum(&parser, gEnbModelIni_SectionHit) > 0) {
        const char *fmt_path;

        ini_val = EnbFileIni_GetDataEntryStr(&parser, gEnbModelIni_SectionHit, 0);
        fmt_path = EnbPathStatic_Format(tmp_path, 1, ini_val);
        if (fs_vt->load_file(fs, &unit->buf_14, fmt_path, 1) != 0 && unit->buf_14.size > 0U) {
            EnbBndNode *iter_node;
            EnbBndNode *node;

            EnbFileMetaTree_InitDummy(&iter_node);
            EnbFileMetaTree_BindAndRelocate(&iter_node, unit->buf_14.data);
            for (node = iter_node; node != NULL; node = node->next) {
                const void *node_raw = node;
                const EnbBndNamedNode *named_node = node_raw;
                const char *node_tag = (named_node->tag_name != NULL) ? (named_node->tag_name + 1) : NULL;

                EnbTaskList_FormatName16(tag_buf, kEnbStr_HIT_MODEL);
                if (node_tag != NULL && strcmp(tag_buf, node_tag) == 0) {
                    unit->hit_model = node->file_data;
                    EnbHitModel_RelocateAndPrepare(unit->hit_model);
                }
            }
        }
    }

    ini_val = EnbFileIni_GetDataEntryStr(&parser, gEnbModelIni_SectionAni, 0);
    if (ini_val != NULL) {
        const char *fmt_path = EnbPathStatic_Format(tmp_path, 1, ini_val);
        EnbBndNode *iter_node;

        fs_vt->load_file(fs, &unit->buf_24, fmt_path, 1);
        EnbFileMetaTree_InitDummy(&iter_node);
        EnbFileMetaTree_BindAndRelocate(&iter_node, unit->buf_24.data);
        if (iter_node != NULL) {
            EnbMi2AniFile_BindChunks(&unit->ani_file, iter_node->file_data);
        }
    }

    if (EnbFileIni_GetDataNum(&parser, gEnbModelIni_SectionTex) > 0) {
        s32 vram_base = unit->vtable->get_vram_base(unit);
        const char *fmt_path;

        EnbTextureVramAlloc_FillTbpWords(unit->tex_bank.vram_tbp_words, vram_base);
        ini_val = EnbFileIni_GetDataEntryStr(&parser, gEnbModelIni_SectionTex, 0);
        fmt_path = EnbPathStatic_Format(tmp_path, 1, ini_val);
        EnbTextureBank_LoadFromBnd(&unit->tex_bank, fmt_path);
    }

    EnbFilePath_FormatSafe(cap_path.model_path, load_desc->model_path);
    cap_path.load_flags = load_desc->load_flags;
    EnbPath_SetExtension(cap_path.model_path, kEnbStr_cap);
    fs_vt->load_file(fs, &unit->buf_34, cap_path.model_path, 0);

    EnbSceneModelUnit_PrepareDrawSlots(unit);
    enb_model_ini_teardown(&parser, &parser.tail_buf);
}

void *EnbReverbIniBuf_Destroy(void *self_raw, s16 delete_flag) {
    EnbOwnedMemBuf *buf = self_raw;

    if (buf != NULL) {
        enb_model_set_buf_vtable(buf, kEnbReverbIniBuf_Vtable);
        EnbOwnedMemBuf_Clear(buf);
        enb_model_set_buf_vtable(buf, kEnbSceneLinkCursor_Vtable);
        EnbOwnedMemBuf_Clear(buf);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(buf);
        }
    }
    return buf;
}

void *EnbReverbIniBuf_AllocBlock(void *self_raw, s32 size) {
    (void)self_raw;
    enb_model_ensure_arena();
    return EnbMemoryArena_AllocAlignedInSlot(&gEnbMemoryArena, 2U, size, 16);
}

void EnbReverbIniBuf_FreeBlock(void *self_raw, void *ptr) {
    (void)self_raw;
    enb_model_ensure_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 2U, ptr);
}
