#ifndef RENDER_PALETTE_BANK_H
#define RENDER_PALETTE_BANK_H

#include "types/all_types.h"

const EnbPaletteSlotEntry *EnbPaletteLookupBank_GetByByteKey(
    const EnbPaletteLookupBank *bank,
    const u8 *key_byte);

#endif /* RENDER_PALETTE_BANK_H */
