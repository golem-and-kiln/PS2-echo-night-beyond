/* Virtual-base task hook thunks, pointer helpers, and debug tree utilities. */

#include <stddef.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "core/task_hooks_thunks.h"

static void *enb_perf_update_owner(void *self_raw) {
    const EnbTaskHookNode *node = self_raw;
    char *bytes = self_raw;

    return bytes - (s32)offsetof(EnbPerfCounterTask, update_hook) + node->base_offset;
}

static void *enb_perf_draw_owner(void *self_raw) {
    const EnbTaskHookNode *node = self_raw;
    char *bytes = self_raw;

    return bytes - (s32)offsetof(EnbPerfCounterTask, draw_hook) + node->base_offset;
}

/* 0x00138230 */
void *EnbPerfTaskUpdateNode_Destroy(void *self_raw, s16 delete_flag) {
    return EnbPerfCounterTask_Destroy(enb_perf_update_owner(self_raw), delete_flag);
}

/* 0x00138240 */
void EnbPerfTaskUpdateNode_OnPostUpdate(void *self_raw) {
    EnbPerfCounterTask_Slot03(enb_perf_update_owner(self_raw));
}

/* 0x00138250 */
void EnbPerfTaskUpdateNode_OnLateUpdate(void *self_raw) {
    EnbPerfCounterTask_Slot02(enb_perf_update_owner(self_raw));
}

/* 0x00138260 */
void EnbPerfTaskUpdateNode_OnUpdate(void *self_raw) {
    EnbPerfCounterTask_OnUpdate(enb_perf_update_owner(self_raw));
}

/* 0x00138270 */
void EnbPerfTaskDrawNode_OnLateUpdate(void *self_raw) {
    EnbPerfCounterTask_Slot06(enb_perf_draw_owner(self_raw));
}

/* 0x00138280 */
void EnbPerfTaskDrawNode_OnUpdate(void *self_raw) {
    EnbPerfCounterTask_Slot05(enb_perf_draw_owner(self_raw));
}

/* 0x00138290 */
void *EnbPerfTaskDrawNode_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    (void)EnbPerfCounterTask_Slot04(enb_perf_draw_owner(self_raw));
    return enb_perf_draw_owner(self_raw);
}

/* 0x001382A0 */
void *EnbSceneDataLoader_BaseCleanupThunk(void *self_raw, s16 delete_flag) {
    char *bytes = self_raw;

    return EnbMapEnvSystem_Destroy(bytes - (s32)sizeof(uptr), delete_flag);
}

/* 0x001382B0 */
void EnbEcho3App_BaseNoopStepThunk(void *self_raw) {
    char *bytes = self_raw;
    void *app_raw = bytes - (s32)offsetof(EnbEcho3App, base_vtable);

    EnbEcho3App_NoopStep(app_raw);
}

/* 0x001382C0 */
void *EnbEcho3App_BaseDestroyThunk(void *self_raw, s16 delete_flag) {
    char *bytes = self_raw;

    return EnbEcho3App_Destroy(bytes - (s32)offsetof(EnbEcho3App, base_vtable), delete_flag);
}

/* 0x001382D0 */
void *EnbEcho3App_TaskListDestroyThunk(void *self_raw, s16 delete_flag) {
    char *bytes = self_raw;

    return EnbEcho3App_Destroy(bytes - (s32)offsetof(EnbEcho3App, update_tasks), delete_flag);
}

/* 0x00139280 */
void *EnbPtr_AdvanceBytes(void *base, s32 offset) {
    char *bytes = base;
    return bytes + offset;
}

/* 0x00139290 */
void *EnbPtr_AdvanceBytesAlt(void *base, s32 offset) {
    char *bytes = base;
    return bytes + offset;
}

/* 0x001393B0 */
EnbStayDataEntry *EnbStayDataEntry_ResetState(EnbStayDataEntry *entry) {
    entry->state_word = 0U;
    return entry;
}

/* 0x001393C0 */
void EnbTweakerPropSchema_ResetState(void *schema_raw) {
    EnbTweakerPropSchema *schema = schema_raw;
    schema->prop_count = 0;
}

/* 0x0013AB60 */
s32 EnbDebugWidget_HasAncestor(const void *node_raw, const void *target_raw) {
    const EnbDebugPanelView *cur = node_raw;

    while (cur != NULL) {
        if (cur == target_raw) {
            return 1;
        }
        cur = cur->parent_node;
    }
    return 0;
}

/* 0x0013AD30 */
void *EnbDebugTextDraw_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugTextDrawScope *scope = self_raw;

    if (scope != NULL) {
        scope->vtable = &kEnbDebugTextDraw_Vtable;
        scope->vtable->end_draw(scope, scope->target);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(scope);
        }
    }
    return scope;
}
