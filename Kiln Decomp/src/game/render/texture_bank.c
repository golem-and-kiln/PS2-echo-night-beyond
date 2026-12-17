/* Texture bank management, .bnd/.gst/.tm2/.t32 parsing, and GS VRAM TBP allocation. */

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
#include "render/texture_bank.h"

static void enb_copy_tex_name(EnbTextureSlot *slot, const char *path) {
    const char *file_name = EnbPath_GetFileName(path);
    char *term;

    if (file_name != NULL) {
        CRT__strncpy(slot->name, file_name, 31);
        term = Crt_InternalHelper_091(slot->name, 31);
        *term = '\0';
    } else {
        term = Crt_InternalHelper_091(slot->name, 0);
        *term = '\0';
    }
}

static s32 enb_prepare_fallback_tm2(EnbTextureSlot *slot, const char *path) {
    char tm2_path[256];
    const char *ext;
    char term_check;

    (void)term_check;
    CRT__strncpy(tm2_path, path, 255);
    tm2_path[255] = '\0';
    EnbPath_SetExtension(tm2_path, kEnbStr_tm2);
    enb_copy_tex_name(slot, tm2_path);
    EnbGsTex_ParseHeaderInfo(&slot->raw_data_ptr, slot->mem_buf.data);
    ext = EnbPath_StripExtension(path);
    (void)ext;
    return 1;
}

static s32 enb_resolve_gst_or_tm2(
    EnbTextureSlot *slot,
    const char *path,
    s32 *out_bank_index,
    s32 *out_is_tm2) {
    const char *ext = EnbPath_StripExtension(path);
    s32 bank_index = 0;
    s32 is_tm2 = 0;

    if (ext != NULL && strcmp(".gst", ext) == 0) {
        EnbGstHeader *gst = slot->mem_buf.data;
        u8 *gst_base = slot->mem_buf.data;

        slot->gst_header = gst;
        if (gst->is_tm2_fallback != 0U) {
            is_tm2 = enb_prepare_fallback_tm2(slot, path);
        } else {
            const void *tex_hdr = EnbPtr_AdvanceBytes(gst_base, (s32)gst->clut_data_offset);
            const s32 *bank_ptr = EnbPtr_AdvanceBytes(gst_base, (s32)gst->tex_gif_offset);

            EnbGsTex_ParseHeaderInfo(&slot->raw_data_ptr, tex_hdr);
            if (bank_ptr != NULL) {
                bank_index = *bank_ptr;
            }
        }
    } else if (ext != NULL && strcmp(".t32", ext) == 0) {
        is_tm2 = enb_prepare_fallback_tm2(slot, path);
    } else {
        EnbGsTex_ParseHeaderInfo(&slot->raw_data_ptr, slot->mem_buf.data);
        is_tm2 = 1;
    }

    *out_bank_index = bank_index;
    *out_is_tm2 = is_tm2;
    return 1;
}

static void enb_finalize_slot_gs_layout(
    EnbTextureSlot *slot,
    u32 *vram_cursor,
    s32 is_tm2) {
    s32 tw = (s32)((slot->tex0_reg >> 26) & 0x0FU);
    s32 th = (s32)((slot->tex0_reg >> 30) & 0x0FU);
    s32 raw_psm = (s32)((slot->tex0_reg >> 20) & 0x3FU);
    s32 cpsm = (s32)((slot->tex0_reg >> 51) & 0x0FU);
    u32 tbp_word;
    u64 tbp0;
    u64 cbp;
    s32 tex_blocks;
    s32 clut_blocks;

    slot->width = 1 << tw;
    slot->height = 1 << th;

    if (is_tm2 == 0) {
        slot->tbw = (s32)((slot->tex0_reg >> 14) & 0x3FU);
        slot->psm = raw_psm;
    } else {
        slot->psm = 0;
        if ((raw_psm & 0x3) != 0) {
            slot->width >>= 1;
            slot->height >>= 1;
        } else if (slot->width < 128 || slot->height < 128) {
            s32 orig_w = slot->width;
            slot->width = slot->height >> 1;
            slot->height = orig_w >> 2;
        } else {
            slot->width >>= 1;
            slot->height >>= 2;
        }
        slot->tbw = (slot->width + 0x3F) >> 6;
    }

    tbp_word = ((*vram_cursor + 0xFFU) >> 8) << 8;
    *vram_cursor = tbp_word;
    tbp0 = (u64)(((*vram_cursor + 0xFFU) >> 8) & 0x3FFFU);
    slot->tex0_reg = (slot->tex0_reg & ~0x3FFFULL) | tbp0;

    tex_blocks = EnbGsTex_CalcImageBytes(1 << tw, 1 << th, raw_psm);
    *vram_cursor += (u32)tex_blocks;

    tbp_word = ((*vram_cursor + 0xFFU) >> 8) << 8;
    *vram_cursor = tbp_word;
    cbp = (u64)(((*vram_cursor + 0xFFU) >> 8) & 0x3FFFU);
    slot->tex0_reg = (slot->tex0_reg & ~(0x3FFFULL << 37)) | (cbp << 37);

    clut_blocks = EnbGsTex_CalcClutBytes(raw_psm, cpsm);
    *vram_cursor += (u32)clut_blocks;
}

/* 0x00161780 */
void EnbTextureBank_Clear(EnbTextureBank *bank) {
    s32 i;

    for (i = 0; i < bank->entry_count; i++) {
        EnbTextureSlot_Reset(&bank->entries[i]);
    }
    if (bank->owned != 0U) {
        CRT____destroy_new_array3(
            bank->entries,
            (u32)sizeof(EnbTextureSlot),
            EnbSceneResourceEntry_Destroy,
            0);
        bank->owned = 0U;
    }
    bank->entries = NULL;
    bank->entry_capacity = 0;
    EnbOwnedMemBuf_Clear(&bank->aux_buf);
    bank->entry_count = 0;
}

/* 0x00161860 */
s32 EnbTextureBank_LoadFromBnd(EnbTextureBank *bank, const char *bnd_path) {
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    EnbBndNode *iter_node = NULL;
    EnbBndNode *node;
    s32 tex_count;
    s32 i;

    if (bank->entry_count > 0) {
        if (gEnbTexture_IgnoreClearAllOnLoadPrompt == 0U) {
            s32 confirm = EnbDebug_AssertPrompt(
                "EN3_Texture.cpp",
                0x143,
                /* "いったん消しちゃいます" */
                "\x82\xa2\x82\xc1\x82\xbd\x82\xf1\x8f\xc1\x82\xb5\x82\xbf\x82\xe1\x82\xa2\x82\xdc\x82\xb7");
            gEnbTexture_IgnoreClearAllOnLoadPrompt = ((u8)confirm != 0U) ? 1U : 0U;
        }
        for (i = 0; i < bank->entry_count; i++) {
            EnbTextureSlot_Reset(&bank->entries[i]);
        }
        if (bank->owned != 0U) {
            CRT____destroy_new_array3(
                bank->entries,
                (u32)sizeof(EnbTextureSlot),
                EnbSceneResourceEntry_Destroy,
                0);
            bank->owned = 0U;
        }
        bank->entries = NULL;
        bank->entry_capacity = 0;
        EnbOwnedMemBuf_Clear(&bank->aux_buf);
        bank->entry_count = 0;
    }

    if (fs->vtable->load_file(fs, &bank->aux_buf, bnd_path, 1) == 0) {
        return 0;
    }

    EnbFileMetaTree_InitDummy(&iter_node);
    EnbFileMetaTree_BindAndRelocate(&iter_node, bank->aux_buf.data);
    tex_count = EnbFileMetaTree_CountByName(&iter_node, "TEXTURE");
    EnbTextureBank_ResetAndAlloc(bank, tex_count);

    for (node = iter_node; node != NULL; node = node->next) {
        if (node->file_data != NULL && node->file_size > 0) {
            EnbOwnedMemBuf mem_entry;
            char path_scratch[272];
            const char *full_path;
            s32 ok;

            if (bank->entry_count >= bank->entry_capacity) {
                if (gEnbTexture_IgnoreBndOverflowPrompt == 0U) {
                    s32 confirm = EnbDebug_AssertPrompt(
                        "EN3_Texture.cpp",
                        0x15F,
                        /* "TEX ファイル %s\n …テクスチャ使いすぎ。" */
                        "TEX \x83\x74\x83\x40\x83\x43\x83\x8b %s\n"
                        "\x81\x63\x83\x65\x83\x4e\x83\x58\x83\x60\x83\x83\x8e\x67\x82\xa2\x82\xb7\x82\xac\x81\x42",
                        bnd_path);
                    gEnbTexture_IgnoreBndOverflowPrompt = ((u8)confirm != 0U) ? 1U : 0U;
                }
                return 0;
            }

            mem_entry.vtable = NULL;
            mem_entry.data = node->file_data;
            mem_entry.size = (u32)node->file_size;
            mem_entry.owned = 0U;
            full_path = EnbPathStatic_Format(path_scratch, 1, node->file_path);
            ok = EnbTextureSlot_LoadFromMemEntry(
                &bank->entries[bank->entry_count],
                bank->vram_tbp_words,
                full_path,
                &mem_entry);
            EnbOwnedMemBuf_Clear(&mem_entry);
            if (ok == 0) {
                return 0;
            }
            bank->entry_count++;
        }
    }
    return 1;
}

/* 0x00161B40 */
s32 EnbTextureBank_RegisterFile(EnbTextureBank *bank, const char *path) {
    if (bank->entry_count >= bank->entry_capacity) {
        if (gEnbTexture_IgnoreLimitPrompt == 0U) {
            s32 confirm = EnbDebug_AssertPrompt(
                "EN3_Texture.cpp",
                0x12F,
                /* "テクスチャ(%s)…登録失敗。" */
                "\x83\x65\x83\x4e\x83\x58\x83\x60\x83\x83(%s)\x81\x63\x93\x6f\x98\x5e\x8e\xb8\x94\x73\x81\x42",
                path);
            gEnbTexture_IgnoreLimitPrompt = ((u8)confirm != 0U) ? 1U : 0U;
        }
        return 0;
    }

    if (EnbTextureSlot_LoadFromFile(&bank->entries[bank->entry_count], bank->vram_tbp_words, path) == 0) {
        return 0;
    }
    bank->entry_count++;
    return 1;
}

/* 0x00161C00 */
s32 EnbTextureBank_ResetAndAlloc(EnbTextureBank *bank, s32 capacity) {
    EnbArrayStorage storage_view;
    s32 ok;

    if (bank->entry_count > 0) {
        if (gEnbTexture_IgnoreResetPrompt == 0U) {
            s32 confirm = EnbDebug_AssertPrompt(
                "EN3_Texture.cpp",
                0x122,
                /* "テクスチャ消しちゃった" */
                "\x83\x65\x83\x4e\x83\x58\x83\x60\x83\x83\x8f\xc1\x82\xb5\x82\xbf\x82\xe1\x82\xc1\x82\xbd");
            gEnbTexture_IgnoreResetPrompt = ((u8)confirm != 0U) ? 1U : 0U;
        }
        EnbTextureBank_Clear(bank);
    }

    storage_view.data = bank->entries;
    storage_view.capacity = bank->entry_capacity;
    storage_view.owned = bank->owned;
    ok = EnbSceneResourceEntryArray_Alloc(&storage_view, capacity, "TMemory[%d]", capacity);
    bank->entries = storage_view.data;
    bank->entry_capacity = storage_view.capacity;
    bank->owned = storage_view.owned;
    return ok;
}

/* 0x00161D50 */
void EnbTextureVramAlloc_FillTbpWords(u32 *tbp_words, s32 tbp_base) {
    u32 shifted = (u32)tbp_base << 8;
    u32 i;

    for (i = 0U; i < ENB_TEX_VRAM_BANK_COUNT; i++) {
        tbp_words[i] = shifted;
    }
}

/* 0x00161D80 */
void EnbTextureSlot_Reset(EnbTextureSlot *slot) {
    char *term;

    slot->raw_data_ptr = NULL;
    slot->width = 0;
    slot->height = 0;
    slot->tbw = 0;
    slot->psm = -1;
    EnbOwnedMemBuf_Clear(&slot->mem_buf);
    term = Crt_InternalHelper_091(slot->name, 0);
    *term = '\0';
}

/* 0x00161DD0 */
s32 EnbTextureSlot_LoadFromMemEntry(
    EnbTextureSlot *slot,
    u32 *vram_cursors,
    const char *path,
    const EnbOwnedMemBuf *mem_entry) {
    s32 bank_index = 0;
    s32 is_tm2 = 0;

    enb_copy_tex_name(slot, path);
    EnbOwnedMemBuf_Clear(&slot->mem_buf);
    slot->mem_buf.data = mem_entry->data;
    slot->mem_buf.size = mem_entry->size;
    slot->mem_buf.owned = 0U;
    slot->gst_header = NULL;

    enb_resolve_gst_or_tm2(slot, path, &bank_index, &is_tm2);
    enb_finalize_slot_gs_layout(slot, &vram_cursors[bank_index], is_tm2);
    return 1;
}

/* 0x00162410 */
s32 EnbTextureSlot_LoadFromFile(EnbTextureSlot *slot, u32 *vram_cursors, const char *path) {
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    s32 bank_index = 0;
    s32 is_tm2 = 0;

    if (fs->vtable->load_file(fs, &slot->mem_buf, path, 1) == 0) {
        EnbTextureSlot_Reset(slot);
        return 0;
    }

    enb_copy_tex_name(slot, path);
    slot->gst_header = NULL;

    enb_resolve_gst_or_tm2(slot, path, &bank_index, &is_tm2);
    enb_finalize_slot_gs_layout(slot, vram_cursors, is_tm2);
    return 1;
}
