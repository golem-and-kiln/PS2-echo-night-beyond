#ifndef TYPES_AUDIO_H
#define TYPES_AUDIO_H

#include "common.h"
#include "types/boot.h"
#include "types/objects.h"
#include "types/movie.h"
#include "types/math.h"

#define ENB_IOP_RPC_BUF_SIZE       0x100U
#define ENB_IOP_RPC_STACK_SIZE     0x1000U
#define ENB_IOP_RPC_HANDLER_MAX    16
#define ENB_IOP_RPC_CLIENT_SID     0x101A
#define ENB_IOP_RPC_SERVER_SID     0x102A
#define ENB_IOP_RPC_POLL_LIMIT     10000000

#define ENB_IOP_CHAN_SYS           0
#define ENB_IOP_CHAN_AUDIO         4
#define ENB_IOP_CHAN_SOUND         5

#define ENB_IOP_CMD_INIT           0x00010000
#define ENB_IOP_CMD_STOP_SOUND     0x00040000
#define ENB_IOP_CMD_ALLOC_LOW      0x00020000
#define ENB_IOP_CMD_ALLOC_QUERY    0x00030000
#define ENB_IOP_CMD_CORE_VOL       0x00040000
#define ENB_IOP_CMD_SND_START      0x03020000
#define ENB_IOP_CMD_SND_RESET      0x03030000
#define ENB_IOP_CMD_SND_CTRL       0x03040000
#define ENB_IOP_CMD_SND_QUERY_POS  0x03060000
#define ENB_IOP_CMD_SND_STOP       0x03070000
#define ENB_IOP_CMD_SND_PAN_VOL    0x03090000

#define ENB_AUDIO_BANK_MAX         16
#define ENB_AUDIO_SEQ_MAX          4
#define ENB_AUDIO_VOICE_MAX        126
#define ENB_AUDIO_STREAM_MAX       4
#define ENB_AUDIO_MIDI_QUEUE_BYTES 0x400U
#define ENB_AUDIO_SPU_RAM_BASE     0x5010U
#define ENB_AUDIO_SPU_RAM_LIMIT    0x1E7FBFU
#define ENB_AUDIO_TRIG_CYCLE       2048
#define ENB_AUDIO_TRIG_QUARTER     512
#define ENB_AUDIO_VOL_MAX          0x3FFF
#define ENB_AUDIO_PAN_CENTER       0x4000

typedef void *(*EnbIopRpcDispatchFn)(u32 subcmd, const void *data, s32 size, s32 *out_reply_size);

typedef struct EnbSifClientData {
    u32 opaque_00[9];
    u32 serve;
    u32 opaque_28[2];
} EnbSifClientData;

typedef struct EnbSifServeData {
    u8 opaque[0x48];
} EnbSifServeData;

typedef struct EnbSifQueueData {
    u8 opaque[0x20];
} EnbSifQueueData;

typedef struct EnbEeThreadParam {
    s32 status;
    void *func;
    void *stack;
    s32 stack_size;
    void *gp_reg;
    s32 initial_priority;
    s32 current_priority;
    u32 attr;
    u32 option;
} EnbEeThreadParam;

typedef struct EnbSifDmaTransfer {
    uptr src;
    uptr dest;
    s32 size;
    s32 attr;
} EnbSifDmaTransfer;

typedef struct EnbAudioUploadState {
    u32 iop_addr;        /* +0x00 */
    u8 *ee_ptr;          /* +0x04 */
    s32 remaining_bytes; /* +0x08 */
    u32 chunk_aligned;   /* +0x0C */
    s32 chunk_raw;       /* +0x10 */
    s32 dma_id;          /* +0x14 */
    s32 active;          /* +0x18 */
} EnbAudioUploadState;

typedef struct EnbAudioBankSlot {
    u32 iop_hd_addr;  /* +0x00 */
    u32 iop_bd_addr;  /* +0x04 */
    u32 iop_sq_addr;  /* +0x08 */
    u32 spu_bd_addr;  /* +0x0C */
    u32 hd_size;      /* +0x10 */
    u32 bd_size;      /* +0x14 */
    s16 bank_id;      /* +0x18 */
    u8 port_idx;      /* +0x1A */
    s8 bd_flags;      /* +0x1B */
    s32 initialized;  /* +0x1C */
} EnbAudioBankSlot;

typedef struct EnbAudioSeqSlot {
    u32 seq_iop_addr; /* +0x00 */
    s32 active;       /* +0x04 */
    s32 bank_idx;     /* +0x08 */
    s32 seq_size;     /* +0x0C */
} EnbAudioSeqSlot;

typedef struct EnbAudioVoiceSlot {
    s8 bank;          /* +0x00 */
    u8 prog;          /* +0x01 */
    u8 note;          /* +0x02 */
    s8 key_slot;      /* +0x03 (-1 = free) */
} EnbAudioVoiceSlot;

typedef struct EnbAudioStreamParam {
    s32 flags;        /* +0x00 (-1 = free) */
    s32 mode;         /* +0x04 */
    s16 left_vol;     /* +0x08 */
    s16 right_vol;    /* +0x0A */
    s32 spu_addr;     /* +0x0C */
    s32 size;         /* +0x10 */
    s16 loop_start;   /* +0x14 */
    s16 pitch;        /* +0x16 */
} EnbAudioStreamParam;

typedef struct EnbAudioMidiNoteFlushPacket {
    u16 left_vol[16];     /* +0x00 */
    u16 right_vol[16];    /* +0x20 */
    u32 bank_iop_hd[16];  /* +0x40 */
    s16 prog[16];         /* +0x80 */
    s16 voice_idx[16];    /* +0xA0 */
} EnbAudioMidiNoteFlushPacket;

typedef struct EnbAudioMidiFlushVoice {
    s32 volume;       /* +0x00 */
    s32 pan;          /* +0x04 */
    u32 reserved_08;  /* +0x08 */
    u32 reserved_0c;  /* +0x0C */
} EnbAudioMidiFlushVoice;

typedef struct EnbAudioBgmStartDesc {
    u32 reserved_00;  /* +0x00 */
    s32 mode;         /* +0x04 */
    s16 left_vol;     /* +0x08 */
    s16 right_vol;    /* +0x0A */
    s16 spu_lo;       /* +0x0C */
    s16 pad_0e;       /* +0x0E */
    s16 size_lo;      /* +0x10 */
    s16 pad_12;       /* +0x12 */
    s16 loop_start;   /* +0x14 */
    s16 pitch;        /* +0x16 */
} EnbAudioBgmStartDesc;

typedef struct EnbAudioListenerState {
    u8 pad_00[0x60];         /* +0x000 */
    s32 active_id;           /* +0x060 */
    u8 pad_64[0x24];         /* +0x064 */
    u8 spatial_mode;         /* +0x088 */
    u8 pad_89;               /* +0x089 */
    u8 se_master_vol;        /* +0x08A */
    u8 bgm_master_vol;       /* +0x08B */
    u8 stream_master_vol;    /* +0x08C */
    u8 pad_8d[0x13];         /* +0x08D */
    EnbVec4f world_pos;      /* +0x0A0 */
    f32 yaw;                 /* +0x0B0 */
    u8 pad_b4[0x4C];         /* +0x0B4 */
    s32 cfg_enabled;         /* +0x100 */
    s32 cfg_max_voices;      /* +0x104 */
    f32 cfg_dist_scale;      /* +0x108 */
    f32 cfg_gain_scale;      /* +0x10C */
    f32 cfg_forward_offset;  /* +0x110 */
    u8 cfg_active_flag;      /* +0x114 */
    u8 pad_115[0x2B];        /* +0x115 */
} EnbAudioListenerState;

STATIC_ASSERT(sizeof(EnbAudioListenerState) == 0x140U, "EnbAudioListenerState size mismatch");

typedef struct EnbAudioBankEntry {
    u8 reserved_00[4];       /* +0x00 */
    u8 prog;                 /* +0x04 */
    u8 base_volume;          /* +0x05 */
    u8 loop_mode;            /* +0x06 */
    u8 note;                 /* +0x07 */
    u8 reserved_08[4];       /* +0x08 */
    f32 min_dist;            /* +0x0C */
    f32 max_dist;            /* +0x10 */
    u8 reserved_14[0x0C];    /* +0x14 */
} EnbAudioBankEntry;

STATIC_ASSERT(sizeof(EnbAudioBankEntry) == 0x20U, "EnbAudioBankEntry size mismatch");

typedef struct EnbAudioBankHeader {
    u32 magic;               /* +0x00 */
    s16 entry_count;         /* +0x04 */
    s16 reserved_06;         /* +0x06 */
    u32 reserved_08;         /* +0x08 */
    u32 reserved_0c;         /* +0x0C */
    EnbAudioBankEntry entries[1]; /* +0x10 */
} EnbAudioBankHeader;

typedef struct EnbAudioEmitterRequest {
    s8 reserved_00;          /* +0x00 */
    s8 spatial_mode;         /* +0x01 */
    s8 reserved_02;          /* +0x02 */
    s8 loop_mode;            /* +0x03 */
    const EnbVec4f *pos_ptr; /* +0x04 */
    f32 max_dist;            /* +0x08 */
    s16 base_volume;         /* +0x0C */
    s16 reserved_0e;         /* +0x0E */
    u8 pad_10[0x10];         /* +0x10 */
    EnbVec4f inline_pos;     /* +0x20 */
    u8 pad_30[0x0C];         /* +0x30 */
    s32 prog;                /* +0x3C */
    u16 reserved_40;         /* +0x40 */
    s16 bank_slot;           /* +0x42 */
    u8 pad_44[0x04];         /* +0x44 */
    s16 note;                /* +0x48 */
    u8 pad_4a[0x0E];         /* +0x4A */
    s8 allow_high_slots;     /* +0x58 */
    u8 pad_59[0x0B];         /* +0x59 */
    f32 min_dist;            /* +0x64 */
} EnbAudioEmitterRequest;

typedef struct EnbAudioEmitterSlot {
    s8 active;               /* +0x00 */
    s8 spatial_mode;         /* +0x01 */
    s8 reserved_02;          /* +0x02 */
    s8 loop_mode;            /* +0x03 */
    const EnbVec4f *pos_ptr; /* +0x04 */
    f32 max_dist;            /* +0x08 */
    s16 base_volume;         /* +0x0C */
    s16 current_volume;      /* +0x0E */
    u8 pad_10[0x10];         /* +0x10 */
    EnbVec4f inline_pos;     /* +0x20 */
    s16 reserved_30;         /* +0x30 */
    s16 reserved_32;         /* +0x32 */
    s16 reserved_34;         /* +0x34 */
    s16 reserved_36;         /* +0x36 */
    s32 elapsed_ticks;       /* +0x38 */
    u32 reserved_3c;         /* +0x3C */
    s16 state;               /* +0x40 */
    s16 bank_slot;           /* +0x42 */
    s16 prog;                /* +0x44 */
    s16 voice_idx;           /* +0x46 */
    s16 note;                /* +0x48 */
    s16 current_pan;         /* +0x4A */
    s16 last_pan_unused;     /* +0x4C */
    s16 bank_sub_idx;        /* +0x4E */
    s32 distance_mm;         /* +0x50 */
    u32 instance_id;         /* +0x54 */
    s8 allow_high_slots;     /* +0x58 */
    u8 pad_59[0x0B];         /* +0x59 */
    f32 min_dist;            /* +0x64 */
    f32 prev_azimuth;        /* +0x68 */
    s32 azimuth_init_flag;   /* +0x6C */
    s8 muted;                /* +0x70 */
    u8 pad_71[0x0F];         /* +0x71 */
} EnbAudioEmitterSlot;

typedef struct EnbSoundControllerVtable {
    u32 null_slot_00;
    u32 null_slot_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 terminator_0c;
} EnbSoundControllerVtable;

/* Embedded at EnbSoundSystem +0x150 (size 0x24F0). */
typedef struct EnbSoundController {
    const EnbSoundControllerVtable *vtable; /* +0x0000 */
    void *listener_state;                   /* +0x0004 */
    u8 pad_08[0x08];                        /* +0x0008 */
    f32 work_matrix[4][4];                  /* +0x0010 */
    s32 channel_slots[2][8];                /* +0x0050 */
    EnbAudioBankHeader *bank_headers[ENB_AUDIO_BANK_MAX]; /* +0x0090 */
    EnbAudioEmitterSlot emitters[64];       /* +0x00D0 */
    s32 active_emitter_count;               /* +0x20D0 */
    u8 pad_20d4[0x0C];                      /* +0x20D4 */
    EnbAudioMidiFlushVoice voice_flush[64]; /* +0x20E0 */
    s32 active_oneshot_count;               /* +0x24E0 */
    u32 next_instance_id;                   /* +0x24E4 */
    u8 pad_24e8[0x08];                      /* +0x24E8 */
} EnbSoundController;

typedef struct EnbSoundSystemVtable {
    u32 null_slot_00;
    u32 null_slot_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 terminator_0c;
} EnbSoundSystemVtable;

typedef struct EnbSoundStreamPair {
    s32 left_slot;
    s32 right_slot;
} EnbSoundStreamPair;

typedef struct EnbStreamTrackInfo {
    void *sample_ptr;     /* +0x00 */
    u32 sample_rate;      /* +0x04 */
    u32 sample_size;      /* +0x08 */
    s16 vol_left;         /* +0x0C */
    s16 vol_right;        /* +0x0E */
} EnbStreamTrackInfo;

typedef struct EnbStreamAssetBundle {
    void *hd_ptr;         /* +0x00 */
    void *bd_ptr;         /* +0x04 */
    s32 relocated;        /* +0x08 */
} EnbStreamAssetBundle;

typedef struct EnbIopStreamDriverState {
    void *iop_buf;        /* +0x00 */
    s32 buf_size;         /* +0x04 */
    u8 *ee_sample_ptr;    /* +0x08 */
    u32 sample_size;      /* +0x0C */
    u32 sample_rate;      /* +0x10 */
    s32 dma_id;           /* +0x14 */
    s16 vol_left;         /* +0x18 */
    s16 vol_right;        /* +0x1A */
    u8 state;             /* +0x1C */
    u8 pad_1d;            /* +0x1D */
    u8 started_flag;      /* +0x1E */
    u8 loop_flag;         /* +0x1F */
} EnbIopStreamDriverState;

typedef struct EnbStreamAudioPlayerVtable {
    u32 null_slot_00;
    u32 null_slot_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 terminator_0c;
} EnbStreamAudioPlayerVtable;

/* Positional 3D audio stream player embedded at EnbSoundSystem +0x2640 (size 0x70). */
typedef struct EnbStreamAudioPlayer {
    const EnbStreamAudioPlayerVtable *vtable; /* +0x00 */
    u8 pad_04[0x0C];                          /* +0x04 */
    f32 default_pos[4];                       /* +0x10 */
    f32 *source_pos;                          /* +0x20 */
    u32 reserved_24;                          /* +0x24 */
    s32 base_volume;                          /* +0x28 */
    s32 current_volume;                       /* +0x2C */
    s32 current_pan;                          /* +0x30 */
    s32 reserved_34;                          /* +0x34 */
    s32 reserved_38;                          /* +0x38 */
    void *hd_data;                            /* +0x3C */
    void *bd_data;                            /* +0x40 */
    EnbStreamTrackInfo track_info;            /* +0x44 */
    u8 loop_enabled;                          /* +0x54 */
    u8 is_playing;                            /* +0x55 */
    u8 pad_56[2];                             /* +0x56 */
    f32 fade_elapsed;                         /* +0x58 */
    f32 fade_duration;                        /* +0x5C */
    void *listener_state;                     /* +0x60 */
    f32 prev_azimuth;                         /* +0x64 */
    s32 azimuth_init_flag;                    /* +0x68 */
    u32 pad_6c;                               /* +0x6C */
} EnbStreamAudioPlayer;

typedef struct EnbSoundSystem {
    const EnbSoundSystemVtable *vtable;     /* +0x0000 */
    u8 pad_04[0x0C];                        /* +0x0004 */
    EnbAudioListenerState listener_state;   /* +0x0010 */
    EnbSoundController controller;          /* +0x0150 */
    EnbStreamAudioPlayer stream_player;     /* +0x2640 */
    s32 active_bgm_bank;                    /* +0x26B0 */
    s32 stream_pair_idx;                    /* +0x26B4 */
    s32 stream_pair_alt_idx;                /* +0x26B8 */
    EnbSoundStreamPair stream_pairs[2];     /* +0x26BC */
    u32 initialized_flags;                  /* +0x26CC */
} EnbSoundSystem;


/* Super-Wave B Types (audio.h) */

typedef struct EnbReverbRegion {
    char name[32];
    f32 x_min;
    f32 z_min;
    f32 x_max;
    f32 z_max;
    s32 reverb_id;
} EnbReverbRegion;

typedef struct EnbReverbRegionArray {
    EnbReverbRegion *regions;
    s32 count;
    u8 owned;
    u8 tail_padding[3];
} EnbReverbRegionArray;

typedef struct EnbReverbRegionTable {
    const void *vtable;
    EnbReverbRegionArray storage;
} EnbReverbRegionTable;

typedef struct EnbSfxEmitter {
    const void *vtable;
    s32 ref_count;
    const void *sub_vtable_08;
    u8 emitter_body[0x10C];
    const void *inner_vtable;
    u8 inner_tail[0x34];
} EnbSfxEmitter;

typedef struct EnbVoiceMemory {
    EnbOwnedMemBuf base_buf;
    s32 ref_count;
    u8 reserved_14[0x20];
} EnbVoiceMemory;

typedef struct EnbAudioVoiceSubSlot {
    const void *vtable;
    u8 reserved_04[0x0C];
    EnbArrayStorage entry_array;
} EnbAudioVoiceSubSlot;

typedef struct EnbAudioEmitterNode {
    const void *vtable;
    u8 reserved_04[0x0C];
    EnbArrayStorage entry_array;
} EnbAudioEmitterNode;

typedef struct EnbAudioEmitterHolder {
    const void *vtable;
    const void *sub_vtable;
    u32 reserved_08;
    u32 emitter_state;
} EnbAudioEmitterHolder;

typedef struct EnbVoiceBankSlot {
    EnbArrayStorage voice_array;
    EnbAudioEmitterNode emitter_node;
    EnbAudioVoiceSubSlot sub_slot;
} EnbVoiceBankSlot;

typedef struct EnbReverbController {
    const void *vtable;
    u8 reverb_sub[0x154C];
    EnbSfxEmitter reverb_emitter;
    EnbSfxEmitter bank_emitter;
    struct EnbSceneInstance *active_scene;
} EnbReverbController;


/* Super-Wave E Types (audio.h) */

/* SwE c2 */
/* Super-Wave E Cluster C2: Echo Sound System & Param Database Views */
typedef struct EnbSoundBankMetaView {
    const char *bank_name;
    s16 sub_idx;
    s16 bank_idx;
    void *raw_header;
    u32 reserved_0c;
} EnbSoundBankMetaView;

typedef struct EnbSoundBankEntryView {
    const EnbSoundBankMetaView *meta;
    EnbOwnedMemBuf hd_buf;
    EnbOwnedMemBuf bd_buf;
} EnbSoundBankEntryView;

typedef struct EnbSoundParamDbView {
    u32 reserved_00[6];
    s32 count;
    EnbSoundBankEntryView *entries;
} EnbSoundParamDbView;

typedef struct EnbAudioListenerCfgView {
    u8 sound_mode;
    u8 pad_01[3];
    f32 bgm_vol;
    f32 se_vol;
    f32 stream_vol;
} EnbAudioListenerCfgView;

typedef struct EnbAudioListenerCfgCopyView {
    s32 cfg_enabled;
    s32 cfg_max_voices;
    f32 cfg_dist_scale;
    f32 cfg_gain_scale;
    f32 cfg_forward_offset;
    u8 cfg_active_flag;
    u8 pad_15[3];
} EnbAudioListenerCfgCopyView;

typedef struct EnbCoreSoundSettingsView {
    s32 cfg_enabled;
    s32 cfg_max_voices;
    f32 cfg_dist_scale;
    f32 cfg_gain_scale;
    f32 cfg_forward_offset;
    u8 cfg_active_flag;
    u8 pad_15[11];
    f32 stream_gain;
} EnbCoreSoundSettingsView;

typedef struct EnbCoreEnvSoundView {
    u8 pad_00[0xA4];
    EnbCoreSoundSettingsView *audio_sub;
} EnbCoreEnvSoundView;

typedef struct EnbStayBgmCfgNodeView {
    u32 reserved_00;
    s32 bank_slot_count;
} EnbStayBgmCfgNodeView;

typedef struct EnbStayBgmCfgHolderView {
    u32 reserved_00;
    EnbStayBgmCfgNodeView *bgm_cfg;
} EnbStayBgmCfgHolderView;

typedef struct EnbStayBgmCfgRootView {
    u8 pad_00[0x1C];
    EnbStayBgmCfgHolderView *sub_1c;
} EnbStayBgmCfgRootView;

typedef struct EnbEchoStreamCtrlView {
    u8 pad_00[5];
    s8 active_slot;
    u8 pad_06[0x4A2];
} EnbEchoStreamCtrlView;

typedef struct EnbEchoSoundBankSlot {
    const EnbAudioBgmStartDesc *bgm_desc;
    s32 mode;
    s16 left_vol;
    s16 right_vol;
    s16 spu_lo;
    s16 size_lo;
    s16 loop_start;
    s16 pitch;
    s32 reverb_depth;
    s32 stream_handle;
} EnbEchoSoundBankSlot;

typedef struct EnbEchoSoundSystemView {
    const void *vtable;
    u8 reserved_04[0x0C];
    EnbSoundSystem sound_sys;
    char stay_scene_name[32];
    EnbEchoStreamCtrlView stream_ctrl;
    EnbAudioListenerCfgView listener_cfg;
    EnbArrayStorage bank_slots;
    s32 active_bgm_slot;
    s32 current_reverb_depth;
    s32 prev_reverb_depth;
    s32 target_reverb_depth;
    f32 reverb_fade_dur;
    f32 reverb_fade_elapsed;
    u32 pad_2bdc;
} EnbEchoSoundSystemView;

typedef struct EnbStayBgmEntryView {
    s32 mode;
    s32 vol;
    s16 spu_lo;
    s16 size_lo;
    s32 pitch;
    s32 reverb_depth;
} EnbStayBgmEntryView;

typedef struct EnbStayBgmTableView {
    s32 count;
    EnbStayBgmEntryView entries[1];
} EnbStayBgmTableView;

typedef struct EnbStaySoundTagView {
    u8 pad_00[0x10];
    EnbStayBgmTableView *bgm_table;
} EnbStaySoundTagView;

typedef struct EnbSoundParamDbHeaderView {
    u32 reserved_00[2];
    u32 table_offset;
    void *table_ptr;
} EnbSoundParamDbHeaderView;

typedef struct EnbSoundParamEntryView {
    const char *name;
    u32 param_04;
} EnbSoundParamEntryView;

typedef struct EnbSoundParamFileHeader {
    u32 magic;
    s32 entry_count;
    const char *string_table;
    u32 reserved_0c;
    EnbSoundParamEntryView entries[1];
} EnbSoundParamFileHeader;

typedef struct EnbSoundParamDbContainerView {
    EnbOwnedMemBuf header_buf;
    EnbArrayStorage entries;
} EnbSoundParamDbContainerView;

typedef struct EnbEchoDummyBgmDescView {
    const char *track_name;
    const char *bank_tag;
    s32 slot_id;
    s32 loop_flag;
    s32 fade_in_mode;
    s32 fade_out_mode;
    s32 priority;
} EnbEchoDummyBgmDescView;

typedef struct EnbStayIniScopeParserView {
    const void *ini_vtable;
    u8 ini_stream_body[0x214];
    EnbOwnedMemBuf tail_buf;
    u8 reserved_22c[0x100];
} EnbStayIniScopeParserView;

#endif /* TYPES_AUDIO_H */
