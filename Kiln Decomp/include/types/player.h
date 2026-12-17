#ifndef TYPES_PLAYER_H
#define TYPES_PLAYER_H

#include "common.h"
#include "types/boot.h"

#define ENB_PAD_PORT_MAX         2
#define ENB_PAD_SLOT_MAX         4
#define ENB_PAD_BUTTON_COUNT     16
#define ENB_PAD_MODE_UNREADY     0xFFU
#define ENB_PAD_REQ_NONE         0xFFU
#define ENB_PAD_REQ_MAIN_MODE    1U
#define ENB_PAD_REQ_PRESS_MODE   2U

#define ENB_PAD_CAP_MAIN_MODE    0x01U
#define ENB_PAD_CAP_ACTUATORS    0x02U
#define ENB_PAD_CAP_PRESS_MODE   0x04U

#define ENB_PAD_REPEAT_NONE      0U
#define ENB_PAD_REPEAT_EDGE      1U
#define ENB_PAD_REPEAT_HELD      2U

typedef enum EnbPadConfigPhase {
    ENB_PAD_PHASE_DETECT         = 0x00,
    ENB_PAD_PHASE_READY_DIGITAL  = 0x28,
    ENB_PAD_PHASE_READY_ANALOG   = 0x46,
    ENB_PAD_PHASE_MAIN_LOCK_WAIT = 0x64,
    ENB_PAD_PHASE_MAIN_LOCK_POLL = 0x65,
    ENB_PAD_PHASE_PRESS_LOCK_WAIT = 0x6E,
    ENB_PAD_PHASE_PRESS_LOCK_POLL = 0x6F,
    ENB_PAD_PHASE_EXIT_PRESS_RETRY = 0x78,
    ENB_PAD_PHASE_EXIT_PRESS_POLL  = 0x79,
    ENB_PAD_PHASE_MAIN_RESET_WAIT  = 0x82,
    ENB_PAD_PHASE_MAIN_RESET_POLL  = 0x83,
    ENB_PAD_PHASE_ACT_ALIGN_START  = 0xC8,
    ENB_PAD_PHASE_ACT_ALIGN_POLL   = 0xC9,
    ENB_PAD_PHASE_QUERY_ANALOG     = 0xFD,
    ENB_PAD_PHASE_QUERY_CAPS       = 0xFE,
    ENB_PAD_PHASE_IDLE             = 0xFF
} EnbPadConfigPhase;

typedef struct EnbPadButtonRepeat {
    u8 initial_delay;
    u8 repeat_interval;
    u8 countdown;
    u8 state;
} EnbPadButtonRepeat;

typedef struct EnbPadData {
    u8 valid_status;
    u8 id_byte;
    u16 buttons;
    u8 right_x;
    u8 right_y;
    u8 left_x;
    u8 left_y;
    u8 pressure[12];
    u8 ext_bytes[12];
    u16 pressed_edges;
    u16 repeat_edges;
} EnbPadData;

typedef struct EnbPadSlot {
    u8 dma_align_buf[0x100];
    EnbPadData data;
    EnbPadButtonRepeat repeat[ENB_PAD_BUTTON_COUNT];
    u16 repeat_mask;
    u16 pad_166;
    s32 pad_state;
    s32 req_state;
    s32 act_count;
    u8 act_direct[6];
    u8 config_phase;
    u8 saved_config_phase;
    u8 id_nibble;
    u8 caps_flags;
    u8 active_mode_id;
    u8 requested_mode;
    u8 main_mode_lock;
    u8 act_align_done;
    u8 act_locked;
    u8 reserved_183[0x3D];
} EnbPadSlot;


typedef struct EnbPadDeviceVtable {
    u32 null_slot_00;
    u32 null_slot_04;
    void *(*destroy)(void *self, s16 delete_flag);
    s32 (*open)(void *self, s32 device_idx, s32 port, s32 slot);
    void (*update)(void *self);
} EnbPadDeviceVtable;

typedef struct EnbPadDevice {
    const EnbPadDeviceVtable *vtable; /* +0x00 */
    s32 device_idx;                   /* +0x04 */
    s32 port;                         /* +0x08 */
    s32 slot;                         /* +0x0C */
    u32 mode_state;                   /* +0x10 */
    u32 buttons;                      /* +0x14 */
    u8 left_x;                        /* +0x18 */
    u8 left_y;                        /* +0x19 */
    u8 right_x;                       /* +0x1A */
    u8 right_y;                       /* +0x1B */
} EnbPadDevice;

typedef struct EnbPadManagerVtable {
    u32 null_slot_00;
    u32 null_slot_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void *(*slot_0c)(void);
    void *(*slot_10)(void);
    void *(*slot_14)(void);
} EnbPadManagerVtable;

typedef struct EnbPadManager {
    const EnbPadManagerVtable *vtable; /* +0x00 */
    s32 device_count;                  /* +0x04 */
    u8 active_flag;                    /* +0x08 */
    u8 pad_09[3];                      /* +0x09 */
    EnbPadDevice *devices[8];          /* +0x0C */
} EnbPadManager;


/* Super-Wave B Types (player.h) */

/* PadManager + SpriteDrawConfig controller allocated at +0x15EC of EnbEcho3App (0x80 bytes on PS2). */
typedef struct EnbPadSpriteCtrl {
    EnbPadManager base;
    union {
        EnbSpriteDrawConfig sprite_cfg;
        struct {
            const void *cfg_vtable;
            u32 pad_state_04;
            u32 buttons_down;
        } pad_input;
    };
    u8 reserved_48[0x34];
    u8 active_a;
    u8 active_b;
    u8 tail_pad[2];
} EnbPadSpriteCtrl;


/* Super-Wave E Types (player.h) */

/* SwE c1 */
/* ---- Super-Wave E C1 Types (Player) ---- */
typedef struct EnbPadReplayPacket {
    u32 buttons;
    u8 right_x;
    u8 right_y;
    u8 left_x;
    u8 left_y;
} EnbPadReplayPacket;

typedef struct EnbPadReplayOwnedVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
} EnbPadReplayOwnedVtable;

typedef struct EnbPadReplayOwnedObj {
    const EnbPadReplayOwnedVtable *vtable;
} EnbPadReplayOwnedObj;

typedef struct EnbPadReplayState {
    u32 cur_buttons;
    u32 pressed_buttons;
    u32 repeat_buttons;
    f32 right_x;
    f32 right_y;
    f32 left_x;
    f32 left_y;
    s16 repeat_timers[16];
    EnbPadDevice *pad_device;
    void *replay_reader;
    void *replay_stream;
    u8 rumble_enable;
    u8 pad_49[3];
    f32 rumble_power;
} EnbPadReplayState;

typedef struct EnbPadBootConfigLayout {
    s32 pad_index;
    char replay_read_path[0x80];
    char replay_write_path[0x80];
} EnbPadBootConfigLayout;

#endif /* TYPES_PLAYER_H */
