#ifndef AUDIO_SFX_BANK_LOADER_H
#define AUDIO_SFX_BANK_LOADER_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

#ifndef ENB_SWG_C3_AUDIO_BANK_TYPES_DEFINED
#define ENB_SWG_C3_AUDIO_BANK_TYPES_DEFINED

/* Vtable slice for VMD model slots inside EnbSfxDataBank (slots +0x0C and +0x10). */
typedef struct EnbSfxVmdSlotVtable {
    u32 reserved_00[3];
    s32 (*load_mlt)(void *self, const char *path);
    void (*cleanup)(void *self);
} EnbSfxVmdSlotVtable;

typedef struct EnbSfxVmdSlotObj {
    const EnbSfxVmdSlotVtable *vtable;
    u8 raw_body[0xAF4];
} EnbSfxVmdSlotObj;

/* SFX resource bank managing .bin configs, .mlt VMD models, and .tex sprite banks. */
typedef struct EnbSfxDataBank {
    const void *vtable;           /* +0x00 */
    EnbArrayStorage cfg_storage;  /* +0x04..+0x0F */
    EnbArrayStorage mdl_storage;  /* +0x10..+0x1B */
    EnbArrayStorage tex_storage;  /* +0x1C..+0x27 */
} EnbSfxDataBank;

#endif /* ENB_SWG_C3_AUDIO_BANK_TYPES_DEFINED */

/* Cross-cluster external callee in Super-Wave G C4 (0x001D0840). */
void EnbSfxConfig_RelocateAndInit(void *sfx_bin, s32 sfx_id);

void EnbSfxDataBank_LoadResources(void *bank_raw);
s32 EnbSfxDataBank_AllocTexArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
s32 EnbSfxDataBank_AllocModelArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
void *EnbSfxVmdModelSlot_Construct(void *slot_raw);
void *EnbSceneVmdModelBase_Construct(void *slot_raw, s16 arena_reg);
void *EnbSfxDataBank_GetConfigPtr(void *bank_raw, u32 index);
EnbTextureBank *EnbSfxDataBank_GetTexPtr(void *bank_raw, u32 index);
void *EnbSfxDataBank_GetModelPtr(void *bank_raw, u32 index);
void EnbGhostActiveSlot_Cleanup(void *slot);

#endif /* AUDIO_SFX_BANK_LOADER_H */
