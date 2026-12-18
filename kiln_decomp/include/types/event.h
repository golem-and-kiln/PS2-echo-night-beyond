#ifndef TYPES_EVENT_H
#define TYPES_EVENT_H

#include "common.h"
#include "types/objects.h"


/* Super-Wave E Types (event.h) */

/* SwE c4 */
/* ---- Super-Wave E C4 Types (Event) ---- */
typedef struct EnbEventScriptEntry {
    char script_name[32]; /* +0x00 */
    s32 ctrl_id;          /* +0x20 */
    u8 category;          /* +0x24 */
    u8 pad_25[3];         /* +0x25 */
} EnbEventScriptEntry;

typedef struct EnbEventScriptBank {
    u8 owned;                   /* +0x00 */
    u8 pad_01[3];               /* +0x01 */
    EnbEventScriptEntry *items; /* +0x04 */
    s32 count;                  /* +0x08 */
} EnbEventScriptBank;

typedef struct EnbEventScriptPtrPair {
    EnbEventScriptEntry **first;  /* +0x00 */
    EnbEventScriptEntry **second; /* +0x04 */
} EnbEventScriptPtrPair;

typedef struct EnbEventFogLinkEntry {
    char map_tag[16]; /* +0x00 */
    s32 fog_level;    /* +0x10 */
} EnbEventFogLinkEntry;

typedef struct EnbEventFogTagList {
    const EnbName32 *items; /* +0x00 */
    s32 count;              /* +0x04 */
} EnbEventFogTagList;

typedef struct EnbEventByteArray {
    const void *vtable;
    u8 *data;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbEventByteArray;

typedef struct EnbEventVoidPair {
    void *first;  /* +0x00 */
    void *second; /* +0x04 */
} EnbEventVoidPair;

typedef struct EnbEventDynArrayScriptPtr {
    const void *vtable;
    EnbEventScriptEntry **items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbEventDynArrayScriptPtr;

typedef struct EnbEventDynArrayLinkPtr {
    const void *vtable;
    EnbDynArrayS32 **items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbEventDynArrayLinkPtr;

typedef struct EnbEventDynArrayFogLink {
    const void *vtable;
    EnbEventFogLinkEntry *items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbEventDynArrayFogLink;

typedef struct EnbEventObjectList {
    EnbEventScriptBank script_banks[3];       /* +0x00 */
    EnbEventDynArrayFogLink fog_links;        /* +0x24 */
    EnbEventDynArrayScriptPtr sorted_scripts; /* +0x40 */
    EnbDynArrayS32 link_keys;                 /* +0x5C */
    EnbEventDynArrayLinkPtr link_lists;       /* +0x78 */
} EnbEventObjectList;


/* Super-Wave F Types (event.h) */

/* SwF c4 */
/* ---- Super-Wave F C4 Types (Event Script VM) ---- */
typedef s32 (*EnbScriptCmpFn)(s32 lhs, s32 rhs);

typedef struct EnbEventScriptHostVtable {
    u32 reserved_00[5]; /* +0x00..+0x13 */
    void (*dispatch_event)(void *host, s32 fn_id, s32 arg1, void *payload); /* +0x14 */
    s32 (*get_var)(void *host, s32 var_id);                                 /* +0x18 */
    void (*set_var)(void *host, s32 var_id, s32 val);                       /* +0x1C */
    void (*set_flag)(void *host, s32 flag_id, s32 val);                     /* +0x20 */
    s32 (*check_cond)(void *host, s32 cond_id);                             /* +0x24 */
} EnbEventScriptHostVtable;

typedef struct EnbEventScriptHost {
    const EnbEventScriptHostVtable *vtable; /* +0x00 */
} EnbEventScriptHost;

typedef struct EnbEventScriptVm {
    u32 state_tag;       /* +0x00 */
    u8 *code_base;       /* +0x04 */
    u8 *pc;              /* +0x08 */
    u32 stack_head_ptr;  /* +0x0C */
    s32 *stack_base;     /* +0x10 */
    s32 *stack_sp;       /* +0x14 */
    u8 reserved_18[0x20];/* +0x18 */
    u32 wait_active;     /* +0x38 */
    u32 wait_ticks;      /* +0x3C */
    f32 wait_elapsed;    /* +0x40 */
    u32 pad_wait_slot;   /* +0x44 */
    u32 reserved_48;     /* +0x48 */
    f32 wait_timers[4];  /* +0x4C */
} EnbEventScriptVm;

#endif /* TYPES_EVENT_H */
