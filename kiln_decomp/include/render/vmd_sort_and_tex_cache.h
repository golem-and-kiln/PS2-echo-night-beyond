#ifndef ENB_RENDER_VMD_SORT_AND_TEX_CACHE_H
#define ENB_RENDER_VMD_SORT_AND_TEX_CACHE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbVmdSortPrimNode {
    u16 index_raw_00;
    u16 pad_02;
    const void *bounds_04;
    u8 pad_08[0x20];
    struct EnbVmdSortPrimNode *next_28;
    const EnbGsTexDesc *tex_desc_2c;
} EnbVmdSortPrimNode;

typedef struct EnbVmdSortPrimListNode {
    const void *bounds_00;
    EnbVmdSortPrimNode *prim_head_04;
    struct EnbVmdSortPrimListNode *left_08;
    struct EnbVmdSortPrimListNode *right_0c;
} EnbVmdSortPrimListNode;

typedef struct EnbGsVramBlockNode {
    u32 base_block;
    u32 size_blocks;
    struct EnbGsVramBlockNode *prev;
    struct EnbGsVramBlockNode *next;
    u8 active;
    u8 pad_11[3];
} EnbGsVramBlockNode;

typedef struct EnbGsVramBlockAllocator {
    EnbGsVramBlockNode *head;
    EnbGsVramBlockNode blocks[256];
} EnbGsVramBlockAllocator;

typedef struct EnbGsTexCacheEntry {
    char name[32];
    const EnbGsTexDesc *tex_desc;
    u32 vram_tex_addr;
    u32 vram_tex_blocks;
    u32 vram_clut_addr;
    u32 vram_clut_blocks;
    u8 tex_uploaded;
    u8 clut_uploaded;
    u8 pad_3a[2];
} EnbGsTexCacheEntry;

typedef struct EnbGsTexCacheState {
    const void *vtable;
    EnbGsTexCacheEntry entries[256];
    s32 entry_count;
    EnbGsVramBlockAllocator vram_alloc;
    u32 vram_start_block;
    u32 vram_total_blocks;
    s32 evict_cursor;
    u8 cache_enabled;
    u8 pad_5019[3];
} EnbGsTexCacheState;

/* Particle pool sorting & packet initialization (0x002180D0..0x00218A50) */
void EnbParticlePool_BuildSortBuckets(EnbParticlePoolController *pool);
void EnbParticlePool_BuildSortList(EnbParticlePoolController *pool, const void *prim_list, EnbRenderContext *render_ctx, u8 flag_a, u8 flag_b, void *model_pos);
void EnbParticlePool_InsertSortRange(EnbParticlePoolController *pool, EnbRenderContext *render_ctx, EnbVmdSortPacket *head, EnbVmdSortPacket *tail);
s32 EnbParticlePool_ShouldEmitPacket(const EnbParticlePoolController *pool, const EnbVmdSortPacket *pkt);
void EnbParticlePool_InsertSortPacket(EnbParticlePoolController *pool, EnbVmdSortPacket *pkt, f32 depth);
void *EnbParticlePool_Destroy(void *pool_raw, s16 delete_flag);
void EnbVmdSortPacket_Init(EnbVmdSortPacket *pkt, void *cursor_or_ctx, void *vmd_obj, void *mesh, uintptr_t fade_flag, void *prim_node);
void EnbVmdSortPacket_InitElem(void *elem);

/* GS texture cache & VRAM block allocator (0x0021AD70..0x0021B790) */
void EnbGsTexCache_EvictSlot(void *tex_cache, u32 tex_blocks, u32 clut_blocks);
u8 EnbGsTexCache_CheckAndQueue(void *tex_cache, const EnbGsTexDesc *tex_desc);
void EnbGsTexCache_EndFrame(void *tex_cache);
void EnbGsTexCache_ResetFrame(void *tex_cache);
s32 EnbGsTexCache_Init(void *tex_cache);
void *EnbGsTexCache_Construct(void *tex_cache);
void EnbGsVramAlloc_EvictContiguous(void *alloc_raw, u32 *out_bases, s32 *out_count, s32 min_blocks);
s32 EnbGsVramAlloc_FreeBlock(void *alloc_raw, u32 base_block);
u32 EnbGsVramAlloc_AllocBlock(void *alloc_raw, s32 size_blocks);
void *EnbGsTexCache_Destroy(void *tex_cache, s16 delete_flag);

#endif
