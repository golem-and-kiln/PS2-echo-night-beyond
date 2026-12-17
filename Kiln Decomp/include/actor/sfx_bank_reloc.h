#ifndef ACTOR_SFX_BANK_RELOC_H
#define ACTOR_SFX_BANK_RELOC_H

#include "common.h"
#include "types/all_types.h"
#include "actor/sfx_types.h"

void EnbSfxEffectDesc_Relocate(EnbSfxEffectDesc *desc, const void *base_raw);
void EnbSfxBank_Relocate(void *bank_raw, u32 relocated_word);

#endif /* ACTOR_SFX_BANK_RELOC_H */
