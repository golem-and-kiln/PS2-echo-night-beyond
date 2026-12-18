/* Scene/ghost vtable destructors, noop stubs, and callback relay invocation. */

#include "field/scene_vtable_dtors.h"
#include "game_protos.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void *enb_scene_dtor_destroy_pair(
    void *self_raw,
    s16 delete_flag,
    const void *derived_vt,
    const void *base_vt) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        if (derived_vt != NULL) {
            obj->vtable_address = derived_vt;
        }
        if (base_vt != NULL) {
            obj->vtable_address = base_vt;
        }
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00182950 */
s32 EnbMapProbe_IsEnabled(void) {
    return 1;
}

/* 0x00182960 */
void *EnbGhostVmdSlotA_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbGhostVmdSlotA_Vtable;
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbWorld_ArenaAtexitNode);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, obj);
        }
    }
    return obj;
}

/* 0x00182A00 */
void *EnbGhostVmdSlotB_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostVmdSlotB_Vtable, NULL);
}

/* 0x00182A50 */
void *EnbGhostVmdSlotC_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostVmdSlotC_Vtable, kEnbGhostVmdSlotB_Vtable);
}

/* 0x00182AB0 */
void *EnbGhostVmdSlotD_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostVmdSlotD_Vtable, NULL);
}

/* 0x00182B00 */
void *EnbGhostVmdSlotE_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostVmdSlotE_Vtable, kEnbGhostVmdSlotD_Vtable);
}

/* 0x00182B60 */
void *EnbSceneVtable_VoiceBankSlotDestroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbVoiceBankSlot_Vtable, kEnbMapGridSlot_Vtable);
}

/* 0x00182BC0 */
void *EnbGhostEffectSlot_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostEffectSlot_Vtable, NULL);
}

/* 0x00182C10 */
void EnbGhostEffectSlot_UpdateNoop(void) {
}

/* 0x00182C20 */
void EnbGhostEffectSlot_ResetNoop(void) {
}

/* 0x00182C30 */
void EnbGhostEffectSlot_DrawNoop(void) {
}

/* 0x00182C40 */
void *EnbSceneVtable_GhostEffectSubDestroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostEffectSub_Vtable, kEnbDrawBase_Vtable);
}

/* 0x00182CA0 */
void *EnbGhostModelNodeA_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostModelNodeA_Vtable, NULL);
}

/* 0x00182CF0 */
void *EnbGhostModelNodeB_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbGhostModelNodeB_Vtable, kEnbGhostModelNodeA_Vtable);
}

/* 0x00182D50 */
void *EnbDrawNodeSubA_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbStayEntryBase_Vtable, kEnbDrawBase_Vtable);
}

/* 0x00182DB0 */
void *EnbDrawNodeSubB_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbStayEntrySub_Vtable, kEnbDrawBase_Vtable);
}

/* 0x00182E10 */
void *EnbDrawNodeSubC_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbStayNodeBase_Vtable, kEnbDrawBase_Vtable);
}

/* 0x00182E70 */
void *EnbDrawNodeSubD_Destroy(void *self_raw, s16 delete_flag) {
    return enb_scene_dtor_destroy_pair(self_raw, delete_flag, kEnbStayNodeSub_Vtable, kEnbDrawBase_Vtable);
}

/* 0x00182ED0 */
void EnbGhostRayQuery_BaseCleanupNoop(void) {
}

/* 0x00182EE0 */
void EnbGhostRayQuery_PrepareNoop(void) {
}

/* 0x00182EF0 */
void EnbGhostRayQuery_ExecuteNoop(void) {
}

/* 0x00182F00 */
void EnbCallbackRelay_Invoke(void *relay_raw) {
    EnbCallbackRelayObj *relay = relay_raw;

    if (relay->target != NULL) {
        CRT____ptmf_scall(relay->target, &relay->callback);
    }
}
