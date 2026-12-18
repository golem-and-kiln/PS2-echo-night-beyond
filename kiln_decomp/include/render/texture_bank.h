#ifndef RENDER_TEXTURE_BANK_H
#define RENDER_TEXTURE_BANK_H

#include "types/all_types.h"

#define ENB_TEX_VRAM_BANK_COUNT 8U
#define ENB_TEX_NAME_CAPACITY 32U

void EnbTextureBank_Clear(EnbTextureBank *bank);
s32 EnbTextureBank_LoadFromBnd(EnbTextureBank *bank, const char *bnd_path);
s32 EnbTextureBank_RegisterFile(EnbTextureBank *bank, const char *path);
s32 EnbTextureBank_ResetAndAlloc(EnbTextureBank *bank, s32 capacity);
void EnbTextureVramAlloc_FillTbpWords(u32 *tbp_words, s32 tbp_base);
void EnbTextureSlot_Reset(EnbTextureSlot *slot);
s32 EnbTextureSlot_LoadFromMemEntry(
    EnbTextureSlot *slot,
    u32 *vram_cursors,
    const char *path,
    const EnbOwnedMemBuf *mem_entry);
s32 EnbTextureSlot_LoadFromFile(EnbTextureSlot *slot, u32 *vram_cursors, const char *path);

#endif /* RENDER_TEXTURE_BANK_H */
