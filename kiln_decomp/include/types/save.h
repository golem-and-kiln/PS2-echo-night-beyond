#ifndef TYPES_SAVE_H
#define TYPES_SAVE_H

#include "common.h"
#include "types/objects.h"

#define ENB_MC_PORT_MAX           3
#define ENB_MC_SLOT_MAX           5
#define ENB_MC_MAX_RETRIES        2
#define ENB_MC_MIN_FREE_BLOCKS    3
#define ENB_MC_CHUNK_SIZE         0x400U
#define ENB_MC_SLOT_CHUNK0_MAX    0x3FBU
#define ENB_MC_SLOT_CHUNKN_MAX    0x3FFU
#define ENB_MC_SLOT_PACKET_ALIGN  0x20U

#define ENB_MC_TYPE_PS2           2

#define ENB_MC_OPEN_RDONLY        0x0001
#define ENB_MC_OPEN_RDWR_EXISTING 0x0003
#define ENB_MC_OPEN_RDWR_CREAT    0x0203

#define ENB_MC_REQ_OK             0
#define ENB_MC_REQ_BUSY           1
#define ENB_MC_REQ_INVALID        (-1)

#define ENB_MC_STEP_POLL            0
#define ENB_MC_STEP_DONE            1
#define ENB_MC_STEP_ERR             (-1)
#define ENB_MC_STEP_BAD_TYPE        (-4)
#define ENB_MC_STEP_OPEN_READ_ABORT (-5)
#define ENB_MC_STEP_NO_SYS_SPACE    (-6)
#define ENB_MC_STEP_MC_IO_FAIL      (-8)
#define ENB_MC_STEP_ABORT           (-10)
#define ENB_MC_STEP_SYNC_LOST       (-11)
#define ENB_MC_STEP_GENERIC_FAIL    (-100)
#define ENB_MC_STEP_NO_FILE_SPACE   (-101)
#define ENB_MC_STEP_ABORT_POLL      (-200)
#define ENB_MC_ERR_CHECKSUM_FAIL    (-399)
#define ENB_MC_STEP_IO_FAIL         (-999)

#define ENB_MC_ERR_OK             0
#define ENB_MC_ERR_NO_CARD        1
#define ENB_MC_ERR_NOT_FOUND      3
#define ENB_MC_ERR_NO_SYS_SPACE   0x1F
#define ENB_MC_ERR_NO_SPACE       30
#define ENB_MC_ERR_DIR_MISSING    0x2D
#define ENB_MC_ERR_DIR_EXISTS     0x2E
#define ENB_MC_ERR_FORMAT_FAIL    0x32
#define ENB_MC_ERR_FORMAT_PENDING 0x33
#define ENB_MC_ERR_FORMAT_OK      0x34
#define ENB_MC_ERR_WRITE_PENDING  0x3C
#define ENB_MC_ERR_WRITE_FAIL     0x3D
#define ENB_MC_ERR_WRITE_OK       0x3E
#define ENB_MC_ERR_READ_PENDING   0x46
#define ENB_MC_ERR_READ_FAIL      0x47
#define ENB_MC_ERR_READ_OK        0x48
#define ENB_MC_ERR_GENERIC        100

typedef enum EnbMemCardCommand {
    ENB_MC_CMD_NONE = 0,
    ENB_MC_CMD_GET_INFO = 3,
    ENB_MC_CMD_GET_DIR = 4,
    ENB_MC_CMD_WRITE_SLOT = 5,
    ENB_MC_CMD_READ_SLOT = 6,
    ENB_MC_CMD_WRITE_FILE = 7,
    ENB_MC_CMD_COPY_HOST_FILE = 8,
    ENB_MC_CMD_FORMAT = 9,
    ENB_MC_CMD_CHDIR = 10,
    ENB_MC_CMD_MKDIR = 11,
    ENB_MC_CMD_READ_FILE = 12,
    ENB_MC_CMD_CHECK_DIR = 13
} EnbMemCardCommand;


/* Document, Inventory & Memory Card Slot Types (Super-Wave A, Cluster C1) */

typedef struct EnbDocPoseSample {
    s16 rot_x_centideg;
    s16 rot_y_centideg;
    s16 yaw_centirad;
    s16 reserved_06;
} EnbDocPoseSample;

typedef struct EnbDocPosePair {
    s32 *key_ptr;
    EnbDocPoseSample *sample;
} EnbDocPosePair;

typedef struct EnbDynArrayDocPose {
    const EnbContainerVtable *vtable;
    EnbDocPoseSample *items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbDynArrayDocPose;

typedef struct EnbDocItemBag {
    const EnbContainerVtable *vtable;
    u8 *items;
    s32 count;
    s32 capacity;
} EnbDocItemBag;

typedef struct EnbDocSpawnState {
    u8 area_flag;
    u8 reserved_01;
    u8 reserved_02;
    u8 reserved_03;
    EnbVec3f pos;
    u8 map_id;
    u8 room_id;
    u8 reserved_12;
    u8 reserved_13;
    f32 yaw;
    u8 door_id_a;
    u8 door_id_b;
    u8 reserved_1a;
    u8 reserved_1b;
} EnbDocSpawnState;

typedef struct EnbDocWatcher {
    u8 reserved[0x34];
} EnbDocWatcher;

typedef struct EnbDocCore {
    u8 header_data[0x98];
    EnbDynArrayS32 keys_a;
    EnbDynArrayS32 vals_a;
    EnbDynArrayS32 pose_keys;
    EnbDynArrayDocPose pose_vals;
    u32 flags_a[256];
    u8 flags_b[1024];
} EnbDocCore;

typedef struct EnbDocument {
    const EnbVtable *vtable;
    EnbDocCore core;
    s32 max_vitality_or_mode;
    f32 player_hp;
    EnbDocItemBag item_bag;
    u8 bag_storage[0x40];
    f32 play_time;
    s32 step_count;
    EnbDocSpawnState spawn;
    EnbDocWatcher watcher;
    char current_map_name[64];
} EnbDocument;

typedef struct EnbDocSaveRecord {
    f32 play_time;
    s32 step_count;
    u8 reserved_08[0x10];
    EnbDocSpawnState spawn;
    s32 max_vitality_or_mode;
    f32 player_hp;
    u8 items[64];
} EnbDocSaveRecord;

typedef struct EnbDocSaveSlotEntry {
    u8 status;
    u8 reserved_01;
    u8 reserved_02;
    u8 reserved_03;
    f32 play_time;
    u8 timestamp[8];
    u32 save_flags;
    s32 map_id;
    s32 area_id;
    EnbName32 label;
} EnbDocSaveSlotEntry;

typedef struct EnbDocSaveSlotList {
    s32 slot_tag;
    u8 valid_flag;
    u8 reserved_05[0x1F];
    EnbDocSaveSlotEntry slots[8];
} EnbDocSaveSlotList;

typedef struct EnbDocMcSlotSummary {
    s16 map_id;
    s16 area_id;
    f32 play_time;
    u32 save_flags;
    u8 reserved_0c[0x14];
} EnbDocMcSlotSummary;

typedef struct EnbDocMcHeader {
    u32 magic;
    u32 reserved_04;
    u32 slot_mask;
    s32 slot_tag;
    u8 reserved_10[0x10];
    EnbDocMcSlotSummary slots[8];
} EnbDocMcHeader;

typedef struct EnbDocMcDirEntry {
    u8 reserved_00[8];
    u8 timestamp[6];
    u16 year;
    u8 reserved_10[0x30];
} EnbDocMcDirEntry;

typedef struct EnbDocMcDir {
    EnbDocMcDirEntry *entries;
    s32 count;
} EnbDocMcDir;

typedef struct EnbDocItemTplEntry {
    u32 reserved_00;
    s32 item_id;
    u8 reserved_08[0x20];
} EnbDocItemTplEntry;

typedef struct EnbDocMemoTplEntry {
    char tag[20];
} EnbDocMemoTplEntry;

typedef struct EnbDocTemplateData {
    u8 reserved_00[0x18];
    EnbDocItemTplEntry *key_items;
    s32 key_item_count;
    u8 reserved_20[8];
    EnbDocMemoTplEntry *memos;
    s32 memo_count;
} EnbDocTemplateData;

typedef struct EnbItemTableEntry {
    u8 reserved_00[0x20];
    u8 flags_20;
    u8 reserved_21[3];
} EnbItemTableEntry;


/* Super-Wave C Types (save.h) */

/* SwC c1 */
typedef struct EnbDocGridSet {
    const void *vtable;
    const void *layer_vtable;
    union {
        u32 reserved_08;
        void *reserved_ptr;
    };
    u32 slot_count;
    u32 slot_capacity;
} EnbDocGridSet;

typedef struct EnbDocDynArrayPair {
    EnbDynArrayS32 first;
    EnbDynArrayPtr second;
} EnbDocDynArrayPair;

typedef struct EnbDocPoseKeyValPair {
    EnbDynArrayS32 keys;
    EnbDynArrayDocPose vals;
} EnbDocPoseKeyValPair;

typedef struct EnbDocCoreObj {
    const void *vtable;
    EnbDocGridSet grid_set;
    u8 inline_grid_buf[0x80];
    EnbDocDynArrayPair kv_pair;
    EnbDocPoseKeyValPair pose_pair;
    u32 flags_a[256];
    u8 flags_b[1024];
} EnbDocCoreObj;

typedef struct EnbDocWatcherObj {
    EnbDocItemBag bag;
    u8 bag_storage[0x40];
} EnbDocWatcherObj;

typedef struct EnbDocSpawnStateObj {
    const void *vtable;
    EnbDocGridSet grid_set;
    u8 inline_slots[0x20];
} EnbDocSpawnStateObj;


/* Super-Wave E Types (save.h) */

/* SwE c4 */
/* ---- Super-Wave E C4 Types (Save) ---- */
typedef struct EnbDocSaveCategoryDesc {
    const char *name; /* +0x00 */
    s32 start_offset; /* +0x04 */
    s32 flags;        /* +0x08 */
} EnbDocSaveCategoryDesc;

typedef struct EnbDocIntMapPair {
    s32 *key_ptr; /* +0x00 */
    s32 *val_ptr; /* +0x04 */
} EnbDocIntMapPair;

typedef struct EnbDocSavePoseSlot {
    s32 key;                 /* +0x00 */
    EnbDocPoseSample sample; /* +0x04 */
} EnbDocSavePoseSlot;

typedef struct EnbDocSaveCtrlSlot {
    s32 ctrl_id; /* +0x00 */
    s32 state;   /* +0x04 */
} EnbDocSaveCtrlSlot;

typedef struct EnbDocSavedEntityWork {
    s8 ctrl_offset; /* +0x00 */
    s8 flag_0;      /* +0x01 */
    s8 flag_1;      /* +0x02 */
    s8 pair_0;      /* +0x03 */
    s16 pair_1;     /* +0x04 */
    s8 flag_4;      /* +0x06 */
    s8 flag_5;      /* +0x07 */
} EnbDocSavedEntityWork;

typedef struct EnbDocSaveMemoSlot {
    s16 memo_id; /* +0x00 */
    s8 flag_a;   /* +0x02 */
    s8 flag_b;   /* +0x03 */
} EnbDocSaveMemoSlot;

typedef struct EnbDocSaveItemPair {
    s8 ctrl_offset; /* +0x00 */
    s8 flag_val;    /* +0x01 */
} EnbDocSaveItemPair;

typedef struct EnbDocSaveStage {
    u8 reserved_00[0x08];                     /* +0x0000 */
    s32 global_flag_a;                        /* +0x0008 */
    s32 global_flag_b;                        /* +0x000C */
    u8 reserved_10[0x8C];                     /* +0x0010 */
    EnbDocSavePoseSlot pose_slots[0x8C];      /* +0x009C */
    EnbDocSaveCtrlSlot ctrl_slots[0xC8];      /* +0x072C */
    EnbDocSavedEntityWork entity_works[0x3C]; /* +0x0D6C */
    EnbDocSaveMemoSlot memo_slots[0x82];      /* +0x0F4C */
    s16 short_flags_1154[0x82];               /* +0x1154 */
    s8 area_bytes_1258[0x3C];                 /* +0x1258 */
    s8 tail_flags_1294[0x1B];                 /* +0x1294 */
    EnbDocSaveItemPair item_pairs[0x0F];      /* +0x12AF */
    s8 item_flags_a[0x64];                    /* +0x12CD */
    s8 item_flags_b[0x0F];                    /* +0x1331 */
    s8 item_flags_c[0x28];                    /* +0x1340 */
    s8 tail_flags_1368[0x1B];                 /* +0x1368 */
    u8 pad_1383;                              /* +0x1383 */
} EnbDocSaveStage;

#endif /* TYPES_SAVE_H */
