#include "render/particle_pass_sprite.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"
#include <string.h>

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void enb_sprite_ensure_arena_init(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_302);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_sprite_add_int_item(EnbDebugPanelView *folder, const void *label_tbl, const void *target_raw,
                                    s32 min_v, s32 max_v, s32 step_v, s32 flag_v) {
    void *item;

    enb_sprite_ensure_arena_init();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbConstPtrConv tgt;
        const char *lbl = label_tbl;
        tgt.ro = target_raw;
        EnbTweakerIntItem_Init(item, lbl, tgt.rw, min_v, max_v, step_v, flag_v);
    }
    folder->vtable.widget->add_child(folder, item, 1);
}

static void enb_sprite_add_float_item(EnbDebugPanelView *folder, const void *label_tbl, const void *target_raw,
                                      s32 prec_v, f32 min_v, f32 max_v, f32 step_v) {
    void *item;

    enb_sprite_ensure_arena_init();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbConstPtrConv tgt;
        const char *lbl = label_tbl;
        tgt.ro = target_raw;
        EnbTweakerFloatItem_Init(item, lbl, tgt.rw, prec_v, min_v, max_v, step_v);
    }
    folder->vtable.widget->add_child(folder, item, 1);
}

static EnbParticleMgr *enb_sprite_get_mgr(void) {
    void *mgr_raw = gEnbScene_MapEnvSystemPtr->reserved_00 + 0x35C;
    EnbParticleMgr **slot = mgr_raw;
    return *slot;
}

static void enb_sprite_push_u64(EnbGifStreamCursor *cursor, u64 val) {
    u64 *out = cursor->write_ptr;
    cursor->write_ptr += 1;
    *out = val;
}

static void enb_sprite_push_vec4_words(EnbGifStreamCursor *cursor, u32 w0, u32 w1, u32 w2, u32 w3) {
    void *dst_raw = cursor->write_ptr;
    EnbQuadWordBlock *blk = dst_raw;
    cursor->write_ptr += 2;
    blk->word_0 = w0;
    blk->word_1 = w1;
    blk->word_2 = w2;
    blk->word_3 = w3;
}

static void enb_sprite_push_vec4_f32(EnbGifStreamCursor *cursor, f32 x, f32 y, f32 z, u32 w_bits) {
    enb_sprite_push_vec4_words(cursor, EnbBits_F32ToU32(x), EnbBits_F32ToU32(y), EnbBits_F32ToU32(z), w_bits);
}

void EnbParticleSpritePass_InitTweaker(EnbParticleSpritePass *pass, EnbDebugPanelView *parent) {
    const void *folder_raw = kEnbRoData_Table_2052;
    const void *sub_raw = kEnbRoData_Table_2034;
    void *sprite_folder_raw = EnbTweakerFolder_Create(parent, folder_raw);
    EnbDebugPanelView *folder = EnbTweakerFolder_Create(sprite_folder_raw, sub_raw);
    f32 step_01 = EnbBits_U32ToF32(0x3DCCCCCDU);
    f32 step_001 = EnbBits_U32ToF32(0x3C23D70AU);

    (void)pass;
    enb_sprite_add_float_item(folder, kEnbRoData_Table_2035, gEnbBss_Buffer_296, 1, 0.0f, 30.0f, step_01);
    enb_sprite_add_int_item(folder, kEnbRoData_Table_2036, gEnbBss_Buffer_295, 0, 0x258, 1, 0);
    enb_sprite_add_int_item(folder, kEnbRoData_Table_2037, gEnbBss_Buffer_294, 0, 0x273C, 0xA, 1);
    enb_sprite_add_float_item(folder, kEnbRoData_Table_2041, kEnbRoData_Table_482, 1, step_001, 100.0f, step_001);
    enb_sprite_add_int_item(folder, kEnbRoData_Table_2044, kEnbRoData_Table_481, 0, 1, 1, 1);
    enb_sprite_add_float_item(folder, kEnbRoData_Table_2053, kEnbRoData_Table_483, 1, 0.0f, 20.0f, step_001);
}

void EnbParticleSpritePass_EnqueueItem(void *pass_raw, EnbParticleEmitter *emitter) {
    u32 idx = emitter->emit_counter;
    u32 slot_idx = idx % 0x3EU;
    EnbParticleBlockDesc *blk = emitter->block;
    void *slot_a_raw = blk->slot_a;
    void *slot_b_raw = blk->slot_b;
    EnbParticleSlotA *slot_a = slot_a_raw;
    EnbParticleSlotB *slot_b = slot_b_raw;

    (void)pass_raw;
    emitter->emit_counter = idx + 1U;
    slot_a[slot_idx].active_flag = 1U;
    slot_a[slot_idx].timer_word = 0U;
    slot_a[slot_idx].slot_param = emitter->emit_param;
    Sce_InternalHelper_189(&slot_b[slot_idx].vec_10, &emitter->vec_20);

    slot_b[slot_idx].vec_00 = emitter->vec_40;
    slot_b[slot_idx].vec_10.w = 1.0f;
    emitter->active_count_8c += 1;
    blk->active_count += 1U;
}

void EnbParticleSpritePass_EmitHeader(EnbParticleSpritePass *pass) {
    EnbParticleMgr *mgr = enb_sprite_get_mgr();
    void *cur_raw = &mgr->nodes_b[2];
    EnbGifStreamCursor *cursor = cur_raw;
    const void *vif_tbl = (kEnbRoData_Table_481[0] != 0U) ? kEnbRoData_Table_1426 : kEnbRoData_Table_1427;

    (void)pass;
    enb_sprite_push_u64(cursor, enb_vif_pack_ref_addr(vif_tbl));
    enb_sprite_push_u64(cursor, 0ULL);

    if (kEnbRoData_Table_481[0] != 0U) {
        EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 5);
        u64 tex0 = 0ULL;
        u64 tex1 = 0ULL;

        memcpy(&tex0, &rec->slot_bytes[0x20], sizeof(tex0));
        memcpy(&tex1, &rec->slot_bytes[0x28], sizeof(tex1));

        enb_sprite_push_vec4_words(cursor, 0x10000005U, 0U, 0U, 0x50000005U);
        enb_sprite_push_u64(cursor, 0x1000000500008004ULL);
        enb_sprite_push_u64(cursor, ENB_GIF_REG_AD);
        enb_sprite_push_u64(cursor, 0ULL);
        enb_sprite_push_u64(cursor, ENB_GS_REG_TEXFLUSH);
        enb_sprite_push_u64(cursor, ENB_SPRITE_GS_TEXA_VAL);
        enb_sprite_push_u64(cursor, ENB_GS_REG_TEXA);
        enb_sprite_push_u64(cursor, tex1);
        enb_sprite_push_u64(cursor, ENB_GS_REG_TEX1_1);
        enb_sprite_push_u64(cursor, tex0);
        enb_sprite_push_u64(cursor, ENB_GS_REG_TEX0_1);
    }

    enb_sprite_push_vec4_words(cursor, 0x10000004U, 0U, 0U, 0x50000004U);
    enb_sprite_push_u64(cursor, 0x1000000400008003ULL);
    enb_sprite_push_u64(cursor, ENB_GIF_REG_AD);
    enb_sprite_push_u64(cursor, 0ULL);
    enb_sprite_push_u64(cursor, ENB_GS_REG_PABE);
    enb_sprite_push_u64(cursor, ENB_SPRITE_GS_ALPHA_VAL);
    enb_sprite_push_u64(cursor, ENB_GS_REG_ALPHA_1);
    enb_sprite_push_u64(cursor, ENB_SPRITE_GS_TEST_ZGE_VAL);
    enb_sprite_push_u64(cursor, ENB_GS_REG_TEST_1);

    enb_d0_kick_chain(kEnbRoData_Table_1424, ENB_DMA_CHCR_CHAIN_GO);
}

void EnbParticleSpritePass_BuildMatrix(EnbParticleSpritePass *pass, EnbDrawViewport *viewport,
                                       const EnbParticleTexHeaderArg *tex_arg) {
    EnbGifStreamCursor *cursor = viewport->gif_cursor;

    (void)pass;
    EnbParticle_PackGsTexHeader(tex_arg, viewport);

    if (kEnbRoData_Table_481[0] != 0U) {
        void *env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
        EnbParticleEnvView *env_view = env_view_raw;
        const f32 *proj = env_view->proj_ptr;
        const EnbScreenTexDesc *tex_top = viewport->tex_stack_top;
        s32 span = tex_top->viewport_rect.x1 - tex_top->viewport_rect.x0;
        f32 scale = (f32)span / 512.0f;
        f32 neg_half_z = -proj[2] * scale;
        f32 pos_half_z = proj[2] * scale;
        u32 one_bits = EnbBits_F32ToU32(1.0f);

        enb_sprite_push_vec4_words(cursor, 0x10000005U, 0U, 0U, 0x6C050084U);
        enb_sprite_push_vec4_words(cursor, 0U, 0U, 0U, 0U);
        enb_sprite_push_vec4_f32(cursor, neg_half_z, neg_half_z, 0.0f, one_bits);
        enb_sprite_push_vec4_words(cursor, 0x1F0U, 0x1F0U, 0U, 0U);
        enb_sprite_push_vec4_f32(cursor, pos_half_z, pos_half_z, 0.0f, one_bits);
        enb_sprite_push_vec4_words(cursor, 0U, EnbBits_F32ToU32(proj[1]), EnbBits_F32ToU32(proj[0] - proj[1]), one_bits);
    }

    {
        const EnbScreenTexDesc *tex_top = viewport->tex_stack_top;
        u64 zbuf_reg = tex_top->clut_or_misc | (1ULL << 32);
        u32 dma_cnt = 0U;
        u64 dma_ret = 0ULL;
        u64 zbuf_copy = 0ULL;

        DmaPacket_WriteRetTag(&dma_cnt, 2U);
        DmaPacket_WriteCntTag(&dma_ret, 2U);
        {
            void *pkt_raw = cursor;
            GifPacket_PushQuad(pkt_raw, &dma_cnt, &dma_ret);
        }
        EnbGifStream_PushAdTag(cursor, 1U, 1);
        EnbParticleGif_PushZbuf1(cursor, EnbGsZbufReg_Copy(&zbuf_copy, &zbuf_reg));
    }
}

static void enb_sprite_emit_chunk_dma(EnbParticleChunk *chunk, EnbParticleEmitter *emitter,
                                      const f32 *row_vec, f32 dist_sq, f32 t0, f32 t1, f32 size_scale) {
    EnbParticleMgr *mgr = enb_sprite_get_mgr();
    EnbParticleDmaPair *dma_pair;
    EnbGifStreamCursor cur;
    u32 count = chunk->count;
    u32 one_bits = EnbBits_F32ToU32(1.0f);
    u32 neg_one_bits = EnbBits_F32ToU32(-1.0f);

    mgr->active_dma_idx ^= 1U;
    dma_pair = &mgr->dma_pairs[mgr->active_dma_idx];
    dma_pair->write_ptr = dma_pair->base_ptr;

    cur.base_address = 0U;
    cur.write_ptr = dma_pair->write_ptr;

    enb_sprite_push_vec4_words(&cur, 0x10000002U, 0U, 0U, 0x6C02C001U);
    enb_sprite_push_vec4_f32(&cur, emitter->vec_10.x, emitter->vec_10.y, emitter->vec_10.z, EnbBits_F32ToU32(emitter->vec_10.w));
    enb_sprite_push_vec4_f32(&cur, row_vec[0], row_vec[1], row_vec[2], one_bits);
    enb_sprite_push_vec4_words(&cur, 0x10000002U, 0U, 0U, 0x6C02C004U);
    enb_sprite_push_vec4_words(&cur, one_bits, one_bits, one_bits, one_bits);
    enb_sprite_push_vec4_words(&cur, one_bits, neg_one_bits, one_bits, one_bits);
    enb_sprite_push_vec4_words(&cur, 0x10000002U, 0U, 0U, 0x6C02C007U);
    enb_sprite_push_vec4_f32(&cur, chunk->vec_10.x, chunk->vec_10.y, chunk->vec_10.z, EnbBits_F32ToU32(chunk->vec_10.w));
    enb_sprite_push_vec4_f32(&cur, t0, t1, 1.0f / (t1 - t0), EnbBits_F32ToU32(size_scale));

    enb_d0_kick_tadr_chain(dma_pair->base_ptr, ENB_DMA_CHCR_CHAIN_MEM2DEV);

    mgr->active_dma_idx ^= 1U;
    dma_pair = &mgr->dma_pairs[mgr->active_dma_idx];
    dma_pair->write_ptr = dma_pair->base_ptr;
    cur.write_ptr = dma_pair->write_ptr;

    enb_sprite_push_vec4_words(&cur, 0x10000003U, 0U, 0U, 0U);
    enb_sprite_push_vec4_words(&cur, 0U, 0U, 0U, 0x6C010000U);
    enb_sprite_push_vec4_words(&cur, 0x3A83126FU, EnbBits_F32ToU32(dist_sq), one_bits, 0x3EU);
    enb_sprite_push_vec4_words(&cur, 0U, 0U, 0U, 0x6C010003U);
    enb_sprite_push_vec4_words(&cur, 0x30000001U, (u32)(uptr)&chunk->phase_20, 0U, 0U);
    enb_sprite_push_vec4_words(&cur, 0x10000001U, 0U, 0U, 0U);
    enb_sprite_push_vec4_words(&cur, 0U, 0U, 0U, 0x6C000020U | (count << 17));
    enb_sprite_push_vec4_words(&cur, 0x30000000U | (count << 1), (u32)(uptr)chunk->data_b, 0U, 0U);
    enb_sprite_push_vec4_words(&cur, 0x10000001U, 0U, 0U, 0U);
    enb_sprite_push_vec4_words(&cur, 0U, 0U, 0U, 0x6C00009EU | (count << 16));
    enb_sprite_push_vec4_words(&cur, 0x30000000U | count, (u32)(uptr)chunk->data_a, 0U, 0U);
    enb_sprite_push_vec4_words(&cur, 0x70000001U, 0U, 0U, 0U);
    enb_sprite_push_vec4_words(&cur, 0x14000000U, 0x10000003U, 0U, 0U);

    enb_d0_kick_kseg0_chain(dma_pair->base_ptr);
    mgr->active_dma_idx ^= 1U;
    dma_pair = &mgr->dma_pairs[mgr->active_dma_idx];
    dma_pair->write_ptr = dma_pair->base_ptr;
}

void EnbParticleSpritePass_FlushBatch(EnbParticleSpritePass *pass, void *unused_a, void *unused_b,
                                      EnbParticleBatchHeader *batch, EnbParticleEmitter *emitter) {
    u32 mask_a = 0U;
    u32 mask_b = 0U;
    u32 chunk_idx = 0U;
    f32 fade_dist_sq = 0.0f;
    f32 size_scale = 0.0f;
    EnbParticleChunk *chunk;

    (void)unused_a;
    (void)unused_b;
    if (emitter->active_count_8c > 0) {
        if (emitter->dirty_flag_a != 0U) {
            mask_a = 1U;
        }
        if (emitter->dirty_flag_b != 0U) {
            emitter->active_count_8c = 0;
            mask_b = 1U;
            emitter->active_count_88 = 0;
        }
    }
    emitter->dirty_flag_a = 0U;
    emitter->dirty_flag_b = 0U;

    if (mask_b == 0U && mask_a == 0U) {
        return;
    }

    EnbParticleSpritePass_EmitHeader(pass);
    memcpy(&fade_dist_sq, kEnbRoData_Table_482, sizeof(fade_dist_sq));
    memcpy(&size_scale, kEnbRoData_Table_483, sizeof(size_scale));
    FlushCache(0);

    for (chunk = batch->head; chunk != NULL; chunk = chunk->next, chunk_idx += 1U) {
        f32 dist_sq = fade_dist_sq;
        f32 row_vec[3] = {0.0f, 0.0f, 0.0f};
        f32 t0 = 0.0f;
        f32 t1 = 1.0f;

        if (chunk->count == 0U) {
            continue;
        }

        chunk->phase_20 = 0U;
        if (emitter->slot_table != NULL) {
            EnbParticleSlotOwner *owner = emitter->slot_table[emitter->slot_idx + 0x1149];
            if (owner != NULL && owner->metrics != NULL) {
                f32 val = owner->metrics->scale_2c;
                dist_sq = val * val;
            }
        }
        memcpy(row_vec, &gEnbBss_Buffer_277[(chunk_idx & 0xFU) * 0x10U], sizeof(row_vec));
        if (chunk->emitter_desc != NULL && chunk->emitter_desc->params != NULL) {
            t0 = chunk->emitter_desc->params->time_start;
            t1 = chunk->emitter_desc->params->time_end;
        }

        enb_sprite_emit_chunk_dma(chunk, emitter, row_vec, dist_sq, t0, t1, size_scale);

        {
            EnbDrawPacketBuffer *pkt_buf = &emitter->packet_bufs[emitter->active_buf_idx];
            EnbGifStreamCursor cur;
            void *spr_buf = EnbScratchHeap_Alloc(0x1000U);
            u32 vif_cnt = chunk->count << 1;

            cur.base_address = 0U;
            cur.write_ptr = pkt_buf->write_ptr;

            enb_sprite_push_vec4_words(&cur, 0x30000001U, (u32)(uptr)&chunk->phase_20, 0U, 0x6C01C000U);
            enb_sprite_push_vec4_words(&cur, 0x30000000U | vif_cnt, (u32)(uptr)chunk->data_b, 0U, 0U);
            if (kEnbRoData_Table_481[0] != 0U) {
                enb_sprite_push_u64(&cur, 0x50AB400000008000ULL | (u64)chunk->count);
                enb_sprite_push_u64(&cur, 0x53153ULL);
                enb_sprite_push_vec4_words(&cur, 0x6C00C001U | (chunk->count << 17), 0U, 0U, 0U);
            } else {
                enb_sprite_push_vec4_words(&cur, 0U, 0U, 0U, 0x6C02C000U);
                enb_sprite_push_vec4_words(&cur, 0U, 0U, 0U, chunk->count);
                enb_sprite_push_u64(&cur, 0x2020400000008000ULL | (u64)chunk->count);
                enb_sprite_push_u64(&cur, 0x51ULL);
                enb_sprite_push_vec4_words(&cur, 0x6C00C002U | (chunk->count << 17), 0U, 0U, 0U);
            }
            enb_sprite_push_vec4_words(&cur, 0x10000000U, 0U, 0x14000000U, 0x10000000U);
            pkt_buf->write_ptr = cur.write_ptr;

            enb_spr_vu1_transfer(spr_buf, 0xDDU, chunk->data_b, vif_cnt, chunk->data_a, chunk->count);
            {
                const u32 *spr_words = spr_buf;
                u32 new_count = spr_words[0x34 / 4];

                chunk->phase_20 = spr_words[0x30 / 4] % chunk->cap_08;
                chunk->count = new_count;
                emitter->active_count_8c += (s32)new_count;
                if (new_count != 0U) {
                    emitter->active_count_88 += 1;
                }
            }
            EnbScratchHeap_FreeLastBlock();
        }
    }

    batch->total_count = (u32)emitter->active_count_8c;
    emitter->step_dt_bits = 0U;
    {
        EnbDrawPacketBuffer *pkt_buf = &emitter->packet_bufs[emitter->active_buf_idx];
        s32 qwc_used = (s32)(((uptr)pkt_buf->write_ptr - (uptr)pkt_buf->base_ptr) >> 4);

        if (qwc_used != 0) {
            EnbGifStreamCursor end_cur;
            end_cur.base_address = 0U;
            end_cur.write_ptr = pkt_buf->write_ptr;
            enb_sprite_push_u64(&end_cur, 0x60000000ULL);
            enb_sprite_push_u64(&end_cur, 0ULL);
            pkt_buf->write_ptr = end_cur.write_ptr;
        }
    }
}

void EnbParticleSpritePass_Destroy(EnbParticleSpritePass *pass) {
    void *state_raw = gEnbBss_Buffer_293;
    EnbParticleDefaultParams *def = state_raw;
    const void *zero_raw = kEnbRoData_Table_1874;
    const EnbVec4f *zero_v = zero_raw;

    (void)pass;
    def->vec_00 = *zero_v;
    def->vec_10 = *zero_v;
    def->vec_20 = *zero_v;
    def->vec_20.z = EnbBits_U32ToF32(0x3DCCCCCDU);
    def->col_r = 0x40;
    def->col_g = 0x80;
    def->col_b = 0x80;
    def->col_a = 0x7F;
    def->life = 0xC8;
    def->param_44 = -1;
    def->param_48 = 0x28;
    def->param_4c = 0x12C;
    def->param_50 = 1;
    def->scale = 1.0f;
}

s32 EnbParticleSpritePass_GetDrawBucket(void *pass_raw) {
    (void)pass_raw;
    return 5;
}

void *EnbParticleSpritePass_GetState(void *pass_raw) {
    (void)pass_raw;
    return gEnbBss_Buffer_293;
}
