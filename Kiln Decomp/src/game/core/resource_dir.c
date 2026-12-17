/* Binary-search resource directory lookup by integer key. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/resource_dir.h"

s32 EnbResourceDirectory_Lookup(const void **entry_out, const EnbResourceDirectory *directory, s32 key_id) {
    const u8 *base_bytes = (const u8 *)directory;
    const u32 *offset_table = (const u32 *)(base_bytes + directory->offsets_table_offset);
    s32 low = 0;
    s32 high = directory->range_count - 1;

    *entry_out = NULL;
    while (low <= high) {
        s32 mid = (low + high) / 2;
        const EnbResourceRangeRecord *range = &directory->ranges[mid];

        if (range->max_key < key_id) {
            low = mid + 1;
        } else if (key_id < range->min_key) {
            high = mid - 1;
        } else {
            u32 slot_index = range->base_slot_index + (u32)(key_id - range->min_key);
            u32 data_offset = offset_table[slot_index];

            if (data_offset == 0) {
                return -3;
            }
            *entry_out = base_bytes + data_offset;
            return 0;
        }
    }
    return -2;
}
