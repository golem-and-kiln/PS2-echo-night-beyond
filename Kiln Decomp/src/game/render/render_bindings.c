/* Render-chain owner bindings for scene draw passes. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/render_bindings.h"

EnbRenderChainBinding *EnbRenderChainBinding_Init(EnbRenderChainBinding *binding, u32 owner_handle) {
    binding->primary_vtable = kEnbRenderChainBinding_PrimaryVtable;
    binding->secondary_vtable = kEnbRenderChainBinding_SecondaryVtable;
    binding->owner_handle = owner_handle;
    binding->status_word = 0;
    return binding;
}
