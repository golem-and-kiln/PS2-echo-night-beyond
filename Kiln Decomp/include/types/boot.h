#ifndef TYPES_BOOT_H
#define TYPES_BOOT_H

#include "common.h"
#include "types/objects.h"

/* C++ new[] allocation prefix header placed 16 bytes before array elements. */
typedef struct EnbNewArrayHeader {
    u32 elem_size;
    u32 elem_count;
    u32 reserved_08;
    u32 reserved_0c;
} EnbNewArrayHeader;

/* Fixed 32-byte ASCII/Shift-JIS debug label used in heap name registries. */
typedef struct EnbName32 {
    char text[32];
} EnbName32;

/* Global C++ atexit destructor node used by static singleton registration. */
typedef struct EnbAtexitNode {
    void *next;
    void *destructor_fn;
    void *object_ptr;
} EnbAtexitNode;

typedef struct EnbMemoryHeapVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void *(*alloc)(void *self, s32 size);
    void *(*alloc_aligned)(void *self, s32 size, s32 align);
    void *(*alloc_top)(void *self, s32 size);
    void *(*alloc_aligned_top)(void *self, s32 size, s32 align);
    s32 (*free_block)(void *self, void *ptr);
    void *(*op_new)(void *self, u32 size);
    void (*op_delete)(void *self, void *ptr);
} EnbMemoryHeapVtable;

/* Owned byte-buffer vtable (shared by scene cursor and owned buffer wrapper). */
typedef struct EnbOwnedMemBufVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void *(*alloc)(void *self, s32 size);
    void (*free_buf)(void *self, void *ptr);
} EnbOwnedMemBufVtable;

/* Embedded/generic container destructor vtable. */
typedef struct EnbContainerVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
} EnbContainerVtable;

/* Top-level memory manager vtable. */
typedef struct EnbMemoryArenaVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void *(*alloc)(void *self, s32 size);
    void (*free_ptr)(void *self, void *ptr);
} EnbMemoryArenaVtable;

/* Base heap controller (0x24 bytes on PS2). */
typedef struct EnbMemoryHeap {
    const EnbMemoryHeapVtable *vtable;
    u8 initialized;
    u8 pad_05[3];
    void *buffer_base;
    u32 buffer_size;
    u32 alignment;
    u32 magic_tag;
    s32 used_bytes;
    u32 total_bytes;
    void *cursor_block;
} EnbMemoryHeap;

/* Owned buffer helper (0x10 bytes on PS2). */
typedef struct EnbOwnedMemBuf {
    const EnbOwnedMemBufVtable *vtable;
    void *data;
    u32 size;
    u8 owned;
    u8 pad_0d[3];
} EnbOwnedMemBuf;

/* Scene heap extending EnbMemoryHeap with reverse/top-down sub-buffer toggle (0x38 bytes on PS2). */
typedef struct EnbSceneHeap {
    EnbMemoryHeap base;
    EnbOwnedMemBuf cursor;
    u8 reverse_alloc_mode;
    u8 pad_35[3];
} EnbSceneHeap;

/* Backing dynamic buffer descriptor (0x0C bytes on PS2). */
typedef struct EnbArrayStorage {
    void *data;
    s32 capacity;
    u8 owned;
    u8 pad_09[3];
} EnbArrayStorage;

/* Dynamic array of 32-bit integers/IDs (0x1C bytes on PS2). */
typedef struct EnbDynArrayS32 {
    const EnbContainerVtable *vtable;
    s32 *items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbDynArrayS32;

/* Dynamic array of heap/object pointers (0x1C bytes on PS2). */
typedef struct EnbDynArrayPtr {
    const EnbContainerVtable *vtable;
    void **items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbDynArrayPtr;

/* Dynamic array of 32-byte fixed debug strings (0x1C bytes on PS2). */
typedef struct EnbDynArrayName32 {
    const EnbContainerVtable *vtable;
    EnbName32 *items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbDynArrayName32;

/* Inline 16-entry registered heap pointer array inside EnbStackHeap. */
typedef struct EnbInlineHeapPtrArray {
    const EnbContainerVtable *vtable;
    EnbMemoryHeap **items;
    s32 count;
    s32 capacity;
    EnbMemoryHeap *inline_data[16];
} EnbInlineHeapPtrArray;

/* Active-heap stack multiplexer (0x98 bytes on PS2 at arena +0xFC). */
typedef struct EnbStackHeap {
    EnbMemoryHeap base;
    EnbMemoryHeap **stack_top;
    EnbMemoryHeap *stack_slots[8];
    EnbInlineHeapPtrArray registered_heaps;
} EnbStackHeap;

/* RAII heap scope guard (0x08 bytes on PS2). */
typedef struct EnbHeapScopeGuard {
    s32 heap_id;
    u8 active;
    u8 pad_05[3];
} EnbHeapScopeGuard;

/* Global memory arena manager (0x208 bytes on PS2 at 0x002A4D70). */
typedef struct EnbMemoryManager {
    EnbMemoryHeap sys_heap;         /* +0x000 */
    EnbSceneHeap scene_heap;        /* +0x024 */
    EnbMemoryHeap mon_heap;         /* +0x05C */
    EnbMemoryHeap sfx_heap;         /* +0x080 */
    EnbMemoryHeap temporary_heap;   /* +0x0A4 */
    EnbMemoryHeap debug_heap;       /* +0x0C8 */
    EnbMemoryHeap *default_heaps[4];/* +0x0EC */
    EnbStackHeap stack_heap;        /* +0x0FC */
    EnbDynArrayS32 id_to_heap_keys; /* +0x194 */
    EnbDynArrayPtr id_to_heap_vals; /* +0x1B0 */
    EnbDynArrayS32 id_to_name_keys; /* +0x1CC */
    EnbDynArrayName32 id_to_name_vals; /* +0x1E8 */
    void *mem_tracker;              /* +0x204 */
} EnbMemoryManager;

/* EE scratchpad bump/qword allocator state (0x002AF400..0x002AF420). */
typedef struct EnbScratchHeapState {
    s32 current_qword_index;
    void *base_ptr;
    u32 total_qwords;
    u8 active;
} EnbScratchHeapState;

/* Intrusive doubly-linked heap block header (0x10 bytes on PS2, positive=free, negative=allocated). */
typedef struct EnbHeapBlockHeader {
    u32 magic_tag;
    s32 block_size;
    struct EnbHeapBlockHeader *prev;
    struct EnbHeapBlockHeader *next;
} EnbHeapBlockHeader;

/* Two-pointer iterator/cursor pair over heap block headers (0x08 bytes on PS2). */
typedef struct EnbHeapBlockIter {
    EnbHeapBlockHeader *anchor;
    EnbHeapBlockHeader *current;
} EnbHeapBlockIter;


/* Super-Wave D Types (boot.h) */

/* SwD c2 */
/* Super-Wave D Cluster C2: File Manager, Host/CDVD Streams & Bind Archive Types */

typedef struct EnbFilePathSpec {
    char path[0x100];
    s32 device_idx;
} EnbFilePathSpec;

typedef struct EnbFileHostIoStreamVtable {
    u32 reserved_00[2];
    void (*close)(void *self);
} EnbFileHostIoStreamVtable;

typedef struct EnbFileHostIoStream {
    const EnbFileHostIoStreamVtable *vtable;
    s32 fd;
    u8 pad_08[0x10];
} EnbFileHostIoStream;

typedef struct EnbFileSystemEx2Vtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    s32 (*get_file_size)(void *self, const char *path);
    s32 (*file_exists)(void *self, const char *path);
    s32 (*load_file)(void *self, EnbOwnedMemBuf *dst_buf, const char *path, s32 flags);
} EnbFileSystemEx2Vtable;

typedef struct EnbFileSystemEx2Obj {
    const EnbFileSystemEx2Vtable *vtable;
} EnbFileSystemEx2Obj;

typedef struct EnbFileSystemHandleObj {
    const void *vtable;
    void *bind_ptr;
    u8 fallback_flag;
    u8 pad_09[3];
} EnbFileSystemHandleObj;

typedef struct EnbFileBindHeader {
    void *base_data;
} EnbFileBindHeader;

typedef struct EnbFileBindEntry {
    u32 offset;
    u32 size;
} EnbFileBindEntry;

typedef struct EnbFileCdLookupOut {
    u32 lsn;
    u8 pad_04[0x0C];
} EnbFileCdLookupOut;

typedef struct EnbFileManagerObj {
    const void *vtable;
    u32 cdvd_handle;
    EnbFileBindHeader bind_header;
    u32 cdvd_lba;
    EnbOwnedMemBuf bind_buf;
} EnbFileManagerObj;

typedef struct EnbFileBindHandleObj {
    EnbFileBindHeader header;
    EnbOwnedMemBuf buf;
} EnbFileBindHandleObj;

typedef struct EnbFileTaskDispatchVtable {
    u32 reserved_00[4];
    s32 (*dispatch_msg)(void *self, s32 limit, u32 full_tag, const void *payload, s32 extra);
} EnbFileTaskDispatchVtable;

typedef struct EnbFileTaskDispatchObj {
    const EnbFileTaskDispatchVtable *vtable;
} EnbFileTaskDispatchObj;

typedef struct EnbFileMetaFieldRef {
    union {
        s32 rel_offset;
        void *ptr;
        const char *str;
    };
} EnbFileMetaFieldRef;

typedef struct EnbFileMetaNode {
    EnbFileMetaFieldRef name;
    EnbFileMetaFieldRef sub_a;
    u32 pad_08;
    EnbFileMetaFieldRef sub_b;
    EnbFileMetaFieldRef sub_c;
    u32 pad_14;
    EnbFileMetaFieldRef next;
} EnbFileMetaNode;

typedef struct EnbFileMetaTree {
    EnbFileMetaNode *root;
} EnbFileMetaTree;


/* Super-Wave E Types (boot.h) */

/* SwE c3 */
typedef struct EnbFromLogoBindSlot {
    u8 active_flag;
    u8 pad_01[3];
    EnbFileBindHandleObj bind_handle;
} EnbFromLogoBindSlot;


/* Super-Wave F Types (boot.h) */

/* SwF c2 */
/* ---- Super-Wave F C2 Types (Boot MemTracker) ---- */
typedef struct EnbMemTrackerPanelVtable {
    u32 reserved_00[3];
    void (*remove_child)(void *self, void *child);
} EnbMemTrackerPanelVtable;

typedef struct EnbMemTrackerPanel {
    const EnbMemTrackerPanelVtable *vtable; /* +0x00 */
    u8 reserved_04[0x58];                   /* +0x04 */
    s32 child_count;                        /* +0x5C */
    u8 reserved_60[0x428];                  /* +0x60 */
    u8 auto_prune;                          /* +0x488 */
    u8 pad_489[3];                          /* +0x489 */
} EnbMemTrackerPanel;

typedef struct EnbMemTrackerEntry {
    const void *vtable;        /* +0x00 */
    void *block;               /* +0x04 */
    u32 size;                  /* +0x08 */
    u32 serial;                /* +0x0C */
    char tag[32];              /* +0x10 */
    EnbMemTrackerPanel *panel; /* +0x30 */
    void *menu_item;           /* +0x34 */
} EnbMemTrackerEntry;

typedef struct EnbMemTrackerPairIter {
    void *key_ptr; /* +0x00 */
    void *val_ptr; /* +0x04 */
} EnbMemTrackerPairIter;

typedef struct EnbMemTracker {
    const void *vtable;          /* +0x000 */
    char label[16];              /* +0x004 */
    EnbMemoryManager *arena;     /* +0x014 */
    EnbDynArrayS32 heap_ids;     /* +0x018 */
    EnbDynArrayPtr folder_items; /* +0x034 */
    EnbMemTrackerEntry *blocks;  /* +0x050 */
    s32 block_count;             /* +0x054 */
    u8 blocks_owned;             /* +0x058 */
    u8 pad_59[3];                /* +0x059 */
    EnbDynArrayPtr *panels_ptr;  /* +0x05C */
    u8 reserved_60[0x100];       /* +0x060 */
    EnbDynArrayPtr panels;       /* +0x160 */
    u32 reserved_17c;            /* +0x17C */
    u32 next_serial;             /* +0x180 */
} EnbMemTracker;

/* SwF c3 */
/* ---- Super-Wave F C3 Types (Boot / CDVD Bind) ---- */
typedef struct EnbFileBindRecord {
    EnbFileBindEntry base; /* +0x00: offset (+0x00), size (+0x04) */
    u32 flags_08;          /* +0x08 */
    u32 name_offset;       /* +0x0C: byte offset of entry name inside archive */
} EnbFileBindRecord;

typedef struct EnbFileBindArchiveHeader {
    u8 header_00[0x10];    /* +0x00 */
    s32 entry_count;       /* +0x10 */
    u8 reserved_14[0x0C];  /* +0x14 */
} EnbFileBindArchiveHeader;

typedef struct EnbCdvdReadSpec {
    u32 lsn;               /* +0x00 */
    u32 size_bytes;        /* +0x04 */
    void *dst_buf;         /* +0x08 */
    u32 reserved_0c;       /* +0x0C */
} EnbCdvdReadSpec;

typedef struct EnbCdvdReadPair {
    void *dst;             /* +0x00 */
    u32 sector_count;      /* +0x04 */
} EnbCdvdReadPair;

typedef struct EnbCdvdHandle {
    const void *vtable;    /* +0x00 */
    u32 flags_04;          /* +0x04 */
} EnbCdvdHandle;

#endif /* TYPES_BOOT_H */
