#include "render/vmd_sort_and_tex_cache.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbParticleDraw_SubmitQuad(
    void *emitter_raw,
    const void *ctrl_raw,
    EnbRenderContext *render_ctx,
    void *prim_start,
    void *prim_end,
    const void *bone_mats,
    s32 mat_count,
    s32 mat_idx,
    const void *light_arr,
    const void *light_list);

static s32 enb_particle_pool_depth_slot(f32 depth) {
    s32 slot;

    if (depth < 0.0f) {
        depth = 0.0f;
    }
    slot = (s32)(depth * 10.0f);
    if ((u32)slot >= 0x3E8U) {
        slot = 0x3E7;
    }
    return slot;
}

static void enb_particle_pool_push_slot_pkt(EnbVmdSortPacket *pkt, f32 depth) {
    s32 slot;
    u32 old_head;

    if (depth < 0.0f) {
        depth = 0.0f;
    }
    CRT__memcpy(&pkt->next_08, &depth, sizeof(depth));
    slot = enb_particle_pool_depth_slot(depth);
    old_head = gEnbParticlePool_SlotStates[slot];
    gEnbParticlePool_SlotStates[slot] = (u32)(uintptr_t)pkt;
    pkt->next_10 = (EnbVmdSortPacket *)(uintptr_t)old_head;
}

static u32 enb_particle_pool_read_u32(const EnbParticlePoolController *pool, u32 byte_offset) {
    const u8 *bytes = (const u8 *)pool;
    u32 value = 0U;

    CRT__memcpy(&value, &bytes[byte_offset], sizeof(value));
    return value;
}

static void enb_particle_pool_write_u32(EnbParticlePoolController *pool, u32 byte_offset, u32 value) {
    u8 *bytes = (u8 *)pool;

    CRT__memcpy(&bytes[byte_offset], &value, sizeof(value));
}

static void enb_gs_tex_read_clut_and_flag(const EnbGsTexDesc *tex_desc, u32 *out_clut_ptr, u8 *out_flag_38) {
    const u8 *after_psm = (const u8 *)(&tex_desc->upload_psm + 1);
    u32 clut_val = 0U;

    CRT__memcpy(&clut_val, tex_desc->pad_20, sizeof(clut_val));
    *out_clut_ptr = clut_val;
    *out_flag_38 = after_psm[0];
}

static void enb_gs_tex_write_tex0(const EnbGsTexDesc *tex_desc, u64 new_tex0) {
    void *raw_copy = NULL;
    const void *src_ptr = tex_desc;
    EnbGsTexDesc *tex_mut;

    CRT__memcpy(&raw_copy, &src_ptr, sizeof(raw_copy));
    tex_mut = raw_copy;
    CRT__memcpy(&tex_mut->tex0, &new_tex0, sizeof(new_tex0));
}

static s32 enb_gs_tex_bytes_to_blocks(s32 byte_count) {
    return (byte_count + 255) >> 8;
}

/* 0x002180D0 */
void EnbParticlePool_BuildSortBuckets(EnbParticlePoolController *pool) {
    s32 slot;
    u32 total_count = 0U;

    enb_particle_pool_write_u32(pool, 0x24U, 0U);
    for (slot = 0; slot < 0x3E8; slot++) {
        EnbVmdSortPacket *pkt = (EnbVmdSortPacket *)(uintptr_t)gEnbParticlePool_SlotStates[slot];

        while (pkt != NULL) {
            EnbVmdSortPacket *next_pkt = pkt->next_10;
            u32 bucket = (u32)pkt->sort_key;

            if (bucket >= 0xFAU) {
                bucket -= 0xF9U;
            }
            if (bucket >= 16U) {
                bucket = 0U;
            }
            pkt->next_14 = (EnbVmdSortPacket *)(uintptr_t)gEnbParticlePool_BucketHeads[bucket];
            gEnbParticlePool_BucketHeads[bucket] = (u32)(uintptr_t)pkt;
            total_count += 1U;
            enb_particle_pool_write_u32(pool, 0x24U, total_count);
            pkt = next_pkt;
        }
    }
}

/* 0x00218170 */
void EnbParticlePool_BuildSortList(
    EnbParticlePoolController *pool,
    const void *prim_list,
    EnbRenderContext *render_ctx,
    u8 flag_a,
    u8 flag_b,
    void *model_pos) {
    const EnbVmdSortPrimListNode *list_node = prim_list;
    const EnbVmdMeshPacket *mesh_pkt = (const void *)render_ctx;
    u8 clip_a = flag_a;
    u8 clip_b = flag_b;
    u8 reject = 0U;
    u8 cull_active = 0U;
    u8 vis_out = 0U;
    u32 sphere_threshold = 0x4B18967FU;
    EnbVmdSortPrimNode *run_start = NULL;
    EnbVmdSortPrimNode *run_next = NULL;
    EnbVmdSortPrimNode *prim_node;
    s32 prim_idx = 0;

    if (list_node->left_08 != NULL) {
        EnbParticlePool_BuildSortList(pool, list_node->left_08, render_ctx, clip_a, clip_b, model_pos);
    }

    if (clip_a != 0U) {
        if (clip_b != 0U) {
            reject = (u8)EnbVmdPrim_TestClipBox(list_node->bounds_00, &clip_a, &clip_b);
        } else {
            reject = EnbVmdPrim_TestBoxFrustumFlags(list_node->bounds_00, &clip_a);
        }
    }

    if (model_pos != NULL) {
        cull_active = (u8)(EnbVmdPrim_TestSphereCull(list_node->bounds_00, &sphere_threshold, &vis_out) == 0);
    }

    if (reject == 0U) {
        prim_node = list_node->prim_head_04;
        while (prim_node != NULL) {
            u32 pkt_index = (u32)(prim_node->index_raw_00 >> 1);
            EnbVmdSortPacket *pkt = &mesh_pkt->sort_packets[pkt_index];
            u8 emit_ok = 0U;
            u8 mode = pool->enabled_flag;

            if (mode == 2U || mode == 0U) {
                emit_ok = 1U;
            } else if (mode == 1U && (u32)pkt->sort_key < 0xFAU) {
                emit_ok = 1U;
            }

            if (emit_ok != 0U && prim_node->tex_desc_2c != NULL) {
                const EnbVmdCtrlObject *vmd_ctrl = (const void *)(uintptr_t)pool->primary_param;
                u32 pass_mode = vmd_ctrl->pass_mode;
                u32 clut_ptr_val = 0U;
                u8 tex_flag_38 = 0U;
                u8 skip_prim = 0U;

                enb_gs_tex_read_clut_and_flag(prim_node->tex_desc_2c, &clut_ptr_val, &tex_flag_38);
                if ((pass_mode == 0xDU || pass_mode == 0xEU || pass_mode == 0xFU) && clut_ptr_val == 0U) {
                    skip_prim = 1U;
                }
                if (gEnbVmd_DebugSinglePrimIdx != -1 && gEnbVmd_DebugSinglePrimIdx != prim_idx) {
                    skip_prim = 1U;
                }

                if (skip_prim == 0U) {
                    u8 local_vis = 0U;
                    u8 strip_culled = 0U;
                    u8 *pkt_bytes = (u8 *)pkt;

                    if (cull_active != 0U) {
                        local_vis = (u8)(EnbVmdPrim_TestSphereCull(prim_node->bounds_04, NULL, &vis_out) == 0);
                    }
                    if (gEnbVmd_EnableStripClip != 0) {
                        if (clip_a != 0U) {
                            if (EnbVmdPrim_TestClipSphere(prim_node->bounds_04, &pkt_bytes[0x04U]) == 1U) {
                                strip_culled = 1U;
                            }
                        } else {
                            pkt_bytes[0x04U] = EnbVmdPrim_TestGuardClip(prim_node->bounds_04);
                        }
                    } else {
                        pkt_bytes[0x04U] = 1U;
                    }

                    if (strip_culled == 0U) {
                        f32 depth;
                        u8 is_particle_pass;

                        pkt_bytes[0x0CU] = local_vis;
                        depth = EnbVmdPrim_ProjectDepth(prim_node->bounds_04);
                        is_particle_pass = (u8)(pool->enabled_flag == 1U &&
                                                pass_mode != 0xDU && pass_mode != 0xEU && pass_mode != 0xFU &&
                                                enb_particle_pool_read_u32(pool, 0x1CU) != 0U &&
                                                tex_flag_38 != 0U);
                        if (is_particle_pass != 0U) {
                            u8 flush_now = 0U;

                            if (run_start == NULL) {
                                run_next = prim_node->next_28;
                                run_start = prim_node;
                                if (run_next == NULL) {
                                    flush_now = 1U;
                                }
                            } else if (run_next != prim_node) {
                                EnbParticleDraw_SubmitQuad(
                                    (void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x1CU),
                                    (const void *)(uintptr_t)pool->primary_param,
                                    render_ctx,
                                    run_start,
                                    run_next,
                                    (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x0CU),
                                    (s32)enb_particle_pool_read_u32(pool, 0x10U),
                                    (s32)enb_particle_pool_read_u32(pool, 0x14U),
                                    (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x18U),
                                    (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x20U));
                                run_next = prim_node->next_28;
                                run_start = prim_node;
                                if (run_next == NULL) {
                                    flush_now = 1U;
                                }
                            } else {
                                run_next = prim_node->next_28;
                                if (run_next == NULL) {
                                    flush_now = 1U;
                                }
                            }

                            if (flush_now != 0U) {
                                EnbParticleDraw_SubmitQuad(
                                    (void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x1CU),
                                    (const void *)(uintptr_t)pool->primary_param,
                                    render_ctx,
                                    run_start,
                                    run_next,
                                    (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x0CU),
                                    (s32)enb_particle_pool_read_u32(pool, 0x10U),
                                    (s32)enb_particle_pool_read_u32(pool, 0x14U),
                                    (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x18U),
                                    (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x20U));
                                run_start = NULL;
                                run_next = NULL;
                            }
                        } else {
                            enb_particle_pool_push_slot_pkt(pkt, depth);
                        }
                    }
                }
            }

            prim_node = prim_node->next_28;
            prim_idx += 1;
        }

        if (run_start != NULL) {
            EnbParticleDraw_SubmitQuad(
                (void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x1CU),
                (const void *)(uintptr_t)pool->primary_param,
                render_ctx,
                run_start,
                run_next,
                (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x0CU),
                (s32)enb_particle_pool_read_u32(pool, 0x10U),
                (s32)enb_particle_pool_read_u32(pool, 0x14U),
                (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x18U),
                (const void *)(uintptr_t)enb_particle_pool_read_u32(pool, 0x20U));
        }
    }

    if (list_node->right_0c != NULL) {
        EnbParticlePool_BuildSortList(pool, list_node->right_0c, render_ctx, clip_a, clip_b, model_pos);
    }
}

/* 0x002186F0 */
void EnbParticlePool_InsertSortRange(
    EnbParticlePoolController *pool,
    EnbRenderContext *render_ctx,
    EnbVmdSortPacket *head,
    EnbVmdSortPacket *tail) {
    EnbVmdSortPrimNode *cur = (void *)head;
    EnbVmdSortPrimNode *end = (void *)tail;
    const EnbVmdMeshPacket *mesh_pkt = (const void *)render_ctx;

    (void)pool;
    while (cur != end) {
        f32 depth = EnbVmdPrim_ProjectDepth(cur->bounds_04);
        u32 pkt_index = (u32)(cur->index_raw_00 >> 1);
        EnbVmdSortPacket *pkt = &mesh_pkt->sort_packets[pkt_index];

        enb_particle_pool_push_slot_pkt(pkt, depth);
        cur = cur->next_28;
    }
}

/* 0x002187D0 */
s32 EnbParticlePool_ShouldEmitPacket(const EnbParticlePoolController *pool, const EnbVmdSortPacket *pkt) {
    u8 mode = pool->enabled_flag;

    if (mode == 2U || mode == 0U) {
        return 1;
    }
    if (mode == 1U && (u32)pkt->sort_key < 0xFAU) {
        return 1;
    }
    return 0;
}

/* 0x00218830 */
void EnbParticlePool_InsertSortPacket(EnbParticlePoolController *pool, EnbVmdSortPacket *pkt, f32 depth) {
    (void)pool;
    enb_particle_pool_push_slot_pkt(pkt, depth);
}

/* 0x002188A0 */
void *EnbParticlePool_Destroy(void *pool_raw, s16 delete_flag) {
    EnbParticlePoolController *pool = pool_raw;

    if (pool != NULL) {
        pool->vtable_address = kEnbParticlePoolController_Vtable;
        pool->vtable_address = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_539);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, pool);
        }
    }
    return pool;
}

/* 0x00218A00 */
void EnbVmdSortPacket_Init(
    EnbVmdSortPacket *pkt,
    void *cursor_or_ctx,
    void *vmd_obj,
    void *mesh,
    uintptr_t fade_flag,
    void *prim_node) {
    const EnbGifStreamCursor *cursor = cursor_or_ctx;
    const EnbVmdDrawMaterial *mat_fade = (const void *)fade_flag;

    pkt->owner_obj = vmd_obj;
    pkt->packet_ptr = cursor->write_ptr;
    if (fade_flag > 0xFFU && mat_fade->fade_disable_flag >= 0xFAU) {
        pkt->sort_key = (s32)mat_fade->fade_disable_flag;
    } else {
        pkt->sort_key = 0;
    }
    pkt->mesh_ptr = mesh;
    pkt->model_pos = prim_node;
}

/* 0x00218A50 */
void EnbVmdSortPacket_InitElem(void *elem) {
    EnbVmdSortPacket *pkt = elem;

    pkt->vtable = &kEnbMiBase_Vtable;
    pkt->vtable = kEnbVmdSortPacket_Vtable;
}

/* 0x0021AD70 */
void EnbGsTexCache_EvictSlot(void *tex_cache, u32 tex_blocks, u32 clut_blocks) {
    EnbGsTexCacheState *cache = tex_cache;
    s32 cur_idx = cache->evict_cursor;
    s32 limit = cache->entry_count;
    s32 stop_idx;
    u32 evicted_bases[32];
    s32 evicted_count = 0;
    s32 i;

    if (cur_idx >= limit) {
        cur_idx = 0;
    }
    stop_idx = ((cur_idx == 0) ? limit : cur_idx) - 1;

    while (cur_idx != stop_idx) {
        EnbGsTexCacheEntry *entry = &cache->entries[cur_idx];

        if (entry->tex_uploaded != 0U && entry->clut_uploaded != 0U) {
            if (cur_idx == 0x20) {
                cur_idx = 0x20;
            }
            if (entry->vram_tex_blocks >= tex_blocks && entry->vram_clut_blocks >= clut_blocks) {
                EnbGsVramAlloc_FreeBlock(&cache->vram_alloc, entry->vram_tex_addr);
                EnbGsVramAlloc_FreeBlock(&cache->vram_alloc, entry->vram_clut_addr);
                entry->tex_uploaded = 0U;
                entry->clut_uploaded = 0U;
                cache->evict_cursor = cur_idx + 1;
                return;
            }
        }

        cur_idx += 1;
        if (cur_idx >= limit || cur_idx >= 0x100) {
            cur_idx = 0;
        }
    }

    cache->evict_cursor = cur_idx + 1;
    EnbGsVramAlloc_EvictContiguous(&cache->vram_alloc, evicted_bases, &evicted_count, (s32)(tex_blocks + clut_blocks));
    for (i = 0; i < evicted_count; i++) {
        s32 j;

        for (j = 0; j < cache->entry_count; j++) {
            EnbGsTexCacheEntry *entry = &cache->entries[j];

            if (entry->tex_uploaded != 0U && entry->vram_tex_addr == evicted_bases[i]) {
                entry->tex_uploaded = 0U;
            }
            if (entry->clut_uploaded != 0U && entry->vram_clut_addr == evicted_bases[i]) {
                entry->clut_uploaded = 0U;
            }
        }
    }
}

/* 0x0021AF60 */
u8 EnbGsTexCache_CheckAndQueue(void *tex_cache, const EnbGsTexDesc *tex_desc) {
    EnbGsTexCacheState *cache = tex_cache;
    EnbGsTexCacheEntry *entry = NULL;
    s32 idx;
    u64 tex0;
    u32 tex_w;
    u32 tex_h;
    u32 tex_psm;
    u32 clut_psm;
    s32 tex_bytes;
    s32 tex_blocks;
    s32 clut_bytes;
    s32 clut_blocks;
    u32 old_tbp;
    u32 old_cbp;

    if (cache->cache_enabled == 0U) {
        return 0U;
    }

    for (idx = 0; idx < 0x100; idx++) {
        if (cache->entries[idx].tex_desc == tex_desc) {
            break;
        }
    }

    if (idx < 0x100 && cache->entries[idx].tex_desc == tex_desc) {
        entry = &cache->entries[idx];
        if (entry->tex_uploaded == 1U && entry->clut_uploaded == 1U) {
            return 0U;
        }
    } else {
        entry = &cache->entries[cache->entry_count];
        entry->tex_uploaded = 0U;
        entry->clut_uploaded = 0U;
        entry->tex_desc = tex_desc;
        entry->vram_tex_addr = 0U;
        entry->vram_tex_blocks = 0U;
        entry->vram_clut_blocks = 0U;
        entry->vram_clut_addr = 0U;
        entry->pad_3a[0] = 0U;
        cache->entry_count += 1;
    }

    tex0 = tex_desc->tex0;
    tex_w = 1U << (u32)((tex0 >> 26) & 0x0FU);
    tex_h = 1U << (u32)((tex0 >> 30) & 0x0FU);
    tex_psm = (u32)((tex0 >> 20) & 0x3FU);
    tex_bytes = EnbGsTex_CalcImageBytes((s32)tex_w, (s32)tex_h, (s32)tex_psm);
    tex_blocks = enb_gs_tex_bytes_to_blocks(tex_bytes);

    clut_psm = (u32)((tex0 >> 51) & 0x0FU);
    clut_bytes = EnbGsTex_CalcClutBytes((s32)tex_psm, (s32)clut_psm);
    if (clut_bytes == 0) {
        clut_blocks = 0;
    } else {
        clut_blocks = enb_gs_tex_bytes_to_blocks(clut_bytes);
        if (clut_blocks == 0) {
            clut_blocks = 1;
        }
    }

    if (entry->tex_uploaded == 0U) {
        u32 alloc_tex = 0U;

        while (alloc_tex == 0U) {
            alloc_tex = EnbGsVramAlloc_AllocBlock(&cache->vram_alloc, tex_blocks);
            if (alloc_tex == 0U) {
                EnbGsTexCache_EvictSlot(cache, (u32)tex_blocks, (u32)clut_blocks);
            } else {
                entry->vram_tex_addr = alloc_tex;
                entry->vram_tex_blocks = (u32)tex_blocks;
            }
        }
    }

    if (entry->clut_uploaded == 0U && clut_blocks > 0) {
        u32 alloc_clut = 0U;

        while (alloc_clut == 0U) {
            alloc_clut = EnbGsVramAlloc_AllocBlock(&cache->vram_alloc, clut_blocks);
            if (alloc_clut == 0U) {
                return 0U;
            }
            entry->vram_clut_addr = alloc_clut;
            entry->vram_clut_blocks = (u32)clut_blocks;
        }
    }

    entry->tex_uploaded = 1U;
    entry->clut_uploaded = 1U;
    entry->tex_desc = NULL;

    tex0 = tex_desc->tex0;
    old_tbp = (u32)(tex0 & 0x3FFFULL);
    old_cbp = (u32)((tex0 >> 37) & 0x3FFFULL);
    if ((s32)(old_cbp - old_tbp) != (s32)(entry->vram_clut_addr - entry->vram_tex_addr)) {
        return 0U;
    }

    tex0 = (tex0 & ~0x3FFFULL) | ((u64)(entry->vram_tex_addr & 0x3FFFU));
    tex0 = (tex0 & ~(0x3FFFULL << 37)) | (((u64)(entry->vram_clut_addr & 0x3FFFU)) << 37);
    enb_gs_tex_write_tex0(tex_desc, tex0);
    return 0U;
}

/* 0x0021B260 */
void EnbGsTexCache_EndFrame(void *tex_cache) {
    (void)tex_cache;
}

/* 0x0021B270 */
void EnbGsTexCache_ResetFrame(void *tex_cache) {
    EnbGsTexCacheState *cache = tex_cache;

    CRT__memset(cache->entries, 0, sizeof(cache->entries));
    cache->entry_count = 0;
    CRT__memset(cache->vram_alloc.blocks, 0, sizeof(cache->vram_alloc.blocks));
    cache->vram_alloc.blocks[0].base_block = cache->vram_start_block;
    cache->vram_alloc.blocks[0].size_blocks = cache->vram_total_blocks;
    cache->vram_alloc.head = &cache->vram_alloc.blocks[0];
}

/* 0x0021B2E0 */
s32 EnbGsTexCache_Init(void *tex_cache) {
    EnbGsTexCacheState *cache = tex_cache;

    CRT__memset(cache->entries, 0, sizeof(cache->entries));
    cache->entry_count = 0;
    cache->evict_cursor = 0;
    cache->vram_start_block = 0x32A0U;
    cache->vram_total_blocks = 0xBE0U;
    CRT__memset(cache->vram_alloc.blocks, 0, sizeof(cache->vram_alloc.blocks));
    cache->vram_alloc.blocks[0].base_block = cache->vram_start_block;
    cache->vram_alloc.blocks[0].size_blocks = cache->vram_total_blocks;
    cache->vram_alloc.head = &cache->vram_alloc.blocks[0];
    return 1;
}

/* 0x0021B360 */
void *EnbGsTexCache_Construct(void *tex_cache) {
    EnbGsTexCacheState *cache = tex_cache;
    s32 i;

    cache->vtable = &kEnbMiBase_Vtable;
    gEnbGs_TexCachePtr = cache;
    cache->vtable = gEnbData_Table_473;

    for (i = 0; i < 0x100; i++) {
        char *dst_name = cache->entries[i].name;
        const char *empty_str = kEnbStr_Empty;

        if (empty_str != NULL) {
            CRT__strncpy(dst_name, empty_str, 0x1F);
            dst_name[0x1F] = '\0';
        } else {
            dst_name[0] = '\0';
        }
    }

    cache->cache_enabled = 0U;
    return cache;
}

/* 0x0021B410 */
void EnbGsVramAlloc_EvictContiguous(void *alloc_raw, u32 *out_bases, s32 *out_count, s32 min_blocks) {
    EnbGsVramBlockAllocator *alloc = alloc_raw;
    EnbGsVramBlockNode *node;

    *out_count = 0;
    node = alloc->head;
    while (node != NULL) {
        if (node->active != 0U) {
            u32 base = node->base_block;

            EnbGsVramAlloc_FreeBlock(alloc, base);
            out_bases[*out_count] = base;
            *out_count += 1;
            node = alloc->head;
        } else if ((s32)node->size_blocks < min_blocks) {
            node = node->next;
        } else {
            break;
        }
    }
}

/* 0x0021B4D0 */
s32 EnbGsVramAlloc_FreeBlock(void *alloc_raw, u32 base_block) {
    EnbGsVramBlockAllocator *alloc = alloc_raw;
    EnbGsVramBlockNode *node = alloc->head;

    while (node != NULL && node->base_block != base_block) {
        node = node->next;
    }

    if (node != NULL) {
        EnbGsVramBlockNode *prev_node = node->prev;
        EnbGsVramBlockNode *next_node = node->next;

        node->active = 0U;
        if (prev_node != NULL && prev_node->active == 0U) {
            if (next_node != NULL) {
                prev_node->next = next_node;
                next_node->prev = prev_node;
            }
            prev_node->size_blocks += node->size_blocks;
            CRT__memset(node, 0, sizeof(*node));
            node = prev_node;
        }

        if (next_node != NULL && next_node->active == 0U) {
            EnbGsVramBlockNode *after_next = next_node->next;

            node->next = after_next;
            if (after_next != NULL) {
                after_next->prev = node;
            }
            node->size_blocks += next_node->size_blocks;
            CRT__memset(next_node, 0, sizeof(*next_node));
        }
    }
    return 0;
}

/* 0x0021B5D0 */
u32 EnbGsVramAlloc_AllocBlock(void *alloc_raw, s32 size_blocks) {
    EnbGsVramBlockAllocator *alloc = alloc_raw;
    EnbGsVramBlockNode *free_node = alloc->head;
    EnbGsVramBlockNode *new_node = NULL;
    s32 i;

    while (free_node != NULL && free_node->active != 0U) {
        free_node = free_node->next;
    }

    if (free_node == NULL) {
        return 0U;
    }
    if ((s32)free_node->size_blocks < size_blocks) {
        return 0U;
    }

    for (i = 0; i < 0x100; i++) {
        if (alloc->blocks[i].prev == NULL && alloc->blocks[i].size_blocks == 0U) {
            new_node = &alloc->blocks[i];
            break;
        }
    }

    if (new_node == NULL) {
        EnbDebug_AssertPrompt(kEnbStr_EN3_TexCache_cpp, 0x2A, (const char *)kEnbRoData_Table_2446);
    }

    if (free_node->prev == NULL) {
        alloc->head = new_node;
    } else {
        free_node->prev->next = new_node;
    }

    new_node->prev = free_node->prev;
    free_node->prev = new_node;
    new_node->next = free_node;
    new_node->base_block = free_node->base_block;
    new_node->size_blocks = (u32)size_blocks;
    new_node->active = 1U;

    free_node->base_block += (u32)size_blocks;
    free_node->size_blocks -= (u32)size_blocks;
    if (free_node->size_blocks == 0U) {
        EnbGsVramBlockNode *after = free_node->next;

        new_node->next = after;
        if (after != NULL) {
            after->prev = new_node;
        }
        CRT__memset(free_node, 0, sizeof(*free_node));
    }

    return new_node->base_block;
}

/* 0x0021B790 */
void *EnbGsTexCache_Destroy(void *tex_cache, s16 delete_flag) {
    EnbGsTexCacheState *cache = tex_cache;

    if (cache != NULL) {
        cache->vtable = gEnbData_Table_473;
        gEnbGs_TexCachePtr = NULL;
        cache->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_541);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, cache);
        }
    }
    return cache;
}
