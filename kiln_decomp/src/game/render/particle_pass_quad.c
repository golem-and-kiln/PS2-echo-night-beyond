#include "render/particle_pass_quad.h"
#include "render/particle_mgr.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"
#include <math.h>
#include <string.h>

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void enb_quad_ensure_arena_init(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_302);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_quad_add_int_item(EnbDebugPanelView *folder, const void *label_tbl, const void *target_raw,
                                  s32 min_v, s32 max_v, s32 step_v, s32 flag_v) {
    void *item;

    enb_quad_ensure_arena_init();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbConstPtrConv tgt;
        const char *lbl = label_tbl;
        tgt.ro = target_raw;
        EnbTweakerIntItem_Init(item, lbl, tgt.rw, min_v, max_v, step_v, flag_v);
    }
    folder->vtable.widget->add_child(folder, item, 1);
}

static void enb_quad_add_float_item(EnbDebugPanelView *folder, const void *label_tbl, const void *target_raw,
                                    s32 prec_v, f32 min_v, f32 max_v, f32 step_v) {
    void *item;

    enb_quad_ensure_arena_init();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbConstPtrConv tgt;
        const char *lbl = label_tbl;
        tgt.ro = target_raw;
        EnbTweakerFloatItem_Init(item, lbl, tgt.rw, prec_v, min_v, max_v, step_v);
    }
    folder->vtable.widget->add_child(folder, item, 1);
}

static EnbParticleMgr *enb_quad_get_mgr(void) {
    void *mgr_raw = gEnbScene_MapEnvSystemPtr->reserved_00 + 0x35C;
    EnbParticleMgr **slot = mgr_raw;
    return *slot;
}

static void enb_quad_push_u64(EnbGifStreamCursor *cursor, u64 val) {
    u64 *out = cursor->write_ptr;
    cursor->write_ptr += 1;
    *out = val;
}

static void enb_quad_push_vec4_words(EnbGifStreamCursor *cursor, u32 w0, u32 w1, u32 w2, u32 w3) {
    void *dst_raw = cursor->write_ptr;
    EnbQuadWordBlock *blk = dst_raw;
    cursor->write_ptr += 2;
    blk->word_0 = w0;
    blk->word_1 = w1;
    blk->word_2 = w2;
    blk->word_3 = w3;
}

static void enb_quad_push_vec4_f32(EnbGifStreamCursor *cursor, f32 x, f32 y, f32 z, u32 w_bits) {
    enb_quad_push_vec4_words(cursor, EnbBits_F32ToU32(x), EnbBits_F32ToU32(y), EnbBits_F32ToU32(z), w_bits);
}

void EnbParticleQuadPass_InitTweaker(EnbParticleQuadPass *pass, EnbDebugPanelView *parent) {
    const void *folder_raw = kEnbRoData_Table_2033;
    const void *sub_raw = kEnbRoData_Table_2034;
    void *quad_folder_raw = EnbTweakerFolder_Create(parent, folder_raw);
    EnbDebugPanelView *folder = EnbTweakerFolder_Create(quad_folder_raw, sub_raw);
    f32 step_01 = EnbBits_U32ToF32(0x3DCCCCCDU);
    f32 step_001 = EnbBits_U32ToF32(0x3C23D70AU);

    enb_quad_add_float_item(folder, kEnbRoData_Table_2035, gEnbBss_Buffer_301, 1, 0.0f, 30.0f, step_01);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2036, gEnbBss_Buffer_300, 0, 0x258, 1, 0);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2037, gEnbBss_Buffer_298, 0, 0x273C, 0xA, 1);
    enb_quad_add_float_item(folder, kEnbRoData_Table_2041, kEnbRoData_Table_482, 1, step_001, 100.0f, step_001);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2043, gEnbBss_Buffer_299, 0, 0x64, 1, 1);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2044, kEnbRoData_Table_481, 0, 1, 1, 1);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2045, &pass->param_10, 0, 0xFF, 1, 0);
    enb_quad_add_float_item(folder, kEnbRoData_Table_2046, &pass->param_14, 1, 0.0f, 20.0f, step_01);
    enb_quad_add_float_item(folder, kEnbRoData_Table_2047, &pass->param_18, 1, 0.0f, 10.0f, step_01);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2048, &pass->param_1c, 0, 0x1F4, 1, 0);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2049, &pass->param_20, 0, 0x1F4, 1, 0);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2050, &pass->param_24, 0, 0x64, 1, 0);
    enb_quad_add_int_item(folder, kEnbRoData_Table_2051, &pass->param_28, 0, 0x64, 1, 0);
}

void EnbParticleQuadPass_EnqueueItem(void *pass_raw, EnbParticleEmitter *emitter) {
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
    emitter->flag_3c_clear = 0U;
    emitter->active_count_8c += 1;
    blk->active_count += 1U;
}

void EnbParticleQuadPass_EmitDraw(EnbParticleQuadPass *pass) {
    EnbParticleMgr *mgr = enb_quad_get_mgr();
    void *cur_raw = &mgr->nodes_b[1];
    EnbGifStreamCursor *cursor = cur_raw;
    const void *vif_tbl = (kEnbRoData_Table_481[0] != 0U) ? kEnbRoData_Table_1426 : kEnbRoData_Table_1427;

    (void)pass;
    enb_quad_push_u64(cursor, enb_vif_pack_ref_addr(vif_tbl));
    enb_quad_push_u64(cursor, 0ULL);

    if (kEnbRoData_Table_481[0] != 0U) {
        EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 6);
        u64 tex0 = 0ULL;
        u64 tex1 = 0ULL;

        memcpy(&tex0, &rec->slot_bytes[0x20], sizeof(tex0));
        memcpy(&tex1, &rec->slot_bytes[0x28], sizeof(tex1));

        enb_quad_push_vec4_words(cursor, 0x10000004U, 0U, 0U, 0x50000004U);
        enb_quad_push_u64(cursor, 0x1000000400008003ULL);
        enb_quad_push_u64(cursor, ENB_GIF_REG_AD);
        enb_quad_push_u64(cursor, 0ULL);
        enb_quad_push_u64(cursor, ENB_GS_REG_TEXFLUSH);
        enb_quad_push_u64(cursor, tex1);
        enb_quad_push_u64(cursor, ENB_GS_REG_TEX1_1);
        enb_quad_push_u64(cursor, tex0);
        enb_quad_push_u64(cursor, ENB_GS_REG_TEX0_1);
    }

    enb_quad_push_vec4_words(cursor, 0x10000002U, 0U, 0U, 0x50000002U);
    enb_quad_push_u64(cursor, ENB_GIF_TAG_AD_SINGLE_EOP);
    enb_quad_push_u64(cursor, ENB_GIF_REG_AD);
    enb_quad_push_u64(cursor, ENB_ALPHA_BLEND_STD);
    enb_quad_push_u64(cursor, ENB_GS_REG_ALPHA_1);

    enb_d0_kick_chain(kEnbRoData_Table_1425, ENB_DMA_CHCR_CHAIN_GO);
}

void EnbParticleQuadPass_BuildMatrix(EnbParticleQuadPass *pass, EnbDrawViewport *viewport,
                                     const EnbParticleTexHeaderArg *tex_arg) {
    EnbParticle_PackGsTexHeader(tex_arg, viewport);

    if (kEnbRoData_Table_481[0] != 0U) {
        EnbGifStreamCursor *cursor = viewport->gif_cursor;
        EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, pass->slot_id);
        void *env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
        EnbParticleEnvView *env_view = env_view_raw;
        const f32 *proj = env_view->proj_ptr;
        const EnbScreenTexDesc *tex_top = viewport->tex_stack_top;
        u64 tex0 = 0ULL;
        u32 tw;
        u32 th;
        u32 u_max;
        u32 v_max;
        s32 span = tex_top->viewport_rect.x1 - tex_top->viewport_rect.x0;
        f32 scale = (f32)span / 512.0f;
        f32 neg_half_z = -proj[2] * scale;
        f32 pos_half_z = proj[2] * scale;
        u32 one_bits = EnbBits_F32ToU32(1.0f);

        memcpy(&tex0, &rec->slot_bytes[0x20], sizeof(tex0));
        tw = (u32)((tex0 >> 26) & 0xFU);
        th = (u32)((tex0 >> 30) & 0xFU);
        u_max = ((1U << tw) - 1U) << 4;
        v_max = ((1U << th) - 1U) << 4;

        enb_quad_push_vec4_words(cursor, 0x10000005U, 0U, 0U, 0x6C050084U);
        enb_quad_push_vec4_words(cursor, 0U, 0U, 0U, 0U);
        enb_quad_push_vec4_f32(cursor, neg_half_z, neg_half_z, 0.0f, one_bits);
        enb_quad_push_vec4_words(cursor, u_max, v_max, 0U, 0U);
        enb_quad_push_vec4_f32(cursor, pos_half_z, pos_half_z, 0.0f, one_bits);
        enb_quad_push_vec4_words(cursor, 0U, EnbBits_F32ToU32(proj[1]), EnbBits_F32ToU32(proj[0] - proj[1]), one_bits);

        {
            u64 zbuf_reg = tex_top->clut_or_misc;
            u64 test_reg = zbuf_reg | (1ULL << 32);
            f32 dx = tex_arg->pos.x - viewport->camera.view_mat.m[3][0];
            f32 dy = tex_arg->pos.y - viewport->camera.view_mat.m[3][1];
            f32 dz = tex_arg->pos.z - viewport->camera.view_mat.m[3][2];
            f32 dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            f32 lod_f = (dist < pass->lod_dist) ? dist : 3.0f;
            u64 lod_u = (u64)CRT____fixunssfdi(lod_f);
            u64 tex1_reg = (lod_u << 17) | 0x1000DULL;
            u32 dma_cnt = 0U;
            u64 dma_ret = 0ULL;
            u64 zbuf_copy = 0ULL;
            u64 test_copy = 0ULL;

            DmaPacket_WriteRetTag(&dma_cnt, 3U);
            DmaPacket_WriteCntTag(&dma_ret, 3U);
            {
                void *pkt_raw = cursor;
                GifPacket_PushQuad(pkt_raw, &dma_cnt, &dma_ret);
            }
            EnbGifStream_PushAdTag(cursor, 1U, 2);
            EnbParticleGif_PushZbuf1(cursor, EnbGsZbufReg_Copy(&zbuf_copy, &zbuf_reg));
            EnbParticleGif_PushTest1(cursor, EnbGsTestReg_Copy(&test_copy, &test_reg));
            (void)tex1_reg;
        }
    }
}

void EnbParticleGif_PushTest1(EnbGifStreamCursor *cursor, const u64 *test_reg) {
    enb_quad_push_u64(cursor, *test_reg);
    enb_quad_push_u64(cursor, ENB_GS_REG_TEST_1);
}

void EnbParticleGif_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *zbuf_reg) {
    enb_quad_push_u64(cursor, *zbuf_reg);
    enb_quad_push_u64(cursor, ENB_GS_REG_ZBUF_1);
}

void EnbParticleQuadPass_FlushBatch(EnbParticleQuadPass *pass, void *unused_a, void *unused_b,
                                    EnbParticleBatchHeader *batch, EnbParticleEmitter *emitter) {
    u32 mask_a = 0U;
    u32 mask_b = 0U;
    EnbParticleChunk *chunk;

    (void)unused_a;
    (void)unused_b;
    if (emitter->active_count_8c > 0) {
        if (emitter->dirty_flag_a != 0U) {
            mask_a = 1U;
        }
        if (emitter->dirty_flag_b != 0U) {
            emitter->active_count_88 = 0;
            mask_b = 1U;
            emitter->active_count_8c = 0;
        }
    }
    emitter->dirty_flag_a = 0U;
    emitter->dirty_flag_b = 0U;

    if (mask_b == 0U && mask_a == 0U) {
        return;
    }

    EnbParticleQuadPass_EmitDraw(pass);
    FlushCache(0);

    for (chunk = batch->head; chunk != NULL; chunk = chunk->next) {
        u32 bit_flag = 1U << chunk->bit_idx;
        EnbParticleMgr *env_mgr = enb_quad_get_mgr();

        if (chunk->count == 0U) {
            continue;
        }

        if ((mask_b & bit_flag) != 0U) {
            EnbParticleDmaPair *dma_pair;
            void *pkt_base;
            u32 vif_cnt = chunk->count << 1;
            u32 vif_tag_0 = (chunk->count << 17) | 0x9EU;

            env_mgr->active_dma_idx ^= 1U;
            dma_pair = &env_mgr->dma_pairs[env_mgr->active_dma_idx];
            dma_pair->write_ptr = dma_pair->base_ptr;
            pkt_base = dma_pair->base_ptr;

            {
                EnbGifStreamCursor dma_cur;
                dma_cur.base_address = 0U;
                dma_cur.write_ptr = dma_pair->write_ptr;

                enb_quad_push_vec4_words(&dma_cur, 0x10000001U, 0U, 0U, 0x6C02C001U);
                enb_quad_push_vec4_f32(&dma_cur, 0.001f, pass->param_14, 1.0f, 0U);
                enb_quad_push_vec4_words(&dma_cur, 0x10000001U, 0U, 0U, 0x6C02C002U);
                enb_quad_push_vec4_words(&dma_cur, 0U, 0U, 0U, 0x6C04C004U);
                enb_quad_push_vec4_f32(&dma_cur, -1.0f, -1.0f, 0.0f, EnbBits_F32ToU32(1.0f));
                enb_quad_push_vec4_words(&dma_cur, 0U, 0U, 0U, 0U);
                enb_quad_push_vec4_f32(&dma_cur, 1.0f, 1.0f, 0.0f, EnbBits_F32ToU32(1.0f));
                enb_quad_push_vec4_f32(&dma_cur, 0.0f, 0.0f, 0.0f, EnbBits_F32ToU32(1.0f));
                enb_quad_push_vec4_words(&dma_cur, 0x10000002U, 0U, 0U, 0x6C02C001U);
                enb_quad_push_vec4_words(&dma_cur, 0x30000001U | (vif_cnt << 0), (u32)(uptr)chunk->data_b, 0U, 0U);
                enb_quad_push_vec4_words(&dma_cur, 0x10000001U, 0U, 0U, 0x6C02C000U | vif_tag_0);
                enb_quad_push_vec4_words(&dma_cur, 0x30000000U | chunk->count, (u32)(uptr)chunk->data_a, 0U, 0U);
                enb_quad_push_vec4_words(&dma_cur, 0x14000000U, 0x10000003U, 0U, 0x10000000U);
                dma_pair->write_ptr = dma_cur.write_ptr;
            }
            enb_d0_kick_kseg0_chain(pkt_base);
            env_mgr->active_dma_idx ^= 1U;
            dma_pair = &env_mgr->dma_pairs[env_mgr->active_dma_idx];
            dma_pair->write_ptr = dma_pair->base_ptr;
        }

        if ((mask_a & bit_flag) != 0U) {
            EnbDrawPacketBuffer *pkt_buf = &emitter->packet_bufs[emitter->active_buf_idx];
            EnbGifStreamCursor pkt_cur;
            void *spr_buf = EnbScratchHeap_Alloc(0x1000U);
            u32 vif_cnt = chunk->count << 1;
            u32 vif_unpack = 0x6C00C001U | (chunk->count << 17);

            pkt_cur.base_address = 0U;
            pkt_cur.write_ptr = pkt_buf->write_ptr;

            enb_quad_push_vec4_words(&pkt_cur, 0x30000000U | vif_cnt, (u32)(uptr)chunk->data_b, 0U, 0U);
            if (kEnbRoData_Table_481[0] != 0U) {
                enb_quad_push_vec4_words(&pkt_cur, 0U, 0U, 0U, 0x6C01C000U);
                enb_quad_push_u64(&pkt_cur, 0x50AB400000008000ULL | (u64)chunk->count);
                enb_quad_push_u64(&pkt_cur, 0x53153ULL);
                enb_quad_push_vec4_words(&pkt_cur, vif_unpack, 0U, 0U, 0U);
            } else {
                enb_quad_push_vec4_words(&pkt_cur, 0U, 0U, 0U, 0x6C02C000U);
                enb_quad_push_vec4_words(&pkt_cur, 0U, 0U, 0U, chunk->count);
                enb_quad_push_u64(&pkt_cur, 0x2020400000008000ULL | (u64)chunk->count);
                enb_quad_push_u64(&pkt_cur, 0x51ULL);
                enb_quad_push_vec4_words(&pkt_cur, vif_unpack, 0U, 0U, 0U);
            }
            enb_quad_push_vec4_words(&pkt_cur, 0x10000000U, 0U, 0x14000000U, 0x10000000U);
            pkt_buf->write_ptr = pkt_cur.write_ptr;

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
            enb_quad_push_u64(&end_cur, 0x60000000ULL);
            enb_quad_push_u64(&end_cur, 0ULL);
            pkt_buf->write_ptr = end_cur.write_ptr;
        }
    }
}

void EnbParticleQuadPass_Destroy(EnbParticleQuadPass *pass) {
    void *state_raw = gEnbBss_Buffer_297;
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
    def->life = 0xC8;
    def->param_44 = -1;
    def->param_48 = 1;
    def->param_4c = 0x1F4;
    def->param_50 = 1;
    def->scale = 1.0f;

    pass->param_10 = 0x14;
    pass->param_14 = 6.0f;
    pass->param_18 = 3.0f;
    pass->param_1c = 0x14;
    pass->param_20 = 0x1E0;
    pass->param_24 = 1;
    pass->param_28 = 1;
}
