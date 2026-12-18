#include "render/particle_pool_flush.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbVmd_FlushDebugLightRig(void *light_rig, EnbRenderContext *render_ctx, EnbVmdData *vmd_data);

/* 0x00217A60 */
void EnbParticlePool_FlushSortedRange(EnbParticlePoolController *pool, EnbRenderContext *render_ctx, EnbVmdData *vmd_data, void *tex_bank, void *skin_mats) {
    EnbGifStreamCursor *gif_cursor;
    EnbVmdHeader *header;
    EnbParticleFlushLightRig *light_rig;
    EnbParticleFlushOwner *owner;
    s32 sentinel_slot;
    s32 has_fog_flag;
    s32 i;
    u64 *wp;

    pool->secondary_param = 0;

    for (i = 0; i < 1000; i++) {
        EnbParticleFlushSortNode *node = (EnbParticleFlushSortNode *)(uptr)gEnbParticlePool_SlotStates[i];
        while (node != NULL) {
            u32 bucket = node->bucket_id;
            if (bucket >= 0xFAU) {
                bucket -= 0xF9U;
            }
            if (bucket >= 16U) {
                bucket = 0U;
            }
            node->next_sorted = (EnbParticleFlushSortNode *)(uptr)gEnbParticlePool_BucketHeads[bucket];
            gEnbParticlePool_BucketHeads[bucket] = (u32)(uptr)node;
            pool->secondary_param++;
            node = node->next_raw;
        }
    }

    gif_cursor = render_ctx->gif_cursor;
    header = vmd_data->header;
    light_rig = NULL;

    if (header->model_magic_ptr != NULL) {
        switch (*header->model_magic_ptr) {
        case 3U:
        case 5U:
        case 6U:
        case 11U:
            light_rig = (EnbParticleFlushLightRig *)(void *)&gEnbVmd_DebugLightSnapshot;
            break;
        case 1U:
            if (header->model_magic == 0x9705U) {
                light_rig = (EnbParticleFlushLightRig *)(void *)gEnbBss_Buffer_691;
            } else if (header->model_magic == 0x997A5U) {
                light_rig = (EnbParticleFlushLightRig *)(void *)gEnbBss_Buffer_677;
            }
            break;
        case 2U:
            if (header->model_magic == 0x97A5U) {
                light_rig = (EnbParticleFlushLightRig *)(void *)&gEnbVmd_DebugLightSnapshot;
            } else if (header->model_magic == 0x9705U) {
                light_rig = (EnbParticleFlushLightRig *)(void *)gEnbBss_Buffer_691;
            } else if (header->model_magic == 0x9997A5U) {
                light_rig = (EnbParticleFlushLightRig *)(void *)gEnbBss_Buffer_684;
            }
            break;
        default:
            break;
        }
    }

    if (light_rig == NULL) {
        return;
    }

    if (gEnbVmd_PolySplitMode != 0) {
        EnbVmd_FlushDebugLightRig(light_rig, render_ctx, vmd_data);
    }

    sentinel_slot = 0xFF;

    for (i = 0; i < 16; i++) {
        EnbParticleFlushSortNode *node = (EnbParticleFlushSortNode *)(uptr)gEnbParticlePool_BucketHeads[i];
        while (node != NULL) {
            u32 prim_count;
            owner = (EnbParticleFlushOwner *)(uptr)pool->primary_param;

            if (owner->draw_mode_108 == 15) {
                wp = gif_cursor->write_ptr;
                wp[0] = 0x10000004ULL;
                wp[1] = 0x6C04008000000000ULL;
                gif_cursor->write_ptr = wp + 2;
                sceVu0CopyMatrix((float (*)[4])(void *)gif_cursor->write_ptr, render_ctx->world_view_matrix_3c0.m);
                gif_cursor->write_ptr += 8;

                wp = gif_cursor->write_ptr;
                wp[0] = 0x10000004ULL;
                wp[1] = 0x6C04008400000000ULL;
                gif_cursor->write_ptr = wp + 2;
                sceVu0CopyMatrix((float (*)[4])(void *)gif_cursor->write_ptr, render_ctx->light_env_matrix_440.m);
                gif_cursor->write_ptr += 8;
            }

            owner = (EnbParticleFlushOwner *)(uptr)pool->primary_param;
            if ((owner->flags_54 & 0x8000U) != 0U || pool->enabled_flag == 2U) {
                s32 slot_id = (s32)node->mat_desc->slot_id;
                if (slot_id != sentinel_slot) {
                    sentinel_slot = slot_id;
                    owner->vtable->bind_material(owner, render_ctx, gif_cursor, node->mat_desc, tex_bank);
                }
            }

            if (node->dma_ptr_20 != NULL) {
                wp = gif_cursor->write_ptr;
                wp[0] = ((u64)(uptr)node->dma_ptr_20 << 32) | 0x50000000ULL;
                wp[1] = 0ULL;
                gif_cursor->write_ptr = wp + 2;
                owner = (EnbParticleFlushOwner *)(uptr)pool->primary_param;
                owner->vtable->submit_node(owner, render_ctx, gif_cursor, node);
            }

            if (gEnbVmd_EnableVu1Draw != 0) {
                wp = gif_cursor->write_ptr;
                wp[0] = ((u64)node->vu1_qwc_1c << 32) | 0x50000000ULL;
                wp[1] = 0ULL;
                gif_cursor->write_ptr = wp + 2;
            }

            prim_count = (u32)node->prim_hdr_28->prim_count_byte;
            gEnbVmd_ClippedShadowCount += (s32)prim_count;
            if (node->split_flag_0c != 0) {
                gEnbVmd_SplitPrimEmitCount += (s32)prim_count;
            }

            node = node->next_sorted;
        }
    }

    wp = gif_cursor->write_ptr;
    wp[0] = 0x10000000ULL;
    wp[1] = 0x1500000000000000ULL;
    gif_cursor->write_ptr = wp + 2;
    sentinel_slot = 0xFF;

    owner = (EnbParticleFlushOwner *)(uptr)pool->primary_param;
    if (owner->draw_mode_108 == 13 || owner->draw_mode_108 == 14 || owner->draw_mode_108 == 15) {
        return;
    }

    if (owner->vmd_obj->vmd_data->header->model_magic_ptr != NULL) {
        u32 obj_magic = *owner->vmd_obj->vmd_data->header->model_magic_ptr;
        if (obj_magic == 5U || obj_magic == 11U) {
            return;
        }
    }

    header = vmd_data->header;
    has_fog_flag = 0;
    if (header->model_magic == 0x9705U) {
        has_fog_flag = 0;
    } else if (header->model_magic == 0x9997A5U || header->model_magic == 0x997A5U || header->model_magic == 0x97A5U) {
        EnbRenderTarget *rt = render_ctx->render_target;
        s32 pass_idx = 0;
        if (rt->force_primary_only == 0) {
            pass_idx = (rt->primary_active != 0) ? 1 : 0;
        }
        if ((rt->passes[pass_idx].pass_flags & 2U) != 0U) {
            has_fog_flag = (rt->passes[pass_idx].fog_span.reserved_dc[0x50] != 0) ? 1 : 0;
        }
    } else {
        return;
    }

    for (i = 0; i < 16; i++) {
        EnbParticleFlushSortNode *node = (EnbParticleFlushSortNode *)(uptr)gEnbParticlePool_BucketHeads[i];
        while (node != NULL) {
            if (gEnbVmd_PolySplitMode != 0 && node->light_enabled_04 == 1U && node->dma_ptr_20 != NULL) {
                if (has_fog_flag != 0) {
                    light_rig->fog_enable_a = 1;
                    light_rig->fog_enable_b = 1;
                }
                light_rig->vtable->emit_split_pass(light_rig, render_ctx, (void *)(uptr)pool->primary_param,
                                                   node->mat_desc, node->prim_hdr_28, skin_mats, &sentinel_slot,
                                                   node->dma_ptr_20);
                if (has_fog_flag != 0) {
                    light_rig->fog_enable_a = 0;
                    light_rig->fog_enable_b = 0;
                }
            }
            node = node->next_sorted;
        }
    }
}
