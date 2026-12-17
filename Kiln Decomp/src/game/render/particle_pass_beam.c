#include "render/particle_pass_beam.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"
#include <string.h>

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void enb_beam_ensure_arena_init(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_302);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_beam_add_int_item(EnbDebugPanelView *folder, const void *label_tbl, const void *target_raw,
                                  s32 min_v, s32 max_v, s32 step_v, s32 flag_v) {
    void *item;

    enb_beam_ensure_arena_init();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbConstPtrConv tgt;
        const char *lbl = label_tbl;
        tgt.ro = target_raw;
        EnbTweakerIntItem_Init(item, lbl, tgt.rw, min_v, max_v, step_v, flag_v);
    }
    folder->vtable.widget->add_child(folder, item, 1);
}

static void enb_beam_add_float_item(EnbDebugPanelView *folder, const void *label_tbl, const void *target_raw,
                                    s32 prec_v, f32 min_v, f32 max_v, f32 step_v) {
    void *item;

    enb_beam_ensure_arena_init();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbConstPtrConv tgt;
        const char *lbl = label_tbl;
        tgt.ro = target_raw;
        EnbTweakerFloatItem_Init(item, lbl, tgt.rw, prec_v, min_v, max_v, step_v);
    }
    folder->vtable.widget->add_child(folder, item, 1);
}

static EnbParticleMgr *enb_beam_get_mgr(void) {
    void *mgr_raw = gEnbScene_MapEnvSystemPtr->reserved_00 + 0x35C;
    EnbParticleMgr **slot = mgr_raw;
    return *slot;
}

static void enb_beam_push_u64(EnbGifStreamCursor *cursor, u64 val) {
    u64 *out = cursor->write_ptr;
    cursor->write_ptr += 1;
    *out = val;
}

static void enb_beam_push_vec4_words(EnbGifStreamCursor *cursor, u32 w0, u32 w1, u32 w2, u32 w3) {
    void *dst_raw = cursor->write_ptr;
    EnbQuadWordBlock *blk = dst_raw;
    cursor->write_ptr += 2;
    blk->word_0 = w0;
    blk->word_1 = w1;
    blk->word_2 = w2;
    blk->word_3 = w3;
}

static void enb_beam_push_vec4_f32(EnbGifStreamCursor *cursor, f32 x, f32 y, f32 z, u32 w_bits) {
    enb_beam_push_vec4_words(cursor, EnbBits_F32ToU32(x), EnbBits_F32ToU32(y), EnbBits_F32ToU32(z), w_bits);
}

void EnbParticleBeamPass_EmitDraw(EnbParticleBeamPass *pass, const EnbVec4f *center_vec) {
    EnbParticleMgr *mgr = enb_beam_get_mgr();
    void *pkt_raw = &mgr->packet_bufs[mgr->active_buf_idx];
    EnbGifStreamCursor *cursor = pkt_raw;
    const void *vif_tbl = (kEnbRoData_Table_481[0] != 0U) ? kEnbRoData_Table_1426 : kEnbRoData_Table_1427;

    enb_beam_push_u64(cursor, enb_vif_pack_ref_addr(vif_tbl));
    enb_beam_push_u64(cursor, 0ULL);

    if (kEnbRoData_Table_481[0] != 0U) {
        u32 one_bits = EnbBits_F32ToU32(1.0f);
        EnbParticleDmaPair *dma_pair;
        EnbGifStreamCursor dma_cur;

        enb_beam_push_vec4_words(cursor, 0x10000004U, 0U, 0U, 0x6C040084U);
        enb_beam_push_vec4_words(cursor, 0U, 0U, 0U, 0U);
        enb_beam_push_vec4_f32(cursor, -pass->scale_10, -pass->scale_10, 0.0f, one_bits);
        enb_beam_push_vec4_words(cursor, 0x1F0U, 0x1F0U, 0U, 0U);
        enb_beam_push_vec4_f32(cursor, pass->scale_10, pass->scale_10, 0.0f, one_bits);

        dma_pair = &mgr->dma_pairs[mgr->active_dma_idx];
        dma_cur.base_address = 0U;
        dma_cur.write_ptr = dma_pair->write_ptr;

        enb_beam_push_vec4_words(&dma_cur, 0x70000001U, 0U, 0U, 0x6C01C001U);
        enb_beam_push_vec4_f32(&dma_cur, center_vec->x, center_vec->y, center_vec->z, EnbBits_F32ToU32(center_vec->w));
        dma_pair->write_ptr = dma_cur.write_ptr;

        enb_d0_kick_tadr_chain(dma_pair->base_ptr, ENB_DMA_CHCR_CHAIN_MEM2DEV);

        mgr->active_dma_idx ^= 1U;
        dma_pair = &mgr->dma_pairs[mgr->active_dma_idx];
        dma_pair->write_ptr = dma_pair->base_ptr;
    }

    if (kEnbRoData_Table_481[0] != 0U) {
        EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 5);
        u64 tex0 = 0ULL;
        u64 tex1 = 0ULL;

        memcpy(&tex0, &rec->slot_bytes[0x20], sizeof(tex0));
        memcpy(&tex1, &rec->slot_bytes[0x28], sizeof(tex1));

        enb_beam_push_vec4_words(cursor, 0x10000004U, 0U, 0U, 0x50000004U);
        enb_beam_push_u64(cursor, 0x1000000400008003ULL);
        enb_beam_push_u64(cursor, ENB_GIF_REG_AD);
        enb_beam_push_u64(cursor, 0ULL);
        enb_beam_push_u64(cursor, ENB_GS_REG_TEXFLUSH);
        enb_beam_push_u64(cursor, tex1);
        enb_beam_push_u64(cursor, ENB_GS_REG_TEX1_1);
        enb_beam_push_u64(cursor, tex0);
        enb_beam_push_u64(cursor, ENB_GS_REG_TEX0_1);
    }

    enb_d0_kick_chain(kEnbRoData_Table_1423, ENB_DMA_CHCR_CHAIN_GO);
}

void EnbParticleBeamPass_InitTweaker(EnbParticleBeamPass *pass, EnbDebugPanelView *parent) {
    const void *folder_raw = kEnbRoData_Table_2026;
    const void *sub_raw = kEnbRoData_Table_2034;
    void *beam_folder_raw = EnbTweakerFolder_Create(parent, folder_raw);
    EnbDebugPanelView *folder = EnbTweakerFolder_Create(beam_folder_raw, sub_raw);
    f32 step_01 = EnbBits_U32ToF32(0x3DCCCCCDU);
    f32 step_001 = EnbBits_U32ToF32(0x3C23D70AU);

    enb_beam_add_float_item(folder, kEnbRoData_Table_2054, gEnbBss_Buffer_282, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2055, gEnbBss_Buffer_283, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2056, gEnbBss_Buffer_284, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2057, gEnbBss_Buffer_288, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2058, gEnbBss_Buffer_289, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2059, gEnbBss_Buffer_290, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2060, gEnbBss_Buffer_285, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2061, gEnbBss_Buffer_286, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2062, gEnbBss_Buffer_287, 1, -30.0f, 30.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2035, gEnbBss_Buffer_292, 1, 0.0f, 30.0f, step_01);
    enb_beam_add_int_item(folder, kEnbRoData_Table_2037, gEnbBss_Buffer_291, 0, 0x273C, 0xA, 1);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2063, &pass->scale_10, 1, 0.0f, 100.0f, step_01);
    enb_beam_add_float_item(folder, kEnbRoData_Table_2041, kEnbRoData_Table_482, 1, step_001, 100.0f, step_001);
    enb_beam_add_int_item(folder, kEnbRoData_Table_2044, kEnbRoData_Table_481, 0, 1, 1, 1);
}

void EnbParticleBeamPass_EnqueueItem(void *pass_raw, EnbParticleEmitter *emitter) {
    u32 slot_idx = emitter->emit_counter % 0x3EU;
    EnbParticleBlockDesc *blk = emitter->block;
    void *slot_a_raw = blk->slot_a;
    void *slot_b_raw = blk->slot_b;
    EnbParticleSlotA *slot_a = slot_a_raw;
    EnbParticleSlotB *slot_b = slot_b_raw;

    (void)pass_raw;
    slot_a[slot_idx].active_flag = 1U;
    slot_a[slot_idx].timer_word = 0U;
    slot_a[slot_idx].slot_param = emitter->emit_param;
    Sce_InternalHelper_189(&slot_b[slot_idx].vec_10, &emitter->vec_20);

    slot_b[slot_idx].vec_00 = emitter->vec_40;
    slot_b[slot_idx].vec_10.w = 1.0f;
    blk->active_count += 1U;
}

static void enb_beam_emit_chunk_dma(EnbParticleChunk *chunk, f32 fade_dist_sq) {
    EnbParticleMgr *mgr = enb_beam_get_mgr();
    EnbParticleDmaPair *dma_pair = &mgr->dma_pairs[mgr->active_dma_idx];
    EnbGifStreamCursor cur;
    u32 count = chunk->count;
    u32 idx = chunk->phase_20;
    u32 one_bits = EnbBits_F32ToU32(1.0f);
    void *data_b_ptr = &chunk->data_b[idx];
    void *data_a_ptr = &chunk->data_a[idx];

    cur.base_address = 0U;
    cur.write_ptr = dma_pair->write_ptr;

    enb_beam_push_vec4_words(&cur, 0x10000003U, 0U, 0U, 0U);
    enb_beam_push_vec4_words(&cur, 0U, 0U, 0U, 0x00010003U);
    enb_beam_push_vec4_words(&cur, 0x3A83126FU, EnbBits_F32ToU32(fade_dist_sq), one_bits, count);
    enb_beam_push_vec4_words(&cur, 0U, 0U, 0U, 0x00010003U);
    enb_beam_push_vec4_words(&cur, 0x30000001U, (u32)(uptr)&chunk->phase_20, 0U, 0U);
    enb_beam_push_vec4_words(&cur, 0x10000001U, 0U, 0U, 0U);
    enb_beam_push_vec4_words(&cur, 0U, 0U, 0U, 0x00000004U | (count << 17));
    enb_beam_push_vec4_words(&cur, 0x30000001U | (count << 1), (u32)(uptr)data_b_ptr, 0U, 0U);
    enb_beam_push_vec4_words(&cur, 0x10000001U, 0U, 0U, 0U);
    enb_beam_push_vec4_words(&cur, 0U, 0U, 0U, 0x00000082U | (count << 16));
    enb_beam_push_vec4_words(&cur, 0x30000001U | count, (u32)(uptr)data_a_ptr, 0U, 0U);
    enb_beam_push_vec4_words(&cur, 0x70000001U, 0U, 0U, 0U);
    enb_beam_push_vec4_words(&cur, 0x14000000U, 0x10000003U, 0U, 0U);

    enb_d0_kick_kseg0_chain(dma_pair->base_ptr);
    mgr->active_dma_idx ^= 1U;
    dma_pair = &mgr->dma_pairs[mgr->active_dma_idx];
    dma_pair->write_ptr = dma_pair->base_ptr;
}

void EnbParticleBeamPass_FlushBatch(EnbParticleBeamPass *pass, void *unused_a, void *unused_b,
                                    EnbParticleBatchHeader *batch, EnbParticleEmitter *emitter) {
    u32 run_mask = 0U;
    f32 fade_dist_sq = 0.0f;
    EnbParticleChunk *chunk;

    (void)unused_a;
    (void)unused_b;
    if (emitter->dirty_flag_a != 0U) {
        run_mask = 1U;
    }
    emitter->dirty_flag_a = 0U;

    if (batch->total_count == 0U) {
        return;
    }

    EnbParticleBeamPass_EmitDraw(pass, &emitter->vec_10);
    memcpy(&fade_dist_sq, kEnbRoData_Table_482, sizeof(fade_dist_sq));
    FlushCache(0);

    for (chunk = batch->head; chunk != NULL; chunk = chunk->next) {
        f32 step_dt = EnbBits_U32ToF32(emitter->step_dt_bits);

        if (chunk->count == 0U) {
            continue;
        }
        if (step_dt != 0.0f) {
            enb_beam_emit_chunk_dma(chunk, fade_dist_sq);
        }

        if ((run_mask & (1U << chunk->bit_idx)) != 0U) {
            EnbParticleMgr *mgr = enb_beam_get_mgr();
            void *pkt_raw = &mgr->packet_bufs[mgr->active_buf_idx];
            EnbGifStreamCursor *cur = pkt_raw;
            u32 idx = chunk->phase_20;
            void *data_b_ptr = &chunk->data_b[idx];

            enb_beam_push_vec4_words(cur, 0x30000000U | (chunk->count << 1), (u32)(uptr)data_b_ptr, 0U, 0U);
            if (kEnbRoData_Table_481[0] != 0U) {
                enb_beam_push_vec4_words(cur, 0U, 0U, 0U, 0x6C01C000U);
                enb_beam_push_u64(cur, 0x50AB400000008000ULL | (u64)chunk->count);
                enb_beam_push_u64(cur, 0x53153ULL);
                enb_beam_push_vec4_words(cur, 0x6C00C001U | (chunk->count << 17), 0U, 0U, 0U);
            } else {
                enb_beam_push_vec4_words(cur, 0U, 0U, 0U, 0x6C02C000U);
                enb_beam_push_vec4_words(cur, 0U, 0U, 0U, chunk->count);
                enb_beam_push_u64(cur, 0x2020400000008000ULL | (u64)chunk->count);
                enb_beam_push_u64(cur, 0x51ULL);
                enb_beam_push_vec4_words(cur, 0x6C00C002U | (chunk->count << 17), 0U, 0U, 0U);
            }
            enb_beam_push_vec4_words(cur, 0x10000000U, 0U, 0x14000000U, 0x10000000U);
        }

        if (step_dt != 0.0f) {
            void *spr_buf = EnbScratchHeap_Alloc(0xC80U);
            u32 idx = chunk->phase_20;
            void *data_b_ptr = &chunk->data_b[idx];
            void *data_a_ptr = &chunk->data_a[idx];
            const u32 *spr_words = spr_buf;

            enb_spr_vu1_transfer_offsets(spr_buf, 0xC1U, data_b_ptr, chunk->count << 1, 0x40U,
                                         data_a_ptr, chunk->count, 0x820U);
            chunk->phase_20 = spr_words[0x30 / 4] % chunk->cap_08;
            chunk->count = spr_words[0x34 / 4];
            EnbScratchHeap_FreeLastBlock();
        }
    }
}

void EnbParticleBeamPass_Destroy(EnbParticleBeamPass *pass) {
    void *state_raw = gEnbBss_Buffer_282;
    EnbParticleDefaultParams *def = state_raw;
    const void *zero_raw = kEnbRoData_Table_1874;
    const EnbVec4f *zero_v = zero_raw;

    def->vec_00 = *zero_v;
    def->vec_10 = *zero_v;
    def->vec_20 = *zero_v;
    def->vec_20.z = EnbBits_U32ToF32(0x3DCCCCCDU);
    def->col_r = 0x40;
    def->col_g = 0x80;
    def->col_b = 0x80;
    def->col_a = 0x7F;
    def->life = 0x3E8;
    def->param_44 = -1;
    def->param_48 = 0x5D;
    def->param_4c = 0x5A;
    def->param_50 = 1;
    def->scale = 3.0f;

    pass->scale_10 = 5.0f;
}

void EnbParticleBeamPass_Noop(void *pass_raw) {
    (void)pass_raw;
}

s32 EnbParticleBeamPass_GetDrawBucket(void *pass_raw) {
    (void)pass_raw;
    return 5;
}

void *EnbParticleBeamPass_GetState(void *pass_raw) {
    (void)pass_raw;
    return gEnbBss_Buffer_282;
}
