#ifndef CORE_RESOURCE_DIR_H
#define CORE_RESOURCE_DIR_H

#include "types/all_types.h"

s32 EnbResourceDirectory_Lookup(const void **entry_out, const EnbResourceDirectory *directory, s32 key_id);

#endif /* CORE_RESOURCE_DIR_H */
