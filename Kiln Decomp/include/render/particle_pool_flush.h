#ifndef ENB_RENDER_PARTICLE_POOL_FLUSH_H
#define ENB_RENDER_PARTICLE_POOL_FLUSH_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbParticleFlushOwnerVtable {
    u32 reserved_00[24];
    void (*bind_material)(void *self, EnbRenderContext *render_ctx, EnbGifStreamCursor *cursor, void *mat_desc, void *tex_bank);
    void (*submit_node)(void *self, EnbRenderContext *render_ctx, EnbGifStreamCursor *cursor, void *node);
} EnbParticleFlushOwnerVtable;

typedef struct EnbParticleFlushOwner {
    const EnbParticleFlushOwnerVtable *vtable;
    EnbVmdObject *vmd_obj;
    u8 reserved_08[0x4C];
    u32 flags_54;
    u8 reserved_58[0xB0];
    s32 draw_mode_108;
} EnbParticleFlushOwner;

typedef struct EnbParticleFlushMatDesc {
    u8 reserved_00[0x30];
    s16 slot_id;
    s16 pad_32;
} EnbParticleFlushMatDesc;

typedef struct EnbParticleFlushPrimHdr {
    u8 reserved_00[0x02];
    u8 prim_count_byte;
    u8 pad_03;
} EnbParticleFlushPrimHdr;

typedef struct EnbParticleFlushSortNode {
    u32 reserved_00;
    u8 light_enabled_04;
    u8 reserved_05[0x07];
    u8 split_flag_0c;
    u8 reserved_0d[0x03];
    struct EnbParticleFlushSortNode *next_raw;
    struct EnbParticleFlushSortNode *next_sorted;
    u32 bucket_id;
    u32 vu1_qwc_1c;
    void *dma_ptr_20;
    EnbParticleFlushMatDesc *mat_desc;
    EnbParticleFlushPrimHdr *prim_hdr_28;
} EnbParticleFlushSortNode;

typedef struct EnbParticleFlushLightVtable {
    u32 reserved_00[3];
    void (*emit_split_pass)(void *self, EnbRenderContext *render_ctx, void *owner, EnbParticleFlushMatDesc *mat_desc, EnbParticleFlushPrimHdr *prim_hdr, void *skin_mats, s32 *mat_slot_io, void *dma_ptr);
} EnbParticleFlushLightVtable;

typedef struct EnbParticleFlushLightRig {
    const EnbParticleFlushLightVtable *vtable;
    u8 reserved_04[0x12C];
    u8 fog_enable_a;
    u8 fog_enable_b;
    u8 pad_132[2];
} EnbParticleFlushLightRig;

/* 0x00217A60 */
void EnbParticlePool_FlushSortedRange(EnbParticlePoolController *pool, EnbRenderContext *render_ctx, EnbVmdData *vmd_data, void *tex_bank, void *skin_mats);

#endif /* ENB_RENDER_PARTICLE_POOL_FLUSH_H */
