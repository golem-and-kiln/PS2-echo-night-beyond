#include "render/particle_mgr.h"
#include "game_protos.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void enb_particle_ensure_arena_init(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_302);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_particle_init_combo_widget(EnbDebugPanelView *parent, const char *label,
                                           u8 *target_byte, const char *alloc_tag) {
    void *item_raw;
    EnbDebugComboBox *combo;
    s32 matched_idx = -1;
    s32 k;

    enb_particle_ensure_arena_init();
    item_raw = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, alloc_tag);
    combo = item_raw;
    if (combo != NULL) {
        const void *opts_raw = kEnbDebug_OnOffOptions;
        EnbTweakerIntItem_Init(combo, label, &combo->selected_index, 0, 1, 1, 1);
        combo->vtable = &kEnbDebugComboBox_Vtable;
        combo->target_byte = target_byte;
        combo->options = opts_raw;
        if (combo->max_option_index >= 0) {
            u8 cur = *target_byte;
            for (k = 0; k <= combo->max_option_index; k++) {
                if (cur == (u8)combo->options[k].value) {
                    matched_idx = k;
                    break;
                }
            }
        }
        combo->selected_index = matched_idx;
    }
    parent->vtable.widget->add_child(parent, combo, 1);
}

static void enb_particle_init_pool_blocks(EnbParticleMgr *mgr) {
    u8 *base_a = mgr->pool_mem_a;
    u8 *base_b = mgr->pool_mem_b;
    void *blocks_raw = base_a + 0x26FE0U;
    EnbParticleBlockDesc *blocks = blocks_raw;
    void *head_slot_raw = base_a + 0x29820U;
    EnbParticleBlockDesc **head_slot = head_slot_raw;
    u8 *cur_a = base_a;
    u8 *cur_b = base_b;
    s32 i;
    s32 s;

    for (i = 0; i < 0xA1; i++) {
        EnbParticleBlockDesc *blk = &blocks[i];
        void *slot_a_raw = cur_a;
        EnbParticleSlotA *slot_a = slot_a_raw;

        blk->slot_a = cur_a;
        blk->slot_b = cur_b;
        blk->block_base = blocks;
        blk->next_block = &blocks[i + 1];
        blk->prev_block = &blocks[i - 1];

        for (s = 0; s < 0x3E; s++) {
            slot_a[s].owner_block = blk;
        }

        blk->reserved_24 = 0U;
        blk->active_count = 0U;
        blk->reserved_14 = 0xFFFFFFFFU;
        for (s = 0; s < 0x18; s++) {
            blk->sub_flags[s] = 0xFFU;
        }

        cur_a += 0x3E0U;
        cur_b += 0x7C0U;
    }

    blocks[0xA0].next_block = NULL;
    *head_slot = blocks;
    blocks[0].prev_block = NULL;

    {
        void *slots_a_raw = base_a;
        EnbParticleSlotA *slots_a = slots_a_raw;
        void *slots_b_raw = base_b;
        EnbParticleSlotB *slots_b = slots_b_raw;
        const void *zero_quad_raw = kEnbRoData_Table_1874;
        const EnbVec4f *zero_quad = zero_quad_raw;

        for (i = 0; i < 0x26FE; i++) {
            slots_a[i].active_flag = 0U;
            slots_a[i].timer_word = 0U;
            slots_a[i].slot_param = 0U;
            slots_b[i].vec_00 = *zero_quad;
            slots_b[i].vec_10 = *zero_quad;
        }
    }
}

static void *enb_particle_alloc_pass(s32 size_bytes, const void *fmt_table,
                                     const void *vtable_ptr, s32 has_slot_id, s32 slot_id) {
    const void *base_vt = gEnbData_Table_297;
    const char *fmt = fmt_table;
    void *obj_raw = EnbMemoryArena_OpNewArray((u32)size_bytes, fmt);
    EnbParticlePassHeader *hdr = obj_raw;

    if (hdr != NULL) {
        hdr->vtable = base_vt;
        hdr->vtable = vtable_ptr;
    }
    if (has_slot_id != 0) {
        hdr->slot_id = slot_id;
    }
    hdr->vtable->slot_08(hdr);
    return hdr;
}

s32 EnbParticlePass_GetDrawBucket(void *pass_raw) {
    (void)pass_raw;
    return 5;
}

void *EnbParticlePass_GetQuadState(void *pass_raw) {
    (void)pass_raw;
    return gEnbBss_Buffer_297;
}

void EnbParticleMgr_SwapBuffers(void *particle_mgr) {
    EnbParticleMgr *mgr = particle_mgr;
    EnbDrawPacketBuffer *buf;

    mgr->active_buf_idx ^= 1U;
    buf = &mgr->packet_bufs[mgr->active_buf_idx];
    buf->write_ptr = buf->base_ptr;
    mgr->rendered_flag = 0U;
}

void *EnbDrawCoreBase_Destroy(void *self_raw) {
    EnbParticleMgr *mgr = self_raw;
    union {
        sptr s;
        void *p;
    } ret_one;

    EnbScratchHeap_FreeLastBlock();
    EnbScratchHeap_FreeLastBlock();
    (void)mgr->scratch_buf_b;
    (void)mgr->scratch_buf_a;

    if (mgr->dma_pairs != NULL) {
        void *pairs_raw = mgr->dma_pairs;
        u8 *raw_pairs = pairs_raw;
        EnbMemoryArena_Delete(raw_pairs - 0x10);
    }

    ret_one.s = 1;
    return ret_one.p;
}

s32 EnbParticleMgr_Init(void *particle_mgr) {
    EnbParticleMgr *mgr = particle_mgr;
    EnbParticleDmaPair *pairs;
    const void *fmt_raw;
    const char *fmt_str;
    void *root_folder_raw;
    EnbDebugPanelView *root_folder;
    void *ch_folder_raw;
    EnbDebugPanelView *ch_folder;
    s32 i;

    for (i = 0; i < 2; i++) {
        EnbDrawPacketBuffer_Alloc(&mgr->packet_bufs[i], 0, 0x1400);
    }
    mgr->active_buf_idx = 0U;
    CRT__memset(mgr->state_48, 0, 0x0C);

    fmt_raw = kEnbRoData_Table_2023;
    fmt_str = fmt_raw;
    EnbOwnedMemBuf_ReallocFormatted(&mgr->pool_buf_a, 0x29830, fmt_str);

    fmt_raw = kEnbRoData_Table_2024;
    fmt_str = fmt_raw;
    EnbOwnedMemBuf_ReallocFormatted(&mgr->pool_buf_b, 0x4DFC0, fmt_str);

    mgr->pool_mem_a = mgr->pool_buf_a.data;
    mgr->pool_mem_b = mgr->pool_buf_b.data;
    mgr->scratch_buf_a = EnbScratchHeap_Alloc(0x1000U);
    mgr->scratch_buf_b = EnbScratchHeap_Alloc(0x1000U);

    fmt_raw = kEnbRoData_Table_2025;
    fmt_str = fmt_raw;
    pairs = CRT____construct_new_array(EnbMemoryArena_OpNew(0x30U, fmt_str),
                                       EnbParticleWorkSlot_Construct, NULL, 0x10, 2);
    mgr->dma_pairs = pairs;

    {
        u8 *bytes_a = mgr->scratch_buf_a;
        u8 *bytes_b = mgr->scratch_buf_b;
        void *buf_a = bytes_a;
        void *end_a = bytes_a + 0x1000;
        void *buf_b = bytes_b;
        void *end_b = bytes_b + 0x1000;

        pairs[0].base_ptr = buf_a;
        pairs[0].write_ptr = buf_a;
        pairs[0].end_ptr = end_a;
        pairs[1].base_ptr = buf_b;
        pairs[1].write_ptr = buf_b;
        pairs[1].end_ptr = end_b;
    }
    mgr->active_dma_idx = 0U;

    mgr->passes[0] = enb_particle_alloc_pass(0x14, kEnbRoData_Table_2026, gEnbData_Table_296, 0, 0);
    mgr->passes[1] = enb_particle_alloc_pass(0x2C, kEnbRoData_Table_2027, gEnbData_Table_294, 1, 6);
    mgr->passes[2] = enb_particle_alloc_pass(0x10, kEnbRoData_Table_2028, gEnbData_Table_295, 1, 5);

    CRT__memset(mgr->active_slots, 0, 0xA0);
    enb_particle_init_pool_blocks(mgr);

    mgr->debug_wireframe = 0U;
    mgr->debug_enabled = 0U;

    fmt_raw = kEnbRoData_Table_2023;
    fmt_str = fmt_raw;
    root_folder_raw = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, fmt_str);
    root_folder = root_folder_raw;

    fmt_raw = kEnbRoData_Table_2029;
    enb_particle_init_combo_widget(root_folder, fmt_raw, &mgr->debug_wireframe, kEnbStr_ComboBox);
    fmt_raw = kEnbRoData_Table_2030;
    enb_particle_init_combo_widget(root_folder, fmt_raw, &mgr->debug_enabled, kEnbStr_ComboBox);

    for (i = 0; i < 3; i++) {
        EnbParticlePassHeader *pass = mgr->passes[i];
        pass->vtable->slot_20(pass, root_folder);
    }

    fmt_raw = kEnbRoData_Table_2031;
    fmt_str = fmt_raw;
    ch_folder_raw = EnbTweakerFolder_Create(root_folder, fmt_str);
    ch_folder = ch_folder_raw;

    for (i = 0; i < 0x28; i++) {
        EnbName32 ch_name;
        const char *empty_str = kEnbStr_Empty;
        fmt_raw = kEnbRoData_Table_2032;
        fmt_str = fmt_raw;

        mgr->channel_enabled[i] = 1U;
        if (empty_str != NULL) {
            u8 *tail;
            CRT__strncpy(ch_name.text, empty_str, 0x1F);
            tail = Crt_InternalHelper_091(ch_name.text, 0x1F);
            *tail = '\0';
        } else {
            u8 *tail = Crt_InternalHelper_091(ch_name.text, 0);
            *tail = '\0';
        }
        EnbName32_Format(&ch_name, fmt_str, i);
        enb_particle_init_combo_widget(ch_folder, ch_name.text, &mgr->channel_enabled[i], kEnbStr_ComboBox);
    }
    return 1;
}

void EnbParticleWorkSlot_Clear(EnbParticleWorkSlot *slot) {
    slot->write_ptr = NULL;
}

void *EnbParticleWorkSlot_Construct(EnbParticleWorkSlot *slot) {
    slot->base_ptr = NULL;
    slot->write_ptr = NULL;
    slot->end_ptr = NULL;
    slot->state_flag = 0U;
    return slot;
}

void *EnbParticleMgr_Construct(void *particle_mgr) {
    EnbParticleMgr *mgr = particle_mgr;
    const void *vt_mi = &kEnbMiBase_Vtable;
    const void *vt_core = kEnbDrawCore_Vtable;
    const void *vt_cursor = kEnbSceneLinkCursor_Vtable;
    s32 i;

    mgr->vtable = vt_mi;
    mgr->vtable = vt_core;
    CRT____construct_array(mgr->packet_bufs, EnbPrintLineItem_Construct, EnbPrintLineItem_Destroy, 0x20, 2);

    for (i = 0; i < 40; i++) {
        mgr->nodes_a[i].base_addr = 0U;
        mgr->nodes_a[i].write_addr = 0U;
        mgr->nodes_a[i].end_addr = 0U;
        mgr->nodes_a[i].active_flag = 0U;
    }
    for (i = 0; i < 4; i++) {
        mgr->nodes_b[i].base_addr = 0U;
        mgr->nodes_b[i].write_addr = 0U;
        mgr->nodes_b[i].end_addr = 0U;
        mgr->nodes_b[i].active_flag = 0U;
    }

    mgr->pool_buf_a.vtable = vt_cursor;
    mgr->pool_buf_a.data = NULL;
    mgr->pool_buf_a.size = 0U;
    mgr->pool_buf_a.owned = 0U;

    mgr->pool_buf_b.vtable = vt_cursor;
    mgr->pool_buf_b.data = NULL;
    mgr->pool_buf_b.size = 0U;
    mgr->pool_buf_b.owned = 0U;

    mgr->active_count_31c = 0U;
    return mgr;
}

void EnbParticle_PackGsTexHeader(const EnbParticleTexHeaderArg *tex_arg, EnbDrawViewport *viewport) {
    EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, tex_arg->slot_id);
    void *tex_desc_raw = &rec->slot_bytes[0x08];
    const EnbGsTexDesc *tex_desc = tex_desc_raw;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    EnbDmaVifPacketHeader *dma_hdr;
    EnbGifTag *gif;
    u64 *qword_out;
    u64 tex0 = tex_desc->tex0;
    u64 cbp = (tex0 >> 37) & 0x3FFFULL;
    u64 tex0_adj = (tex0 & ~(0x3FFFULL << 37)) | ((cbp - 1ULL) << 37);

    EnbGsTex_UploadImageAndClut(cursor, tex_desc, 1);

    {
        void *hdr_raw = cursor->write_ptr;
        dma_hdr = hdr_raw;
        cursor->write_ptr += 2;
        dma_hdr->dma_tag = (u64)ENB_DMA_CNT_QWC2_WORD;
        dma_hdr->vif_nop = 0U;
        dma_hdr->vif_direct = ENB_VIF_DIRECT_QWC2;
    }

    {
        void *gif_raw = cursor->write_ptr;
        gif = gif_raw;
        cursor->write_ptr += 2;
        gif->lo = ENB_GIF_TAG_AD_SINGLE_EOP;
        gif->hi = ENB_GIF_REG_AD;
    }

    qword_out = cursor->write_ptr;
    cursor->write_ptr += 1;
    *qword_out = tex0_adj;

    qword_out = cursor->write_ptr;
    cursor->write_ptr += 1;
    *qword_out = ENB_GS_REG_TEX0_1;
}
