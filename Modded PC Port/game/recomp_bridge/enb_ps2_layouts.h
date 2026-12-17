/*
 * Canonical 32-bit PS2 Guest RDRAM Offsets & Safe Accessors for Echo Night: Beyond (SLUS_209.28).
 *
 * IMPORTANT (64-bit Windows PC Port vs. 32-bit PS2 EE Guest RDRAM):
 * Golem's PC port (EchoNightBeyondPort.exe) is a 64-bit (x64) Windows binary hosting a
 * 32-bit PS2 RDRAM buffer (32 MiB, masked with 0x01FFFFFFu). Because host `void *` is 8 bytes
 * on x64 while PS2 pointers are 4 bytes, NEVER cast `rdram + guest_addr` to a decomp C
 * struct containing native C pointer members (`T *` / `void *`).
 *
 * Use these verified 32-bit byte-offset constants and `enb_rdram_read_*`/`enb_rdram_write_*`
 * helpers (with `EnbGuestPtr32` = uint32_t) whenever reading or writing guest RDRAM.
 */
#ifndef ENB_PS2_LAYOUTS_H
#define ENB_PS2_LAYOUTS_H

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
static_assert(sizeof(EnbGuestPtr32) == 4u, "PS2 guest pointers must remain 32-bit (4 bytes)");
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Static_assert(sizeof(EnbGuestPtr32) == 4u, "PS2 guest pointers must remain 32-bit (4 bytes)");
#endif

/* Verified Echo Night: Beyond (SLUS_209.28) PS2 RDRAM global & function addresses */
#ifndef ENB_ADDR_MEMORY_ARENA
#define ENB_ADDR_MEMORY_ARENA            0x002A4D70u
#endif
#ifndef ENB_ADDR_TASK_VM_APP
#define ENB_ADDR_TASK_VM_APP             0x002AC6B0u
#endif
#ifndef ENB_ADDR_APP_INSTANCE_PTR
#define ENB_ADDR_APP_INSTANCE_PTR        0x002ADCACu
#endif
#ifndef ENB_ADDR_PAD_SPRITE_CTRL_PTR
#define ENB_ADDR_PAD_SPRITE_CTRL_PTR     0x002AE120u
#endif

/* EnbEcho3App 32-bit guest field byte offsets (verified against SLUS_209.28) */
#define ENB_APP_OFS_QUIT_FLAG            0x0008u /* u8 quit_flag */
#define ENB_APP_OFS_FRAME_STEPS          0x001Cu /* s32 frame_steps */
#define ENB_APP_OFS_DELTA_TIME           0x0020u /* f32 delta_time */
#define ENB_APP_OFS_TOTAL_ELAPSED        0x0024u /* f32 total_elapsed_time */
#define ENB_APP_OFS_MEASURED_FPS         0x0030u /* f32 measured_fps */
#define ENB_APP_OFS_TOTAL_FRAME_COUNT    0x0034u /* u32 total_frame_count */
#define ENB_APP_OFS_SCENE_MGR_A          0x0080u /* EnbSceneMgrA embedded */

/* Canonical 32-bit fixed RDRAM snapshot header for state readout */
typedef struct EnbGuestReadoutView {
    EnbGuestPtr32 app_ptr;
    EnbGuestPtr32 scene_ctrl_ptr;
    EnbGuestPtr32 pad_ctrl_ptr;
    uint32_t      total_frame_count;
    float         measured_fps;
    float         total_elapsed_time;
    uint32_t      menu_state;
    uint32_t      status_flags;
} EnbGuestReadoutView;

#if defined(__cplusplus)
static_assert(sizeof(EnbGuestReadoutView) == 32u, "EnbGuestReadoutView must stay 32-bit compact (32 bytes)");
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Static_assert(sizeof(EnbGuestReadoutView) == 32u, "EnbGuestReadoutView must stay 32-bit compact (32 bytes)");
#endif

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

static inline void enb_rdram_write_u8(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, uint8_t v) {
    rdram[(base + off) & ENB_RDRAM_MASK] = v;
}

static inline void enb_rdram_write_s16(uint8_t *rdram, EnbGuestPtr32 base, uint32_t off, int16_t v) {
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

#ifdef __cplusplus
}
#endif

#endif /* ENB_PS2_LAYOUTS_H */
