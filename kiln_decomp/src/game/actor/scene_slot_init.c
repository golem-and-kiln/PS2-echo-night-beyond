/* Echo Night - Beyond scene slot and tint default constructors. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "actor/scene_slot_init.h"

static EnbSceneLinkSlot *EnbSceneLinkSlot_ResetCommon(EnbSceneLinkSlot *slot)
{
    slot->first_word = 0U;
    slot->second_word = 0U;
    slot->active_flag = 0U;
    return slot;
}

EnbSceneRenderTint *EnbSceneRenderTint_InitDefaults(EnbSceneRenderTint *tint)
{
    tint->enabled_primary = 1U;
    tint->scale_x = 1.0f;
    tint->scale_y = 1.0f;
    tint->scale_z = 1.0f;
    tint->active_flag = 1U;
    tint->secondary_clear = 0U;
    tint->blend_weight = 0.5f;
    tint->flag_a = 1U;
    tint->flag_b = 1U;
    return tint;
}

EnbSceneHandleSlot *EnbSceneHandleSlot_Clear(EnbSceneHandleSlot *slot)
{
    slot->handle_word = 0U;
    return slot;
}

EnbSceneLinkSlot *EnbSceneLinkSlot_Reset0(EnbSceneLinkSlot *slot)
{
    return EnbSceneLinkSlot_ResetCommon(slot);
}

EnbSceneLinkSlot *EnbSceneLinkSlot_Reset1(EnbSceneLinkSlot *slot)
{
    return EnbSceneLinkSlot_ResetCommon(slot);
}

EnbSceneLinkSlot *EnbSceneLinkSlot_Reset2(EnbSceneLinkSlot *slot)
{
    return EnbSceneLinkSlot_ResetCommon(slot);
}

EnbSceneLinkSlot *EnbSceneLinkSlot_Reset3(EnbSceneLinkSlot *slot)
{
    return EnbSceneLinkSlot_ResetCommon(slot);
}

EnbSceneLinkSlot *EnbSceneLinkSlot_Reset4(EnbSceneLinkSlot *slot)
{
    return EnbSceneLinkSlot_ResetCommon(slot);
}

EnbSceneLinkSlot *EnbSceneLinkSlot_Reset5(EnbSceneLinkSlot *slot)
{
    return EnbSceneLinkSlot_ResetCommon(slot);
}

EnbSceneLinkSlot *EnbSceneLinkSlot_Reset6(EnbSceneLinkSlot *slot)
{
    return EnbSceneLinkSlot_ResetCommon(slot);
}
