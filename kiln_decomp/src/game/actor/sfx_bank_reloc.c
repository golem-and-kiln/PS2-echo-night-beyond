#include "actor/sfx_bank_reloc.h"

static void enb_sfx_reloc_field(EnbSfxFieldRef *field, const void *base_raw) {
    union {
        const void *ro;
        u8 *rw;
    } base_conv;

    if (field->rel_offset != 0U) {
        base_conv.ro = base_raw;
        field->ptr = base_conv.rw + field->rel_offset;
    }
}

static void enb_sfx_reloc_track_array(EnbSfxDescTrackArray *arr, const void *base_raw) {
    EnbSfxFieldRef *entries;
    s32 i;

    if (arr == NULL) {
        return;
    }

    enb_sfx_reloc_field(&arr->ref_04, base_raw);
    enb_sfx_reloc_field(&arr->items, base_raw);
    entries = arr->items.ptr;
    for (i = 0; i < arr->count; i++) {
        enb_sfx_reloc_field(&entries[i], base_raw);
    }
}

/* 0x001D0610 */
void EnbSfxEffectDesc_Relocate(EnbSfxEffectDesc *desc, const void *base_raw) {
    EnbSfxSubData0C *sub_0c;
    EnbSfxDescTrackArray *render_desc;
    EnbSfxDescTrackArray *behavior_desc;

    enb_sfx_reloc_field(&desc->name, base_raw);
    enb_sfx_reloc_field(&desc->behavior_desc, base_raw);
    enb_sfx_reloc_field(&desc->render_desc, base_raw);
    enb_sfx_reloc_field(&desc->ref_18, base_raw);
    enb_sfx_reloc_field(&desc->ref_1c, base_raw);
    enb_sfx_reloc_field(&desc->ref_20, base_raw);
    enb_sfx_reloc_field(&desc->header, base_raw);
    enb_sfx_reloc_field(&desc->sub_0c, base_raw);

    sub_0c = desc->sub_0c.ptr;
    if (sub_0c != NULL) {
        enb_sfx_reloc_field(&sub_0c->ref_04, base_raw);
        enb_sfx_reloc_field(&sub_0c->ref_0c, base_raw);
        enb_sfx_reloc_field(&sub_0c->ref_14, base_raw);
    }

    render_desc = desc->render_desc.ptr;
    enb_sfx_reloc_track_array(render_desc, base_raw);

    behavior_desc = desc->behavior_desc.ptr;
    enb_sfx_reloc_track_array(behavior_desc, base_raw);
}

/* 0x001D0840 */
void EnbSfxBank_Relocate(void *bank_raw, u32 relocated_word) {
    EnbSfxBank *bank = bank_raw;
    EnbSfxFieldRef *entries;
    s32 i;

    bank->relocated_flag = relocated_word;
    enb_sfx_reloc_field(&bank->name, bank);
    enb_sfx_reloc_field(&bank->entries, bank);
    entries = bank->entries.ptr;
    for (i = 0; i < bank->entry_count; i++) {
        enb_sfx_reloc_field(&entries[i], bank);
        EnbSfxEffectDesc_Relocate(entries[i].ptr, bank);
    }
}
