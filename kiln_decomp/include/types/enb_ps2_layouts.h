/*
 * Canonical 32-bit PS2 Guest RDRAM Offsets & Safe Accessors for Echo Night - Beyond (SLUS_209.28).
 *
 * IMPORTANT (64-bit Windows PC Port vs. 32-bit Guest RDRAM):
 * Golem's native Windows PC ports are 64-bit (x64) executables hosting a 32-bit
 * console RDRAM buffer (masked with 0x01FFFFFFu). Because host `void *` is 8 bytes on x64
 * while console guest pointers are 4 bytes, NEVER cast `rdram + guest_addr` to a
 * decomp C struct containing native C pointer members (`T *` / `void *`) — every field
 * after the first pointer shifts by +4/+8+ bytes on x64 and corrupts memory.
 *
 * Use explicit `EnbGuestPtr32` (uint32_t) guest pointers, verified 32-bit byte-offset
 * constants, `_Static_assert` offset checks, and `enb_rdram_read_*`/`write_*`
 * helpers whenever reading or patching guest RDRAM from PC port hooks or mods.
 */
#ifndef ENB_PS2_LAYOUTS_H
#define ENB_PS2_LAYOUTS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t EnbGuestPtr32;

#ifndef ENB_RDRAM_MASK
#define ENB_RDRAM_MASK 0x01FFFFFFu
#endif

#if defined(__cplusplus)
#define ENB_STATIC_ASSERT(cond, msg) static_assert(cond, msg)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#else
#define ENB_SA_CAT_(a, b) a##b
#define ENB_SA_CAT(a, b) ENB_SA_CAT_(a, b)
#if defined(__GNUC__) || defined(__clang__)
#define ENB_SA_UNUSED __attribute__((unused))
#else
#define ENB_SA_UNUSED
#endif
#endif

ENB_STATIC_ASSERT(sizeof(EnbGuestPtr32) == 4u, "PS2 guest pointers must remain 32-bit (4 bytes)");

/* Safe RDRAM byte-offset read/write helpers (endian-clean, unaligned-safe on x64) */
static inline uint8_t enb_rdram_read_u8(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    return rdram[(base + off) & ENB_RDRAM_MASK];
}

static inline int8_t enb_rdram_read_s8(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    return (int8_t)rdram[(base + off) & ENB_RDRAM_MASK];
}

static inline uint16_t enb_rdram_read_u16(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    uint16_t v = 0u;
    memcpy(&v, rdram + ((base + off) & ENB_RDRAM_MASK), sizeof(v));
    return v;
}

static inline int16_t enb_rdram_read_s16(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    int16_t v = 0;
    memcpy(&v, rdram + ((base + off) & ENB_RDRAM_MASK), sizeof(v));
    return v;
}

static inline uint32_t enb_rdram_read_u32(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    uint32_t v = 0u;
    memcpy(&v, rdram + ((base + off) & ENB_RDRAM_MASK), sizeof(v));
    return v;
}

static inline int32_t enb_rdram_read_s32(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    int32_t v = 0;
    memcpy(&v, rdram + ((base + off) & ENB_RDRAM_MASK), sizeof(v));
    return v;
}

static inline float enb_rdram_read_f32(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    float v = 0.0f;
    memcpy(&v, rdram + ((base + off) & ENB_RDRAM_MASK), sizeof(v));
    return v;
}

static inline EnbGuestPtr32 enb_rdram_read_ptr32(const uint8_t *rdram, EnbGuestPtr32 base, uint32_t off) {
    return (EnbGuestPtr32)enb_rdram_read_u32(rdram, base, off);
}

static inline void enb_rdram_write_u8(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, uint8_t v) {
    rdram[(base + off) & ENB_RDRAM_MASK] = v;
}

static inline void enb_rdram_write_u16(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, uint16_t v) {
    memcpy(rdram + ((base + off) & ENB_RDRAM_MASK), &v, sizeof(v));
}

static inline void enb_rdram_write_u32(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, uint32_t v) {
    memcpy(rdram + ((base + off) & ENB_RDRAM_MASK), &v, sizeof(v));
}

static inline void enb_rdram_write_s32(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, int32_t v) {
    memcpy(rdram + ((base + off) & ENB_RDRAM_MASK), &v, sizeof(v));
}

static inline void enb_rdram_write_f32(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, float v) {
    memcpy(rdram + ((base + off) & ENB_RDRAM_MASK), &v, sizeof(v));
}

static inline void enb_rdram_write_ptr32(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, EnbGuestPtr32 v) {
    enb_rdram_write_u32(rdram, base, off, (uint32_t)v);
}

/*
 * Define verified 32-bit guest struct layouts and offset assertions below.
 * Example (keep every pointer field typed as EnbGuestPtr32, never T*):
 *
 *   typedef struct EnbGuestActorSample {
 *       EnbGuestPtr32 vtable_ptr;   // +0x00
 *       uint32_t   flags;        // +0x04
 *       float      pos[3];       // +0x08
 *   } EnbGuestActorSample;
 *   ENB_STATIC_ASSERT(offsetof(EnbGuestActorSample, flags) == 0x04u, "flags offset");
 *   ENB_STATIC_ASSERT(sizeof(EnbGuestActorSample) == 0x14u, "GuestActorSample size");
 */

typedef struct EnbGuestCoreEnvMetrics {
    uint8_t reserved_00[0x34];
    float   metric_a;        /* +0x34 */
    float   metric_b;        /* +0x38 */
} EnbGuestCoreEnvMetrics;
ENB_STATIC_ASSERT(offsetof(EnbGuestCoreEnvMetrics, metric_a) == 0x34u, "metric_a offset");
ENB_STATIC_ASSERT(offsetof(EnbGuestCoreEnvMetrics, metric_b) == 0x38u, "metric_b offset");

typedef struct EnbGuestCoreEnvView {
    uint8_t       reserved_00[0x124];
    EnbGuestPtr32 sub_metrics; /* +0x124 */
} EnbGuestCoreEnvView;
ENB_STATIC_ASSERT(offsetof(EnbGuestCoreEnvView, sub_metrics) == 0x124u, "sub_metrics offset");

typedef struct EnbGuestCoreEnvRoot {
    uint32_t      header_word; /* +0x00 */
    EnbGuestPtr32 env_view;    /* +0x04 */
} EnbGuestCoreEnvRoot;
ENB_STATIC_ASSERT(offsetof(EnbGuestCoreEnvRoot, env_view) == 0x04u, "env_view offset");

typedef struct EnbGifTagGuest32 {
    uint64_t lo;               /* +0x00 */
    uint64_t hi;               /* +0x08 */
} EnbGifTagGuest32;
ENB_STATIC_ASSERT(sizeof(EnbGifTagGuest32) == 0x10u, "EnbGifTagGuest32 size");

typedef struct EnbDmaVifPacketHeaderGuest32 {
    uint64_t dma_tag;          /* +0x00 */
    uint32_t vif_nop;          /* +0x08 */
    uint32_t vif_direct;       /* +0x0C */
} EnbDmaVifPacketHeaderGuest32;
ENB_STATIC_ASSERT(sizeof(EnbDmaVifPacketHeaderGuest32) == 0x10u, "EnbDmaVifPacketHeaderGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDmaVifPacketHeaderGuest32, vif_direct) == 0x0Cu, "vif_direct offset");

typedef struct EnbGifStreamCursorGuest32 {
    uint32_t      base_address;    /* +0x00 */
    EnbGuestPtr32 write_ptr_guest; /* +0x04 */
} EnbGifStreamCursorGuest32;
ENB_STATIC_ASSERT(sizeof(EnbGifStreamCursorGuest32) == 0x08u, "EnbGifStreamCursorGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGifStreamCursorGuest32, write_ptr_guest) == 0x04u, "write_ptr_guest offset");

typedef struct EnbPoint2iGuest32 {
    int32_t x; /* +0x00 */
    int32_t y; /* +0x04 */
} EnbPoint2iGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPoint2iGuest32) == 0x08u, "EnbPoint2iGuest32 size");

typedef struct EnbRect2iGuest32 {
    int32_t x;      /* +0x00 */
    int32_t y;      /* +0x04 */
    int32_t width;  /* +0x08 */
    int32_t height; /* +0x0C */
} EnbRect2iGuest32;
ENB_STATIC_ASSERT(sizeof(EnbRect2iGuest32) == 0x10u, "EnbRect2iGuest32 size");

typedef struct EnbPadButtonRepeatGuest32 {
    uint8_t initial_delay;
    uint8_t repeat_interval;
    uint8_t countdown;
    uint8_t state;
} EnbPadButtonRepeatGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPadButtonRepeatGuest32) == 0x04u, "EnbPadButtonRepeatGuest32 size");

typedef struct EnbPadSlotGuest32 {
    uint8_t dma_align_buf[0x100]; /* +0x000 */
    uint8_t valid_status;         /* +0x100 */
    uint8_t id_byte;              /* +0x101 */
    uint16_t buttons;             /* +0x102 */
    uint8_t right_x;              /* +0x104 */
    uint8_t right_y;              /* +0x105 */
    uint8_t left_x;               /* +0x106 */
    uint8_t left_y;               /* +0x107 */
    uint8_t pressure[12];         /* +0x108 */
    uint8_t ext_bytes[12];        /* +0x114 */
    uint16_t pressed_edges;       /* +0x120 */
    uint16_t repeat_edges;        /* +0x122 */
    EnbPadButtonRepeatGuest32 repeat[16]; /* +0x124 */
    uint16_t repeat_mask;         /* +0x164 */
    uint16_t pad_166;             /* +0x166 */
    int32_t pad_state;            /* +0x168 */
    int32_t req_state;            /* +0x16C */
    int32_t act_count;            /* +0x170 */
    uint8_t act_direct[6];        /* +0x174 */
    uint8_t config_phase;         /* +0x17A */
    uint8_t saved_config_phase;   /* +0x17B */
    uint8_t id_nibble;            /* +0x17C */
    uint8_t caps_flags;           /* +0x17D */
    uint8_t active_mode_id;       /* +0x17E */
    uint8_t requested_mode;       /* +0x17F */
    uint8_t main_mode_lock;       /* +0x180 */
    uint8_t act_align_done;       /* +0x181 */
    uint8_t act_locked;           /* +0x182 */
    uint8_t reserved_183[0x3D];   /* +0x183 */
} EnbPadSlotGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPadSlotGuest32) == 0x1C0u, "EnbPadSlotGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, buttons) == 0x102u, "buttons offset");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, pressed_edges) == 0x120u, "pressed_edges offset");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, repeat) == 0x124u, "repeat offset");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, repeat_mask) == 0x164u, "repeat_mask offset");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, pad_state) == 0x168u, "pad_state offset");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, act_direct) == 0x174u, "act_direct offset");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, config_phase) == 0x17Au, "config_phase offset");
ENB_STATIC_ASSERT(offsetof(EnbPadSlotGuest32, act_locked) == 0x182u, "act_locked offset");

typedef struct EnbSifClientDataGuest32 {
    uint32_t opaque_00[9]; /* +0x00 */
    EnbGuestPtr32 serve;   /* +0x24 */
    uint32_t opaque_28[2]; /* +0x28 */
} EnbSifClientDataGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSifClientDataGuest32) == 0x30u, "EnbSifClientDataGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSifClientDataGuest32, serve) == 0x24u, "serve offset");

typedef struct EnbEeThreadParamGuest32 {
    int32_t status;           /* +0x00 */
    EnbGuestPtr32 func;       /* +0x04 */
    EnbGuestPtr32 stack;      /* +0x08 */
    int32_t stack_size;       /* +0x0C */
    EnbGuestPtr32 gp_reg;     /* +0x10 */
    int32_t initial_priority; /* +0x14 */
    int32_t current_priority; /* +0x18 */
    uint32_t attr;            /* +0x1C */
    uint32_t option;          /* +0x20 */
} EnbEeThreadParamGuest32;
ENB_STATIC_ASSERT(sizeof(EnbEeThreadParamGuest32) == 0x24u, "EnbEeThreadParamGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbEeThreadParamGuest32, initial_priority) == 0x14u, "initial_priority offset");

typedef struct EnbMemoryHeapGuest32 {
    EnbGuestPtr32 vtable;       /* +0x00 */
    uint8_t initialized;        /* +0x04 */
    uint8_t pad_05[3];          /* +0x05 */
    EnbGuestPtr32 buffer_base;  /* +0x08 */
    uint32_t buffer_size;       /* +0x0C */
    uint32_t alignment;         /* +0x10 */
    uint32_t magic_tag;         /* +0x14 */
    int32_t used_bytes;         /* +0x18 */
    uint32_t total_bytes;       /* +0x1C */
    EnbGuestPtr32 cursor_block; /* +0x20 */
} EnbMemoryHeapGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMemoryHeapGuest32) == 0x24u, "EnbMemoryHeapGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMemoryHeapGuest32, cursor_block) == 0x20u, "cursor_block offset");

typedef struct EnbOwnedMemBufGuest32 {
    EnbGuestPtr32 vtable; /* +0x00 */
    EnbGuestPtr32 data;   /* +0x04 */
    uint32_t size;        /* +0x08 */
    uint8_t owned;        /* +0x0C */
    uint8_t pad_0d[3];    /* +0x0D */
} EnbOwnedMemBufGuest32;
ENB_STATIC_ASSERT(sizeof(EnbOwnedMemBufGuest32) == 0x10u, "EnbOwnedMemBufGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbOwnedMemBufGuest32, owned) == 0x0Cu, "owned offset");

typedef struct EnbSceneHeapGuest32 {
    EnbMemoryHeapGuest32 base;      /* +0x00 */
    EnbOwnedMemBufGuest32 cursor;   /* +0x24 */
    uint8_t reverse_alloc_mode;     /* +0x34 */
    uint8_t pad_35[3];              /* +0x35 */
} EnbSceneHeapGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSceneHeapGuest32) == 0x38u, "EnbSceneHeapGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneHeapGuest32, reverse_alloc_mode) == 0x34u, "reverse_alloc_mode offset");

typedef struct EnbArrayStorageGuest32 {
    EnbGuestPtr32 data; /* +0x00 */
    int32_t capacity;   /* +0x04 */
    uint8_t owned;      /* +0x08 */
    uint8_t pad_09[3];  /* +0x09 */
} EnbArrayStorageGuest32;
ENB_STATIC_ASSERT(sizeof(EnbArrayStorageGuest32) == 0x0Cu, "EnbArrayStorageGuest32 size");

typedef struct EnbDynArrayGuest32 {
    EnbGuestPtr32 vtable;           /* +0x00 */
    EnbGuestPtr32 items;            /* +0x04 */
    int32_t count;                  /* +0x08 */
    int32_t capacity;               /* +0x0C */
    EnbArrayStorageGuest32 storage; /* +0x10 */
} EnbDynArrayGuest32;
ENB_STATIC_ASSERT(sizeof(EnbDynArrayGuest32) == 0x1Cu, "EnbDynArrayGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDynArrayGuest32, storage) == 0x10u, "storage offset");

typedef struct EnbInlineHeapPtrArrayGuest32 {
    EnbGuestPtr32 vtable;             /* +0x00 */
    EnbGuestPtr32 items;              /* +0x04 */
    int32_t count;                    /* +0x08 */
    int32_t capacity;                 /* +0x0C */
    EnbGuestPtr32 inline_data[16];    /* +0x10 */
} EnbInlineHeapPtrArrayGuest32;
ENB_STATIC_ASSERT(sizeof(EnbInlineHeapPtrArrayGuest32) == 0x50u, "EnbInlineHeapPtrArrayGuest32 size");

typedef struct EnbStackHeapGuest32 {
    EnbMemoryHeapGuest32 base;                /* +0x00 */
    EnbGuestPtr32 stack_top;                  /* +0x24 */
    EnbGuestPtr32 stack_slots[8];             /* +0x28 */
    EnbInlineHeapPtrArrayGuest32 registered;  /* +0x48 */
} EnbStackHeapGuest32;
ENB_STATIC_ASSERT(sizeof(EnbStackHeapGuest32) == 0x98u, "EnbStackHeapGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbStackHeapGuest32, registered) == 0x48u, "registered offset");

typedef struct EnbMemoryManagerGuest32 {
    EnbMemoryHeapGuest32 sys_heap;      /* +0x000 */
    EnbSceneHeapGuest32 scene_heap;     /* +0x024 */
    EnbMemoryHeapGuest32 mon_heap;      /* +0x05C */
    EnbMemoryHeapGuest32 sfx_heap;      /* +0x080 */
    EnbMemoryHeapGuest32 temporary_heap;/* +0x0A4 */
    EnbMemoryHeapGuest32 debug_heap;    /* +0x0C8 */
    EnbGuestPtr32 default_heaps[4];     /* +0x0EC */
    EnbStackHeapGuest32 stack_heap;     /* +0x0FC */
    EnbDynArrayGuest32 id_to_heap_keys; /* +0x194 */
    EnbDynArrayGuest32 id_to_heap_vals; /* +0x1B0 */
    EnbDynArrayGuest32 id_to_name_keys; /* +0x1CC */
    EnbDynArrayGuest32 id_to_name_vals; /* +0x1E8 */
    EnbGuestPtr32 mem_tracker;          /* +0x204 */
} EnbMemoryManagerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMemoryManagerGuest32) == 0x208u, "EnbMemoryManagerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMemoryManagerGuest32, stack_heap) == 0x0FCu, "stack_heap offset");
ENB_STATIC_ASSERT(offsetof(EnbMemoryManagerGuest32, id_to_heap_keys) == 0x194u, "id_to_heap_keys offset");
ENB_STATIC_ASSERT(offsetof(EnbMemoryManagerGuest32, mem_tracker) == 0x204u, "mem_tracker offset");

typedef struct EnbHeapBlockHeaderGuest32 {
    uint32_t magic_tag; /* +0x00 */
    int32_t block_size; /* +0x04 */
    EnbGuestPtr32 prev; /* +0x08 */
    EnbGuestPtr32 next; /* +0x0C */
} EnbHeapBlockHeaderGuest32;
ENB_STATIC_ASSERT(sizeof(EnbHeapBlockHeaderGuest32) == 0x10u, "EnbHeapBlockHeaderGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbHeapBlockHeaderGuest32, next) == 0x0Cu, "next offset");

typedef struct EnbHeapBlockIterGuest32 {
    EnbGuestPtr32 anchor;  /* +0x00 */
    EnbGuestPtr32 current; /* +0x04 */
} EnbHeapBlockIterGuest32;
ENB_STATIC_ASSERT(sizeof(EnbHeapBlockIterGuest32) == 0x08u, "EnbHeapBlockIterGuest32 size");

/* Wave 10/11 Audio & PSS Movie 32-Bit PS2 Guest Layouts */
typedef struct EnbSifDmaTransferGuest32 {
    EnbGuestPtr32 src;  /* +0x00 */
    EnbGuestPtr32 dest; /* +0x04 */
    int32_t size;       /* +0x08 */
    int32_t attr;       /* +0x0C */
} EnbSifDmaTransferGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSifDmaTransferGuest32) == 0x10u, "EnbSifDmaTransferGuest32 size");

typedef struct EnbAudioBankSlotGuest32 {
    uint32_t iop_hd_addr; /* +0x00 */
    uint32_t iop_bd_addr; /* +0x04 */
    uint32_t iop_sq_addr; /* +0x08 */
    uint32_t spu_bd_addr; /* +0x0C */
    uint32_t hd_size;     /* +0x10 */
    uint32_t bd_size;     /* +0x14 */
    int16_t bank_id;      /* +0x18 */
    uint8_t port_idx;     /* +0x1A */
    int8_t bd_flags;      /* +0x1B */
    int32_t initialized;  /* +0x1C */
} EnbAudioBankSlotGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAudioBankSlotGuest32) == 0x20u, "EnbAudioBankSlotGuest32 size");

typedef struct EnbAudioSeqSlotGuest32 {
    uint32_t seq_iop_addr; /* +0x00 */
    int32_t active;        /* +0x04 */
    int32_t bank_idx;      /* +0x08 */
    int32_t seq_size;      /* +0x0C */
} EnbAudioSeqSlotGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAudioSeqSlotGuest32) == 0x10u, "EnbAudioSeqSlotGuest32 size");

typedef struct EnbAudioStreamParamGuest32 {
    int32_t flags;      /* +0x00 */
    int32_t mode;       /* +0x04 */
    int16_t left_vol;   /* +0x08 */
    int16_t right_vol;  /* +0x0A */
    int32_t spu_addr;   /* +0x0C */
    int32_t size;       /* +0x10 */
    int16_t loop_start; /* +0x14 */
    int16_t pitch;      /* +0x16 */
} EnbAudioStreamParamGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAudioStreamParamGuest32) == 0x18u, "EnbAudioStreamParamGuest32 size");

typedef struct EnbAudioMidiNoteFlushPacketGuest32 {
    uint16_t left_vol[16];     /* +0x00 */
    uint16_t right_vol[16];    /* +0x20 */
    uint32_t bank_iop_hd[16];  /* +0x40 */
    int16_t prog[16];          /* +0x80 */
    int16_t voice_idx[16];     /* +0xA0 */
} EnbAudioMidiNoteFlushPacketGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAudioMidiNoteFlushPacketGuest32) == 0xC0u, "EnbAudioMidiNoteFlushPacketGuest32 size");

typedef struct EnbAudioListenerStateGuest32 {
    uint8_t pad_00[0x60];         /* +0x000 */
    int32_t active_id;            /* +0x060 */
    uint8_t pad_64[0x24];         /* +0x064 */
    uint8_t spatial_mode;         /* +0x088 */
    uint8_t pad_89;               /* +0x089 */
    uint8_t se_master_vol;        /* +0x08A */
    uint8_t bgm_master_vol;       /* +0x08B */
    uint8_t stream_master_vol;    /* +0x08C */
    uint8_t pad_8d[0x13];         /* +0x08D */
    float world_pos[4];           /* +0x0A0 */
    float yaw;                    /* +0x0B0 */
    uint8_t pad_b4[0x4C];         /* +0x0B4 */
    int32_t cfg_enabled;          /* +0x100 */
    int32_t cfg_max_voices;       /* +0x104 */
    float cfg_dist_scale;         /* +0x108 */
    float cfg_gain_scale;         /* +0x10C */
    float cfg_forward_offset;     /* +0x110 */
    uint8_t cfg_active_flag;      /* +0x114 */
    uint8_t pad_115[0x2B];        /* +0x115 */
} EnbAudioListenerStateGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAudioListenerStateGuest32) == 0x140u, "EnbAudioListenerStateGuest32 size");

typedef struct EnbAudioEmitterSlotGuest32 {
    int8_t active;                /* +0x00 */
    int8_t spatial_mode;          /* +0x01 */
    int8_t reserved_02;           /* +0x02 */
    int8_t loop_mode;             /* +0x03 */
    EnbGuestPtr32 pos_ptr;        /* +0x04 */
    float max_dist;               /* +0x08 */
    int16_t base_volume;          /* +0x0C */
    int16_t current_volume;       /* +0x0E */
    uint8_t pad_10[0x10];         /* +0x10 */
    float inline_pos[4];          /* +0x20 */
    int16_t reserved_30[4];       /* +0x30 */
    int32_t elapsed_ticks;        /* +0x38 */
    uint32_t reserved_3c;         /* +0x3C */
    int16_t state;                /* +0x40 */
    int16_t bank_slot;            /* +0x42 */
    int16_t prog;                 /* +0x44 */
    int16_t voice_idx;            /* +0x46 */
    int16_t note;                 /* +0x48 */
    int16_t current_pan;          /* +0x4A */
    int16_t last_pan_unused;      /* +0x4C */
    int16_t bank_sub_idx;         /* +0x4E */
    int32_t distance_mm;          /* +0x50 */
    uint32_t instance_id;         /* +0x54 */
    int8_t allow_high_slots;      /* +0x58 */
    uint8_t pad_59[0x0B];         /* +0x59 */
    float min_dist;               /* +0x64 */
    float prev_azimuth;           /* +0x68 */
    int32_t azimuth_init_flag;    /* +0x6C */
    int8_t muted;                 /* +0x70 */
    uint8_t pad_71[0x0F];         /* +0x71 */
} EnbAudioEmitterSlotGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAudioEmitterSlotGuest32) == 0x80u, "EnbAudioEmitterSlotGuest32 size");

typedef struct EnbAudioMidiFlushVoiceGuest32 {
    int32_t volume;
    int32_t pan;
    uint32_t reserved_08;
    uint32_t reserved_0c;
} EnbAudioMidiFlushVoiceGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAudioMidiFlushVoiceGuest32) == 0x10u, "EnbAudioMidiFlushVoiceGuest32 size");

typedef struct EnbSoundControllerGuest32 {
    EnbGuestPtr32 vtable;         /* +0x0000 */
    EnbGuestPtr32 listener_state; /* +0x0004 */
    uint8_t pad_08[0x08];         /* +0x0008 */
    float work_matrix[4][4];      /* +0x0010 */
    int32_t channel_slots[2][8];  /* +0x0050 */
    EnbGuestPtr32 bank_headers[16];          /* +0x0090 */
    EnbAudioEmitterSlotGuest32 emitters[64]; /* +0x00D0 */
    int32_t active_emitter_count;            /* +0x20D0 */
    uint8_t pad_20d4[0x0C];                  /* +0x20D4 */
    EnbAudioMidiFlushVoiceGuest32 voice_flush[64]; /* +0x20E0 */
    int32_t active_oneshot_count;            /* +0x24E0 */
    uint32_t next_instance_id;               /* +0x24E4 */
    uint8_t pad_24e8[0x08];                  /* +0x24E8 */
} EnbSoundControllerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSoundControllerGuest32) == 0x24F0u, "EnbSoundControllerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSoundControllerGuest32, emitters) == 0x00D0u, "emitters offset");
ENB_STATIC_ASSERT(offsetof(EnbSoundControllerGuest32, active_oneshot_count) == 0x24E0u, "active_oneshot_count offset");

typedef struct EnbStreamTrackInfoGuest32 {
    EnbGuestPtr32 sample_ptr; /* +0x00 */
    uint32_t sample_rate;     /* +0x04 */
    uint32_t sample_size;     /* +0x08 */
    int16_t vol_left;         /* +0x0C */
    int16_t vol_right;        /* +0x0E */
} EnbStreamTrackInfoGuest32;
ENB_STATIC_ASSERT(sizeof(EnbStreamTrackInfoGuest32) == 0x10u, "EnbStreamTrackInfoGuest32 size");

typedef struct EnbIopStreamDriverStateGuest32 {
    EnbGuestPtr32 iop_buf;       /* +0x00 */
    int32_t buf_size;            /* +0x04 */
    EnbGuestPtr32 ee_sample_ptr; /* +0x08 */
    uint32_t sample_size;        /* +0x0C */
    uint32_t sample_rate;        /* +0x10 */
    int32_t dma_id;              /* +0x14 */
    int16_t vol_left;            /* +0x18 */
    int16_t vol_right;           /* +0x1A */
    uint8_t state;               /* +0x1C */
    uint8_t pad_1d;              /* +0x1D */
    uint8_t started_flag;        /* +0x1E */
    uint8_t loop_flag;           /* +0x1F */
} EnbIopStreamDriverStateGuest32;
ENB_STATIC_ASSERT(sizeof(EnbIopStreamDriverStateGuest32) == 0x20u, "EnbIopStreamDriverStateGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbIopStreamDriverStateGuest32, state) == 0x1Cu, "state offset");

typedef struct EnbStreamAudioPlayerGuest32 {
    EnbGuestPtr32 vtable;            /* +0x00 */
    uint8_t pad_04[0x0C];            /* +0x04 */
    float default_pos[4];            /* +0x10 */
    EnbGuestPtr32 source_pos;        /* +0x20 */
    uint32_t reserved_24;            /* +0x24 */
    int32_t base_volume;             /* +0x28 */
    int32_t current_volume;          /* +0x2C */
    int32_t current_pan;             /* +0x30 */
    int32_t reserved_34;             /* +0x34 */
    int32_t reserved_38;             /* +0x38 */
    EnbGuestPtr32 hd_data;           /* +0x3C */
    EnbGuestPtr32 bd_data;           /* +0x40 */
    EnbStreamTrackInfoGuest32 track; /* +0x44 */
    uint8_t loop_enabled;            /* +0x54 */
    uint8_t is_playing;              /* +0x55 */
    uint8_t pad_56[2];               /* +0x56 */
    float fade_elapsed;              /* +0x58 */
    float fade_duration;             /* +0x5C */
    EnbGuestPtr32 listener_state;    /* +0x60 */
    float prev_azimuth;              /* +0x64 */
    int32_t azimuth_init_flag;       /* +0x68 */
    uint32_t pad_6c;                 /* +0x6C */
} EnbStreamAudioPlayerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbStreamAudioPlayerGuest32) == 0x70u, "EnbStreamAudioPlayerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbStreamAudioPlayerGuest32, is_playing) == 0x55u, "is_playing offset");
ENB_STATIC_ASSERT(offsetof(EnbStreamAudioPlayerGuest32, listener_state) == 0x60u, "listener_state offset");

typedef struct EnbSoundStreamPairGuest32 {
    int32_t left_slot;
    int32_t right_slot;
} EnbSoundStreamPairGuest32;

typedef struct EnbSoundSystemGuest32 {
    EnbGuestPtr32 vtable;                      /* +0x0000 */
    uint8_t pad_04[0x0C];                      /* +0x0004 */
    EnbAudioListenerStateGuest32 listener_state; /* +0x0010 */
    EnbSoundControllerGuest32 controller;      /* +0x0150 */
    EnbStreamAudioPlayerGuest32 stream_player; /* +0x2640 */
    int32_t active_bgm_bank;                   /* +0x26B0 */
    int32_t stream_pair_idx;                   /* +0x26B4 */
    int32_t stream_pair_alt_idx;               /* +0x26B8 */
    EnbSoundStreamPairGuest32 stream_pairs[2]; /* +0x26BC */
    uint32_t initialized_flags;                /* +0x26CC */
} EnbSoundSystemGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSoundSystemGuest32) == 0x26D0u, "EnbSoundSystemGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSoundSystemGuest32, controller) == 0x0150u, "controller offset");
ENB_STATIC_ASSERT(offsetof(EnbSoundSystemGuest32, stream_player) == 0x2640u, "stream_player offset");
ENB_STATIC_ASSERT(offsetof(EnbSoundSystemGuest32, active_bgm_bank) == 0x26B0u, "active_bgm_bank offset");
ENB_STATIC_ASSERT(offsetof(EnbSoundSystemGuest32, stream_pairs) == 0x26BCu, "stream_pairs offset");



/* Super-Wave A 32-Bit PS2 Guest Layouts */
/* Super-Wave A Cluster C1: 32-bit PS2 Guest Layouts for Document & Collision Types */
typedef struct EnbGuestDynArrayDocPose32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 items;
    int32_t count;
    int32_t capacity;
    EnbGuestPtr32 storage_data;
    int32_t storage_capacity;
    uint8_t storage_owned;
    uint8_t reserved_19[3];
} EnbGuestDynArrayDocPose32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDynArrayDocPose32) == 0x1Cu, "EnbGuestDynArrayDocPose32 size mismatch");

typedef struct EnbGuestDocItemBag32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 items;
    int32_t count;
    int32_t capacity;
} EnbGuestDocItemBag32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDocItemBag32) == 0x10u, "EnbGuestDocItemBag32 size mismatch");

typedef struct EnbGuestDocCore32 {
    uint8_t header_data[0x98];
    uint8_t keys_a[0x1C];
    uint8_t vals_a[0x1C];
    uint8_t pose_keys[0x1C];
    EnbGuestDynArrayDocPose32 pose_vals;
    uint32_t flags_a[256];
    uint8_t flags_b[1024];
} EnbGuestDocCore32;
ENB_STATIC_ASSERT(offsetof(EnbGuestDocCore32, keys_a) == 0x98u, "keys_a offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocCore32, vals_a) == 0xB4u, "vals_a offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocCore32, pose_keys) == 0xD0u, "pose_keys offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocCore32, pose_vals) == 0xECu, "pose_vals offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocCore32, flags_a) == 0x108u, "flags_a offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocCore32, flags_b) == 0x508u, "flags_b offset mismatch");
ENB_STATIC_ASSERT(sizeof(EnbGuestDocCore32) == 0x908u, "EnbGuestDocCore32 size mismatch");

typedef struct EnbGuestDocument32 {
    EnbGuestPtr32 vtable;
    EnbGuestDocCore32 core;
    int32_t max_vitality_or_mode;
    float player_hp;
    EnbGuestDocItemBag32 item_bag;
    uint8_t bag_storage[0x40];
    float play_time;
    int32_t step_count;
    uint8_t spawn[0x1C];
    uint8_t watcher[0x34];
    char current_map_name[64];
} EnbGuestDocument32;
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, max_vitality_or_mode) == 0x90Cu, "max_vitality_or_mode offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, player_hp) == 0x910u, "player_hp offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, item_bag) == 0x914u, "item_bag offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, play_time) == 0x964u, "play_time offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, step_count) == 0x968u, "step_count offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, spawn) == 0x96Cu, "spawn offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, watcher) == 0x988u, "watcher offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDocument32, current_map_name) == 0x9BCu, "current_map_name offset mismatch");
ENB_STATIC_ASSERT(sizeof(EnbGuestDocument32) == 0x9FCu, "EnbGuestDocument32 size mismatch");

typedef struct EnbPadDeviceGuest32 {
    EnbGuestPtr32 vtable;         /* +0x00 */
    int32_t device_idx;           /* +0x04 */
    int32_t port;                 /* +0x08 */
    int32_t slot;                 /* +0x0C */
    uint32_t mode_state;          /* +0x10 */
    uint32_t buttons;             /* +0x14 */
    uint8_t left_x;               /* +0x18 */
    uint8_t left_y;               /* +0x19 */
    uint8_t right_x;              /* +0x1A */
    uint8_t right_y;              /* +0x1B */
} EnbPadDeviceGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPadDeviceGuest32) == 0x1Cu, "EnbPadDeviceGuest32 size");

typedef struct EnbPadManagerGuest32 {
    EnbGuestPtr32 vtable;         /* +0x00 */
    int32_t device_count;         /* +0x04 */
    uint8_t active_flag;          /* +0x08 */
    uint8_t pad_09[3];            /* +0x09 */
    EnbGuestPtr32 devices[8];     /* +0x0C */
} EnbPadManagerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPadManagerGuest32) == 0x2Cu, "EnbPadManagerGuest32 size");

typedef struct EnbMi2MotionHeaderGuest32 {
    uint32_t flags_or_magic;
    uint32_t reserved_04;
    int16_t obj_count;
    uint16_t relocated_flag;
    int32_t frame_count;
} EnbMi2MotionHeaderGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2MotionHeaderGuest32) == 0x10u, "EnbMi2MotionHeaderGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi2MotionHeaderGuest32, obj_count) == 0x08u, "obj_count offset");

typedef struct EnbMi2NodeDescGuest32 {
    uint32_t flags;
    uint16_t reserved_04;
    uint16_t parent_delta;
    int32_t rot_channel_a;
    uint32_t reserved_0c;
    EnbGuestPtr32 pos_keys;
    int32_t pos_channel;
    EnbGuestPtr32 first_child;
    EnbGuestPtr32 next_sibling;
} EnbMi2NodeDescGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2NodeDescGuest32) == 0x20u, "EnbMi2NodeDescGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi2NodeDescGuest32, parent_delta) == 0x06u, "parent_delta offset");
ENB_STATIC_ASSERT(offsetof(EnbMi2NodeDescGuest32, first_child) == 0x18u, "first_child offset");
ENB_STATIC_ASSERT(offsetof(EnbMi2NodeDescGuest32, next_sibling) == 0x1Cu, "next_sibling offset");

typedef struct EnbMi2MotionSlotGuest32 {
    EnbGuestPtr32 mi2_header;
    EnbGuestPtr32 motions;
} EnbMi2MotionSlotGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2MotionSlotGuest32) == 0x08u, "EnbMi2MotionSlotGuest32 size");

typedef struct EnbMi2TrackPlayerGuest32 {
    float cur_frame;
    float start_frame;
    float end_frame;
    int32_t total_frames;
    int32_t node_index;
    EnbGuestPtr32 motion_ptr;
    EnbGuestPtr32 node_track_ptr;
    EnbGuestPtr32 keyframe_data;
    EnbGuestPtr32 cur_keyframe;
    uint8_t loop_flag;
    uint8_t pad_25[3];
} EnbMi2TrackPlayerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2TrackPlayerGuest32) == 0x28u, "EnbMi2TrackPlayerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi2TrackPlayerGuest32, motion_ptr) == 0x14u, "motion_ptr offset");
ENB_STATIC_ASSERT(offsetof(EnbMi2TrackPlayerGuest32, loop_flag) == 0x24u, "loop_flag offset");

typedef struct EnbMi3ObjGuest32 {
    EnbGuestPtr32 vtable;
    uint32_t group_mask;
    uint32_t flags;
    float time_scale;
    float blend_timer;
    uint32_t reserved_14[3];
    float pos[3];
    float pos_w;
    float rot[3];
    float rot_w;
    float scale[3];
    float scale_w;
    float local_matrix[4][4];
    EnbMi2TrackPlayerGuest32 anim_player;
    EnbGuestPtr32 parent;
    EnbGuestPtr32 first_child;
    EnbGuestPtr32 next_sibling;
    EnbGuestPtr32 bind_target;
    EnbGuestPtr32 blend_curve_fn;
    uint32_t tail_pad;
} EnbMi3ObjGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi3ObjGuest32) == 0xD0u, "EnbMi3ObjGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi3ObjGuest32, local_matrix) == 0x50u, "local_matrix offset");
ENB_STATIC_ASSERT(offsetof(EnbMi3ObjGuest32, anim_player) == 0x90u, "anim_player offset");
ENB_STATIC_ASSERT(offsetof(EnbMi3ObjGuest32, parent) == 0xB8u, "parent offset");
ENB_STATIC_ASSERT(offsetof(EnbMi3ObjGuest32, bind_target) == 0xC4u, "bind_target offset");
ENB_STATIC_ASSERT(offsetof(EnbMi3ObjGuest32, blend_curve_fn) == 0xC8u, "blend_curve_fn offset");

typedef struct EnbMi3PlayerGuest32 {
    EnbGuestPtr32 vtable;
    int32_t obj_count;
    EnbGuestPtr32 objs;
    EnbGuestPtr32 motion_slot;
    int32_t alloc_count;
    EnbGuestPtr32 target_matrices;
} EnbMi3PlayerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi3PlayerGuest32) == 0x18u, "EnbMi3PlayerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi3PlayerGuest32, obj_count) == 0x04u, "obj_count offset");
ENB_STATIC_ASSERT(offsetof(EnbMi3PlayerGuest32, target_matrices) == 0x14u, "target_matrices offset");

typedef struct EnbMi2ChunkDescGuest32 {
    uint32_t fourcc;
    EnbGuestPtr32 data;
    int32_t entry_count;
    uint32_t reserved_0c;
} EnbMi2ChunkDescGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2ChunkDescGuest32) == 0x10u, "EnbMi2ChunkDescGuest32 size");

typedef struct EnbMi2ChunkContainerGuest32 {
    uint32_t magic;
    uint32_t flags;
    uint32_t reserved_08;
    int32_t chunk_count;
    EnbGuestPtr32 chunks;
} EnbMi2ChunkContainerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2ChunkContainerGuest32) == 0x14u, "EnbMi2ChunkContainerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi2ChunkContainerGuest32, chunks) == 0x10u, "chunks offset");

typedef struct EnbMi2AniFileGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 chunk_container;
    EnbMi2MotionSlotGuest32 motion_slot;
    int32_t cim_count;
    EnbGuestPtr32 cim_table;
    EnbGuestPtr32 group_masks;
    int32_t group_mask_count;
    EnbGuestPtr32 clip_entries;
    int32_t clip_count;
    EnbGuestPtr32 plpm_table;
    int32_t plpm_count;
} EnbMi2AniFileGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2AniFileGuest32) == 0x30u, "EnbMi2AniFileGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi2AniFileGuest32, motion_slot) == 0x08u, "motion_slot offset");
ENB_STATIC_ASSERT(offsetof(EnbMi2AniFileGuest32, group_masks) == 0x18u, "group_masks offset");
ENB_STATIC_ASSERT(offsetof(EnbMi2AniFileGuest32, clip_entries) == 0x20u, "clip_entries offset");
ENB_STATIC_ASSERT(offsetof(EnbMi2AniFileGuest32, plpm_table) == 0x28u, "plpm_table offset");

typedef struct EnbStayDataEntryGuest32 {
    EnbOwnedMemBufGuest32 buffer;
    u32 state_word;
    u8 reserved_14[8];
} EnbStayDataEntryGuest32;

typedef struct EnbSceneResourceEntryGuest32 {
    EnbGuestPtr32 vtable;
    u32 reserved_04;
    EnbGuestPtr32 raw_data_ptr;
    u32 reserved_0c;
    u32 tex_meta_words[4];
    u64 tex0_reg;
    u64 tex1_or_pal_reg;
    s32 width;
    s32 height;
    s32 tbw;
    s32 psm;
    EnbOwnedMemBufGuest32 mem_buf;
    char name[32];
    EnbGuestPtr32 gst_header;
    u32 reserved_74;
} EnbSceneResourceEntryGuest32;

typedef struct EnbSceneManifestEntryGuest32 {
    u8 index;
    u8 past_flag;
    char map_name[16];
    char pgb_name[16];
    u8 reserved_22[2];
    EnbOwnedMemBufGuest32 desc_buf;
} EnbSceneManifestEntryGuest32;

typedef struct EnbSceneIdEntryGuest32 {
    char scene_id[16];
    EnbOwnedMemBufGuest32 scene_name_buf;
} EnbSceneIdEntryGuest32;

typedef struct EnbTextureBankGuest32 {
    u32 vram_tbp_words[8];
    s32 entry_count;
    EnbGuestPtr32 entries;
    s32 entry_capacity;
    u8 owned;
    u8 reserved_2d[3];
    EnbOwnedMemBufGuest32 aux_buf;
} EnbTextureBankGuest32;

typedef struct EnbVmdMaterialGuest32 {
    f32 ambient[4];
    f32 rot[3];
    f32 reserved_1c;
    f32 specular[4];
    f32 emissive[4];
    u8 reserved_40[0x10];
    EnbGuestPtr32 name;
    u8 reserved_54[8];
    EnbGuestPtr32 param;
} EnbVmdMaterialGuest32;

typedef struct EnbVmdObjectGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 vmd_data;
    EnbGuestPtr32 tex_bank;
    u32 packet_start_addr;
    u32 packet_end_addr;
    u8 reserved_14[8];
    u32 dma_prog_addr;
    u32 render_state_20;
    u32 render_state_24;
    u32 render_state_28;
    EnbGuestPtr32 bone_matrices;
    u8 reserved_30[0x0C];
    u32 mesh_mask[4];
    u8 reserved_4c[8];
    u32 render_flags;
    u8 hud_tex_flags[8];
    u8 render_opts_60[0x24];
    u32 vu1_fog_mat_addr;
    u32 vu1_fog_flags_addr;
    u32 vu1_fog_proj_addr;
    u32 vu1_fog_near_addr;
    u32 vu1_fog_color_addr;
    u32 reserved_98;
    u32 vu1_env_vecs_addr;
    u32 reserved_a0;
    u32 vu1_fog_far_addr;
    u32 vu1_fog_light_addr;
    u32 reserved_ac;
    u32 vu1_material_addr;
    u8 reserved_b4[0x30];
    u32 vu1_blend_addr;
    u32 vu1_tex_addr;
    u32 vu1_tex_alt1_addr;
    u32 vu1_tex_alt2_addr;
    u32 vu1_tex_alt3_addr;
    u8 reserved_f8[0x0C];
    u8 dry_run_flag;
    u8 reserved_105[3];
} EnbVmdObjectGuest32;

STATIC_ASSERT(sizeof(EnbStayDataEntryGuest32) == 0x1C, "EnbStayDataEntryGuest32 size");
STATIC_ASSERT(sizeof(EnbSceneResourceEntryGuest32) == 0x78, "EnbSceneResourceEntryGuest32 size");
STATIC_ASSERT(offsetof(EnbSceneResourceEntryGuest32, tex0_reg) == 0x20, "tex0_reg offset");
STATIC_ASSERT(offsetof(EnbSceneResourceEntryGuest32, width) == 0x30, "width offset");
STATIC_ASSERT(offsetof(EnbSceneResourceEntryGuest32, mem_buf) == 0x40, "mem_buf offset");
STATIC_ASSERT(offsetof(EnbSceneResourceEntryGuest32, name) == 0x50, "name offset");
STATIC_ASSERT(offsetof(EnbSceneResourceEntryGuest32, gst_header) == 0x70, "gst_header offset");
STATIC_ASSERT(sizeof(EnbSceneManifestEntryGuest32) == 0x34, "EnbSceneManifestEntryGuest32 size");
STATIC_ASSERT(sizeof(EnbSceneIdEntryGuest32) == 0x20, "EnbSceneIdEntryGuest32 size");
STATIC_ASSERT(sizeof(EnbTextureBankGuest32) == 0x40, "EnbTextureBankGuest32 size");
STATIC_ASSERT(offsetof(EnbTextureBankGuest32, entry_count) == 0x20, "entry_count offset");
STATIC_ASSERT(sizeof(EnbVmdMaterialGuest32) == 0x60, "EnbVmdMaterialGuest32 size");
STATIC_ASSERT(offsetof(EnbVmdMaterialGuest32, name) == 0x50, "VmdMaterial name offset");
STATIC_ASSERT(offsetof(EnbVmdMaterialGuest32, param) == 0x5C, "VmdMaterial param offset");
STATIC_ASSERT(offsetof(EnbVmdObjectGuest32, vu1_fog_mat_addr) == 0x84, "vu1_fog_mat_addr offset");
STATIC_ASSERT(offsetof(EnbVmdObjectGuest32, vu1_material_addr) == 0xB0, "vu1_material_addr offset");
STATIC_ASSERT(offsetof(EnbVmdObjectGuest32, vu1_blend_addr) == 0xE4, "vu1_blend_addr offset");
STATIC_ASSERT(offsetof(EnbVmdObjectGuest32, vu1_tex_addr) == 0xE8, "vu1_tex_addr offset");


/* Super-Wave B 32-Bit PS2 Guest Layouts */

/* SwB c1 */
#include <stddef.h>
#include <stdint.h>

#if !defined(ENB_GUEST_PTR32_DEFINED) && !defined(ENB_PS2_LAYOUTS_H)
#define ENB_GUEST_PTR32_DEFINED
#endif

#ifndef ENB_STATIC_ASSERT
#if defined(__cplusplus)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#else
#define ENB_C1_SA_CAT_(a, b) a##b
#define ENB_C1_SA_CAT(a, b) ENB_C1_SA_CAT_(a, b)
#endif
#endif

typedef struct EnbGuestTweakerOption32 {
    EnbGuestPtr32 label;
    int32_t value;
} EnbGuestTweakerOption32;
ENB_STATIC_ASSERT(sizeof(EnbGuestTweakerOption32) == 0x08u, "EnbGuestTweakerOption32 size mismatch");

typedef struct EnbGuestTweakerFolder32 {
    EnbGuestPtr32 vtable;
} EnbGuestTweakerFolder32;
ENB_STATIC_ASSERT(sizeof(EnbGuestTweakerFolder32) == 0x04u, "EnbGuestTweakerFolder32 size mismatch");

typedef struct EnbGuestTweakerIntItem32 {
    EnbGuestPtr32 vtable;
    uint8_t active_04;
    uint8_t pad_05[3];
    uint32_t reserved_08;
    uint32_t reserved_0c;
    uint32_t reserved_10;
    char label[0x40];
    EnbGuestPtr32 value_ptr;
    int32_t step;
    int32_t min_val;
    int32_t max_val;
    uint8_t wrap_flag;
    uint8_t pad_65[3];
} EnbGuestTweakerIntItem32;
ENB_STATIC_ASSERT(sizeof(EnbGuestTweakerIntItem32) == 0x68u, "EnbGuestTweakerIntItem32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestTweakerIntItem32, value_ptr) == 0x54u, "EnbGuestTweakerIntItem32 value_ptr offset mismatch");

typedef struct EnbGuestTweakerFloatItem32 {
    EnbGuestPtr32 vtable;
    uint8_t active_04;
    uint8_t pad_05[3];
    uint32_t reserved_08;
    uint32_t reserved_0c;
    uint32_t reserved_10;
    char label[0x40];
    EnbGuestPtr32 value_ptr;
    float step;
    float min_val;
    float max_val;
    uint8_t precision_flag;
    uint8_t pad_65[3];
} EnbGuestTweakerFloatItem32;
ENB_STATIC_ASSERT(sizeof(EnbGuestTweakerFloatItem32) == 0x68u, "EnbGuestTweakerFloatItem32 size mismatch");

typedef struct EnbGuestTweakerU8Item32 {
    EnbGuestPtr32 vtable;
    uint8_t active_04;
    uint8_t pad_05[3];
    uint32_t reserved_08;
    uint32_t reserved_0c;
    uint32_t reserved_10;
    char label[0x40];
    EnbGuestPtr32 value_ptr;
    uint8_t step;
    uint8_t min_val;
    uint8_t max_val;
    uint8_t wrap_flag;
} EnbGuestTweakerU8Item32;
ENB_STATIC_ASSERT(sizeof(EnbGuestTweakerU8Item32) == 0x5Cu, "EnbGuestTweakerU8Item32 size mismatch");

typedef struct EnbGuestTweakerComboBox32 {
    EnbGuestTweakerIntItem32 base;
    EnbGuestPtr32 target_ptr;
    int32_t selected_idx;
    EnbGuestPtr32 options;
} EnbGuestTweakerComboBox32;
ENB_STATIC_ASSERT(sizeof(EnbGuestTweakerComboBox32) == 0x74u, "EnbGuestTweakerComboBox32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestTweakerComboBox32, options) == 0x70u, "EnbGuestTweakerComboBox32 options offset mismatch");

typedef struct EnbGuestTexPreviewTweaker32 {
    EnbGuestPtr32 vtable;
    uint8_t reserved_04[0x464];
    uint8_t visible;
    uint8_t pad_469[3];
    int32_t pos_x;
    int32_t pos_y;
    int32_t disp_w;
    int32_t disp_h;
    int32_t tex_w;
    int32_t tex_h;
    uint8_t color_r;
    uint8_t color_g;
    uint8_t color_b;
    uint8_t pad_487;
    int32_t tbp_mode;
    int32_t tbp;
    int32_t psm;
    uint8_t color_comp;
    uint8_t tex_func;
    uint8_t pad_496[10];
    int32_t cbp;
    int32_t cpsm;
    uint8_t clut_mode;
    uint8_t clut_load_ctrl;
    uint8_t csa;
    uint8_t pad_4ab;
} EnbGuestTexPreviewTweaker32;
ENB_STATIC_ASSERT(sizeof(EnbGuestTexPreviewTweaker32) == 0x4ACu, "EnbGuestTexPreviewTweaker32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestTexPreviewTweaker32, visible) == 0x468u, "EnbGuestTexPreviewTweaker32 visible offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestTexPreviewTweaker32, csa) == 0x4AAu, "EnbGuestTexPreviewTweaker32 csa offset mismatch");

typedef struct EnbGuestVmdVu1Layout32 {
    uint32_t addr_00;
    uint32_t addr_04;
    uint32_t addr_08;
    uint32_t addr_0c;
    uint32_t addr_10;
    uint32_t addr_14;
    uint32_t addr_18;
    uint32_t addr_1c;
    uint32_t addr_20;
    uint32_t addr_24;
    uint32_t addr_28;
    uint32_t vu1_fog_mat_addr;
    uint32_t vu1_fog_flags_addr;
    uint32_t vu1_fog_proj_addr;
    uint32_t vu1_fog_near_addr;
    uint32_t vu1_fog_color_addr;
    uint32_t addr_40;
    uint32_t vu1_env_vecs_addr;
    uint32_t addr_48;
    uint32_t vu1_fog_far_addr;
    uint32_t vu1_fog_light_addr;
    uint32_t addr_54;
    uint32_t vu1_material_addr;
    uint32_t addr_5c;
    uint32_t addr_60;
    uint32_t addr_64;
    uint32_t addr_68;
    uint32_t addr_6c;
    uint32_t addr_70;
    uint32_t addr_74;
    uint32_t addr_78;
    uint32_t addr_7c;
    uint32_t addr_80;
    uint32_t addr_84;
    uint32_t addr_88;
    uint32_t vu1_tex_addr;
    uint32_t vu1_tex_alt1_addr;
    uint32_t vu1_tex_alt2_addr;
    uint32_t vu1_tex_alt3_addr;
    uint32_t vu1_tex_extra_addr;
    uint32_t vu1_tail_addr;
    uint32_t vu1_end_addr;
    uint32_t vu1_stride_words;
} EnbGuestVmdVu1Layout32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdVu1Layout32) == 0xACu, "EnbGuestVmdVu1Layout32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdVu1Layout32, vu1_stride_words) == 0xA8u, "EnbGuestVmdVu1Layout32 vu1_stride_words offset mismatch");

typedef struct EnbGuestVmdPacketCursor32 {
    EnbGuestPtr32 base_ptr;
    EnbGuestPtr32 write_ptr;
    EnbGuestPtr32 limit_ptr;
    uint8_t owned;
    uint8_t pad_0d[3];
} EnbGuestVmdPacketCursor32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdPacketCursor32) == 0x10u, "EnbGuestVmdPacketCursor32 size mismatch");

typedef struct EnbGuestVmdPrimNode32 {
    uint8_t reserved_00[0x08];
    EnbGuestPtr32 next;
    uint8_t reserved_0c[0x20];
    EnbGuestPtr32 mat;
} EnbGuestVmdPrimNode32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdPrimNode32) == 0x30u, "EnbGuestVmdPrimNode32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdPrimNode32, mat) == 0x2Cu, "EnbGuestVmdPrimNode32 mat offset mismatch");

typedef struct EnbGuestVmdSubmeshSpan32 {
    int32_t index;
    EnbGuestPtr32 cur_prim;
    EnbGuestPtr32 prim_head;
    int32_t prim_count;
} EnbGuestVmdSubmeshSpan32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdSubmeshSpan32) == 0x10u, "EnbGuestVmdSubmeshSpan32 size mismatch");

typedef struct EnbGuestVmdSortPacket32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 dma_data_04;
    EnbGuestPtr32 next_08;
    uint32_t flags_0c;
    EnbGuestPtr32 next_10;
    EnbGuestPtr32 next_14;
    int32_t sort_key;
    EnbGuestPtr32 packet_ptr;
    EnbGuestPtr32 owner_obj;
    EnbGuestPtr32 mesh_ptr;
    EnbGuestPtr32 model_pos;
} EnbGuestVmdSortPacket32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdSortPacket32) == 0x2Cu, "EnbGuestVmdSortPacket32 size mismatch");

typedef struct EnbGuestVmdMeshPacket32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sort_packets;
    int32_t sort_count;
    uint8_t owned;
    uint8_t pad_0d[3];
    uint32_t prim_count;
    uint32_t dma_addr;
    uint8_t tex_group_id;
    uint8_t pad_19[3];
} EnbGuestVmdMeshPacket32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdMeshPacket32) == 0x1Cu, "EnbGuestVmdMeshPacket32 size mismatch");

typedef struct EnbGuestVmdOwnedMemBuf32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 data;
    uint32_t size;
    uint8_t owned;
    uint8_t pad_0d[3];
} EnbGuestVmdOwnedMemBuf32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdOwnedMemBuf32) == 0x10u, "EnbGuestVmdOwnedMemBuf32 size mismatch");

typedef struct EnbGuestVmdCtrlObject32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 vmd_data;
    EnbGuestPtr32 render_opts_arg;
    EnbGuestVmdPacketCursor32 packet_cursor;
    uint32_t dma_prog_addr;
    uint32_t render_state_20;
    uint32_t render_state_24;
    uint32_t render_state_28;
    EnbGuestPtr32 bone_matrices;
    int32_t bone_count;
    uint8_t owned_bones;
    uint8_t pad_35[3];
    EnbGuestVmdOwnedMemBuf32 scratch_buf_38;
    EnbGuestPtr32 mesh_packets;
    int32_t mesh_packet_count;
    uint8_t owned_mesh_packets;
    uint8_t pad_51[3];
    uint32_t render_flags;
    EnbGuestVmdVu1Layout32 vu1;
    uint8_t dry_run_flag;
    uint8_t pad_105[3];
    uint32_t pass_mode;
    uint8_t dirty_10c;
    uint8_t pad_10d[3];
} EnbGuestVmdCtrlObject32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdCtrlObject32) == 0x110u, "EnbGuestVmdCtrlObject32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdCtrlObject32, mesh_packets) == 0x48u, "EnbGuestVmdCtrlObject32 mesh_packets offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdCtrlObject32, vu1) == 0x58u, "EnbGuestVmdCtrlObject32 vu1 offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdCtrlObject32, dirty_10c) == 0x10Cu, "EnbGuestVmdCtrlObject32 dirty_10c offset mismatch");

typedef struct EnbGuestVmdDebugLightSnapshot32 {
    uint8_t header_00[0x20];
    float mats[4][16];
    float tail_vec[4];
} EnbGuestVmdDebugLightSnapshot32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdDebugLightSnapshot32) == 0x130u, "EnbGuestVmdDebugLightSnapshot32 size mismatch");

typedef struct EnbGuestVmdTexGroupRef32 {
    uint8_t reserved_00[0x18];
    EnbGuestPtr32 group_id_ptr;
} EnbGuestVmdTexGroupRef32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdTexGroupRef32) == 0x1Cu, "EnbGuestVmdTexGroupRef32 size mismatch");

typedef struct EnbGuestVmdQueuedTexEntry32 {
    uint8_t reserved_00[0x08];
    uint8_t tex_desc[0x38];
    uint8_t reserved_40[0x10];
    char name[0x20];
    EnbGuestPtr32 tex_group_ref;
} EnbGuestVmdQueuedTexEntry32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdQueuedTexEntry32) == 0x74u, "EnbGuestVmdQueuedTexEntry32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdQueuedTexEntry32, tex_group_ref) == 0x70u, "EnbGuestVmdQueuedTexEntry32 tex_group_ref offset mismatch");

typedef struct EnbGuestVmdTexQueue32 {
    uint32_t reserved_00;
    int32_t count;
} EnbGuestVmdTexQueue32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdTexQueue32) == 0x08u, "EnbGuestVmdTexQueue32 size mismatch");

typedef struct EnbGuestVmdModelExtra32 {
    uint32_t sub_mode;
    EnbGuestPtr32 model_path;
} EnbGuestVmdModelExtra32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdModelExtra32) == 0x08u, "EnbGuestVmdModelExtra32 size mismatch");

typedef struct EnbGuestVmdDynArray32 {
    EnbGuestPtr32 data;
    int32_t count;
    uint8_t owned;
    uint8_t pad[3];
} EnbGuestVmdDynArray32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdDynArray32) == 0x0Cu, "EnbGuestVmdDynArray32 size mismatch");

typedef struct EnbGuestVmdTexEntry32 {
    EnbGuestPtr32 name;
    uint32_t reserved_04[3];
} EnbGuestVmdTexEntry32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdTexEntry32) == 0x10u, "EnbGuestVmdTexEntry32 size mismatch");

typedef struct EnbGuestVmdHeaderExt32 {
    uint8_t base[0x38];
    EnbGuestPtr32 tex_entries;
} EnbGuestVmdHeaderExt32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdHeaderExt32) == 0x3Cu, "EnbGuestVmdHeaderExt32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdHeaderExt32, tex_entries) == 0x38u, "EnbGuestVmdHeaderExt32 tex_entries offset mismatch");

typedef struct EnbGuestVmdMeshExt32 {
    uint8_t base[0x40];
    int32_t prim_count;
    EnbGuestPtr32 prim_head;
    uint16_t tri_count_48;
    uint16_t pad_4a;
    EnbGuestPtr32 bounds_4c;
    uint32_t reserved_50[2];
    EnbGuestPtr32 prim_list_58;
    uint32_t pad_5c;
} EnbGuestVmdMeshExt32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdMeshExt32) == 0x60u, "EnbGuestVmdMeshExt32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestVmdMeshExt32, prim_list_58) == 0x58u, "EnbGuestVmdMeshExt32 prim_list_58 offset mismatch");

typedef struct EnbGuestVmdVifStreamDesc32 {
    uint32_t header_words[4];
    uint32_t uv_addr;
    uint32_t norm_addr;
    uint32_t color_addr;
    uint32_t weight_addr;
    uint32_t extra_addr;
    uint32_t skin_addr;
} EnbGuestVmdVifStreamDesc32;
ENB_STATIC_ASSERT(sizeof(EnbGuestVmdVifStreamDesc32) == 0x28u, "EnbGuestVmdVifStreamDesc32 size mismatch");

typedef struct EnbGuestHudBufObj32 {
    EnbGuestPtr32 vtable;
} EnbGuestHudBufObj32;
ENB_STATIC_ASSERT(sizeof(EnbGuestHudBufObj32) == 0x04u, "EnbGuestHudBufObj32 size mismatch");

/* SwB c2 */
typedef struct EnbVramViewerGuest32 {
    EnbGuestPtr32 vtable;        /* +0x000 */
    uint8_t pad_004[0x464];
    uint8_t visible;             /* +0x468 */
    uint8_t pad_469[3];
    int32_t pos_x;               /* +0x46C */
    int32_t pos_y;               /* +0x470 */
    int32_t disp_w;              /* +0x474 */
    int32_t disp_h;              /* +0x478 */
    int32_t tex_w;               /* +0x47C */
    int32_t tex_h;               /* +0x480 */
    uint8_t color_r;             /* +0x484 */
    uint8_t color_g;             /* +0x485 */
    uint8_t color_b;             /* +0x486 */
    uint8_t color_alpha;
    int32_t tbp_mode;            /* +0x488 */
    int32_t tbp;                 /* +0x48C */
    int32_t psm;                 /* +0x490 */
    uint8_t color_comp;          /* +0x494 */
    uint8_t tex_func;            /* +0x495 */
    uint8_t pad_496[10];
    int32_t cbp;                 /* +0x4A0 */
    int32_t cpsm;                /* +0x4A4 */
    uint8_t clut_mode;           /* +0x4A8 */
    uint8_t clut_load_ctrl;      /* +0x4A9 */
    uint8_t csa;                 /* +0x4AA */
    uint8_t tail_pad;
} EnbVramViewerGuest32;

ENB_STATIC_ASSERT(offsetof(EnbVramViewerGuest32, visible) == 0x468u, "EnbVramViewer visible offset");
ENB_STATIC_ASSERT(offsetof(EnbVramViewerGuest32, tbp) == 0x48Cu, "EnbVramViewer tbp offset");
ENB_STATIC_ASSERT(offsetof(EnbVramViewerGuest32, csa) == 0x4AAu, "EnbVramViewer csa offset");
ENB_STATIC_ASSERT(sizeof(EnbVramViewerGuest32) == 0x4ACu, "EnbVramViewer size");

typedef struct EnbReverbRegionGuest32 {
    char name[32];               /* +0x00 */
    float x_min;                 /* +0x20 */
    float z_min;                 /* +0x24 */
    float x_max;                 /* +0x28 */
    float z_max;                 /* +0x2C */
    int32_t reverb_id;           /* +0x30 */
} EnbReverbRegionGuest32;

ENB_STATIC_ASSERT(offsetof(EnbReverbRegionGuest32, x_min) == 0x20u, "EnbReverbRegion x_min offset");
ENB_STATIC_ASSERT(offsetof(EnbReverbRegionGuest32, z_max) == 0x2Cu, "EnbReverbRegion z_max offset");
ENB_STATIC_ASSERT(offsetof(EnbReverbRegionGuest32, reverb_id) == 0x30u, "EnbReverbRegion reverb_id offset");
ENB_STATIC_ASSERT(sizeof(EnbReverbRegionGuest32) == 0x34u, "EnbReverbRegion size");

typedef struct EnbSceneFogParamsGuest32 {
    float color_keyframes[16];   /* +0x00 */
    uint8_t ambient_rgb[3];      /* +0x40 */
    uint8_t pad_43;
    uint8_t cam_ambient_rgb[3];  /* +0x44 */
    uint8_t pad_47[9];
    float lerp_color[4];         /* +0x50 */
    int32_t color_u32[4];        /* +0x60 */
    float density_70;            /* +0x70 */
    uint32_t pad_74[3];
    float cur_level;             /* +0x80 */
    float start_density;         /* +0x84 */
    float target_density;        /* +0x88 */
    float elapsed_time;          /* +0x8C */
    float fade_duration;         /* +0x90 */
    int32_t level_tier;          /* +0x94 */
} EnbSceneFogParamsGuest32;

ENB_STATIC_ASSERT(offsetof(EnbSceneFogParamsGuest32, ambient_rgb) == 0x40u, "EnbSceneFogParams ambient_rgb offset");
ENB_STATIC_ASSERT(offsetof(EnbSceneFogParamsGuest32, lerp_color) == 0x50u, "EnbSceneFogParams lerp_color offset");
ENB_STATIC_ASSERT(offsetof(EnbSceneFogParamsGuest32, cur_level) == 0x80u, "EnbSceneFogParams cur_level offset");
ENB_STATIC_ASSERT(offsetof(EnbSceneFogParamsGuest32, level_tier) == 0x94u, "EnbSceneFogParams level_tier offset");
ENB_STATIC_ASSERT(sizeof(EnbSceneFogParamsGuest32) == 0x98u, "EnbSceneFogParams size");

typedef struct EnbSceneFogControllerGuest32 {
    EnbSceneFogParamsGuest32 params; /* +0x00 */
    uint8_t reserved_98[8];
    uint8_t blended_ambient_rgb[4];     /* +0xA0 */
    uint8_t blended_cam_ambient_rgb[4]; /* +0xA4 */
    EnbGuestPtr32 ambient_target;       /* +0xA8 */
} EnbSceneFogControllerGuest32;

ENB_STATIC_ASSERT(offsetof(EnbSceneFogControllerGuest32, blended_ambient_rgb) == 0xA0u, "EnbSceneFogController blended_ambient_rgb offset");
ENB_STATIC_ASSERT(offsetof(EnbSceneFogControllerGuest32, ambient_target) == 0xA8u, "EnbSceneFogController ambient_target offset");
ENB_STATIC_ASSERT(sizeof(EnbSceneFogControllerGuest32) == 0xACu, "EnbSceneFogController size");

/* SwB c3 */
/* 32-bit guest layouts for Super-Wave B Cluster C3 structures containing pointers. */
typedef struct EnbMi2MotionChunkItemGuest32 {
    uint32_t tag_or_id;
    uint32_t flags_04;
    uint32_t size_or_count;
    EnbGuestPtr32 payload;
} EnbMi2MotionChunkItemGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2MotionChunkItemGuest32) == 0x10, "EnbMi2MotionChunkItemGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi2MotionChunkItemGuest32, payload) == 0x0C, "EnbMi2MotionChunkItemGuest32 payload");

typedef struct EnbMi2MotionChunkEntryGuest32 {
    int32_t item_count;
    EnbGuestPtr32 items;
} EnbMi2MotionChunkEntryGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2MotionChunkEntryGuest32) == 0x08, "EnbMi2MotionChunkEntryGuest32 size");

typedef struct EnbMatrixArrayGuest32 {
    EnbGuestPtr32 matrices;
    int32_t count;
    uint8_t owned;
    uint8_t pad_09[3];
} EnbMatrixArrayGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMatrixArrayGuest32) == 0x0C, "EnbMatrixArrayGuest32 size");

typedef struct EnbAnimCtrlGuest32 {
    EnbGuestPtr32 vtable;
    EnbMatrixArrayGuest32 matrix_array;
    EnbGuestPtr32 mi3_vtable;
    int32_t mi3_obj_count;
    EnbGuestPtr32 mi3_objs;
    EnbGuestPtr32 mi3_motion_slot;
    int32_t mi3_alloc_count;
    EnbGuestPtr32 mi3_target_matrices;
    EnbGuestPtr32 ani_file;
} EnbAnimCtrlGuest32;
ENB_STATIC_ASSERT(sizeof(EnbAnimCtrlGuest32) == 0x2C, "EnbAnimCtrlGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbAnimCtrlGuest32, ani_file) == 0x28, "EnbAnimCtrlGuest32 ani_file");

typedef struct EnbPerfCounterTaskGuest32 {
    EnbGuestPtr32 update_hook_ptr;
    EnbGuestPtr32 draw_hook_ptr;
    EnbGuestPtr32 vtable;
    uint8_t graph_state[0x18];
    uint8_t frame_stats[0x5C];
    EnbGuestPtr32 sample_bank_base;
    uint8_t samples[20 * 0x0C];
    uint8_t total_counter[0x0C];
    uint8_t frame_span[0x0C];
    EnbGuestPtr32 update_hook_vt;
    int32_t update_hook_off;
    EnbGuestPtr32 draw_hook_vt;
    int32_t draw_hook_off;
} EnbPerfCounterTaskGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPerfCounterTaskGuest32) == 0x19C, "EnbPerfCounterTaskGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbPerfCounterTaskGuest32, total_counter) == 0x174, "EnbPerfCounterTaskGuest32 total_counter");
ENB_STATIC_ASSERT(offsetof(EnbPerfCounterTaskGuest32, update_hook_vt) == 0x18C, "EnbPerfCounterTaskGuest32 update_hook_vt");
ENB_STATIC_ASSERT(offsetof(EnbPerfCounterTaskGuest32, draw_hook_vt) == 0x194, "EnbPerfCounterTaskGuest32 draw_hook_vt");

typedef struct EnbDebugWidgetBaseGuest32 {
    EnbGuestPtr32 vtable;
    uint8_t visible_flag;
    uint8_t pad_05[3];
    int32_t parent_node;
    int32_t prev_node;
    int32_t next_node;
    char label[64];
} EnbDebugWidgetBaseGuest32;
ENB_STATIC_ASSERT(sizeof(EnbDebugWidgetBaseGuest32) == 0x54, "EnbDebugWidgetBaseGuest32 size");

typedef struct EnbDebugComboBoxGuest32 {
    EnbGuestPtr32 vtable;
    uint8_t widget_storage[0x5C];
    int32_t max_option_index;
    uint32_t reserved_64;
    EnbGuestPtr32 target_byte;
    int32_t selected_index;
    EnbGuestPtr32 options;
} EnbDebugComboBoxGuest32;
ENB_STATIC_ASSERT(sizeof(EnbDebugComboBoxGuest32) == 0x74, "EnbDebugComboBoxGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDebugComboBoxGuest32, target_byte) == 0x68, "EnbDebugComboBoxGuest32 target_byte");
ENB_STATIC_ASSERT(offsetof(EnbDebugComboBoxGuest32, options) == 0x70, "EnbDebugComboBoxGuest32 options");

typedef struct EnbFileManagerGuest32 {
    EnbGuestPtr32 vtable;
    uint32_t active_handle_slot;
    uint8_t handle_state[0x08];
    uint8_t path_buf[0x10];
} EnbFileManagerGuest32;
ENB_STATIC_ASSERT(sizeof(EnbFileManagerGuest32) == 0x20, "EnbFileManagerGuest32 size");

typedef struct EnbEcho3AppGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 base_vtable;
    EnbGuestPtr32 tasks_vtable;
    uint8_t tasks_locked_flag;
    uint8_t tasks_pad_0d[3];
    uint32_t tasks_reserved_10;
    EnbGuestPtr32 tasks_items;
    int32_t tasks_count;
    int32_t tasks_capacity;
    uint8_t reserved_20[0x10];
    EnbGuestPtr32 arg_vtable;
    char raw_args[0x248];
    uint8_t boot_cfg[0x8C4];
    uint8_t stay_data[0x94];
    uint8_t doc_state[0x9FC];
    EnbGuestPtr32 mem_arena;
    EnbGuestPtr32 stack_cursor_15d4;
    uint8_t reserved_15d8[0x10];
    EnbGuestPtr32 file_mgr;
    EnbGuestPtr32 pad_ctrl;
    EnbGuestPtr32 memcard_mgr;
    EnbGuestPtr32 draw_sys;
    EnbGuestPtr32 print_sys;
    EnbGuestPtr32 sound_sys;
    uint8_t scene_mgr_a[0x1B0];
    uint8_t scene_mgr_b[0x124];
    uint32_t cur_ticks;
    uint32_t prev_ticks;
    int32_t frame_steps;
    float delta_time;
    float fps_accum_time;
    int32_t fps_frame_count;
    float measured_fps;
    float total_elapsed_time;
    uint32_t total_frame_count;
    EnbGuestPtr32 scene_ctrl;
    uint8_t step_break_enabled;
    uint8_t quit_flag;
    uint8_t pad_18fe[2];
    EnbGuestPtr32 debug_menu;
    EnbGuestPtr32 perf_task;
    EnbGuestPtr32 mem_debug_panel;
    EnbGuestPtr32 gs_reg_panel;
    uint8_t scene_mgr_c[0x124];
    int32_t debug_step_counter;
    uint8_t debug_menu_open;
    uint8_t pause_in_debug_menu;
    uint8_t fade_in_debug_menu;
    uint8_t debug_break_requested;
} EnbEcho3AppGuest32;
ENB_STATIC_ASSERT(sizeof(EnbEcho3AppGuest32) == 0x1A3C, "EnbEcho3AppGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbEcho3AppGuest32, stay_data) == 0x0B40, "EnbEcho3AppGuest32 stay_data");
ENB_STATIC_ASSERT(offsetof(EnbEcho3AppGuest32, doc_state) == 0x0BD4, "EnbEcho3AppGuest32 doc_state");
ENB_STATIC_ASSERT(offsetof(EnbEcho3AppGuest32, pad_ctrl) == 0x15EC, "EnbEcho3AppGuest32 pad_ctrl");
ENB_STATIC_ASSERT(offsetof(EnbEcho3AppGuest32, debug_menu) == 0x1900, "EnbEcho3AppGuest32 debug_menu");
ENB_STATIC_ASSERT(offsetof(EnbEcho3AppGuest32, debug_break_requested) == 0x1A3B, "EnbEcho3AppGuest32 debug_break_requested");

typedef struct EnbPrintLineItemGuest32 {
    uint32_t state_00;
    uint32_t state_04;
    uint32_t state_08;
    uint8_t active_flag;
    uint8_t pad_0d[3];
    uint8_t text_buf[0x10];
} EnbPrintLineItemGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPrintLineItemGuest32) == 0x20, "EnbPrintLineItemGuest32 size");

typedef struct EnbPrintSlotGuest32 {
    uint32_t state_00;
    uint8_t reserved_04[0x24];
    uint32_t state_28;
    uint32_t state_2c;
    uint32_t state_30;
    int32_t slot_id;
    uint8_t buf_a[0x10];
    uint8_t buf_b[0x10];
    uint8_t reserved_58[0xD8];
} EnbPrintSlotGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPrintSlotGuest32) == 0x130, "EnbPrintSlotGuest32 size");

typedef struct EnbDrawSystemBaseGuest32 {
    EnbGuestPtr32 vtable;
    uint8_t reserved_04[0x14];
    uint8_t shared_buf[0x10];
    uint8_t reserved_28[0x08];
    EnbPrintSlotGuest32 slots[2];
    uint8_t reserved_290[0x08];
    EnbPrintLineItemGuest32 lines[2];
} EnbDrawSystemBaseGuest32;
ENB_STATIC_ASSERT(sizeof(EnbDrawSystemBaseGuest32) == 0x2D8, "EnbDrawSystemBaseGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDrawSystemBaseGuest32, shared_buf) == 0x18, "EnbDrawSystemBaseGuest32 shared_buf");
ENB_STATIC_ASSERT(offsetof(EnbDrawSystemBaseGuest32, slots) == 0x30, "EnbDrawSystemBaseGuest32 slots");
ENB_STATIC_ASSERT(offsetof(EnbDrawSystemBaseGuest32, lines) == 0x298, "EnbDrawSystemBaseGuest32 lines");

/* SwB c4 */
#include <stdint.h>

#ifndef ENB_GUEST_PTR32_DEFINED
#define ENB_GUEST_PTR32_DEFINED
#endif

#ifndef ENB_STATIC_ASSERT
#endif

typedef struct EnbGuestRect4i32 {
    int32_t x0;
    int32_t y0;
    int32_t x1;
    int32_t y1;
} EnbGuestRect4i32;
ENB_STATIC_ASSERT(sizeof(EnbGuestRect4i32) == 0x10u, "EnbGuestRect4i32 size mismatch");

typedef struct EnbGuestDrawChainHead32 {
    EnbGuestPtr32 link_vtable_a;
    uint8_t is_linked;
    uint8_t reserved_05[3];
    EnbGuestPtr32 link_vtable_b;
    EnbGuestPtr32 tail_cursor;
    uint32_t node_count;
    uint32_t max_nodes;
    uint8_t reserved_18[0x14];
} EnbGuestDrawChainHead32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawChainHead32) == 0x2Cu, "EnbGuestDrawChainHead32 size mismatch");

typedef struct EnbGuestDrawOrderNode32 {
    uint32_t reserved_00;
    EnbGuestPtr32 payload;
    EnbGuestPtr32 next;
    uint32_t reserved_0c;
    uint32_t priority;
} EnbGuestDrawOrderNode32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawOrderNode32) == 0x14u, "EnbGuestDrawOrderNode32 size mismatch");

typedef struct EnbGuestDrawZOrderTable32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 nodes;
    int32_t node_capacity;
    uint32_t reserved_0c;
    EnbGuestPtr32 bucket_heads;
    int32_t bucket_head_capacity;
    uint32_t reserved_18;
    EnbGuestPtr32 bucket_extra;
    int32_t bucket_extra_capacity;
    uint8_t reserved_24[0x10];
    EnbGuestPtr32 bucket_counts;
    int32_t bucket_count_capacity;
    uint32_t reserved_3c;
    int32_t node_count;
} EnbGuestDrawZOrderTable32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawZOrderTable32) == 0x44u, "EnbGuestDrawZOrderTable32 size mismatch");

typedef struct EnbGuestOwnedMemBuf32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 data;
    uint32_t size;
    uint8_t owned;
    uint8_t pad_0d[3];
} EnbGuestOwnedMemBuf32;
ENB_STATIC_ASSERT(sizeof(EnbGuestOwnedMemBuf32) == 0x10u, "EnbGuestOwnedMemBuf32 size mismatch");

typedef struct EnbGuestDrawPacketBuffer32 {
    EnbGuestPtr32 base_ptr;
    EnbGuestPtr32 write_ptr;
    EnbGuestPtr32 end_ptr;
    uint32_t reserved_0c;
    EnbGuestOwnedMemBuf32 mem_buf;
} EnbGuestDrawPacketBuffer32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawPacketBuffer32) == 0x20u, "EnbGuestDrawPacketBuffer32 size mismatch");

typedef struct EnbGuestScreenQuadPass32 {
    EnbGuestPtr32 vtable;
    int32_t blend_alpha;
    uint32_t tint_word_08;
    uint32_t tint_word_0c;
    uint32_t tint_word_10;
} EnbGuestScreenQuadPass32;
ENB_STATIC_ASSERT(sizeof(EnbGuestScreenQuadPass32) == 0x14u, "EnbGuestScreenQuadPass32 size mismatch");

typedef struct EnbGuestScreenAlphaPass32 {
    EnbGuestPtr32 vtable;
    int32_t alpha_value;
} EnbGuestScreenAlphaPass32;
ENB_STATIC_ASSERT(sizeof(EnbGuestScreenAlphaPass32) == 0x08u, "EnbGuestScreenAlphaPass32 size mismatch");

typedef struct EnbGuestScreenTintPass32 {
    EnbGuestPtr32 vtable;
    float tint_param;
} EnbGuestScreenTintPass32;
ENB_STATIC_ASSERT(sizeof(EnbGuestScreenTintPass32) == 0x08u, "EnbGuestScreenTintPass32 size mismatch");

typedef struct EnbGuestDrawCore32 {
    EnbGuestPtr32 vtable;
    EnbGuestDrawChainHead32 chain_head;
    EnbGuestDrawZOrderTable32 zorder;
    uint8_t reserved_74[0x28C];
    EnbGuestDrawPacketBuffer32 main_packet_bufs[2];
    union {
        struct {
            uint32_t state_340;
            EnbGuestScreenQuadPass32 quad_pass;
        };
        EnbGuestOwnedMemBuf32 dtor_buf_340;
    };
    uint32_t flags_358;
    EnbGuestPtr32 particle_mgr;
    uint32_t start_timer_ticks;
    EnbGuestScreenAlphaPass32 alpha_pass;
    EnbGuestScreenTintPass32 tint_pass;
    uint8_t tint_active_flag;
    uint8_t reserved_375[3];
    uint32_t frame_sync_state;
    EnbGuestPtr32 vmd_mgr;
    uint8_t pal_video_flag;
    uint8_t reserved_381[3];
    EnbGuestDrawPacketBuffer32 dma_packet_bufs[3];
    float aspect_ratio;
    int32_t max_order_buckets;
    uint8_t is_active;
    uint8_t is_paused;
    uint8_t reserved_3ee[2];
} EnbGuestDrawCore32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawCore32) == 0x3F0u, "EnbGuestDrawCore32 size mismatch");

typedef struct EnbGuestScreenTexDesc32 {
    uint64_t tex0;
    uint64_t clut_or_misc;
    int32_t width;
    int32_t height;
    EnbGuestRect4i32 viewport_rect;
    union {
        uint32_t clear_rgba;
        float scale_x;
    };
    uint32_t reserved_2c;
    float origin_pos[4];
} EnbGuestScreenTexDesc32;
ENB_STATIC_ASSERT(sizeof(EnbGuestScreenTexDesc32) == 0x40u, "EnbGuestScreenTexDesc32 size mismatch");

typedef struct EnbGuestScreenImage32 {
    EnbGuestPtr32 vtable;
    int32_t is_ready;
    int32_t width;
    int32_t height;
    uint32_t reserved_10;
    EnbGuestOwnedMemBuf32 mem_buf;
} EnbGuestScreenImage32;
ENB_STATIC_ASSERT(sizeof(EnbGuestScreenImage32) == 0x24u, "EnbGuestScreenImage32 size mismatch");

typedef struct EnbGuestDrawDispEnv32 {
    uint64_t frame_reg;
    uint64_t frame_addr;
    uint64_t zbuf_reg;
    uint64_t zbuf_addr;
    uint64_t xyoffset_reg;
    uint64_t xyoffset_addr;
    uint64_t scissor_reg;
    uint64_t scissor_addr;
    uint8_t reserved_40[0xB0];
} EnbGuestDrawDispEnv32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawDispEnv32) == 0xF0u, "EnbGuestDrawDispEnv32 size mismatch");

typedef struct EnbGuestDrawDispEnvPair32 {
    uint8_t reserved_00[0x60];
    EnbGuestDrawDispEnv32 field_even;
    EnbGuestDrawDispEnv32 field_odd;
} EnbGuestDrawDispEnvPair32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawDispEnvPair32) == 0x240u, "EnbGuestDrawDispEnvPair32 size mismatch");

typedef struct EnbGuestDrawCamera32 {
    float fov_rad;
    float aspect_scale;
    float fog_coeff;
    float viewport_cx;
    float viewport_cy;
    float view_scale;
    uint8_t reserved_18[8];
    float view_mat[4][4];
    float cam_mat[4][4];
} EnbGuestDrawCamera32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawCamera32) == 0xA0u, "EnbGuestDrawCamera32 size mismatch");

typedef struct EnbGuestDrawEnvSub32 {
    uint32_t reserved_00;
    float near_z;
    float far_z;
    int32_t screen_width;
    int32_t screen_height;
} EnbGuestDrawEnvSub32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawEnvSub32) == 0x14u, "EnbGuestDrawEnvSub32 size mismatch");

typedef struct EnbGuestDrawEnvView32 {
    uint32_t reserved_00;
    EnbGuestPtr32 sub_view;
} EnbGuestDrawEnvView32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawEnvView32) == 0x08u, "EnbGuestDrawEnvView32 size mismatch");

typedef struct EnbGuestGsTexDesc32 {
    EnbGuestPtr32 tex_data;
    uint8_t pad_04[0x08];
    uint32_t clut_offset;
    uint8_t pad_10[0x08];
    uint64_t tex0;
    uint8_t pad_20[0x08];
    int32_t upload_width;
    int32_t upload_height;
    int32_t upload_dbw;
    int32_t upload_psm;
} EnbGuestGsTexDesc32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGsTexDesc32) == 0x38u, "EnbGuestGsTexDesc32 size mismatch");

typedef struct EnbGuestDrawTexBinding32 {
    uint64_t header_00;
    EnbGuestGsTexDesc32 gs_tex;
} EnbGuestDrawTexBinding32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawTexBinding32) == 0x40u, "EnbGuestDrawTexBinding32 size mismatch");

typedef struct EnbGuestDrawLightRig32 {
    float dirs[3][4];
    float colors[4][4];
} EnbGuestDrawLightRig32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawLightRig32) == 0x70u, "EnbGuestDrawLightRig32 size mismatch");

typedef struct EnbGuestDrawViewport32 {
    EnbGuestDrawCamera32 camera;
    float light_dirs[3][4];
    float light_colors[3][4];
    float ambient_color[4];
    EnbGuestPtr32 gif_cursor;
    EnbGuestPtr32 disp_env_pair;
    int32_t active_field_idx;
    uint8_t reserved_11c[4];
    float work_mat_120[4][4];
    float work_mat_160[4][4];
    float work_mat_1a0[4][4];
    int32_t gs_offset_x;
    int32_t gs_offset_y;
    EnbGuestPtr32 render_target;
    EnbGuestPtr32 fog_state_ptr;
    uint32_t state_flags_1f0;
    uint8_t reserved_1f4[0x0C];
    EnbGuestPtr32 tex_stack_top;
    uint8_t reserved_204[0x0C];
    EnbGuestScreenTexDesc32 tex_stack[4];
    float view_mat[4][4];
    float view_proj_mat[4][4];
    uint8_t reserved_390[0x30];
    float world_screen_mat[4][4];
    float proj_mat[4][4];
    float screen_mat[4][4];
    uint32_t frame_counter_480;
    uint32_t reserved_484;
    uint8_t is_initialized;
    uint8_t reserved_489[7];
} EnbGuestDrawViewport32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawViewport32) == 0x490u, "EnbGuestDrawViewport32 size mismatch");

typedef struct EnbGuestScreenFadeParams32 {
    uint32_t reserved_00;
    float alpha_cur;
    float alpha_step;
    uint32_t packed_rgba;
    uint32_t target_rgba;
} EnbGuestScreenFadeParams32;
ENB_STATIC_ASSERT(sizeof(EnbGuestScreenFadeParams32) == 0x14u, "EnbGuestScreenFadeParams32 size mismatch");

typedef struct EnbGuestDrawMemSlot12_32 {
    EnbGuestPtr32 data;
    uint32_t capacity;
    uint8_t owned;
    uint8_t reserved_09[3];
} EnbGuestDrawMemSlot12_32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawMemSlot12_32) == 0x0Cu, "EnbGuestDrawMemSlot12_32 size mismatch");

typedef struct EnbGuestDrawViewportBase32 {
    EnbGuestPtr32 vtable;
    EnbGuestDrawMemSlot12_32 slots[5];
} EnbGuestDrawViewportBase32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawViewportBase32) == 0x40u, "EnbGuestDrawViewportBase32 size mismatch");

typedef struct EnbGuestDrawProjectionParams32 {
    float near_z;
    float far_z;
    float aspect_ratio;
    float scale_x;
    float scale_y;
    float center_x;
    float center_y;
} EnbGuestDrawProjectionParams32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawProjectionParams32) == 0x1Cu, "EnbGuestDrawProjectionParams32 size mismatch");


/* Super-Wave C 32-Bit PS2 Guest Layouts */

/* SwC c1 */
#include <stdint.h>

#ifndef ENB_GUEST_PTR32_DEFINED
#define ENB_GUEST_PTR32_DEFINED
#endif

#ifndef ENB_STATIC_ASSERT
#endif

typedef struct EnbGuestSwcArrayStorage32 {
    EnbGuestPtr32 data;
    int32_t capacity;
    uint8_t owned;
    uint8_t pad_09[3];
} EnbGuestSwcArrayStorage32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcArrayStorage32) == 0x0Cu, "EnbGuestSwcArrayStorage32 size mismatch");

typedef struct EnbGuestSwcOwnedMemBuf32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 data;
    uint32_t size;
    uint8_t owned;
    uint8_t pad_0d[3];
} EnbGuestSwcOwnedMemBuf32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcOwnedMemBuf32) == 0x10u, "EnbGuestSwcOwnedMemBuf32 size mismatch");

typedef struct EnbGuestSwcDocGridSet32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 layer_vtable;
    uint32_t reserved_08;
    uint32_t slot_count;
    uint32_t slot_capacity;
} EnbGuestSwcDocGridSet32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcDocGridSet32) == 0x14u, "EnbGuestSwcDocGridSet32 size mismatch");

typedef struct EnbGuestSwcDocGridSetObj32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 layer_vtable;
    uint32_t reserved_08;
    uint32_t slot_count;
} EnbGuestSwcDocGridSetObj32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcDocGridSetObj32) == 0x10u, "EnbGuestSwcDocGridSetObj32 size mismatch");

typedef struct EnbGuestSwcDocDynArray32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 data;
    uint32_t count;
    uint32_t capacity;
} EnbGuestSwcDocDynArray32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcDocDynArray32) == 0x10u, "EnbGuestSwcDocDynArray32 size mismatch");

typedef struct EnbGuestSwcDocCore32 {
    EnbGuestPtr32 vtable;
    EnbGuestSwcDocGridSet32 grid_set;
    uint8_t inline_grid_buf[0x80];
    EnbGuestSwcDocDynArray32 kv_first;
    EnbGuestSwcDocDynArray32 kv_second;
    EnbGuestSwcDocDynArray32 pose_keys;
    EnbGuestSwcDocDynArray32 pose_vals;
    uint32_t flags_a[256];
    uint8_t flags_b[1024];
} EnbGuestSwcDocCore32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcDocCore32) == 0x8D8u, "EnbGuestSwcDocCore32 size mismatch");

typedef struct EnbGuestSwcMapEnvZOrderStub32 {
    EnbGuestPtr32 vtable;
    EnbGuestSwcArrayStorage32 ui_elem;
    EnbGuestSwcArrayStorage32 ui_node_a;
    EnbGuestSwcArrayStorage32 ui_node_b;
    EnbGuestSwcArrayStorage32 ui_ptr;
    EnbGuestSwcArrayStorage32 array_64;
} EnbGuestSwcMapEnvZOrderStub32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcMapEnvZOrderStub32) == 0x40u, "EnbGuestSwcMapEnvZOrderStub32 size mismatch");

typedef struct EnbGuestSwcDrawLinkHead32 {
    EnbGuestPtr32 vtable;
    uint8_t is_linked;
    uint8_t pad_05[3];
    EnbGuestPtr32 sub_vtable;
    EnbGuestPtr32 tail_cursor;
} EnbGuestSwcDrawLinkHead32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcDrawLinkHead32) == 0x10u, "EnbGuestSwcDrawLinkHead32 size mismatch");

typedef struct EnbGuestSwcStayIdArrayObj32 {
    EnbGuestPtr32 vtable;
    uint32_t reserved_04;
    EnbGuestPtr32 sub_vtable;
    uint32_t reserved_0c;
} EnbGuestSwcStayIdArrayObj32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcStayIdArrayObj32) == 0x10u, "EnbGuestSwcStayIdArrayObj32 size mismatch");

typedef struct EnbGuestSwcTaskIterState32 {
    int32_t count;
    int32_t param;
    int32_t index;
} EnbGuestSwcTaskIterState32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcTaskIterState32) == 0x0Cu, "EnbGuestSwcTaskIterState32 size mismatch");

typedef struct EnbGuestSwcDebugCallbackItem32 {
    EnbGuestPtr32 vtable;
    uint32_t reserved_04;
    uint32_t reserved_08;
    EnbGuestPtr32 callback;
    EnbGuestPtr32 callback_arg;
} EnbGuestSwcDebugCallbackItem32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcDebugCallbackItem32) == 0x14u, "EnbGuestSwcDebugCallbackItem32 size mismatch");

typedef struct EnbGuestSwcSceneEntryPair32 {
    uint32_t key_word;
    uint32_t val_word;
} EnbGuestSwcSceneEntryPair32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcSceneEntryPair32) == 0x08u, "EnbGuestSwcSceneEntryPair32 size mismatch");

typedef struct EnbGuestSwcSceneMgrBInit32 {
    EnbGuestPtr32 vtable;
    char name[0x10];
    EnbGuestPtr32 sub_vtable_14;
    EnbGuestPtr32 items;
    int32_t count;
    int32_t capacity;
    EnbGuestPtr32 inline_items[0x40];
} EnbGuestSwcSceneMgrBInit32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSwcSceneMgrBInit32) == 0x124u, "EnbGuestSwcSceneMgrBInit32 size mismatch");

/* SwC c2 */
/* Super-Wave C Cluster C2 Guest32 Layouts */

typedef struct EnbBootConfigGuest32 {
    s32 pad_id;
    char img_path[128];
    char replay_path[128];
    char binder_path[128];
    char user_name[128];
    char version_str[32];
    char ads_enable_str[32];
    char data_paths[13][128];
} EnbBootConfigGuest32;

typedef struct EnbAppArgBlockGuest32 {
    EnbGuestPtr32 vtable;
    char padrec_path[64];
    char cnf_path[128];
    char img_path[128];
    char replay_path[128];
    char pad_id_str[8];
    char user_name[128];
} EnbAppArgBlockGuest32;

typedef struct EnbMemStreamBufGuest32 {
    EnbGuestPtr32 vtable;
    s32 state_04;
    s32 pos_08;
    EnbGuestPtr32 base_ptr;
    s32 capacity;
    EnbGuestPtr32 cur_ptr;
    s32 avail_bytes;
} EnbMemStreamBufGuest32;

typedef struct EnbBootIniTextParserGuest32 {
    u8 stream_and_buf[0x618];
    EnbMemStreamBufGuest32 mem_stream;
} EnbBootIniTextParserGuest32;

typedef struct EnbDebugWidgetListGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 items;
    s32 count;
    s32 capacity;
    EnbGuestPtr32 inline_items[256];
} EnbDebugWidgetListGuest32;

typedef struct EnbDebugPanelGuest32 {
    EnbGuestPtr32 vtable;
    u8 visible_flag;
    u8 pad_05[3];
    EnbGuestPtr32 parent_node;
    EnbGuestPtr32 prev_node;
    EnbGuestPtr32 next_node;
    char label[64];
    EnbDebugWidgetListGuest32 children;
    s32 selected_index;
    EnbGuestPtr32 active_panel;
    u8 active_flag;
    u8 pad_46d[3];
} EnbDebugPanelGuest32;

typedef struct EnbTweakerPropFieldGuest32 {
    u8 kind;
    u8 pad_01[3];
    EnbGuestPtr32 name;
    EnbGuestPtr32 desc;
    u32 raw_range[4];
} EnbTweakerPropFieldGuest32;

typedef struct EnbTweakerPropSchemaGuest32 {
    EnbOwnedMemBufGuest32 buf;
    s32 prop_count;
    EnbGuestPtr32 fields;
    s32 max_name_len;
} EnbTweakerPropSchemaGuest32;

typedef struct EnbTweakerU16ItemGuest32 {
    EnbGuestPtr32 vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[64];
    EnbGuestPtr32 value_ptr;
    u16 step;
    u16 min_val;
    u16 max_val;
    u8 wrap_flag;
    u8 pad_5f;
} EnbTweakerU16ItemGuest32;

typedef struct EnbTweakerS8ItemGuest32 {
    EnbGuestPtr32 vtable;
    u8 active_04;
    u8 pad_05[3];
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
    char label[64];
    EnbGuestPtr32 value_ptr;
    s8 step;
    s8 min_val;
    s8 max_val;
    u8 wrap_flag;
} EnbTweakerS8ItemGuest32;

ENB_STATIC_ASSERT(sizeof(EnbBootConfigGuest32) == 0x8C4u, "EnbBootConfigGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbBootConfigGuest32, data_paths) == 0x244u, "EnbBootConfigGuest32 data_paths");
ENB_STATIC_ASSERT(sizeof(EnbAppArgBlockGuest32) == 0x24Cu, "EnbAppArgBlockGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbBootIniTextParserGuest32) == 0x634u, "EnbBootIniTextParserGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbBootIniTextParserGuest32, mem_stream) == 0x618u, "EnbBootIniTextParserGuest32 mem_stream");
ENB_STATIC_ASSERT(sizeof(EnbDebugWidgetListGuest32) == 0x410u, "EnbDebugWidgetListGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbDebugPanelGuest32) == 0x470u, "EnbDebugPanelGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDebugPanelGuest32, children) == 0x54u, "EnbDebugPanelGuest32 children");
ENB_STATIC_ASSERT(offsetof(EnbDebugPanelGuest32, selected_index) == 0x464u, "EnbDebugPanelGuest32 selected_index");
ENB_STATIC_ASSERT(offsetof(EnbDebugPanelGuest32, active_panel) == 0x468u, "EnbDebugPanelGuest32 active_panel");
ENB_STATIC_ASSERT(offsetof(EnbTweakerPropFieldGuest32, name) == 0x04u, "EnbTweakerPropFieldGuest32 name");
ENB_STATIC_ASSERT(offsetof(EnbTweakerPropFieldGuest32, desc) == 0x08u, "EnbTweakerPropFieldGuest32 desc");
ENB_STATIC_ASSERT(sizeof(EnbTweakerPropSchemaGuest32) == 0x1Cu, "EnbTweakerPropSchemaGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbTweakerPropSchemaGuest32, prop_count) == 0x10u, "EnbTweakerPropSchemaGuest32 prop_count");
ENB_STATIC_ASSERT(sizeof(EnbTweakerU16ItemGuest32) == 0x60u, "EnbTweakerU16ItemGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbTweakerS8ItemGuest32) == 0x5Cu, "EnbTweakerS8ItemGuest32 size");

/* SwC c3 */
#include <stddef.h>
#include <stdint.h>

#ifndef ENB_GUEST_PTR32_DEFINED
#define ENB_GUEST_PTR32_DEFINED
#endif

#ifndef ENB_STATIC_ASSERT
#endif

typedef struct EnbGuestDrawOrderNodeEx32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 payload;
    EnbGuestPtr32 next;
    EnbGuestPtr32 sort_next;
    int32_t priority;
} EnbGuestDrawOrderNodeEx32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawOrderNodeEx32) == 0x14u, "EnbGuestDrawOrderNodeEx32 size mismatch");

typedef struct EnbGuestDrawMemSlot32 {
    EnbGuestPtr32 data;
    uint32_t capacity;
    uint8_t owned;
    uint8_t reserved_09[3];
} EnbGuestDrawMemSlot32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawMemSlot32) == 0x0Cu, "EnbGuestDrawMemSlot32 size mismatch");

typedef struct EnbGuestDrawZOrderContext32 {
    EnbGuestPtr32 vtable;
    EnbGuestDrawMemSlot32 nodes_slot;
    EnbGuestDrawMemSlot32 heads_slot;
    EnbGuestDrawMemSlot32 tails_slot;
    EnbGuestDrawMemSlot32 flags_slot;
    EnbGuestDrawMemSlot32 counts_slot;
    int32_t node_count;
    int32_t bucket_count;
    int32_t max_priority_plus2;
    int32_t max_priority;
    float z_min;
    float z_max;
    float max_priority_f32;
    float z_range;
    float proj_mat[4][4];
} EnbGuestDrawZOrderContext32;
ENB_STATIC_ASSERT(offsetof(EnbGuestDrawZOrderContext32, node_count) == 0x40u, "EnbGuestDrawZOrderContext32 node_count mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDrawZOrderContext32, proj_mat) == 0x60u, "EnbGuestDrawZOrderContext32 proj_mat mismatch");
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawZOrderContext32) == 0xA0u, "EnbGuestDrawZOrderContext32 size mismatch");

typedef struct EnbGuestDrawTargetSub32 {
    EnbGuestPtr32 vtable;
    uint32_t state_04;
    uint8_t reserved_08[0x0C];
    EnbGuestPtr32 buf_vtable;
    EnbGuestPtr32 buf_data;
    uint32_t buf_size;
    uint8_t buf_owned;
    uint8_t buf_pad[3];
} EnbGuestDrawTargetSub32;
ENB_STATIC_ASSERT(offsetof(EnbGuestDrawTargetSub32, buf_vtable) == 0x14u, "EnbGuestDrawTargetSub32 mem_buf mismatch");
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawTargetSub32) == 0x24u, "EnbGuestDrawTargetSub32 size mismatch");

typedef struct EnbGuestGhostRenderHook32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    uint8_t tail_08[0x0C];
} EnbGuestGhostRenderHook32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostRenderHook32) == 0x14u, "EnbGuestGhostRenderHook32 size mismatch");

typedef struct EnbGuestGhostSub1A8_32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    EnbGuestPtr32 owner_cursor;
    EnbGuestPtr32 mgr_link;
    uint32_t state_10;
    uint8_t tail_14[0x14];
} EnbGuestGhostSub1A8_32;
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostSub1A8_32, mgr_link) == 0x0Cu, "EnbGuestGhostSub1A8_32 mgr_link mismatch");
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostSub1A8_32) == 0x28u, "EnbGuestGhostSub1A8_32 size mismatch");

typedef struct EnbGuestGhostActor32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    uint32_t reserved_08;
    EnbGuestPtr32 type_id_0c;
    EnbGuestPtr32 scene_10;
    EnbGuestPtr32 ref_target_14;
    int32_t ghost_id_18;
    char name_1c[32];
    EnbGuestPtr32 route_tbl_3c;
    float speed_scale_40;
    EnbGuestPtr32 event_a_44;
    EnbGuestPtr32 event_b_48;
    uint32_t pad_4c;
    uint8_t sub_50[0x90];
    EnbGuestDrawMemSlot32 mi3_array_e0;
    EnbGuestPtr32 vmd_ctrl_ec;
    EnbGuestDrawMemSlot32 sound_array_f0;
    uint32_t pad_fc;
    uint8_t sub_100[0x70];
    float pos_170[3];
    uint8_t pad_17c[0x14];
    EnbGuestGhostRenderHook32 render_hook_190;
    EnbGuestPtr32 model_obj_1a4;
    EnbGuestGhostSub1A8_32 sub_1a8;
} EnbGuestGhostActor32;
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostActor32, speed_scale_40) == 0x40u, "EnbGuestGhostActor32 speed_scale_40 mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostActor32, vmd_ctrl_ec) == 0xECu, "EnbGuestGhostActor32 vmd_ctrl_ec mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostActor32, pos_170) == 0x170u, "EnbGuestGhostActor32 pos_170 mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostActor32, model_obj_1a4) == 0x1A4u, "EnbGuestGhostActor32 model_obj_1a4 mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostActor32, sub_1a8) == 0x1A8u, "EnbGuestGhostActor32 sub_1a8 mismatch");
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostActor32) == 0x1D0u, "EnbGuestGhostActor32 size mismatch");

typedef struct EnbGuestGhostResManager32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 ref_list_vtable_04;
    EnbGuestPtr32 owner_cursor_08;
    EnbGuestPtr32 reserved_0c;
    uint32_t state_10;
    uint8_t tail_14[0x10];
} EnbGuestGhostResManager32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostResManager32) == 0x24u, "EnbGuestGhostResManager32 size mismatch");

typedef struct EnbGuestDynArray32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 items;
    int32_t count;
    int32_t capacity;
    EnbGuestDrawMemSlot32 storage;
} EnbGuestDynArray32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDynArray32) == 0x1Cu, "EnbGuestDynArray32 size mismatch");

typedef struct EnbGuestGhostManager32 {
    EnbGuestPtr32 vtable;
    uint32_t state_04;
    EnbGuestPtr32 world_or_scene_08;
    EnbGuestPtr32 res_mgr_0c;
    EnbGuestDynArray32 id_array_10;
    EnbGuestDynArray32 flag_array_2c;
    EnbGuestDynArray32 actor_array_48;
} EnbGuestGhostManager32;
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostManager32, id_array_10) == 0x10u, "EnbGuestGhostManager32 id_array_10 mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostManager32, flag_array_2c) == 0x2Cu, "EnbGuestGhostManager32 flag_array_2c mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostManager32, actor_array_48) == 0x48u, "EnbGuestGhostManager32 actor_array_48 mismatch");
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostManager32) == 0x64u, "EnbGuestGhostManager32 size mismatch");

typedef struct EnbGuestGhostTableEntry32 {
    uint8_t reserved_00[0x20];
    uint8_t flags_20;
    uint8_t reserved_21[3];
    int32_t ghost_res_id;
} EnbGuestGhostTableEntry32;
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostTableEntry32, ghost_res_id) == 0x24u, "EnbGuestGhostTableEntry32 ghost_res_id mismatch");

/* SwC c4 */
typedef struct EnbSceneMsgVtableGuest32 {
    u32 reserved_00[2];
    EnbGuestPtr32 destroy;
    u32 reserved_0c;
    EnbGuestPtr32 dispatch_msg;
    u32 reserved_14[11];
    EnbGuestPtr32 on_render_pass;
    u32 reserved_44[2];
    EnbGuestPtr32 get_id;
    u32 reserved_50;
    EnbGuestPtr32 get_link_target;
    EnbGuestPtr32 get_anchor_obj;
    u32 reserved_5c[4];
    EnbGuestPtr32 on_activate;
    EnbGuestPtr32 on_event;
} EnbSceneMsgVtableGuest32;

ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, destroy) == 0x08, "destroy");
ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, dispatch_msg) == 0x10, "dispatch_msg");
ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, on_render_pass) == 0x40, "on_render_pass");
ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, get_id) == 0x4C, "get_id");
ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, get_link_target) == 0x54, "get_link_target");
ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, get_anchor_obj) == 0x58, "get_anchor_obj");
ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, on_activate) == 0x6C, "on_activate");
ENB_STATIC_ASSERT(offsetof(EnbSceneMsgVtableGuest32, on_event) == 0x70, "on_event");

typedef struct EnbSceneDoorGuest32 {
    EnbGuestPtr32 vtable;
    u8 pad_04[0x14];
    EnbGuestPtr32 info;
    u8 pad_1c[0xE4];
    EnbVec3f pos;
    u8 pad_10c[0x54];
} EnbSceneDoorGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSceneDoorGuest32) == 0x160, "EnbSceneDoorGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneDoorGuest32, info) == 0x18, "info");
ENB_STATIC_ASSERT(offsetof(EnbSceneDoorGuest32, pos) == 0x100, "pos");

typedef struct EnbSceneSpawnPointGuest32 {
    EnbVec3f pos;
    u8 tail_0c[0x14];
} EnbSceneSpawnPointGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSceneSpawnPointGuest32) == 0x20, "EnbSceneSpawnPointGuest32 size");

typedef struct EnbSceneSpawnEntryGuest32 {
    EnbVec3f pos;
    u8 pad_0c[0x08];
    char name[0x3C];
} EnbSceneSpawnEntryGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSceneSpawnEntryGuest32) == 0x50, "EnbSceneSpawnEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneSpawnEntryGuest32, name) == 0x14, "name");

typedef struct EnbSceneNavDataGuest32 {
    u8 pad_00[0x34];
    EnbGuestPtr32 points;
    s32 point_count;
    u32 pad_3c;
    EnbGuestPtr32 entries;
    s32 entry_count;
} EnbSceneNavDataGuest32;

ENB_STATIC_ASSERT(offsetof(EnbSceneNavDataGuest32, points) == 0x34, "points");
ENB_STATIC_ASSERT(offsetof(EnbSceneNavDataGuest32, point_count) == 0x38, "point_count");
ENB_STATIC_ASSERT(offsetof(EnbSceneNavDataGuest32, entries) == 0x40, "entries");
ENB_STATIC_ASSERT(offsetof(EnbSceneNavDataGuest32, entry_count) == 0x44, "entry_count");

typedef struct EnbMapEnvLayerAGuest32 {
    EnbGuestPtr32 vtable;
    char name_32[0x20];
    char id_str[0x10];
    EnbArrayStorageGuest32 link_slots[2];
    EnbArrayStorageGuest32 name_slots[2];
    EnbArrayStorageGuest32 render_groups;
    EnbArrayStorageGuest32 env_groups;
    EnbOwnedMemBufGuest32 mem_buf;
    u8 tail_8c[0x20];
} EnbMapEnvLayerAGuest32;

ENB_STATIC_ASSERT(sizeof(EnbMapEnvLayerAGuest32) == 0xAC, "EnbMapEnvLayerAGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMapEnvLayerAGuest32, id_str) == 0x24, "id_str");
ENB_STATIC_ASSERT(offsetof(EnbMapEnvLayerAGuest32, render_groups) == 0x64, "render_groups");
ENB_STATIC_ASSERT(offsetof(EnbMapEnvLayerAGuest32, env_groups) == 0x70, "env_groups");
ENB_STATIC_ASSERT(offsetof(EnbMapEnvLayerAGuest32, mem_buf) == 0x7C, "mem_buf");

typedef struct EnbGhostSceneStateGuest32 {
    EnbGuestPtr32 vtable;
    u8 pad_04[0x0C];
    u8 model_sys[0x4310];
    u8 target_pool[0x810];
    u8 file_mgr_handle[0x14];
    EnbMapEnvLayerAGuest32 env_layer_a;
    u8 fog_wrap_4bf0[0x84];
    u8 env_layer_b[0x10];
    EnbGuestPtr32 nav_data;
    s32 nav_count;
    EnbGuestPtr32 doors;
    s32 door_count;
    EnbArrayStorageGuest32 array_4c94;
    EnbArrayStorageGuest32 array_4ca0;
    u8 obj_group[0x34];
    u8 extra_4ce0[0x74];
    EnbArrayStorageGuest32 array_4d54;
    EnbArrayStorageGuest32 array_4d60;
    u32 handle_state;
    u32 handle_config;
    u32 handle_flags;
    u8 env_layer_c[0x1C];
    u8 pad_4d94[0x0C];
    u8 fog_params[0x98];
    u8 pad_4e38[0x18];
    u8 draw_hook_4e50[0x10];
    u8 tail_4e60[0x50];
} EnbGhostSceneStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostSceneStateGuest32) == 0x4EB0, "EnbGhostSceneStateGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, target_pool) == 0x4320, "target_pool");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, env_layer_a) == 0x4B44, "env_layer_a");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, fog_wrap_4bf0) == 0x4BF0, "fog_wrap_4bf0");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, nav_data) == 0x4C84, "nav_data");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, doors) == 0x4C8C, "doors");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, obj_group) == 0x4CAC, "obj_group");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, extra_4ce0) == 0x4CE0, "extra_4ce0");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, env_layer_c) == 0x4D78, "env_layer_c");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, fog_params) == 0x4DA0, "fog_params");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, draw_hook_4e50) == 0x4E50, "draw_hook_4e50");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneStateGuest32, tail_4e60) == 0x4E60, "tail_4e60");

typedef struct EnbWorldCoreGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable_04;
    u32 pad_08;
    u32 pad_0c;
    u8 voice_sub[0x2150];
    EnbGuestPtr32 scene_ptrs_vtable;
    EnbGuestPtr32 scene_ptrs_items;
    s32 scene_ptrs_count;
    s32 scene_ptrs_capacity;
    EnbGuestPtr32 scene_ptrs_inline[5];
    EnbGuestPtr32 sfx_mgr;
    u8 state_list[0x98];
    u8 scene_mgr[0x60];
    u8 sound_core[0x70];
    EnbGuestPtr32 doc_ptr;
    EnbGuestPtr32 list_vtable;
    EnbGuestPtr32 list_storage_vtable;
    EnbGuestPtr32 list_data;
    s32 list_count;
    s32 list_capacity;
    EnbGuestPtr32 list_inline_buf[32];
    EnbGuestPtr32 active_scene;
    EnbGuestPtr32 ref_vtable;
    u8 ref_flag_04;
    u8 ref_pad_05[3];
    EnbGuestPtr32 ref_storage_vtable;
    EnbGuestPtr32 ref_data;
    s32 ref_count;
    s32 ref_capacity;
    EnbGuestPtr32 ref_inline_buf[16];
} EnbWorldCoreGuest32;

ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, voice_sub) == 0x0010, "voice_sub");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, sfx_mgr) == 0x2184, "sfx_mgr");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, state_list) == 0x2188, "state_list");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, scene_mgr) == 0x2220, "scene_mgr");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, sound_core) == 0x2280, "sound_core");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, doc_ptr) == 0x22F0, "doc_ptr");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, list_vtable) == 0x22F4, "list_vtable");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, active_scene) == 0x2388, "active_scene");
ENB_STATIC_ASSERT(offsetof(EnbWorldCoreGuest32, ref_vtable) == 0x238C, "ref_vtable");

typedef struct EnbGhostRayQueryGuest32 {
    EnbGuestPtr32 target;
    u8 pad_04[0x18];
    f32 scale_1c;
    u8 pad_20[0x0C];
    f32 scale_2c;
    u8 hit_enabled;
    u8 pad_31[3];
    EnbGuestPtr32 hit_a;
    u8 pad_38[0x08];
    EnbVec3f out_pos;
    f32 scale_4c;
    s32 hit_idx;
    EnbGuestPtr32 hit_b;
    u8 pad_58[8];
} EnbGhostRayQueryGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostRayQueryGuest32) == 0x60, "EnbGhostRayQueryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostRayQueryGuest32, hit_a) == 0x34, "hit_a");
ENB_STATIC_ASSERT(offsetof(EnbGhostRayQueryGuest32, out_pos) == 0x40, "out_pos");
ENB_STATIC_ASSERT(offsetof(EnbGhostRayQueryGuest32, hit_idx) == 0x50, "hit_idx");
ENB_STATIC_ASSERT(offsetof(EnbGhostRayQueryGuest32, hit_b) == 0x54, "hit_b");


/* Super-Wave D 32-Bit PS2 Guest Layouts */

/* SwD c1 */
#include <stddef.h>
#include <stdint.h>

#ifndef ENB_GUEST_PTR32_DEFINED
#define ENB_GUEST_PTR32_DEFINED
#endif

#ifndef ENB_STATIC_ASSERT
#endif

typedef struct EnbGuestGhostLightEntry32 {
    EnbGuestPtr32 vtable;
    uint32_t reserved_04[3];
    float mat[4][4];
    int32_t slot_id;
    uint32_t rgba;
    uint32_t reserved_58[2];
} EnbGuestGhostLightEntry32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostLightEntry32) == 0x60u, "EnbGuestGhostLightEntry32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostLightEntry32, slot_id) == 0x50u, "EnbGuestGhostLightEntry32 slot_id offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostLightEntry32, rgba) == 0x54u, "EnbGuestGhostLightEntry32 rgba offset mismatch");

typedef struct EnbGuestGhostLightList32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    EnbGuestPtr32 entries;
    int32_t capacity;
    uint8_t owned;
    uint8_t pad_11[3];
    int32_t count;
    uint8_t reserved_18[0x0C];
} EnbGuestGhostLightList32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostLightList32) == 0x24u, "EnbGuestGhostLightList32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostLightList32, count) == 0x14u, "EnbGuestGhostLightList32 count offset mismatch");

typedef struct EnbGuestGhostShadowItem32 {
    EnbGuestPtr32 vtable;
    uint32_t reserved_04[3];
    float mat[4][4];
    float start_angle;
    float end_angle;
    float radius;
    float half_height;
    uint32_t rgba;
    uint32_t reserved_64[3];
} EnbGuestGhostShadowItem32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostShadowItem32) == 0x70u, "EnbGuestGhostShadowItem32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostShadowItem32, rgba) == 0x60u, "EnbGuestGhostShadowItem32 rgba offset mismatch");

typedef struct EnbGuestGhostShadowGroup32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    EnbGuestPtr32 array_vtable;
    EnbGuestPtr32 items;
    int32_t count;
    int32_t capacity;
    EnbGuestPtr32 alloc_data;
    int32_t alloc_capacity;
    uint8_t alloc_owned;
    uint8_t pad_21[3];
} EnbGuestGhostShadowGroup32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostShadowGroup32) == 0x24u, "EnbGuestGhostShadowGroup32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostShadowGroup32, alloc_owned) == 0x20u, "EnbGuestGhostShadowGroup32 alloc_owned offset mismatch");

typedef struct EnbGuestGhostRenderQuad32 {
    EnbGuestPtr32 vtable;
    float p0[3];
    float p1[3];
    uint32_t rgba;
} EnbGuestGhostRenderQuad32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostRenderQuad32) == 0x20u, "EnbGuestGhostRenderQuad32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostRenderQuad32, rgba) == 0x1Cu, "EnbGuestGhostRenderQuad32 rgba offset mismatch");

typedef struct EnbGuestGhostRenderChannel32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    EnbGuestPtr32 entries;
    int32_t capacity;
    uint8_t owned;
    uint8_t pad_11[3];
    int32_t count;
} EnbGuestGhostRenderChannel32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGhostRenderChannel32) == 0x18u, "EnbGuestGhostRenderChannel32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestGhostRenderChannel32, count) == 0x14u, "EnbGuestGhostRenderChannel32 count offset mismatch");

typedef struct EnbGuestGsDBuff32 {
    uint8_t disp0[0x28];
    uint8_t disp1[0x28];
    uint64_t giftag[2];
    uint8_t draw0[0xF0];
    uint8_t draw1[0xE0];
} EnbGuestGsDBuff32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGsDBuff32) == 0x230u, "EnbGuestGsDBuff32 size mismatch");

typedef struct EnbGuestDrawCoreView32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 chain_vtable_a;
    uint8_t chain_locked;
    uint8_t pad_09[3];
    EnbGuestPtr32 chain_vtable_b;
    EnbGuestPtr32 chain_items;
    int32_t chain_count;
    uint8_t reserved_18[0x18];
    EnbGuestPtr32 zorder_vtable;
    EnbGuestPtr32 zorder_nodes;
    int32_t zorder_capacity;
    uint32_t zorder_reserved_3c;
    EnbGuestPtr32 zorder_bucket_heads;
    int32_t zorder_head_cap;
    uint32_t zorder_reserved_48;
    EnbGuestPtr32 zorder_extra;
    int32_t zorder_extra_cap;
    uint8_t zorder_reserved_54[0x10];
    EnbGuestPtr32 zorder_bucket_counts;
    int32_t zorder_count_cap;
    uint32_t zorder_reserved_6c;
    int32_t zorder_node_count;
    uint8_t reserved_74[0x5C];
    EnbGuestGsDBuff32 dbuff;
    uint8_t main_packet_bufs[2][0x20];
    uint32_t active_buf_idx;
    EnbGuestPtr32 quad_vtable;
    float fade_alpha;
    float max_fade_alpha;
    uint32_t quad_word_0c;
    uint32_t quad_word_10;
    uint32_t active_field_idx;
    EnbGuestPtr32 particle_mgr;
    uint32_t start_timer_ticks;
    uint8_t alpha_pass[0x08];
    uint8_t tint_pass[0x08];
    uint8_t tint_active_flag;
    uint8_t pad_375[3];
    EnbGuestPtr32 capture_img;
    EnbGuestPtr32 vmd_mgr;
    uint8_t copy_mode_flag;
    uint8_t pad_381[3];
    uint8_t dma_packet_bufs[3][0x20];
    float aspect_ratio;
    int32_t max_order_buckets;
    uint8_t prev_copy_mode_flag;
    uint8_t force_deflicker;
    uint8_t pad_3ee[2];
} EnbGuestDrawCoreView32;
ENB_STATIC_ASSERT(sizeof(EnbGuestDrawCoreView32) == 0x3F0u, "EnbGuestDrawCoreView32 size mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDrawCoreView32, dbuff) == 0xD0u, "EnbGuestDrawCoreView32 dbuff offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDrawCoreView32, copy_mode_flag) == 0x380u, "EnbGuestDrawCoreView32 copy_mode_flag offset mismatch");
ENB_STATIC_ASSERT(offsetof(EnbGuestDrawCoreView32, force_deflicker) == 0x3EDu, "EnbGuestDrawCoreView32 force_deflicker offset mismatch");

/* SwD c2 */
/* Super-Wave D Cluster C2: Canonical 32-bit Guest Layouts */
typedef struct EnbGhostManipActorGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    u32 flags;
    EnbGuestPtr32 type_id_0c;
    EnbGuestPtr32 scene;
    EnbGuestPtr32 ref_target_14;
    s32 ghost_id;
    char name_str[32];
    EnbGuestPtr32 route_tbl;
    f32 speed_scale;
    EnbGuestPtr32 event_a;
    EnbGuestPtr32 event_b;
    u32 pad_4c;
    EnbMat44 local_mtx;
    EnbMat44 world_mtx;
    u32 state_flags_d0;
    u8 pad_d4[0x0C];
    EnbGuestPtr32 mi3_data;
    s32 mi3_capacity;
    u8 mi3_owned;
    u8 mi3_pad[3];
    EnbGuestPtr32 vmd_ctrl;
    EnbGuestPtr32 sound_slots;
    s32 sound_slot_count;
    u8 sound_pad[0x48];
    EnbMat44 probe_mtx;
    u8 dirty_flag;
    u8 pad_181[0x0F];
    EnbGuestPtr32 hook_vtable;
    EnbGuestPtr32 hook_sub_vtable;
    EnbGuestPtr32 hook_pos_ptr;
    f32 hook_radius;
    f32 hook_half_height;
    EnbGuestPtr32 model_obj;
} EnbGhostManipActorGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostManipActorGuest32) == 0x1A8, "EnbGhostManipActorGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, flags) == 0x08, "flags");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, state_flags_d0) == 0xD0, "state_flags_d0");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, vmd_ctrl) == 0xEC, "vmd_ctrl");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, sound_slots) == 0xF0, "sound_slots");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, sound_slot_count) == 0xF4, "sound_slot_count");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, probe_mtx) == 0x140, "probe_mtx");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, dirty_flag) == 0x180, "dirty_flag");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, hook_vtable) == 0x190, "hook_vtable");
ENB_STATIC_ASSERT(offsetof(EnbGhostManipActorGuest32, model_obj) == 0x1A4, "model_obj");

typedef struct EnbGhostVisibilityHookGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable_or_obj;
    EnbGuestPtr32 pos_ref;
    f32 min_range;
    f32 max_range;
} EnbGhostVisibilityHookGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostVisibilityHookGuest32) == 0x14, "EnbGhostVisibilityHookGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostVisibilityHookGuest32, max_range) == 0x10, "max_range");

typedef struct EnbGhostTargetInfoGuest32 {
    EnbVec3f pos;
    EnbGuestPtr32 ref_obj;
    u8 active;
    u8 pad_11[3];
    f32 min_dist;
    f32 active_dist;
    f32 max_dist;
} EnbGhostTargetInfoGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostTargetInfoGuest32) == 0x20, "EnbGhostTargetInfoGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostTargetInfoGuest32, active) == 0x10, "active");

typedef struct EnbFileManagerObjGuest32 {
    EnbGuestPtr32 vtable;
    u32 cdvd_handle;
    EnbGuestPtr32 bind_base_data;
    u32 cdvd_lba;
    EnbGuestPtr32 bind_buf_vtable;
    EnbGuestPtr32 bind_buf_data;
    u32 bind_buf_size;
    u8 bind_buf_owned;
    u8 pad_1d[3];
} EnbFileManagerObjGuest32;

ENB_STATIC_ASSERT(sizeof(EnbFileManagerObjGuest32) == 0x20, "EnbFileManagerObjGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbFileManagerObjGuest32, cdvd_lba) == 0x0C, "cdvd_lba");
ENB_STATIC_ASSERT(offsetof(EnbFileManagerObjGuest32, bind_buf_vtable) == 0x10, "bind_buf_vtable");

typedef struct EnbFileBindHandleObjGuest32 {
    EnbGuestPtr32 header_base_data;
    EnbGuestPtr32 buf_vtable;
    EnbGuestPtr32 buf_data;
    u32 buf_size;
    u8 buf_owned;
    u8 pad_11[3];
} EnbFileBindHandleObjGuest32;

ENB_STATIC_ASSERT(sizeof(EnbFileBindHandleObjGuest32) == 0x14, "EnbFileBindHandleObjGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbFileBindHandleObjGuest32, buf_data) == 0x08, "buf_data");

typedef struct EnbFileMetaNodeGuest32 {
    EnbGuestPtr32 name;
    EnbGuestPtr32 sub_a;
    u32 pad_08;
    EnbGuestPtr32 sub_b;
    EnbGuestPtr32 sub_c;
    u32 pad_14;
    EnbGuestPtr32 next;
} EnbFileMetaNodeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbFileMetaNodeGuest32) == 0x1C, "EnbFileMetaNodeGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbFileMetaNodeGuest32, sub_b) == 0x0C, "sub_b");
ENB_STATIC_ASSERT(offsetof(EnbFileMetaNodeGuest32, next) == 0x18, "next");

typedef struct EnbCollisionProbeCtxGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 scene_data;
    EnbGuestPtr32 mtx_array;
    s32 group_idx;
    u8 is_aabb_mode;
    u8 pad_11[0x0F];
    EnbVec4f pos;
    EnbVec4f dir_or_size;
    EnbGuestPtr32 cb;
} EnbCollisionProbeCtxGuest32;

ENB_STATIC_ASSERT(sizeof(EnbCollisionProbeCtxGuest32) == 0x44, "EnbCollisionProbeCtxGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbCollisionProbeCtxGuest32, pos) == 0x20, "pos");
ENB_STATIC_ASSERT(offsetof(EnbCollisionProbeCtxGuest32, dir_or_size) == 0x30, "dir_or_size");
ENB_STATIC_ASSERT(offsetof(EnbCollisionProbeCtxGuest32, cb) == 0x40, "cb");

typedef struct EnbColGroupDataGuest32 {
    u8 pad_00[0x4C];
    EnbGuestPtr32 verts;
    u32 pad_50;
    EnbGuestPtr32 normals;
    u32 pad_58;
    EnbGuestPtr32 mat_flags;
} EnbColGroupDataGuest32;

ENB_STATIC_ASSERT(sizeof(EnbColGroupDataGuest32) == 0x60, "EnbColGroupDataGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbColGroupDataGuest32, verts) == 0x4C, "verts");
ENB_STATIC_ASSERT(offsetof(EnbColGroupDataGuest32, normals) == 0x54, "normals");
ENB_STATIC_ASSERT(offsetof(EnbColGroupDataGuest32, mat_flags) == 0x5C, "mat_flags");

typedef struct EnbColOctreeNodeGuest32 {
    EnbGuestPtr32 payload;
    EnbGuestPtr32 left;
    EnbGuestPtr32 right;
} EnbColOctreeNodeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbColOctreeNodeGuest32) == 0x0C, "EnbColOctreeNodeGuest32 size");

/* SwD c3 */
/* Super-Wave D Cluster C3 Guest32 Layouts */

typedef struct EnbVec4iGuest32 {
    s32 x;
    s32 y;
    s32 z;
    s32 w;
} EnbVec4iGuest32;

typedef struct EnbHitTriangleGuest32 {
    s16 v0_idx;
    s16 v0_flags;
    s16 v1_idx;
    s16 v1_flags;
    s16 v2_idx;
    s16 v2_flags;
    u32 pad_0c;
    s16 normal_idx;
    u8 mat_idx;
    u8 pad_13;
} EnbHitTriangleGuest32;

typedef struct EnbHitNormalPlaneGuest32 {
    f32 nx;
    f32 ny;
    f32 nz;
    u8 axis_perm[4];
} EnbHitNormalPlaneGuest32;

typedef struct EnbHitMaterialGuest32 {
    u32 surface;
    u32 event_info;
} EnbHitMaterialGuest32;

typedef struct EnbHitBspNodeGuest32 {
    u16 tri_count;
    u16 flags_02;
    EnbGuestPtr32 right;
    EnbGuestPtr32 extra;
    EnbGuestPtr32 next_0c;
    u8 bounds_10[0x40];
    EnbHitTriangleGuest32 triangles[1];
} EnbHitBspNodeGuest32;

typedef struct EnbHitMeshGuest32 {
    u8 reserved_00[0x44];
    EnbGuestPtr32 bsp_root;
    s32 vert_count;
    EnbGuestPtr32 verts;
    s32 plane_count;
    EnbGuestPtr32 planes;
    s32 color_count;
    EnbGuestPtr32 colors;
} EnbHitMeshGuest32;

typedef struct EnbHitModelHeaderGuest32 {
    u32 magic;
    u8 reserved_04[0x08];
    s32 material_count;
    s32 mesh_count;
    u8 reserved_14[0x0C];
    EnbGuestPtr32 materials;
    EnbGuestPtr32 meshes;
    u32 relocated;
} EnbHitModelHeaderGuest32;

typedef struct EnbSpanFrustumStateGuest32 {
    EnbGuestPtr32 vtable;
    u8 reserved_04[0x0C];
    f32 inv_view_mat[16];
    f32 proj_mat[16];
    f32 view_proj_mat[16];
    f32 axis_vec[3];
    f32 axis_w;
    f32 world_corner_a[4];
    f32 world_corner_b[4];
    f32 world_corner_c[4];
    f32 color_ramp_rows[12];
    f32 anchor_140[4];
    f32 origin_150[4];
    f32 extent_160[4];
    u32 reserved_170;
    f32 gain_174;
    s32 mode_178;
    f32 active_scalar;
    f32 band_180[4];
    f32 band_190[4];
    f32 unknown_1a0;
    f32 first_start;
    f32 first_end;
    f32 second_start;
    f32 second_end;
    f32 span_secondary_a;
    f32 span_secondary_b;
    u8 is_active;
    u8 pad_1bd[7];
    u8 state_1c4;
    u8 pad_1c5[3];
    u32 flags_1c8;
} EnbSpanFrustumStateGuest32;

typedef struct EnbModelResDataGuest32 {
    u8 reserved_00[0x04];
    EnbGuestPtr32 name;
    u8 reserved_08[0x1C];
    u32 magic_24;
    u8 reserved_28[0x0C];
    s32 node_count;
    EnbGuestPtr32 type_tag_ptr;
} EnbModelResDataGuest32;

typedef struct EnbModelRefSlotV2Guest32 {
    EnbGuestPtr32 res;
    u32 slot_flags;
    u8 loaded_flag;
    u8 pad_09[3];
} EnbModelRefSlotV2Guest32;

typedef struct EnbSceneModelUnitGuest32 {
    EnbGuestPtr32 vtable;
    u8 buf_04[0x10];
    u8 buf_14[0x10];
    u8 buf_24[0x10];
    u8 buf_34[0x10];
    EnbGuestPtr32 hit_model;
    u8 ani_file[0x30];
    u8 tex_bank[0x40];
    EnbModelRefSlotV2Guest32 model_main;
    EnbModelRefSlotV2Guest32 model_opt;
    EnbModelRefSlotV2Guest32 model_ref;
    EnbModelRefSlotV2Guest32 model_shadow;
    EnbGuestPtr32 active_vmd;
    u8 vmd_slots[8][0x110];
} EnbSceneModelUnitGuest32;

typedef struct EnbSceneModelSubObjGuest32 {
    EnbGuestPtr32 vtable;
    u32 reserved_04;
    EnbGuestPtr32 main_mats;
    s32 main_count;
    EnbGuestPtr32 alt_mats;
    s32 alt_count;
    EnbGuestPtr32 unit;
} EnbSceneModelSubObjGuest32;

typedef struct EnbGhostSubsysGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable_04;
    u8 reserved_08[8];
    u8 entries[0x0C];
    u8 reserved_1c[0xC48];
    u32 subsys_state;
    u8 reserved_c68[0x0C];
    EnbGuestPtr32 type_id_c74;
} EnbGhostSubsysGuest32;

typedef struct EnbGhostCamPresetGuest32 {
    s32 room_id;
    s32 doc_id;
    u8 reserved_08[0x28];
    f32 origin[4];
    f32 default_pitch;
    f32 default_yaw;
    f32 reserved_48;
    f32 default_fov;
    f32 pitch_min;
    f32 pitch_max;
    f32 yaw_min;
    f32 yaw_max;
    f32 fov_min;
    f32 fov_max;
} EnbGhostCamPresetGuest32;

typedef struct EnbGhostCamCtrlGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable_04;
    u32 reserved_08;
    EnbGuestPtr32 type_id_0c;
    EnbGuestPtr32 scene_obj;
    u32 ref_target_14;
    EnbGuestPtr32 unused_18;
    f32 pitch;
    f32 yaw;
    f32 fov_scale;
    u8 cam_draw_28[0x10];
    s32 screen_rect[4];
    u8 reserved_48[0xD90];
    u8 cam_view_dd8[0xEC];
    EnbGuestPtr32 preset;
    EnbGuestPtr32 type_ec8;
    EnbGuestPtr32 type_ecc;
    s8 state_ed0;
    s8 state_ed1;
    u8 pad_ed2[2];
    u8 cam_file[0x558];
    u8 axis_x_142c[0x14];
    u8 axis_y_1440[0x14];
    u8 reserved_1454[0x0C];
    f32 ray_hit_pos[4];
    u32 flags_1470;
} EnbGhostCamCtrlGuest32;

typedef struct EnbGhostCamRayQueryGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 scene_obj;
    u8 reserved_08[0x08];
    f32 hit_origin[4];
    f32 hit_dir[4];
    u8 reserved_30[0x04];
    u8 hit_flag;
    u8 pad_35[0x0B];
    f32 vec_40[4];
    u32 ray_hit_state;
    EnbGuestPtr32 hit_actor;
    u32 ray_hit_flags;
} EnbGhostCamRayQueryGuest32;

typedef struct EnbSceneTable7cObjGuest32 {
    u8 reserved_00[0x24];
    u8 entries_24[0x0C];
    u8 mem_buf_30[0x10];
} EnbSceneTable7cObjGuest32;

typedef struct EnbGhostWorldRegionNodeGuest32 {
    EnbGuestPtr32 vtable;
    u8 mem_buf_04[0x10];
    u8 reserved_14[0x1C];
    EnbSceneTable7cObjGuest32 table_30;
    u8 entries_70[0x0C];
    u8 reserved_7c[0x230];
    EnbGuestPtr32 stream_2ac;
    u8 reserved_2b0[0x114];
    EnbGuestPtr32 sub_3c4;
    u8 reserved_3c8[8];
    u8 mem_buf_3d0[0x10];
    u8 entries_3e0[0x0C];
} EnbGhostWorldRegionNodeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbVec4iGuest32) == 0x10, "EnbVec4iGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbHitTriangleGuest32) == 0x14, "EnbHitTriangleGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbHitTriangleGuest32, normal_idx) == 0x10, "EnbHitTriangle normal_idx");
ENB_STATIC_ASSERT(offsetof(EnbHitTriangleGuest32, mat_idx) == 0x12, "EnbHitTriangle mat_idx");
ENB_STATIC_ASSERT(sizeof(EnbHitNormalPlaneGuest32) == 0x10, "EnbHitNormalPlaneGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbHitMaterialGuest32) == 0x08, "EnbHitMaterialGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbHitBspNodeGuest32, triangles) == 0x50, "EnbHitBspNode triangles");
ENB_STATIC_ASSERT(sizeof(EnbHitMeshGuest32) == 0x60, "EnbHitMeshGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbHitMeshGuest32, bsp_root) == 0x44, "EnbHitMesh bsp_root");
ENB_STATIC_ASSERT(offsetof(EnbHitMeshGuest32, colors) == 0x5C, "EnbHitMesh colors");
ENB_STATIC_ASSERT(sizeof(EnbHitModelHeaderGuest32) == 0x2C, "EnbHitModelHeaderGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbHitModelHeaderGuest32, materials) == 0x20, "EnbHitModelHeader materials");
ENB_STATIC_ASSERT(offsetof(EnbSpanFrustumStateGuest32, active_scalar) == 0x17C, "EnbSpanFrustumState active_scalar");
ENB_STATIC_ASSERT(offsetof(EnbSpanFrustumStateGuest32, is_active) == 0x1BC, "EnbSpanFrustumState is_active");
ENB_STATIC_ASSERT(offsetof(EnbSpanFrustumStateGuest32, flags_1c8) == 0x1C8, "EnbSpanFrustumState flags_1c8");
ENB_STATIC_ASSERT(offsetof(EnbModelResDataGuest32, magic_24) == 0x24, "EnbModelResData magic_24");
ENB_STATIC_ASSERT(offsetof(EnbModelResDataGuest32, type_tag_ptr) == 0x38, "EnbModelResData type_tag_ptr");
ENB_STATIC_ASSERT(sizeof(EnbModelRefSlotV2Guest32) == 0x0C, "EnbModelRefSlotV2Guest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneModelUnitGuest32, hit_model) == 0x44, "EnbSceneModelUnit hit_model");
ENB_STATIC_ASSERT(offsetof(EnbSceneModelUnitGuest32, model_main) == 0xB8, "EnbSceneModelUnit model_main");
ENB_STATIC_ASSERT(offsetof(EnbSceneModelUnitGuest32, active_vmd) == 0xE8, "EnbSceneModelUnit active_vmd");
ENB_STATIC_ASSERT(offsetof(EnbSceneModelUnitGuest32, vmd_slots) == 0xEC, "EnbSceneModelUnit vmd_slots");
ENB_STATIC_ASSERT(offsetof(EnbSceneModelSubObjGuest32, unit) == 0x18, "EnbSceneModelSubObj unit");
ENB_STATIC_ASSERT(offsetof(EnbGhostSubsysGuest32, subsys_state) == 0xC64, "EnbGhostSubsys subsys_state");
ENB_STATIC_ASSERT(offsetof(EnbGhostSubsysGuest32, type_id_c74) == 0xC74, "EnbGhostSubsys type_id_c74");
ENB_STATIC_ASSERT(sizeof(EnbGhostCamPresetGuest32) == 0x68, "EnbGhostCamPresetGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamCtrlGuest32, cam_draw_28) == 0x28, "EnbGhostCamCtrl cam_draw_28");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamCtrlGuest32, cam_view_dd8) == 0xDD8, "EnbGhostCamCtrl cam_view_dd8");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamCtrlGuest32, preset) == 0xEC4, "EnbGhostCamCtrl preset");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamCtrlGuest32, cam_file) == 0xED4, "EnbGhostCamCtrl cam_file");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamCtrlGuest32, axis_x_142c) == 0x142C, "EnbGhostCamCtrl axis_x_142c");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamCtrlGuest32, ray_hit_pos) == 0x1460, "EnbGhostCamCtrl ray_hit_pos");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamCtrlGuest32, flags_1470) == 0x1470, "EnbGhostCamCtrl flags_1470");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamRayQueryGuest32, hit_actor) == 0x54, "EnbGhostCamRayQuery hit_actor");
ENB_STATIC_ASSERT(sizeof(EnbSceneTable7cObjGuest32) == 0x40, "EnbSceneTable7cObjGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostWorldRegionNodeGuest32, table_30) == 0x30, "EnbGhostWorldRegionNode table_30");
ENB_STATIC_ASSERT(offsetof(EnbGhostWorldRegionNodeGuest32, entries_70) == 0x70, "EnbGhostWorldRegionNode entries_70");
ENB_STATIC_ASSERT(offsetof(EnbGhostWorldRegionNodeGuest32, sub_3c4) == 0x3C4, "EnbGhostWorldRegionNode sub_3c4");
ENB_STATIC_ASSERT(offsetof(EnbGhostWorldRegionNodeGuest32, entries_3e0) == 0x3E0, "EnbGhostWorldRegionNode entries_3e0");

/* SwD c4 */
/* ---- Super-Wave D C4 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbDrawViewportGuest32 {
    EnbDrawCamera camera;
    EnbVec4f light_dirs[3];
    EnbVec4f light_colors[3];
    EnbVec4f ambient_color;
    EnbGuestPtr32 gif_cursor;
    EnbGuestPtr32 disp_env_pair;
    s32 active_field_idx;
    u8 reserved_11c[4];
    EnbMat44 work_mat_120;
    EnbMat44 work_mat_160;
    EnbMat44 work_mat_1a0;
    s32 gs_offset_x;
    s32 gs_offset_y;
    EnbGuestPtr32 render_target_ptr;
    EnbGuestPtr32 fog_state_ptr;
    u32 state_flags_1f0;
    u8 reserved_1f4[0x19C];
    u8 fog_state_390[0x24];
    u8 reserved_3b4[0xCC];
    EnbGuestPtr32 tail_4e60_ptr;
    EnbGuestPtr32 model_sys_240_ptr;
    u8 is_initialized;
    u8 reserved_489[7];
} EnbDrawViewportGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDrawViewportGuest32) == 0x490, "EnbDrawViewportGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDrawViewportGuest32, render_target_ptr) == 0x1E8, "viewport.render_target_ptr");
ENB_STATIC_ASSERT(offsetof(EnbDrawViewportGuest32, fog_state_390) == 0x390, "viewport.fog_state_390");
ENB_STATIC_ASSERT(offsetof(EnbDrawViewportGuest32, tail_4e60_ptr) == 0x480, "viewport.tail_4e60_ptr");
ENB_STATIC_ASSERT(offsetof(EnbDrawViewportGuest32, model_sys_240_ptr) == 0x484, "viewport.model_sys_240_ptr");

typedef struct EnbGhostModelSysGuest32 {
    EnbDrawCamera cam;
    u8 cam_b0[0xF0];
    u8 zorder_main[0x34];
    EnbGuestPtr32 target_pool_34;
    u8 zorder_main_mid[0x10];
    s32 order_val_48;
    u8 zorder_main_tail[0x54];
    u8 zorder_aux[0x27F0];
    u8 sub_2a30[0x90];
    u8 tail_2ac0[0x17F0];
    u8 sub_42b0_hdr[0x10];
    u8 sub_42b0_a[0x18];
    u8 sub_42b0_b[0x24];
    u8 sub_42b0_c[0x24];
} EnbGhostModelSysGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostModelSysGuest32) == 0x4310, "EnbGhostModelSysGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostModelSysGuest32, target_pool_34) == 0x1C4, "model_sys.target_pool_34");
ENB_STATIC_ASSERT(offsetof(EnbGhostModelSysGuest32, order_val_48) == 0x1D8, "model_sys.order_val_48");
ENB_STATIC_ASSERT(offsetof(EnbGhostModelSysGuest32, zorder_aux) == 0x230, "model_sys.zorder_aux");
ENB_STATIC_ASSERT(offsetof(EnbGhostModelSysGuest32, sub_2a30) == 0x2A20, "model_sys.sub_2a30");
ENB_STATIC_ASSERT(offsetof(EnbGhostModelSysGuest32, sub_42b0_hdr) == 0x42A0, "model_sys.sub_42b0");

typedef struct EnbGhostSceneGuest32 {
    EnbGuestPtr32 vtable;
    u8 pad_04[0x0C];
    EnbGhostModelSysGuest32 model_sys;
    u8 target_pool[0x410];
    u8 env_sub_4730[0x400];
    u8 file_mgr_handle[0x14];
    u8 env_layer_a[0xAC];
    u8 fog_wrap[0x84];
    u8 env_layer_b[0x10];
    EnbGuestPtr32 map_parts_objs;
    s32 map_parts_count;
    EnbGuestPtr32 map_objects;
    s32 map_object_count;
    u8 chara_layout_list[0x0C];
    u8 monitor_layout_list[0x0C];
    u8 obj_group[0x34];
    u8 extra_light_rig_00[0x60];
    EnbVec4f fog_clear_color;
    EnbGuestPtr32 zorder_render_node;
    u8 chara_array[0x0C];
    u8 monitor_cam_array[0x0C];
    u8 emitter_handle[0x0C];
    u8 dispatch_cursor[0x10];
    u8 dispatch_storage[0x0C];
    u8 pad_4d94[0x0C];
    u8 fog_ctrl[0xB0];
    u8 draw_hook[0x10];
    u8 tail_sub[0x20];
    f32 step_elapsed;
    u8 pad_4e84[0x1C];
    EnbGuestPtr32 debug_folder;
    u8 pad_4ea4[0x0C];
} EnbGhostSceneGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostSceneGuest32) == 0x4EB0, "EnbGhostSceneGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, env_sub_4730) == 0x4730, "scene.env_sub_4730");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, env_layer_a) == 0x4B44, "scene.env_layer_a");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, fog_wrap) == 0x4BF0, "scene.fog_wrap");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, fog_clear_color) == 0x4D40, "scene.fog_clear_color");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, zorder_render_node) == 0x4D50, "scene.zorder_render_node");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, emitter_handle) == 0x4D6C, "scene.emitter_handle");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, dispatch_cursor) == 0x4D78, "scene.dispatch_cursor");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, fog_ctrl) == 0x4DA0, "scene.fog_ctrl");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, draw_hook) == 0x4E50, "scene.draw_hook");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, tail_sub) == 0x4E60, "scene.tail_sub");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, step_elapsed) == 0x4E80, "scene.step_elapsed");
ENB_STATIC_ASSERT(offsetof(EnbGhostSceneGuest32, debug_folder) == 0x4EA0, "scene.debug_folder");

typedef struct EnbSceneFogProfileGuest32 {
    u32 ambient_rgba;
    u32 clear_rgba;
    s32 contrast_lo;
    s32 contrast_hi_a;
    s32 contrast_hi_b;
    s32 contrast_max;
    EnbVec4f fog_keyframes[4];
    u32 fog_back_rgba;
    u32 cam_fog_color_u32;
    u32 ambient_copy_rgba;
    u32 cam_ambient_rgba;
    u32 cam_ambient_fog_lv1_rgba;
    u8 flags_byte;
    u8 pad_6d[3];
    u8 mirror_exists;
    u8 pad_71[3];
    EnbVec3f mirror_pos;
    s32 mirror_plane_id;
} EnbSceneFogProfileGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSceneFogProfileGuest32) == 0x84, "EnbSceneFogProfileGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneFogProfileGuest32, fog_back_rgba) == 0x58, "fog_back_rgba");
ENB_STATIC_ASSERT(offsetof(EnbSceneFogProfileGuest32, flags_byte) == 0x6C, "flags_byte");
ENB_STATIC_ASSERT(offsetof(EnbSceneFogProfileGuest32, mirror_plane_id) == 0x80, "mirror_plane_id");

typedef struct EnbSceneLayoutEntrySizesGuest32 {
    u8 map_entry[0xA0];
    u8 chara_entry[0x50];
    u8 cam_entry[0x70];
    u8 monitor_entry[0x20];
    u8 entrance_entry[0x50];
    u8 standpos_entry[0x50];
    u8 layout_data[0x58];
} EnbSceneLayoutEntrySizesGuest32;

ENB_STATIC_ASSERT(sizeof(((EnbSceneLayoutEntrySizesGuest32 *)0)->map_entry) == 0xA0, "map_entry");
ENB_STATIC_ASSERT(sizeof(((EnbSceneLayoutEntrySizesGuest32 *)0)->chara_entry) == 0x50, "chara_entry");
ENB_STATIC_ASSERT(sizeof(((EnbSceneLayoutEntrySizesGuest32 *)0)->cam_entry) == 0x70, "cam_entry");
ENB_STATIC_ASSERT(sizeof(((EnbSceneLayoutEntrySizesGuest32 *)0)->monitor_entry) == 0x20, "monitor_entry");
ENB_STATIC_ASSERT(sizeof(((EnbSceneLayoutEntrySizesGuest32 *)0)->entrance_entry) == 0x50, "entrance_entry");
ENB_STATIC_ASSERT(sizeof(((EnbSceneLayoutEntrySizesGuest32 *)0)->standpos_entry) == 0x50, "standpos_entry");
ENB_STATIC_ASSERT(sizeof(((EnbSceneLayoutEntrySizesGuest32 *)0)->layout_data) == 0x58, "layout_data");


/* Super-Wave E 32-Bit PS2 Guest Layouts */

/* SwE c1 */
/* ---- Super-Wave E C1 PS2 32-Bit Guest Layouts ---- */
typedef struct EnbGhostCamAuxNode_PS2 {
    EnbGuestPtr32 vtable;
    uint8_t mem_buf_04[0x10];
    uint8_t reserved_14[0x5C];
    uint8_t channel_70[0x0C];
    uint8_t reserved_7c[0x230];
    EnbGuestPtr32 stream_2ac;
    uint8_t reserved_2b0[0x114];
    uint8_t sub_3c4[0x30];
    uint8_t reserved_3f4[0x11C];
    uint8_t rect_510[0x10];
} EnbGhostCamAuxNode_PS2;
ENB_STATIC_ASSERT(offsetof(EnbGhostCamAuxNode_PS2, sub_3c4) == 0x3C4, "EnbGhostCamAuxNode_PS2 sub_3c4");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamAuxNode_PS2, rect_510) == 0x510, "EnbGhostCamAuxNode_PS2 rect_510");

typedef struct EnbMonitorSceneMgr_PS2 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable_04;
    uint32_t reserved_08[2];
    uint8_t stay_entries_10[0x50];
    uint8_t stay_nodes_60[0x88];
    uint8_t reserved_e8[0xC8];
    uint8_t state_1b0;
    uint8_t pad_1b1[3];
    uint8_t slot_1b4[0x100];
    EnbGuestPtr32 ctrl_2b4;
    EnbGuestPtr32 past_vision_2b8;
    int32_t scene_id_2bc;
} EnbMonitorSceneMgr_PS2;
ENB_STATIC_ASSERT(offsetof(EnbMonitorSceneMgr_PS2, state_1b0) == 0x1B0, "EnbMonitorSceneMgr_PS2 state_1b0");
ENB_STATIC_ASSERT(offsetof(EnbMonitorSceneMgr_PS2, slot_1b4) == 0x1B4, "EnbMonitorSceneMgr_PS2 slot_1b4");
ENB_STATIC_ASSERT(offsetof(EnbMonitorSceneMgr_PS2, ctrl_2b4) == 0x2B4, "EnbMonitorSceneMgr_PS2 ctrl_2b4");
ENB_STATIC_ASSERT(sizeof(EnbMonitorSceneMgr_PS2) == 0x2C0, "EnbMonitorSceneMgr_PS2 size");

typedef struct EnbMonitorCamSub_PS2 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable_04;
    uint32_t reserved_08[2];
    uint8_t cam_entries_10[0x0C];
    uint8_t cam_1c[0x810];
    float cam_scale_82c;
    uint8_t reserved_830[0x08];
    uint32_t cam_flag_838;
    uint8_t reserved_83c[0x428];
    EnbGuestPtr32 scene_c64;
    int32_t active_cam_idx_c68;
    int32_t preview_cam_idx_c6c;
    uint8_t tex_saved_flag_c70;
    uint8_t pad_c71[3];
    EnbGuestPtr32 type_id_c74;
    uint32_t input_c78[3];
} EnbMonitorCamSub_PS2;
ENB_STATIC_ASSERT(offsetof(EnbMonitorCamSub_PS2, scene_c64) == 0xC64, "EnbMonitorCamSub_PS2 scene_c64");
ENB_STATIC_ASSERT(offsetof(EnbMonitorCamSub_PS2, type_id_c74) == 0xC74, "EnbMonitorCamSub_PS2 type_id_c74");
ENB_STATIC_ASSERT(sizeof(EnbMonitorCamSub_PS2) == 0xC84, "EnbMonitorCamSub_PS2 size");

typedef struct EnbPadReplayState_PS2 {
    uint32_t cur_buttons;
    uint32_t pressed_buttons;
    uint32_t repeat_buttons;
    float right_x;
    float right_y;
    float left_x;
    float left_y;
    int16_t repeat_timers[16];
    EnbGuestPtr32 pad_device;
    EnbGuestPtr32 replay_reader;
    EnbGuestPtr32 replay_stream;
    uint8_t rumble_enable;
    uint8_t pad_49[3];
    float rumble_power;
} EnbPadReplayState_PS2;
ENB_STATIC_ASSERT(offsetof(EnbPadReplayState_PS2, pad_device) == 0x3C, "EnbPadReplayState_PS2 pad_device");
ENB_STATIC_ASSERT(sizeof(EnbPadReplayState_PS2) == 0x50, "EnbPadReplayState_PS2 size");

typedef struct EnbPrintSlot_PS2 {
    uint32_t state_00;
    uint8_t reserved_04[0x14];
    uint64_t tex0_reg_18;
    uint64_t tex1_reg_20;
    uint32_t state_28;
    uint32_t state_2c;
    uint32_t state_30;
    int32_t slot_id;
    uint8_t buf_a[0x10];
    EnbGuestPtr32 buf_b_vt;
    EnbGuestPtr32 font_desc_4c;
    uint32_t buf_b_cnt;
    uint8_t buf_b_own;
    uint8_t pad_55[3];
    uint8_t font_ctx_58[0x40];
    EnbGuestPtr32 tex_info_98;
    uint8_t reserved_9c[0x94];
} EnbPrintSlot_PS2;
ENB_STATIC_ASSERT(sizeof(EnbPrintSlot_PS2) == 0x130, "EnbPrintSlot_PS2 size");

/* SwE c2 */
#pragma once

#include <stddef.h>
#ifdef __cplusplus
#else
#endif

typedef struct EnbGuestGifCursorState32 {
    u32 base_address;
    EnbGuestPtr32 write_ptr;
    u32 reserved_08;
    u8 active_flag;
    u8 pad_0d[3];
} EnbGuestGifCursorState32;
ENB_STATIC_ASSERT(sizeof(EnbGuestGifCursorState32) == 0x10, "EnbGuestGifCursorState32 size");
ENB_STATIC_ASSERT(offsetof(EnbGuestGifCursorState32, write_ptr) == 0x04, "write_ptr");
ENB_STATIC_ASSERT(offsetof(EnbGuestGifCursorState32, active_flag) == 0x0C, "active_flag");

typedef struct EnbGuestPadDebugLog32 {
    EnbGuestPtr32 vtable;
    u8 active_flag;
    u8 pad_05[3];
    s32 frame_count;
    u32 prev_buttons;
    u8 prev_lx;
    u8 prev_ly;
    u8 prev_rx;
    u8 prev_ry;
    EnbGuestPtr32 stream_vtable;
} EnbGuestPadDebugLog32;
ENB_STATIC_ASSERT(sizeof(EnbGuestPadDebugLog32) == 0x18, "EnbGuestPadDebugLog32 size");
ENB_STATIC_ASSERT(offsetof(EnbGuestPadDebugLog32, prev_buttons) == 0x0C, "prev_buttons");
ENB_STATIC_ASSERT(offsetof(EnbGuestPadDebugLog32, stream_vtable) == 0x14, "stream_vtable");

typedef struct EnbGuestEchoSoundSystem32 {
    EnbGuestPtr32 vtable;
    u8 reserved_04[0x26E0 - 0x04];
    char stay_scene_name[32];
    u8 stream_ctrl[0x4A8];
    u8 listener_sound_mode;
    u8 pad_2ba9[3];
    f32 bgm_vol;
    f32 se_vol;
    f32 stream_vol;
    EnbGuestPtr32 bank_slots_data;
    s32 bank_slots_count;
    u8 bank_slots_owned;
    u8 pad_2bc1[3];
    s32 active_bgm_slot;
    s32 current_reverb_depth;
    s32 prev_reverb_depth;
    s32 target_reverb_depth;
    f32 reverb_fade_dur;
    f32 reverb_fade_elapsed;
    u32 pad_2bdc;
} EnbGuestEchoSoundSystem32;
ENB_STATIC_ASSERT(sizeof(EnbGuestEchoSoundSystem32) == 0x2BE0, "EnbGuestEchoSoundSystem32 size");
ENB_STATIC_ASSERT(offsetof(EnbGuestEchoSoundSystem32, stay_scene_name) == 0x26E0, "stay_scene_name");
ENB_STATIC_ASSERT(offsetof(EnbGuestEchoSoundSystem32, listener_sound_mode) == 0x2BA8, "listener_sound_mode");
ENB_STATIC_ASSERT(offsetof(EnbGuestEchoSoundSystem32, bank_slots_data) == 0x2BB8, "bank_slots_data");
ENB_STATIC_ASSERT(offsetof(EnbGuestEchoSoundSystem32, active_bgm_slot) == 0x2BC4, "active_bgm_slot");
ENB_STATIC_ASSERT(offsetof(EnbGuestEchoSoundSystem32, target_reverb_depth) == 0x2BD0, "target_reverb_depth");

typedef struct EnbGuestStayResHolder32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 owned_bufs_data;
    s32 owned_bufs_count;
    u8 owned_bufs_owned;
    u8 pad_0d[3];
    u8 tex_buf[0x30];
    u8 sub_40[0x30];
    u8 table_70[0x40];
    u8 sub_b0[0x0C];
    u8 buf_bc[0x10];
    EnbGuestPtr32 region_data;
    s32 region_count;
    u8 region_owned;
    u8 pad_d5[11];
} EnbGuestStayResHolder32;
ENB_STATIC_ASSERT(sizeof(EnbGuestStayResHolder32) == 0xE0, "EnbGuestStayResHolder32 size");
ENB_STATIC_ASSERT(offsetof(EnbGuestStayResHolder32, sub_40) == 0x40, "sub_40");
ENB_STATIC_ASSERT(offsetof(EnbGuestStayResHolder32, sub_b0) == 0xB0, "sub_b0");
ENB_STATIC_ASSERT(offsetof(EnbGuestStayResHolder32, buf_bc) == 0xBC, "buf_bc");
ENB_STATIC_ASSERT(offsetof(EnbGuestStayResHolder32, region_data) == 0xCC, "region_data");

typedef struct EnbGuestSceneStreamSlot32 {
    EnbGuestPtr32 vtable;
    u8 pad_04[0x08];
    u32 header_pkt_data;
    u32 header_pkt_size;
    u8 header_pkt_owned;
    u8 pad_15[0x17];
    u32 mesh_pkt_array_data;
    u32 mesh_pkt_array_count;
    u8 mesh_pkt_array_owned;
    u8 pad_35[3];
    u8 buf_38[0x10];
    u32 mesh_pkt_list_data;
    u32 mesh_pkt_list_count;
    u8 mesh_pkt_list_owned;
    u8 pad_51[7];
    u8 render_opts[0xAC];
    u8 stream_ready_flag;
    u8 pad_105[0x0B];
} EnbGuestSceneStreamSlot32;
ENB_STATIC_ASSERT(sizeof(EnbGuestSceneStreamSlot32) == 0x110, "EnbGuestSceneStreamSlot32 size");
ENB_STATIC_ASSERT(offsetof(EnbGuestSceneStreamSlot32, buf_38) == 0x38, "buf_38");
ENB_STATIC_ASSERT(offsetof(EnbGuestSceneStreamSlot32, render_opts) == 0x58, "render_opts");
ENB_STATIC_ASSERT(offsetof(EnbGuestSceneStreamSlot32, stream_ready_flag) == 0x104, "stream_ready_flag");

/* SwE c3 */
typedef struct EnbCamLayoutRawEntryGuest32 {
    u32 reserved_00;
    char name[32];
    u8 reserved_24[0x18];
    f32 scale_w;
    u8 reserved_40[0x30];
} EnbCamLayoutRawEntryGuest32;
ENB_STATIC_ASSERT(sizeof(EnbCamLayoutRawEntryGuest32) == 0x70, "EnbCamLayoutRawEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbCamLayoutRawEntryGuest32, scale_w) == 0x3C, "EnbCamLayoutRawEntryGuest32 scale_w");

typedef struct EnbCharaLayoutRawEntryGuest32 {
    u32 reserved_00;
    char name[32];
    u8 reserved_24[0x18];
    f32 scale_w;
    u8 reserved_40[0x10];
} EnbCharaLayoutRawEntryGuest32;
ENB_STATIC_ASSERT(sizeof(EnbCharaLayoutRawEntryGuest32) == 0x50, "EnbCharaLayoutRawEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbCharaLayoutRawEntryGuest32, scale_w) == 0x3C, "EnbCharaLayoutRawEntryGuest32 scale_w");

typedef struct EnbMapLayoutRawEntryGuest32 {
    u32 reserved_00;
    char map_name[16];
    char name[32];
    u8 reserved_34[0x18];
    f32 pos_w;
    u8 reserved_50[0x4C];
    f32 tail_w;
} EnbMapLayoutRawEntryGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMapLayoutRawEntryGuest32) == 0xA0, "EnbMapLayoutRawEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMapLayoutRawEntryGuest32, pos_w) == 0x4C, "EnbMapLayoutRawEntryGuest32 pos_w");
ENB_STATIC_ASSERT(offsetof(EnbMapLayoutRawEntryGuest32, tail_w) == 0x9C, "EnbMapLayoutRawEntryGuest32 tail_w");

typedef struct EnbMi2KeyframeGuest32 {
    u16 frame_time;
    u16 duration;
    s32 pos_val_idx;
    s32 pos_tan_in;
    s32 pos_tan_out;
    s32 rot_val_idx;
    s32 rot_tan_in;
    s32 rot_tan_out;
    s32 scale_val_idx;
} EnbMi2KeyframeGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMi2KeyframeGuest32) == 0x20, "EnbMi2KeyframeGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMi2KeyframeGuest32, scale_val_idx) == 0x1C, "EnbMi2KeyframeGuest32 scale_val_idx");

typedef struct EnbIniParserViewGuest32 {
    EnbGuestPtr32 vtable;
    s32 saved_pos_04;
    s32 line_num_08;
    char line_buf[0x100];
    u8 has_section_10c;
    u8 pad_10d[3];
    s32 sec_line_num_110;
    s32 sec_stream_pos_114;
    char section_name[0x100];
} EnbIniParserViewGuest32;
ENB_STATIC_ASSERT(sizeof(EnbIniParserViewGuest32) == 0x218, "EnbIniParserViewGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbIniParserViewGuest32, has_section_10c) == 0x10C, "EnbIniParserViewGuest32 has_section_10c");
ENB_STATIC_ASSERT(offsetof(EnbIniParserViewGuest32, section_name) == 0x118, "EnbIniParserViewGuest32 section_name");

typedef struct EnbGhostRenderGroupLayoutGuest32 {
    EnbGuestPtr32 vtable;
    u8 cursors[0x40];
    EnbGuestPtr32 hit_header;
    u8 archive_48[0x30];
    u8 sub_78[0x40];
    u8 slots_b8[0x30];
    u32 group_state;
    u8 vmd_ctrls[0x880];
    u32 pad_96c;
    u8 effect_970[0x298];
    u8 effect_c08[0x298];
} EnbGhostRenderGroupLayoutGuest32;
ENB_STATIC_ASSERT(sizeof(EnbGhostRenderGroupLayoutGuest32) == 0xEA0, "EnbGhostRenderGroupLayoutGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderGroupLayoutGuest32, group_state) == 0xE8, "EnbGhostRenderGroupLayoutGuest32 group_state");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderGroupLayoutGuest32, effect_970) == 0x970, "EnbGhostRenderGroupLayoutGuest32 effect_970");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderGroupLayoutGuest32, effect_c08) == 0xC08, "EnbGhostRenderGroupLayoutGuest32 effect_c08");

/* SwE c4 */
/* ---- Super-Wave E C4 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbFilterRectF32Guest32 {
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
} EnbFilterRectF32Guest32;

ENB_STATIC_ASSERT(sizeof(EnbFilterRectF32Guest32) == 0x10, "EnbFilterRectF32Guest32 size");
ENB_STATIC_ASSERT(offsetof(EnbFilterRectF32Guest32, y0) == 0x04, "EnbFilterRectF32Guest32.y0");
ENB_STATIC_ASSERT(offsetof(EnbFilterRectF32Guest32, x1) == 0x08, "EnbFilterRectF32Guest32.x1");
ENB_STATIC_ASSERT(offsetof(EnbFilterRectF32Guest32, y1) == 0x0C, "EnbFilterRectF32Guest32.y1");

typedef struct EnbDocSaveStageGuest32 {
    u8 reserved_00[0x08];
    s32 global_flag_a;
    s32 global_flag_b;
    u8 reserved_10[0x8C];
    EnbDocSavePoseSlot pose_slots[0x8C];
    EnbDocSaveCtrlSlot ctrl_slots[0xC8];
    EnbDocSavedEntityWork entity_works[0x3C];
    EnbDocSaveMemoSlot memo_slots[0x82];
    s16 short_flags_1154[0x82];
    s8 area_bytes_1258[0x3C];
    s8 tail_flags_1294[0x1B];
    EnbDocSaveItemPair item_pairs[0x0F];
    s8 item_flags_a[0x64];
    s8 item_flags_b[0x0F];
    s8 item_flags_c[0x28];
    s8 tail_flags_1368[0x1B];
    u8 pad_1383;
} EnbDocSaveStageGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDocSaveStageGuest32) == 0x1384, "EnbDocSaveStageGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, global_flag_a) == 0x0008, "stage.global_flag_a");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, pose_slots) == 0x009C, "stage.pose_slots");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, ctrl_slots) == 0x072C, "stage.ctrl_slots");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, entity_works) == 0x0D6C, "stage.entity_works");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, memo_slots) == 0x0F4C, "stage.memo_slots");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, short_flags_1154) == 0x1154, "stage.short_flags_1154");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, area_bytes_1258) == 0x1258, "stage.area_bytes_1258");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, tail_flags_1294) == 0x1294, "stage.tail_flags_1294");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, item_pairs) == 0x12AF, "stage.item_pairs");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, item_flags_a) == 0x12CD, "stage.item_flags_a");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, item_flags_b) == 0x1331, "stage.item_flags_b");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, item_flags_c) == 0x1340, "stage.item_flags_c");
ENB_STATIC_ASSERT(offsetof(EnbDocSaveStageGuest32, tail_flags_1368) == 0x1368, "stage.tail_flags_1368");

typedef struct EnbEventScriptEntryGuest32 {
    char script_name[32];
    s32 ctrl_id;
    u8 category;
    u8 pad_25[3];
} EnbEventScriptEntryGuest32;

ENB_STATIC_ASSERT(sizeof(EnbEventScriptEntryGuest32) == 0x28, "EnbEventScriptEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptEntryGuest32, ctrl_id) == 0x20, "script_entry.ctrl_id");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptEntryGuest32, category) == 0x24, "script_entry.category");

typedef struct EnbEventFogLinkEntryGuest32 {
    char map_tag[16];
    s32 fog_level;
} EnbEventFogLinkEntryGuest32;

ENB_STATIC_ASSERT(sizeof(EnbEventFogLinkEntryGuest32) == 0x14, "EnbEventFogLinkEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbEventFogLinkEntryGuest32, fog_level) == 0x10, "fog_link.fog_level");

typedef struct EnbScreenFilterStateGuest32 {
    EnbGuestPtr32 vtable_mi;
    EnbGuestPtr32 vtable_draw;
    u8 fade_mode;
    u8 pad_09[3];
    s32 active_flags;
    EnbRect4i draw_rect;
    u64 clear_color_reg;
    s32 clear_alpha;
    f32 reserved_2c;
    EnbScreenClearLayer clear_layers[24];
    EnbScreenTexLayer tex_layers[32];
    EnbScreenScanLayer scan_layers[5];
    s32 env_params_a[4];
    EnbScreenFilterConfig config;
    EnbGuestPtr32 noise_param_ptr;
    f32 falloff_a[32];
    f32 falloff_b[25];
    u8 pad_a84[0x124];
    f32 scan_profile[65];
    u8 reserved_cac[0x3C];
} EnbScreenFilterStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbScreenFilterStateGuest32) == 0xCE8, "EnbScreenFilterStateGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, clear_layers) == 0x030, "filter.clear_layers");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, tex_layers) == 0x330, "filter.tex_layers");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, scan_layers) == 0x830, "filter.scan_layers");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, env_params_a) == 0x8BC, "filter.env_params_a");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, config) == 0x8CC, "filter.config");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, noise_param_ptr) == 0x99C, "filter.noise_param_ptr");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, falloff_a) == 0x9A0, "filter.falloff_a");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, falloff_b) == 0xA20, "filter.falloff_b");
ENB_STATIC_ASSERT(offsetof(EnbScreenFilterStateGuest32, scan_profile) == 0xBA8, "filter.scan_profile");

typedef struct EnbScreenNoiseLayerGuest32 {
    EnbGuestPtr32 tex_obj;
    u32 prng_seed;
    u8 mode;
    u8 pad_09[3];
    s32 reserved_0c;
    f32 alpha_scale;
    s32 step_counter;
    f32 fade_val;
} EnbScreenNoiseLayerGuest32;

ENB_STATIC_ASSERT(sizeof(EnbScreenNoiseLayerGuest32) == 0x1C, "EnbScreenNoiseLayerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbScreenNoiseLayerGuest32, prng_seed) == 0x04, "noise.prng_seed");
ENB_STATIC_ASSERT(offsetof(EnbScreenNoiseLayerGuest32, mode) == 0x08, "noise.mode");
ENB_STATIC_ASSERT(offsetof(EnbScreenNoiseLayerGuest32, alpha_scale) == 0x10, "noise.alpha_scale");
ENB_STATIC_ASSERT(offsetof(EnbScreenNoiseLayerGuest32, step_counter) == 0x14, "noise.step_counter");
ENB_STATIC_ASSERT(offsetof(EnbScreenNoiseLayerGuest32, fade_val) == 0x18, "noise.fade_val");


/* Super-Wave F 32-Bit PS2 Guest Layouts */

/* SwF c1 */
/* ---- Super-Wave F C1 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbGhostCamViewFilterGuest32 {
    EnbGuestPtr32 filter_state;
    s32 active_flag;
    u8 phase;
    u8 pad_09[3];
    f32 max_weight;
    f32 cur_weight;
    f32 elapsed;
    f32 duration;
} EnbGhostCamViewFilterGuest32;

ENB_STATIC_ASSERT(offsetof(EnbGhostCamViewFilterGuest32, phase) == 0x08, "EnbGhostCamViewFilterGuest32.phase");
ENB_STATIC_ASSERT(offsetof(EnbGhostCamViewFilterGuest32, duration) == 0x18, "EnbGhostCamViewFilterGuest32.duration");

typedef struct EnbColorLerpStateGuest32 {
    EnbGuestPtr32 vtable;
    f32 elapsed;
    f32 duration;
    u32 cur_rgba;
    u32 target_rgba;
    f32 extra_val;
    u8 ease_mode;
    u8 pad_19[3];
} EnbColorLerpStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbColorLerpStateGuest32) == 0x1C, "EnbColorLerpStateGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbColorLerpStateGuest32, ease_mode) == 0x18, "EnbColorLerpStateGuest32.ease_mode");

typedef struct EnbGhostBlurStateGuest32 {
    EnbGuestPtr32 vtable_mi;
    EnbGuestPtr32 vtable_draw;
    f32 remaining;
    f32 duration;
    s32 start_a;
    s32 start_b;
    s32 target_a;
    s32 target_b;
    s32 cur_a;
    s32 cur_b;
    u8 blur_enable_a;
    u8 blur_enable_b;
    u8 pad_2a[2];
} EnbGhostBlurStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostBlurStateGuest32) == 0x2C, "EnbGhostBlurStateGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostBlurStateGuest32, cur_a) == 0x20, "EnbGhostBlurStateGuest32.cur_a");
ENB_STATIC_ASSERT(offsetof(EnbGhostBlurStateGuest32, blur_enable_b) == 0x29, "EnbGhostBlurStateGuest32.blur_enable_b");

typedef struct EnbGhostFeedbackPassGuest32 {
    EnbGuestPtr32 vtable;
    f32 elapsed;
    f32 duration;
    u8 reserved_0c[0x0C];
    u8 show_vram_flag;
    u8 pad_19[3];
    s32 alpha_override;
} EnbGhostFeedbackPassGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostFeedbackPassGuest32) == 0x20, "EnbGhostFeedbackPassGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostFeedbackPassGuest32, alpha_override) == 0x1C, "EnbGhostFeedbackPassGuest32.alpha_override");

typedef struct EnbGhostTintOverlayStateGuest32 {
    EnbGuestPtr32 vtable_mi;
    EnbGuestPtr32 vtable_draw;
    s32 enabled_flag;
    u8 env_mode;
    u8 pad_0d[0x43];
    f32 cur_wave_a;
    u32 reserved_54;
    s32 rand_seed_idx;
    s32 rand_range;
    u8 reserved_60[0x28];
    s32 env_copy[48];
    s32 step_count;
    f32 blur_f0;
    f32 blur_f1;
    s32 blend_alpha;
    f32 cur_wave_b;
    s32 tail_5c;
    f32 phase_accum;
    u32 tail_64;
} EnbGhostTintOverlayStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostTintOverlayStateGuest32) == 0x168, "EnbGhostTintOverlayStateGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostTintOverlayStateGuest32, env_copy) == 0x088, "EnbGhostTintOverlayStateGuest32.env_copy");
ENB_STATIC_ASSERT(offsetof(EnbGhostTintOverlayStateGuest32, phase_accum) == 0x160, "EnbGhostTintOverlayStateGuest32.phase_accum");

typedef struct EnbVmdPrimBoxGuest32 {
    s16 origin_xyz[3];
    u16 pad_06;
    s16 min_xyz[3];
    s16 max_xyz[3];
} EnbVmdPrimBoxGuest32;

ENB_STATIC_ASSERT(sizeof(EnbVmdPrimBoxGuest32) == 0x14, "EnbVmdPrimBoxGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbVmdPrimBoxGuest32, min_xyz) == 0x08, "EnbVmdPrimBoxGuest32.min_xyz");
ENB_STATIC_ASSERT(offsetof(EnbVmdPrimBoxGuest32, max_xyz) == 0x0E, "EnbVmdPrimBoxGuest32.max_xyz");

/* SwF c2 */
/* ---- Super-Wave F C2 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbMemTrackerEntryGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 block;
    uint32_t size;
    uint32_t serial;
    char tag[32];
    EnbGuestPtr32 panel;
    EnbGuestPtr32 menu_item;
} EnbMemTrackerEntryGuest32;

ENB_STATIC_ASSERT(sizeof(EnbMemTrackerEntryGuest32) == 0x38, "EnbMemTrackerEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerEntryGuest32, block) == 0x04, "entry.block");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerEntryGuest32, tag) == 0x10, "entry.tag");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerEntryGuest32, panel) == 0x30, "entry.panel");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerEntryGuest32, menu_item) == 0x34, "entry.menu_item");

typedef struct EnbMemTrackerGuest32 {
    EnbGuestPtr32 vtable;
    char label[16];
    EnbGuestPtr32 arena;
    uint8_t heap_ids[0x1C];
    uint8_t folder_items[0x1C];
    EnbGuestPtr32 blocks;
    int32_t block_count;
    uint8_t blocks_owned;
    uint8_t pad_59[3];
    EnbGuestPtr32 panels_ptr;
    uint8_t reserved_60[0x100];
    uint8_t panels[0x1C];
    uint32_t reserved_17c;
    uint32_t next_serial;
} EnbMemTrackerGuest32;

ENB_STATIC_ASSERT(sizeof(EnbMemTrackerGuest32) == 0x184, "EnbMemTrackerGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerGuest32, arena) == 0x14, "tracker.arena");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerGuest32, heap_ids) == 0x18, "tracker.heap_ids");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerGuest32, folder_items) == 0x34, "tracker.folder_items");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerGuest32, blocks) == 0x50, "tracker.blocks");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerGuest32, panels_ptr) == 0x5C, "tracker.panels_ptr");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerGuest32, panels) == 0x160, "tracker.panels");
ENB_STATIC_ASSERT(offsetof(EnbMemTrackerGuest32, next_serial) == 0x180, "tracker.next_serial");

typedef struct EnbGhostObjGroupGuest32 {
    uint8_t reserved_00[0x18];
    EnbGuestPtr32 targets_vtable;
    EnbGuestPtr32 targets_items;
    int32_t targets_count;
    int32_t targets_capacity;
    EnbGuestPtr32 storage_items;
    int32_t storage_capacity;
    uint8_t storage_owned;
    uint8_t pad_31[3];
} EnbGhostObjGroupGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostObjGroupGuest32) == 0x34, "EnbGhostObjGroupGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostObjGroupGuest32, targets_count) == 0x20, "group.targets_count");
ENB_STATIC_ASSERT(offsetof(EnbGhostObjGroupGuest32, storage_items) == 0x28, "group.storage_items");

typedef struct EnbSceneObjCmdOpGuest32 {
    int32_t op_or_end;
    int32_t arg_04;
    uint16_t mode;
    uint16_t action;
    uint32_t reserved_0c;
} EnbSceneObjCmdOpGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSceneObjCmdOpGuest32) == 0x10, "EnbSceneObjCmdOpGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjCmdOpGuest32, mode) == 0x08, "cmd.mode");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjCmdOpGuest32, action) == 0x0A, "cmd.action");

typedef struct EnbSceneObjStateDescGuest32 {
    int32_t state_id;
    int32_t filter_off;
    int32_t msg_table_off;
    uint32_t reserved_0c[5];
} EnbSceneObjStateDescGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSceneObjStateDescGuest32) == 0x20, "EnbSceneObjStateDescGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjStateDescGuest32, filter_off) == 0x04, "desc.filter_off");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjStateDescGuest32, msg_table_off) == 0x08, "desc.msg_table_off");

typedef struct EnbSceneObjJudgeGuest32 {
    uint8_t flags_00;
    uint8_t pad_01[3];
    int32_t owner_id;
    int32_t cur_state;
    int32_t prev_state;
    EnbGuestPtr32 script_base;
    EnbGuestPtr32 active_entry;
    uint8_t filter_slot[0x58];
    uint8_t bind_slot[0x58];
    EnbGuestPtr32 handler;
    EnbGuestPtr32 msg_ranges;
} EnbSceneObjJudgeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSceneObjJudgeGuest32) == 0xD0, "EnbSceneObjJudgeGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjJudgeGuest32, owner_id) == 0x04, "judge.owner_id");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjJudgeGuest32, script_base) == 0x10, "judge.script_base");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjJudgeGuest32, active_entry) == 0x14, "judge.active_entry");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjJudgeGuest32, handler) == 0xC8, "judge.handler");
ENB_STATIC_ASSERT(offsetof(EnbSceneObjJudgeGuest32, msg_ranges) == 0xCC, "judge.msg_ranges");

/* SwF c3 */
/* ---- Super-Wave F C3 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbFileBindEntryGuest32 {
    char path[0x20];
    u32 offset;
    u32 size;
} EnbFileBindEntryGuest32;

ENB_STATIC_ASSERT(sizeof(EnbFileBindEntryGuest32) == 0x28, "EnbFileBindEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbFileBindEntryGuest32, offset) == 0x20, "EnbFileBindEntryGuest32.offset");
ENB_STATIC_ASSERT(offsetof(EnbFileBindEntryGuest32, size) == 0x24, "EnbFileBindEntryGuest32.size");

typedef struct EnbFileBindHeaderGuest32 {
    u32 magic;
    s32 entry_count;
    EnbGuestPtr32 entries;
    EnbGuestPtr32 data_base;
} EnbFileBindHeaderGuest32;

ENB_STATIC_ASSERT(sizeof(EnbFileBindHeaderGuest32) == 0x10, "EnbFileBindHeaderGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbFileBindHeaderGuest32, entries) == 0x08, "EnbFileBindHeaderGuest32.entries");
ENB_STATIC_ASSERT(offsetof(EnbFileBindHeaderGuest32, data_base) == 0x0C, "EnbFileBindHeaderGuest32.data_base");

typedef struct EnbGhostTargetNodeGuest32 {
    EnbGuestPtr32 vtable;
    u32 reserved_04[3];
    EnbVec4f color;
    EnbVec4f pos;
    EnbGuestPtr32 desc;
    u8 state_mode;
    u8 pad_35[3];
    f32 timer_38;
    f32 duration_3c;
    f32 pulse_phase;
    f32 active_range;
    f32 aux_48;
    f32 aux_4c;
} EnbGhostTargetNodeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostTargetNodeGuest32) == 0x50, "EnbGhostTargetNodeGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostTargetNodeGuest32, color) == 0x10, "EnbGhostTargetNodeGuest32.color");
ENB_STATIC_ASSERT(offsetof(EnbGhostTargetNodeGuest32, pos) == 0x20, "EnbGhostTargetNodeGuest32.pos");
ENB_STATIC_ASSERT(offsetof(EnbGhostTargetNodeGuest32, desc) == 0x30, "EnbGhostTargetNodeGuest32.desc");
ENB_STATIC_ASSERT(offsetof(EnbGhostTargetNodeGuest32, state_mode) == 0x34, "EnbGhostTargetNodeGuest32.state_mode");
ENB_STATIC_ASSERT(offsetof(EnbGhostTargetNodeGuest32, timer_38) == 0x38, "EnbGhostTargetNodeGuest32.timer_38");
ENB_STATIC_ASSERT(offsetof(EnbGhostTargetNodeGuest32, aux_4c) == 0x4C, "EnbGhostTargetNodeGuest32.aux_4c");

typedef struct EnbShadowLightSlotGuest32 {
    EnbGuestPtr32 vtable;
    f32 dist;
    u32 flags_08;
    u32 flags_0c;
    EnbVec4f dir_vec;
    EnbVec4f diffuse_color;
    EnbVec4f specular_color;
    EnbGuestPtr32 target_node;
    u32 reserved_44[3];
} EnbShadowLightSlotGuest32;

ENB_STATIC_ASSERT(sizeof(EnbShadowLightSlotGuest32) == 0x50, "EnbShadowLightSlotGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbShadowLightSlotGuest32, target_node) == 0x40, "EnbShadowLightSlotGuest32.target_node");

typedef struct EnbDrawTargetPoolGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 slots[128];
    EnbGuestPtr32 active_slots[128];
    s32 active_count;
    u32 reserved_408;
    u32 reserved_40c;
    EnbSpanFrustumState frustums[2];
    u8 pool_initialized;
    u8 frustum_dirty_a;
    u8 frustum_dirty_b;
    u8 reserved_7b3[0x4D];
    EnbGuestPtr32 alloc_list_800;
    u8 reserved_804[0x0C];
} EnbDrawTargetPoolGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDrawTargetPoolGuest32) == 0x810, "EnbDrawTargetPoolGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDrawTargetPoolGuest32, active_slots) == 0x204, "EnbDrawTargetPoolGuest32.active_slots");
ENB_STATIC_ASSERT(offsetof(EnbDrawTargetPoolGuest32, frustums) == 0x410, "EnbDrawTargetPoolGuest32.frustums");
ENB_STATIC_ASSERT(offsetof(EnbDrawTargetPoolGuest32, frustum_dirty_a) == 0x7B1, "EnbDrawTargetPoolGuest32.frustum_dirty_a");
ENB_STATIC_ASSERT(offsetof(EnbDrawTargetPoolGuest32, frustum_dirty_b) == 0x7B2, "EnbDrawTargetPoolGuest32.frustum_dirty_b");
ENB_STATIC_ASSERT(offsetof(EnbDrawTargetPoolGuest32, alloc_list_800) == 0x800, "EnbDrawTargetPoolGuest32.alloc_list_800");

typedef struct EnbGhostRenderNodeGuest32 {
    EnbGuestPtr32 vtable;
    u8 reserved_004[0x0C];
    EnbGuestPtr32 sub_vtable;
    s32 sub14_head;
    u8 reserved_018[0x0C];
    s32 sub_slot_a_24;
    s32 sub_slot_b_28;
    u8 reserved_02c[0x0C];
    f32 sub_scale_38;
    u8 reserved_03c[0x8C];
    u8 alt_env_flag_c8;
    u8 reserved_0c9[0x267];
    EnbGuestPtr32 model_ptr_330;
    s32 sub_pass_mode;
    s32 sub_pass_state;
    f32 param_f_33c;
    f32 param_f_340;
    f32 param_f_344;
    f32 param_f_348;
    f32 param_f_34c;
    EnbRect4i tex_rect_350;
    EnbRect4i disp_rect_360;
    s32 tex_z_370;
    u8 sub_pass_374[0x5C];
    s32 span_3d0;
    f32 span_base_3d4;
    s32 span_3d8;
    s32 span_3dc;
    s32 span_count_a_3e0;
    s32 span_count_b_3e4;
    f32 span_alpha_scale_3e8;
    f32 span_step_3ec;
    u8 reserved_3f0[0x20];
    EnbVec4f color_410;
    u8 reserved_420[0x44];
    f32 scale_464;
    EnbGuestPtr32 world_mat_468;
    EnbGuestPtr32 fog_state_46c;
} EnbGhostRenderNodeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostRenderNodeGuest32) == 0x470, "EnbGhostRenderNodeGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderNodeGuest32, alt_env_flag_c8) == 0xC8, "EnbGhostRenderNodeGuest32.alt_env_flag_c8");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderNodeGuest32, model_ptr_330) == 0x330, "EnbGhostRenderNodeGuest32.model_ptr_330");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderNodeGuest32, tex_rect_350) == 0x350, "EnbGhostRenderNodeGuest32.tex_rect_350");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderNodeGuest32, disp_rect_360) == 0x360, "EnbGhostRenderNodeGuest32.disp_rect_360");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderNodeGuest32, color_410) == 0x410, "EnbGhostRenderNodeGuest32.color_410");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderNodeGuest32, scale_464) == 0x464, "EnbGhostRenderNodeGuest32.scale_464");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderNodeGuest32, world_mat_468) == 0x468, "EnbGhostRenderNodeGuest32.world_mat_468");

typedef struct EnbGhostVmdEnvelopeGuest32 {
    u8 reserved_00[0x08];
    s32 preset_id;
    u8 reserved_0c[0x44];
    EnbGhostVmdPresetKey out_key;
    f32 time_70;
    f32 init_val_74;
    f32 time_78;
    u8 state_7c;
    u8 pad_7d[3];
} EnbGhostVmdEnvelopeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostVmdEnvelopeGuest32) == 0x80, "EnbGhostVmdEnvelopeGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdEnvelopeGuest32, out_key) == 0x50, "EnbGhostVmdEnvelopeGuest32.out_key");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdEnvelopeGuest32, state_7c) == 0x7C, "EnbGhostVmdEnvelopeGuest32.state_7c");

typedef struct EnbGhostVmdInterpGuest32 {
    u8 mode_00;
    u8 pad_01[3];
    s32 phase_flag_04;
    f32 cur_val_08;
    f32 a_start_0c;
    f32 a_end_10;
    f32 cur_val_14;
    f32 b_start_18;
    f32 b_end_1c;
    f32 interp_t_20;
    f32 interp_dur_24;
    EnbGhostVmdVecKey keys[6];
    s32 toggle_idx_88;
} EnbGhostVmdInterpGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostVmdInterpGuest32) == 0x8C, "EnbGhostVmdInterpGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdInterpGuest32, keys) == 0x28, "EnbGhostVmdInterpGuest32.keys");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdInterpGuest32, toggle_idx_88) == 0x88, "EnbGhostVmdInterpGuest32.toggle_idx_88");

typedef struct EnbGhostQuadBlitCmdGuest32 {
    s32 tex_w_or_page;
    s32 tex_h_or_psm;
    s32 mode_08;
    s32 pad_0c;
    u64 tex0_10;
    u64 reg_60_18;
    u64 test_reg_20;
    u64 alpha_reg_28;
    u64 reserved_30;
    u8 has_clut_flag;
    u8 pad_39[3];
    u32 rgba_3c;
    s32 z_40;
    EnbPoint2iGuest32 v0_pos_44;
    EnbPoint2iGuest32 v1_pos_4c;
    EnbPoint2iGuest32 uv0_54;
    EnbPoint2iGuest32 uv1_5c;
    EnbPoint2iGuest32 clip0_64;
    EnbPoint2iGuest32 clip1_6c;
} EnbGhostQuadBlitCmdGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostQuadBlitCmdGuest32) == 0x78, "EnbGhostQuadBlitCmdGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostQuadBlitCmdGuest32, rgba_3c) == 0x3C, "EnbGhostQuadBlitCmdGuest32.rgba_3c");
ENB_STATIC_ASSERT(offsetof(EnbGhostQuadBlitCmdGuest32, v0_pos_44) == 0x44, "EnbGhostQuadBlitCmdGuest32.v0_pos_44");
ENB_STATIC_ASSERT(offsetof(EnbGhostQuadBlitCmdGuest32, clip1_6c) == 0x6C, "EnbGhostQuadBlitCmdGuest32.clip1_6c");

/* SwF c4 */
/* ---- Super-Wave F C4 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbDebugRectAccumGuest32 {
    EnbRect4i rect;
    u8 init_pending;
    u8 pad_11[3];
} EnbDebugRectAccumGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDebugRectAccumGuest32) == 0x14, "EnbDebugRectAccumGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDebugRectAccumGuest32, init_pending) == 0x10, "rect_accum.init_pending");

typedef struct EnbDebugGsScissorPanelGuest32 {
    EnbGuestPtr32 vtable;
    u8 reserved_04[0x478];
    s32 x;
    s32 y;
    s32 width;
    s32 height;
} EnbDebugGsScissorPanelGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDebugGsScissorPanelGuest32) == 0x48C, "EnbDebugGsScissorPanelGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsScissorPanelGuest32, x) == 0x47C, "scissor.x");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsScissorPanelGuest32, y) == 0x480, "scissor.y");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsScissorPanelGuest32, width) == 0x484, "scissor.width");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsScissorPanelGuest32, height) == 0x488, "scissor.height");

typedef struct EnbHitProbeObjGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    EnbGuestPtr32 span_ctrl;
    EnbGuestPtr32 hit_data;
} EnbHitProbeObjGuest32;

ENB_STATIC_ASSERT(sizeof(EnbHitProbeObjGuest32) == 0x10, "EnbHitProbeObjGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbHitProbeObjGuest32, span_ctrl) == 0x08, "probe.span_ctrl");
ENB_STATIC_ASSERT(offsetof(EnbHitProbeObjGuest32, hit_data) == 0x0C, "probe.hit_data");

typedef struct EnbGhostRenderHookViewGuest32 {
    EnbGuestPtr32 vtable;
    EnbGuestPtr32 sub_vtable;
    EnbGuestPtr32 pos_ref;
    f32 radius;
    f32 half_height;
} EnbGhostRenderHookViewGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostRenderHookViewGuest32) == 0x14, "EnbGhostRenderHookViewGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderHookViewGuest32, pos_ref) == 0x08, "ghost_hook.pos_ref");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderHookViewGuest32, radius) == 0x0C, "ghost_hook.radius");
ENB_STATIC_ASSERT(offsetof(EnbGhostRenderHookViewGuest32, half_height) == 0x10, "ghost_hook.half_height");

typedef struct EnbEventScriptVmGuest32 {
    u32 state_tag;
    EnbGuestPtr32 code_base;
    EnbGuestPtr32 pc;
    u32 stack_head_ptr;
    EnbGuestPtr32 stack_base;
    EnbGuestPtr32 stack_sp;
    u8 reserved_18[0x20];
    u32 wait_active;
    u32 wait_ticks;
    f32 wait_elapsed;
    u32 pad_wait_slot;
    u32 reserved_48;
    f32 wait_timers[4];
} EnbEventScriptVmGuest32;

ENB_STATIC_ASSERT(sizeof(EnbEventScriptVmGuest32) == 0x5C, "EnbEventScriptVmGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptVmGuest32, pc) == 0x08, "vm.pc");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptVmGuest32, stack_base) == 0x10, "vm.stack_base");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptVmGuest32, stack_sp) == 0x14, "vm.stack_sp");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptVmGuest32, wait_active) == 0x38, "vm.wait_active");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptVmGuest32, wait_elapsed) == 0x40, "vm.wait_elapsed");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptVmGuest32, pad_wait_slot) == 0x44, "vm.pad_wait_slot");
ENB_STATIC_ASSERT(offsetof(EnbEventScriptVmGuest32, wait_timers) == 0x4C, "vm.wait_timers");

typedef struct EnbParticleWorkSlotGuest32 {
    u32 base_ptr;
    u32 write_ptr;
    u32 end_ptr;
    u32 state_flag;
} EnbParticleWorkSlotGuest32;

ENB_STATIC_ASSERT(sizeof(EnbParticleWorkSlotGuest32) == 0x10, "EnbParticleWorkSlotGuest32 size");

typedef struct EnbDrawPacketBufferGuest32 {
    EnbGuestPtr32 base_ptr;
    EnbGuestPtr32 write_ptr;
    EnbGuestPtr32 end_ptr;
    u32 reserved_0c;
    EnbGuestPtr32 mem_vtable;
    EnbGuestPtr32 mem_data;
    u32 mem_size;
    u8 mem_owned;
    u8 mem_pad[3];
} EnbDrawPacketBufferGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDrawPacketBufferGuest32) == 0x20, "EnbDrawPacketBufferGuest32 size");

typedef struct EnbParticleMgrGuest32 {
    EnbGuestPtr32 vtable;
    EnbDrawPacketBufferGuest32 packet_bufs[2];
    u32 active_buf_idx;
    u8 state_48[0x0C];
    u32 reserved_54;
    EnbParticleWorkSlotGuest32 nodes_a[40];
    u32 reserved_2d8;
    EnbParticleWorkSlotGuest32 nodes_b[4];
    u32 active_count_31c;
    EnbGuestPtr32 scratch_buf_a;
    EnbGuestPtr32 scratch_buf_b;
    EnbGuestPtr32 dma_pairs;
    u32 active_dma_idx;
    EnbGuestPtr32 pool_a_vt;
    EnbGuestPtr32 pool_a_data;
    u32 pool_a_size;
    u8 pool_a_owned;
    u8 pool_a_pad[3];
    EnbGuestPtr32 pool_b_vt;
    EnbGuestPtr32 pool_b_data;
    u32 pool_b_size;
    u8 pool_b_owned;
    u8 pool_b_pad[3];
    EnbGuestPtr32 pool_mem_a;
    EnbGuestPtr32 pool_mem_b;
    u32 reserved_358;
    u8 rendered_flag;
    u8 pad_35d[3];
    u32 active_slots[40];
    EnbGuestPtr32 passes[3];
    u8 debug_wireframe;
    u8 debug_enabled;
    u8 channel_enabled[40];
    u8 pad_436[2];
} EnbParticleMgrGuest32;

ENB_STATIC_ASSERT(sizeof(EnbParticleMgrGuest32) == 0x438, "EnbParticleMgrGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, active_buf_idx) == 0x44, "mgr.active_buf_idx");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, nodes_b) == 0x2DC, "mgr.nodes_b");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, active_count_31c) == 0x31C, "mgr.active_count_31c");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, dma_pairs) == 0x328, "mgr.dma_pairs");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, active_dma_idx) == 0x32C, "mgr.active_dma_idx");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, pool_mem_a) == 0x350, "mgr.pool_mem_a");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, rendered_flag) == 0x35C, "mgr.rendered_flag");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, active_slots) == 0x360, "mgr.active_slots");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, passes) == 0x400, "mgr.passes");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, debug_wireframe) == 0x40C, "mgr.debug_wireframe");
ENB_STATIC_ASSERT(offsetof(EnbParticleMgrGuest32, channel_enabled) == 0x40E, "mgr.channel_enabled");

typedef struct EnbParticleEmitterGuest32 {
    u8 reserved_00[0x10];
    EnbVec4f vec_10;
    EnbVec4f vec_20;
    u8 reserved_30[0x10];
    EnbVec4f vec_40;
    u32 flag_3c_clear;
    u8 reserved_54[0x08];
    u32 slot_life_bits;
    u8 reserved_60[0x1C];
    u32 emit_counter;
    EnbGuestPtr32 block;
    u32 reserved_84;
    s32 active_count_88;
    s32 active_count_8c;
    u8 reserved_90[0x02];
    u8 dirty_flag_a;
    u8 dirty_flag_b;
    u8 reserved_94[0x0C];
    u32 dma_scale_bits;
    EnbDrawPacketBufferGuest32 packet_bufs[2];
    u32 active_buf_idx;
    u8 reserved_e8[0x30];
    EnbGuestPtr32 slot_table;
    s32 slot_idx;
} EnbParticleEmitterGuest32;

ENB_STATIC_ASSERT(sizeof(EnbParticleEmitterGuest32) == 0x120, "EnbParticleEmitterGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbParticleEmitterGuest32, emit_counter) == 0x7C, "emitter.emit_counter");
ENB_STATIC_ASSERT(offsetof(EnbParticleEmitterGuest32, active_count_8c) == 0x8C, "emitter.active_count_8c");
ENB_STATIC_ASSERT(offsetof(EnbParticleEmitterGuest32, dirty_flag_a) == 0x92, "emitter.dirty_flag_a");
ENB_STATIC_ASSERT(offsetof(EnbParticleEmitterGuest32, packet_bufs) == 0xA4, "emitter.packet_bufs");
ENB_STATIC_ASSERT(offsetof(EnbParticleEmitterGuest32, active_buf_idx) == 0xE4, "emitter.active_buf_idx");
ENB_STATIC_ASSERT(offsetof(EnbParticleEmitterGuest32, slot_table) == 0x118, "emitter.slot_table");

typedef struct EnbParticleChunkGuest32 {
    EnbGuestPtr32 data_a;
    EnbGuestPtr32 data_b;
    u32 cap_08;
    EnbGuestPtr32 next;
    EnbVec4f vec_10;
    u32 phase_20;
    u32 count;
    u8 bit_idx;
    u8 pad_29[3];
    EnbGuestPtr32 emitter_desc;
} EnbParticleChunkGuest32;

ENB_STATIC_ASSERT(sizeof(EnbParticleChunkGuest32) == 0x30, "EnbParticleChunkGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbParticleChunkGuest32, phase_20) == 0x20, "chunk.phase_20");
ENB_STATIC_ASSERT(offsetof(EnbParticleChunkGuest32, count) == 0x24, "chunk.count");
ENB_STATIC_ASSERT(offsetof(EnbParticleChunkGuest32, emitter_desc) == 0x2C, "chunk.emitter_desc");


/* Super-Wave G 32-Bit PS2 Guest Layouts */

/* SwG c1 */
/* SwG c1 */
/* ---- Super-Wave G C1 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbGhostVmdSlotSubGuest32 {
    EnbGuestPtr32 vtable;      /* +0x00 */
    EnbGuestPtr32 owner;       /* +0x04 */
} EnbGhostVmdSlotSubGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostVmdSlotSubGuest32) == 0x08u, "EnbGhostVmdSlotSubGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdSlotSubGuest32, owner) == 0x04u, "slot_sub.owner");

typedef struct EnbGhostVmdFilterSubGuest32 {
    EnbGuestPtr32 vtable;      /* +0x00 */
    uint32_t reserved_04;      /* +0x04 */
    uint32_t reserved_08;      /* +0x08 */
    EnbGuestPtr32 owner;       /* +0x0C */
    float fade_bounds[4];      /* +0x10 */
} EnbGhostVmdFilterSubGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostVmdFilterSubGuest32) == 0x20u, "EnbGhostVmdFilterSubGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdFilterSubGuest32, fade_bounds) == 0x10u, "filter_sub.fade_bounds");

typedef struct EnbGhostVmdRigSubGuest32 {
    EnbGuestPtr32 vtable;      /* +0x00 */
    uint8_t reserved_04[0x28]; /* +0x04 */
    float rig_scale;           /* +0x2C */
} EnbGhostVmdRigSubGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostVmdRigSubGuest32) == 0x30u, "EnbGhostVmdRigSubGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdRigSubGuest32, rig_scale) == 0x2Cu, "rig_sub.rig_scale");

typedef struct EnbVmdHitLightEntryGuest32 {
    uint8_t reserved_00[0x10]; /* +0x00 */
    float dir[3];              /* +0x10 */
    uint32_t reserved_1c;      /* +0x1C */
    float diffuse_color[3];    /* +0x20 */
    uint32_t reserved_2c;      /* +0x2C */
    float spec_color[3];       /* +0x30 */
} EnbVmdHitLightEntryGuest32;

ENB_STATIC_ASSERT(sizeof(EnbVmdHitLightEntryGuest32) == 0x3Cu, "EnbVmdHitLightEntryGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbVmdHitLightEntryGuest32, diffuse_color) == 0x20u, "hit_light.diffuse");
ENB_STATIC_ASSERT(offsetof(EnbVmdHitLightEntryGuest32, spec_color) == 0x30u, "hit_light.spec");

typedef struct EnbVmdHitLightSourceGuest32 {
    uint8_t reserved_00[0x8C]; /* +0x00 */
    float rot_x;               /* +0x8C */
    float rot_y;               /* +0x90 */
    float ambient_spec[3];     /* +0x94 */
} EnbVmdHitLightSourceGuest32;

ENB_STATIC_ASSERT(sizeof(EnbVmdHitLightSourceGuest32) == 0xA0u, "EnbVmdHitLightSourceGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbVmdHitLightSourceGuest32, rot_x) == 0x8Cu, "light_src.rot_x");
ENB_STATIC_ASSERT(offsetof(EnbVmdHitLightSourceGuest32, ambient_spec) == 0x94u, "light_src.ambient_spec");

/* SwG c2 */
/* SwG c2 */
/* ---- Super-Wave G C2 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbDebugGsClampPanelGuest32 {
    EnbGuestPtr32 vtable;      /* +0x000 */
    uint8_t reserved_04[0x478];/* +0x004 */
    int8_t wms;                /* +0x47C */
    int8_t wmt;                /* +0x47D */
    int16_t minu;              /* +0x47E */
    int16_t maxu;              /* +0x480 */
    int16_t minv;              /* +0x482 */
    int16_t maxv;              /* +0x484 */
    uint8_t pad_486[2];        /* +0x486 */
} EnbDebugGsClampPanelGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDebugGsClampPanelGuest32) == 0x488u, "EnbDebugGsClampPanelGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsClampPanelGuest32, wms) == 0x47Cu, "clamp.wms");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsClampPanelGuest32, maxv) == 0x484u, "clamp.maxv");

typedef struct EnbDebugGsTestPanelGuest32 {
    EnbGuestPtr32 vtable;      /* +0x000 */
    uint8_t reserved_04[0x478];/* +0x004 */
    int8_t ate;                /* +0x47C */
    int8_t atst;               /* +0x47D */
    uint8_t aref;              /* +0x47E */
    int8_t afail;              /* +0x47F */
    int8_t date;               /* +0x480 */
    int8_t datm;               /* +0x481 */
    int8_t zte;                /* +0x482 */
    int8_t ztst;               /* +0x483 */
} EnbDebugGsTestPanelGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDebugGsTestPanelGuest32) == 0x484u, "EnbDebugGsTestPanelGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsTestPanelGuest32, ate) == 0x47Cu, "test.ate");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsTestPanelGuest32, ztst) == 0x483u, "test.ztst");

typedef struct EnbDebugGsAlphaPanelGuest32 {
    EnbGuestPtr32 vtable;      /* +0x000 */
    uint8_t reserved_04[0x478];/* +0x004 */
    int8_t a;                  /* +0x47C */
    int8_t b;                  /* +0x47D */
    int8_t c;                  /* +0x47E */
    int8_t d;                  /* +0x47F */
    uint8_t fix;               /* +0x480 */
    uint8_t pad_481[3];        /* +0x481 */
} EnbDebugGsAlphaPanelGuest32;

ENB_STATIC_ASSERT(sizeof(EnbDebugGsAlphaPanelGuest32) == 0x484u, "EnbDebugGsAlphaPanelGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsAlphaPanelGuest32, a) == 0x47Cu, "alpha.a");
ENB_STATIC_ASSERT(offsetof(EnbDebugGsAlphaPanelGuest32, fix) == 0x480u, "alpha.fix");

typedef struct EnbGhostVmdSlotGuest32 {
    EnbGuestPtr32 vtable;      /* +0x00 */
    int32_t ref_count;         /* +0x04 */
    int32_t sound_handle;      /* +0x08 */
    int32_t sound_id;          /* +0x0C */
    uint8_t playing_flag;      /* +0x10 */
    uint8_t loop_enabled;      /* +0x11 */
    uint8_t reserved_12[0x1A]; /* +0x12 */
    float volume_scale;        /* +0x2C */
    EnbGuestPtr32 owner_ptr;   /* +0x30 */
    uint8_t reserved_34[0x0C]; /* +0x34 */
} EnbGhostVmdSlotGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostVmdSlotGuest32) == 0x40u, "EnbGhostVmdSlotGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdSlotGuest32, sound_handle) == 0x08u, "slot.sound_handle");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdSlotGuest32, volume_scale) == 0x2Cu, "slot.volume_scale");
ENB_STATIC_ASSERT(offsetof(EnbGhostVmdSlotGuest32, owner_ptr) == 0x30u, "slot.owner_ptr");

typedef struct EnbVmdModelRefGuest32 {
    EnbGuestPtr32 header;      /* +0x00 */
    float inv_scale;           /* +0x04 */
    uint8_t warn_flag;         /* +0x08 */
    uint8_t pad_09[3];         /* +0x09 */
} EnbVmdModelRefGuest32;

ENB_STATIC_ASSERT(sizeof(EnbVmdModelRefGuest32) == 0x0Cu, "EnbVmdModelRefGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbVmdModelRefGuest32, inv_scale) == 0x04u, "vmd_ref.inv_scale");
ENB_STATIC_ASSERT(offsetof(EnbVmdModelRefGuest32, warn_flag) == 0x08u, "vmd_ref.warn_flag");

typedef struct EnbVmdRawFileHeaderGuest32 {
    uint32_t magic;            /* +0x00 (validated by EnbVmd_IsValidModelMagic) */
    EnbGuestPtr32 model_name;  /* +0x04 */
    uint32_t reserved_08;      /* +0x08 */
    int16_t bone_count;        /* +0x0C */
    int16_t reserved_0e;       /* +0x0E */
    int16_t material_count;    /* +0x10 */
    int16_t reserved_12;       /* +0x12 */
    EnbGuestPtr32 bones;       /* +0x14 */
    EnbGuestPtr32 bone_names;  /* +0x18 */
    EnbGuestPtr32 materials;   /* +0x1C */
    float unit_scale;          /* +0x20 */
    uint32_t reserved_24;      /* +0x24 */
    EnbGuestPtr32 tex_entries; /* +0x28 */
    int16_t tex_entry_count;   /* +0x2C */
    int16_t extra_count;       /* +0x2E */
    EnbGuestPtr32 mesh_meta;   /* +0x30 */
    uint32_t reserved_34;      /* +0x34 */
    EnbGuestPtr32 meshes;      /* +0x38 */
    EnbGuestPtr32 extra_slots; /* +0x3C */
} EnbVmdRawFileHeaderGuest32;

ENB_STATIC_ASSERT(sizeof(EnbVmdRawFileHeaderGuest32) == 0x40u, "EnbVmdRawFileHeaderGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbVmdRawFileHeaderGuest32, magic) == 0x00u, "vmd_hdr.magic");
ENB_STATIC_ASSERT(offsetof(EnbVmdRawFileHeaderGuest32, material_count) == 0x10u, "vmd_hdr.material_count");
ENB_STATIC_ASSERT(offsetof(EnbVmdRawFileHeaderGuest32, unit_scale) == 0x20u, "vmd_hdr.unit_scale");
ENB_STATIC_ASSERT(offsetof(EnbVmdRawFileHeaderGuest32, extra_slots) == 0x3Cu, "vmd_hdr.extra_slots");

typedef struct EnbPerfFrameStatsGuest32 {
    uint32_t stat_a;           /* +0x00 */
    uint32_t stat_b;           /* +0x04 */
    uint8_t active_flag;       /* +0x08 */
    uint8_t pad_09[3];         /* +0x09 */
    uint32_t stat_c;           /* +0x0C */
    uint32_t stat_d;           /* +0x10 */
    uint8_t sub_flag_a;        /* +0x14 */
    uint8_t pad_15[3];         /* +0x15 */
    uint8_t reserved_18[0x40]; /* +0x18 */
    uint8_t sub_flag_b;        /* +0x58 */
    uint8_t reset_flag_59;     /* +0x59 (cleared by EnbProfileStats_Reset / 0x001CBF60) */
    uint8_t pad_5a[2];         /* +0x5A */
} EnbPerfFrameStatsGuest32;

ENB_STATIC_ASSERT(sizeof(EnbPerfFrameStatsGuest32) == 0x5Cu, "EnbPerfFrameStatsGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbPerfFrameStatsGuest32, sub_flag_b) == 0x58u, "perf_stats.sub_flag_b");
ENB_STATIC_ASSERT(offsetof(EnbPerfFrameStatsGuest32, reset_flag_59) == 0x59u, "perf_stats.reset_flag_59");

typedef struct EnbProfileRuntimeStackGuest32 {
    uint8_t stack_storage[0x80];     /* +0x000 */
    EnbGuestPtr32 stack_cursor;      /* +0x080 */
    uint8_t reserved_84[0xF0];       /* +0x084 */
    uint32_t stack_top_sentinel[3];  /* +0x174 */
    EnbGuestPtr32 entries;           /* +0x180 */
} EnbProfileRuntimeStackGuest32;

ENB_STATIC_ASSERT(sizeof(EnbProfileRuntimeStackGuest32) == 0x184u, "EnbProfileRuntimeStackGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbProfileRuntimeStackGuest32, stack_cursor) == 0x80u, "prof_stack.stack_cursor");
ENB_STATIC_ASSERT(offsetof(EnbProfileRuntimeStackGuest32, entries) == 0x180u, "prof_stack.entries");

/* SwG c4 */
/* Super-Wave G Cluster C4 (SFX Core / Track Eval / Model & Sprite Render / SfxObject) 32-bit Guest Layouts */
typedef struct EnbSfxTrackHeaderGuest32 {
    uint32_t key_count;       /* +0x00 */
    uint32_t key_stride;      /* +0x04 */
    uint32_t reserved_08[2];  /* +0x08 */
} EnbSfxTrackHeaderGuest32;

typedef struct EnbSfxTrackEvalGuest32 {
    EnbGuestPtr32 vtable;     /* +0x00 */
    EnbGuestPtr32 target_ptr; /* +0x04 */
    EnbGuestPtr32 track;      /* +0x08 */
} EnbSfxTrackEvalGuest32;

typedef struct EnbSfxTrackArrayHeadGuest32 {
    EnbGuestPtr32 vtable;          /* +0x00 */
    EnbGuestPtr32 items;           /* +0x04 */
    int32_t count;                 /* +0x08 */
    int32_t capacity;              /* +0x0C */
    EnbGuestPtr32 inline_items[5]; /* +0x10 */
} EnbSfxTrackArrayHeadGuest32;

typedef struct EnbSfxTrackListGuest32 {
    float time;                         /* +0x00 */
    EnbSfxTrackArrayHeadGuest32 array;  /* +0x04 */
} EnbSfxTrackListGuest32;

typedef struct EnbSfxDescTrackArrayGuest32 {
    uint32_t desc_type;     /* +0x00 */
    EnbGuestPtr32 ref_04;   /* +0x04 */
    int32_t count;          /* +0x08 */
    EnbGuestPtr32 items;    /* +0x0C */
} EnbSfxDescTrackArrayGuest32;

typedef struct EnbSfxEffectDescGuest32 {
    uint32_t effect_flags;        /* +0x00 */
    EnbGuestPtr32 name;           /* +0x04 */
    EnbGuestPtr32 header;         /* +0x08 */
    EnbGuestPtr32 sub_0c;         /* +0x0C */
    EnbGuestPtr32 render_desc;    /* +0x10 */
    EnbGuestPtr32 behavior_desc;  /* +0x14 */
    EnbGuestPtr32 ref_18;         /* +0x18 */
    EnbGuestPtr32 ref_1c;         /* +0x1C */
    EnbGuestPtr32 ref_20;         /* +0x20 */
} EnbSfxEffectDescGuest32;

typedef struct EnbSfxBankGuest32 {
    uint32_t relocated_flag; /* +0x00 */
    uint32_t reserved_04[2]; /* +0x04 */
    EnbGuestPtr32 name;      /* +0x0C */
    int32_t entry_count;     /* +0x10 */
    EnbGuestPtr32 entries;   /* +0x14 */
} EnbSfxBankGuest32;

typedef struct EnbSfxSpriteRenderGuest32 {
    EnbGuestPtr32 vtable;        /* +0x00 */
    EnbGuestPtr32 sub_vtable;    /* +0x04 */
    float scale_x;               /* +0x08 */
    float scale_y;               /* +0x0C */
    float rot_z;                 /* +0x10 */
    float rot_vel;               /* +0x14 */
    uint8_t rgba[4];             /* +0x18 */
    uint32_t pad_1c;             /* +0x1C */
    float pos[4];                /* +0x20 */
    EnbGuestPtr32 tex_res;       /* +0x30 */
    EnbGuestPtr32 desc_34;       /* +0x34 */
    EnbSfxTrackListGuest32 track_list; /* +0x38 */
    EnbSfxTrackEvalGuest32 track_rot_vel; /* +0x60 */
    EnbSfxTrackEvalGuest32 track_scale;   /* +0x6C */
    EnbSfxTrackEvalGuest32 track_rgb;     /* +0x78 */
    EnbSfxTrackEvalGuest32 track_alpha;   /* +0x84 */
} EnbSfxSpriteRenderGuest32;

typedef struct EnbSfxModelSlotGuest32 {
    EnbGuestPtr32 vtable;   /* +0x00 */
    EnbGuestPtr32 unit;     /* +0x04 */
    int32_t mat_count;      /* +0x08 */
    EnbGuestPtr32 mats;     /* +0x0C */
    int32_t alt_count;      /* +0x10 */
    EnbGuestPtr32 alt_mats; /* +0x14 */
} EnbSfxModelSlotGuest32;

typedef struct EnbSfxModelRenderGuest32 {
    EnbGuestPtr32 vtable;     /* +0x00 */
    EnbGuestPtr32 sub_vtable; /* +0x04 */
    float scale[3];           /* +0x08 */
    float rot[3];             /* +0x14 */
    float rot_vel[3];         /* +0x20 */
    uint8_t rgba[4];          /* +0x2C */
    EnbSfxModelSlotGuest32 model_slot;    /* +0x30 */
    EnbGuestPtr32 desc_48;                /* +0x48 */
    EnbSfxTrackListGuest32 track_list;    /* +0x4C */
    EnbSfxTrackEvalGuest32 track_rot_vel; /* +0x74 */
    EnbSfxTrackEvalGuest32 track_scale;   /* +0x80 */
    EnbSfxTrackEvalGuest32 track_rgb;     /* +0x8C */
    EnbSfxTrackEvalGuest32 track_alpha;   /* +0x98 */
} EnbSfxModelRenderGuest32;

typedef struct EnbSfxObjectGuest32 {
    EnbGuestPtr32 vtable;       /* +0x00 */
    EnbGuestPtr32 desc_04;      /* +0x04 */
    uint32_t reserved_08[2];    /* +0x08 */
    float pos[4];               /* +0x10 */
    float scale[4];             /* +0x20 */
    float rot[4];               /* +0x30 */
    EnbGuestPtr32 behavior_40;  /* +0x40 */
    EnbGuestPtr32 renderer_44;  /* +0x44 */
    float life_48;              /* +0x48 */
    uint8_t active_4c;          /* +0x4C */
    uint8_t flags_4d;           /* +0x4D */
    uint8_t pad_4e[2];          /* +0x4E */
    EnbGuestPtr32 parent_50;    /* +0x50 */
    EnbGuestPtr32 first_child_54; /* +0x54 */
    EnbGuestPtr32 next_sibling_58;/* +0x58 */
    int32_t child_count_5c;     /* +0x5C */
} EnbSfxObjectGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSfxTrackEvalGuest32) == 0x0C, "EnbSfxTrackEvalGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbSfxTrackListGuest32) == 0x28, "EnbSfxTrackListGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbSfxEffectDescGuest32) == 0x24, "EnbSfxEffectDescGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbSfxBankGuest32) == 0x18, "EnbSfxBankGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbSfxSpriteRenderGuest32) == 0x90, "EnbSfxSpriteRenderGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbSfxModelSlotGuest32) == 0x18, "EnbSfxModelSlotGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbSfxModelRenderGuest32) == 0xA4, "EnbSfxModelRenderGuest32 size");
ENB_STATIC_ASSERT(sizeof(EnbSfxObjectGuest32) == 0x60, "EnbSfxObjectGuest32 size");


/* swH 32-Bit PS2 Guest Layouts */

/* swH c1 */
/* Super-Wave H Cluster C1 (SFX Emitter / Flicker Filter / Shadow Map) 32-bit Guest Layouts */
typedef struct EnbSfxEmitRuleGuest32 {
    int32_t target_count;
    int32_t duration_frames;
    int32_t max_cycles;
} EnbSfxEmitRuleGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSfxEmitRuleGuest32) == 12, "EnbSfxEmitRuleGuest32 must be 12 bytes");

typedef struct EnbSfxEmitEntryGuest32 {
    uint8_t active;
    uint8_t pad_01[3];
    uint32_t desc_ptr;
    uint32_t parent_obj_ptr;
    uint32_t reserved_0c[3];
    float timer;
    int32_t spawn_count;
    int32_t cycle_count;
} EnbSfxEmitEntryGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSfxEmitEntryGuest32) == 36, "EnbSfxEmitEntryGuest32 must be 36 bytes");

typedef struct EnbSfxRangePair3Guest32 {
    float max_x;
    float min_x;
    float max_y;
    float min_y;
    float max_z;
    float min_z;
} EnbSfxRangePair3Guest32;
ENB_STATIC_ASSERT(sizeof(EnbSfxRangePair3Guest32) == 24, "EnbSfxRangePair3Guest32 must be 24 bytes");

typedef struct EnbSfxEmitterStateGuest32 {
    uint32_t vtable_ptr;
    int32_t flags_or_ref;
    uint32_t obj_vtable_ptr;
    uint32_t obj_items_ptr;
    int32_t obj_count;
    int32_t obj_capacity;
    uint32_t obj_inline_items[64];
    uint32_t entry_vtable_ptr;
    uint32_t entry_items_ptr;
    int32_t entry_count;
    int32_t entry_capacity;
    uint32_t entry_inline_items[64];
    EnbSfxEmitEntryGuest32 entries[64];
} EnbSfxEmitterStateGuest32;
ENB_STATIC_ASSERT(sizeof(EnbSfxEmitterStateGuest32) == 0xB28, "EnbSfxEmitterStateGuest32 must be 0xB28 bytes");

typedef struct EnbFlickerFilterObjGuest32 {
    uint32_t vtable_ptr;
    uint32_t sub_vtable_ptr;
} EnbFlickerFilterObjGuest32;
ENB_STATIC_ASSERT(sizeof(EnbFlickerFilterObjGuest32) == 8, "EnbFlickerFilterObjGuest32 must be 8 bytes");

/* swH c3 */
/* Super-Wave H Cluster C3 (swH_c3) guest32 layouts */
typedef struct EnbMainGameRect4Guest32 {
    int32_t x0; /* +0x00 */
    int32_t y0; /* +0x04 */
    int32_t x1; /* +0x08 */
    int32_t y1; /* +0x0C */
} EnbMainGameRect4Guest32;
ENB_STATIC_ASSERT(sizeof(EnbMainGameRect4Guest32) == 0x10u, "EnbMainGameRect4Guest32 size");

typedef struct EnbMainGameStateFlagsGuest32 {
    uint8_t reserved_00[0xBC];
    uint8_t busy_bc;           /* +0xBC */
    uint8_t closing_bd;        /* +0xBD */
    uint8_t align_be[2];       /* +0xBE */
} EnbMainGameStateFlagsGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMainGameStateFlagsGuest32) == 0xC0u, "EnbMainGameStateFlagsGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbMainGameStateFlagsGuest32, busy_bc) == 0xBCu, "EnbMainGameStateFlagsGuest32 busy_bc offset");
ENB_STATIC_ASSERT(offsetof(EnbMainGameStateFlagsGuest32, closing_bd) == 0xBDu, "EnbMainGameStateFlagsGuest32 closing_bd offset");

/* swH c4 */
/* Super-Wave H Cluster C4 32-bit PS2 Guest Layout Assertions */
typedef struct EnbFloorHitCbStateGuest32 {
    uint8_t reserved_00[0x10]; /* +0x00 */
    float pos_x;               /* +0x10 */
    float min_delta;           /* +0x14 */
    float pos_z;               /* +0x18 */
    uint32_t pad_1c;           /* +0x1C */
    float max_x;               /* +0x20 */
    float max_delta;           /* +0x24 */
    float max_z;               /* +0x28 */
    uint32_t pad_2c;           /* +0x2C */
    uint32_t hit_attr_a;       /* +0x30 */
    int32_t hit_attr_b;        /* +0x34 */
} EnbFloorHitCbStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbFloorHitCbStateGuest32) == 56, "EnbFloorHitCbStateGuest32 size mismatch");

typedef struct EnbWallHitCbStateGuest32 {
    uint8_t reserved_00[0x10]; /* +0x00 */
    float min_push[3];         /* +0x10 */
    uint32_t pad_1c;           /* +0x1C */
    float max_push[3];         /* +0x20 */
} EnbWallHitCbStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbWallHitCbStateGuest32) == 44, "EnbWallHitCbStateGuest32 size mismatch");


/* swI 32-Bit PS2 Guest Layouts */

/* swI c2 */
/* SwI c2 */
/* ---- Super-Wave I C2 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbItemModelFlagByteGuest32 {
    uint8_t flag;              /* +0x000 */
    uint8_t pad_01[3];         /* +0x001 */
} EnbItemModelFlagByteGuest32;
ENB_STATIC_ASSERT(sizeof(EnbItemModelFlagByteGuest32) == 4u, "EnbItemModelFlagByteGuest32 size");

typedef struct EnbItemMenuGridGuest32 {
    uint8_t pad_00[0x70];      /* +0x000 */
    int32_t origin_x_70;       /* +0x070 */
    int32_t origin_y_74;       /* +0x074 */
    uint8_t pad_78[0x08];      /* +0x078 */
    int32_t margin_x_80;       /* +0x080 */
    int32_t margin_y_84;       /* +0x084 */
    int32_t cell_w_88;         /* +0x088 */
    int32_t cell_h_8C;         /* +0x08C */
    uint8_t pad_90[0x98];      /* +0x090 */
    int32_t col_count_128;     /* +0x128 */
    int32_t row_count_12C;     /* +0x12C */
} EnbItemMenuGridGuest32;
ENB_STATIC_ASSERT(sizeof(EnbItemMenuGridGuest32) == 304u, "EnbItemMenuGridGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbItemMenuGridGuest32, origin_x_70) == 0x70u, "origin_x_70 offset");
ENB_STATIC_ASSERT(offsetof(EnbItemMenuGridGuest32, col_count_128) == 0x128u, "col_count_128 offset");
ENB_STATIC_ASSERT(offsetof(EnbItemMenuGridGuest32, row_count_12C) == 0x12Cu, "row_count_12C offset");

typedef struct EnbItemGridBoundsRect4Guest32 {
    int32_t x0;                /* +0x000 */
    int32_t y0;                /* +0x004 */
    int32_t x1;                /* +0x008 */
    int32_t y1;                /* +0x00C */
} EnbItemGridBoundsRect4Guest32;
ENB_STATIC_ASSERT(sizeof(EnbItemGridBoundsRect4Guest32) == 16u, "EnbItemGridBoundsRect4Guest32 size");
ENB_STATIC_ASSERT(offsetof(EnbItemGridBoundsRect4Guest32, y1) == 0x0Cu, "y1 offset");

typedef struct EnbMenuFloatScalarGuest32 {
    float val;                 /* +0x000 */
} EnbMenuFloatScalarGuest32;
ENB_STATIC_ASSERT(sizeof(EnbMenuFloatScalarGuest32) == 4u, "EnbMenuFloatScalarGuest32 size");

/* swI c3 */
/* Super-Wave I Cluster C3 32-bit PS2 Guest Layout Assertions */
typedef struct EnbGridCursorRangeGuest32 {
    int32_t cur_slot_00;     /* +0x00 */
    int32_t max_slot_04;     /* +0x04 */
    int32_t cur_cursor_08;   /* +0x08 */
    int32_t prev_cursor_0c;  /* +0x0C */
    int32_t max_cursor_10;   /* +0x10 */
    int32_t scroll_14;       /* +0x14 */
    int32_t prev_scroll_18;  /* +0x18 */
    int32_t last_delta_1c;   /* +0x1C */
    uint8_t cursor_changed_20; /* +0x20 */
    uint8_t scroll_changed_21; /* +0x21 */
    uint8_t at_limit_22;       /* +0x22 */
    uint8_t wrap_flag_23;      /* +0x23 */
    int32_t edge_bounds_24[2]; /* +0x24 */
    int32_t snap_bounds_2c[2]; /* +0x2C */
} EnbGridCursorRangeGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGridCursorRangeGuest32) == 52, "EnbGridCursorRangeGuest32 size mismatch");

/* swI c4 */
/* Super-Wave I Cluster C4 32-bit PS2 Guest Layout Assertions */
typedef struct EnbGhostWorldNodeBaseGuest32 {
    uint8_t reserved_00[0x14]; /* +0x00 */
    int32_t node_state_a;      /* +0x14 */
    int32_t node_state_b;      /* +0x18 */
    int32_t node_count_a;      /* +0x1C */
    int32_t route_flag;        /* +0x20 */
    int32_t node_count_b;      /* +0x24 */
    int32_t link_index_a;      /* +0x28 */
    int32_t link_index_b;      /* +0x2C */
} EnbGhostWorldNodeBaseGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostWorldNodeBaseGuest32) == 48, "EnbGhostWorldNodeBaseGuest32 size mismatch");


/* swJ 32-Bit PS2 Guest Layouts */

/* swJ c1a */
/* Super-Wave J Cluster C1A 32-bit PS2 Guest Layout Assertions */
typedef struct EnbSwJVec4fGuest32 {
    float x; /* +0x00 */
    float y; /* +0x04 */
    float z; /* +0x08 */
    float w; /* +0x0C */
} EnbSwJVec4fGuest32;

ENB_STATIC_ASSERT(sizeof(EnbSwJVec4fGuest32) == 16, "EnbSwJVec4fGuest32 size mismatch");

/* swJ c1b */
/* SwJ c1b */
/* ---- Super-Wave J C1B 32-bit PS2 Guest Layout Assertions ---- */
typedef struct EnbPadReplaySnapshotGuest32 {
    float right_x;           /* +0x000 */
    float right_y;           /* +0x004 */
    float left_x;            /* +0x008 */
    float left_y;            /* +0x00C */
    float dpad_x;            /* +0x010 */
    float dpad_y;            /* +0x014 */
    float stick_rx_cubic;    /* +0x018 */
    float stick_ry_cubic;    /* +0x01C */
    float stick_lx_cubic;    /* +0x020 */
    float stick_ly_cubic;    /* +0x024 */
    uint32_t prev_buttons;   /* +0x028 */
    uint32_t cur_buttons;    /* +0x02C */
} EnbPadReplaySnapshotGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPadReplaySnapshotGuest32) == 48u, "EnbPadReplaySnapshotGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbPadReplaySnapshotGuest32, prev_buttons) == 0x28u, "prev_buttons offset");
ENB_STATIC_ASSERT(offsetof(EnbPadReplaySnapshotGuest32, cur_buttons) == 0x2Cu, "cur_buttons offset");

typedef struct EnbPadInputSampleGuest32 {
    uint32_t held_buttons;   /* +0x000 */
    uint32_t edge_buttons;   /* +0x004 */
    uint32_t reserved_08;    /* +0x008 */
    float stick_rx;          /* +0x00C */
    float stick_ry;          /* +0x010 */
    float stick_lx;          /* +0x014 */
    float stick_ly;          /* +0x018 */
} EnbPadInputSampleGuest32;
ENB_STATIC_ASSERT(sizeof(EnbPadInputSampleGuest32) == 28u, "EnbPadInputSampleGuest32 size");
ENB_STATIC_ASSERT(offsetof(EnbPadInputSampleGuest32, edge_buttons) == 0x04u, "edge_buttons offset");

/* swJ c2b */
/* Super-Wave J Cluster C2B 32-bit PS2 Guest Layout Assertions */
typedef struct EnbGhostModelBindStressFlagGuest32 {
    uint8_t active_flag;  /* +0x00 */
    uint8_t align_pad[3]; /* +0x01 */
    uint32_t status_word; /* +0x04 */
} EnbGhostModelBindStressFlagGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostModelBindStressFlagGuest32) == 8, "EnbGhostModelBindStressFlagGuest32 size mismatch");

typedef struct EnbGhostBlurSubStateGuest32 {
    uint32_t mode_word;  /* +0x00 */
    uint32_t state_word; /* +0x04 */
    uint32_t param_word; /* +0x08 */
} EnbGhostBlurSubStateGuest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostBlurSubStateGuest32) == 12, "EnbGhostBlurSubStateGuest32 size mismatch");

typedef struct EnbPlayerStressResetGuest32 {
    float stress_val;      /* +0x00 */
    float delta_rate;      /* +0x04 */
    float prev_stress_val; /* +0x08 */
    float target_stress;   /* +0x0C */
    float impulse_accum;   /* +0x10 */
} EnbPlayerStressResetGuest32;

ENB_STATIC_ASSERT(sizeof(EnbPlayerStressResetGuest32) == 20, "EnbPlayerStressResetGuest32 size mismatch");

typedef struct EnbPlayerHeartWorkGuest32 {
    uint8_t active;     /* +0x00 */
    uint8_t pad_01[3];  /* +0x01 */
    float timer;                /* +0x04 */
    uint32_t pulse_interval_bits; /* +0x08 */
    uint8_t triggered;          /* +0x0C */
    uint8_t pad_0d[3];  /* +0x0D */
} EnbPlayerHeartWorkGuest32;

ENB_STATIC_ASSERT(sizeof(EnbPlayerHeartWorkGuest32) == 16, "EnbPlayerHeartWorkGuest32 size mismatch");

/* swJ c4 */
/* Super-Wave J Cluster C4 32-bit PS2 Guest Layout Assertions */
typedef struct EnbPolygTrailWeightGuest32 {
    uint8_t reserved_00[0x64]; /* +0x00 */
    float   blend_weight;      /* +0x64 */
} EnbPolygTrailWeightGuest32;

ENB_STATIC_ASSERT(sizeof(EnbPolygTrailWeightGuest32) == 104, "EnbPolygTrailWeightGuest32 size mismatch");

typedef struct EnbPolygTrailSliceGuest32 {
    uint8_t reserved_00[0x44]; /* +0x00 */
    int32_t slice_buf;         /* +0x44 */
    uint8_t reserved_48[0x08]; /* +0x48 */
    int32_t slice_size;        /* +0x50 */
} EnbPolygTrailSliceGuest32;

ENB_STATIC_ASSERT(sizeof(EnbPolygTrailSliceGuest32) == 84, "EnbPolygTrailSliceGuest32 size mismatch");

typedef struct EnbPolygTrailTrackResetGuest32 {
    uint8_t reserved_00[0x40]; /* +0x00 */
    int32_t track_ptr;         /* +0x40 */
    uint8_t reserved_44[0x08]; /* +0x44 */
    int32_t work_buf;          /* +0x4C */
} EnbPolygTrailTrackResetGuest32;

ENB_STATIC_ASSERT(sizeof(EnbPolygTrailTrackResetGuest32) == 80, "EnbPolygTrailTrackResetGuest32 size mismatch");


/* swK 32-Bit PS2 Guest Layouts */

/* swK c3 */
/* Super-Wave K Cluster C3 32-bit PS2 Guest Layout Assertions */
typedef struct EnbGhostStrategyVec4Guest32 {
    float x; /* +0x00 */
    float y; /* +0x04 */
    float z; /* +0x08 */
    float w; /* +0x0C */
} EnbGhostStrategyVec4Guest32;

ENB_STATIC_ASSERT(sizeof(EnbGhostStrategyVec4Guest32) == 16, "EnbGhostStrategyVec4Guest32 size mismatch");

#ifdef __cplusplus
}
#endif

#endif /* ENB_PS2_LAYOUTS_H */
