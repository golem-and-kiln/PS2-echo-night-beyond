#ifndef ACTOR_SFX_EMITTER_H
#define ACTOR_SFX_EMITTER_H

#include "types/all_types.h"
#include "actor/sfx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EnbSfxEmitRule {
    s32 target_count;    /* +0x00 */
    s32 duration_frames; /* +0x04 */
    s32 max_cycles;      /* +0x08 (< 0 = infinite) */
} EnbSfxEmitRule;

typedef struct EnbSfxHeaderExt {
    s32 life_frames;     /* +0x00 */
    u32 reserved_04;     /* +0x04 */
    s32 burst_delay;     /* +0x08 */
} EnbSfxHeaderExt;

typedef struct EnbSfxConfigEntry {
    u32 reserved_00[3];           /* +0x00 */
    const EnbSfxEffectDesc *desc; /* +0x0C */
} EnbSfxConfigEntry;

typedef struct EnbSfxConfigRecord {
    u32 reserved_00[4];               /* +0x00 */
    s32 count;                        /* +0x10 */
    const EnbSfxConfigEntry **entries;/* +0x14 */
} EnbSfxConfigRecord;

typedef struct EnbSfxEmitEntry {
    u8 active;                    /* +0x00 */
    u8 pad_01[3];                 /* +0x01 */
    const EnbSfxEffectDesc *desc; /* +0x04 */
    EnbSfxObject *parent_obj;     /* +0x08 */
    u32 reserved_0c[3];           /* +0x0C */
    f32 timer;                    /* +0x18 */
    s32 spawn_count;              /* +0x1C */
    s32 cycle_count;              /* +0x20 */
} EnbSfxEmitEntry;

typedef struct EnbSfxPtrArrayHead {
    const void *vtable; /* +0x00 */
    void **items;       /* +0x04 */
    s32 count;          /* +0x08 */
    s32 capacity;       /* +0x0C */
} EnbSfxPtrArrayHead;

typedef struct EnbSfxEmitterObjArray {
    EnbSfxPtrArrayHead head;       /* +0x00..+0x0F */
    EnbSfxObject *inline_items[64];/* +0x10..+0x10F */
} EnbSfxEmitterObjArray;

typedef struct EnbSfxEmitterEntryArray {
    EnbSfxPtrArrayHead head;         /* +0x00..+0x0F */
    EnbSfxEmitEntry *inline_items[64];/* +0x10..+0x10F */
} EnbSfxEmitterEntryArray;

typedef struct EnbSfxEmitterState {
    const void *vtable;                  /* +0x000 */
    s32 flags_or_ref;                    /* +0x004 */
    EnbSfxEmitterObjArray obj_array;     /* +0x008..+0x117 */
    EnbSfxEmitterEntryArray entry_array; /* +0x118..+0x227 */
    EnbSfxEmitEntry entries[64];         /* +0x228..+0xB27 */
} EnbSfxEmitterState;

typedef struct EnbSfxEmitterBindArg {
    EnbSfxEffectBindArg base; /* +0x00..+0x3B */
    void *emitter;            /* +0x3C */
} EnbSfxEmitterBindArg;

typedef struct EnbSfxRangePair3 {
    f32 max_x;
    f32 min_x;
    f32 max_y;
    f32 min_y;
    f32 max_z;
    f32 min_z;
} EnbSfxRangePair3;

void EnbSfxEmitter_ResetFields(void *emitter_raw);
u32 EnbSfxEmitter_StepPeriodicEntry(void *emitter_raw, void *entry_raw, const void *rule_raw);
u32 EnbSfxEmitter_StepBurstEntry(void *emitter_raw, void *entry_raw, const void *rule_raw);
u32 EnbSfxEmitter_IsEmpty(const void *emitter_raw);
void EnbSfxEmitter_PrepareRender(void *emitter_raw, void *render_ctx);
void EnbSfxEmitter_SpawnFromEntry(void *emitter_raw, void *entry_raw, s32 spawn_count);
void *EnbSfxEmitter_CreateEffectObject(void *emitter_raw, const void *bind_arg_raw);
void EnbSfxEmitter_Cleanup(void *emitter);
void EnbSfxEmitter_Update(void *emitter_raw, f32 dt);
void *EnbSfxBank_SpawnEmitter(
    const void *sfx_bank,
    s32 sfx_id,
    const void *pos_vec,
    const void *rot_vec,
    void *owner_raw);

void EnbSfxBind_AddRandomDegRangeXYZ(void *bind_arg_raw, const void *range_raw);
void EnbSfxBind_AddSymmetricRandomDegXYZ(void *bind_arg_raw, const void *vec_raw);
void EnbSfxBind_AddFixedDegXYZ(void *bind_arg_raw, const void *vec_raw);
void EnbSfxBind_NoopRot(void *bind_arg_raw, const void *cfg_raw);
void EnbSfxBind_AddRandomRangePos(void *bind_arg_raw, const void *range_raw);
void EnbSfxBind_AddSymmetricRandomPos(void *bind_arg_raw, const void *vec_raw);
void EnbSfxBind_AddFixedPos(void *bind_arg_raw, const void *vec_raw);
void EnbSfxBind_AddRotatedLocalOffset(void *bind_arg_raw, const void *offset_raw);
void EnbSfxBind_NoopPos(void *bind_arg_raw, const void *cfg_raw);
void *EnbSfxPtrArray_EraseAt(void *arr_raw, s32 index);
void *EnbSfxEntryPtrArray_EraseAt(void *arr_raw, s32 index);

#ifdef __cplusplus
}
#endif

#endif /* ACTOR_SFX_EMITTER_H */
