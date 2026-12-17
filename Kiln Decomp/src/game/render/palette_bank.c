/* CLUT palette slot lookup with fallback entry. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/palette_bank.h"

const EnbPaletteSlotEntry *EnbPaletteLookupBank_GetByByteKey(
    const EnbPaletteLookupBank *bank,
    const u8 *key_byte) {
    u32 entry_index = *key_byte;

    if (entry_index < bank->entry_count) {
        return &bank->entries[entry_index];
    }
    return &kEnbPalette_DefaultFallbackEntry;
}
