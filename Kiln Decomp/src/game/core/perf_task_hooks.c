/* Task-hook iteration, performance counter task destructor/dispatch, and timer ISR. */

#include "core/perf_task_hooks.h"

#include "game_protos.h"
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

static void enb_perf_set_vtable(void *obj_raw, const void *vt) {
    EnbBaseSceneObject *obj = obj_raw;
    obj->vtable_address = vt;
}

static void enb_perf_free_hdr_array(EnbArrayStorage *arr) {
    if (arr->owned != 0U) {
        if (arr->data != NULL) {
            EnbNewArrayHeader *hdr = arr->data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;
}

static void enb_perf_free_raw_array(EnbArrayStorage *arr) {
    if (arr->owned != 0U) {
        EnbMemoryArena_Delete(arr->data);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;
}

/* 0x00137310 */
s32 EnbTaskHookList_ClearRange(void *list_raw, s32 count, s32 param) {
    EnbTaskIterObj *obj = list_raw;
    EnbTaskIterState state;

    state.count = count;
    state.param = param;
    state.index = 1;
    while (state.index < state.count) {
        if (obj->vtable->step(obj, &state) == 0) {
            return 0;
        }
        state.index += 1;
    }
    return 1;
}

/* 0x001373B0 */
void EnbTaskHook_NoopUpdate0(void *self_raw) {
    (void)self_raw;
}

/* 0x001373C0 */
void EnbTaskHook_NoopUpdate1(void *self_raw) {
    (void)self_raw;
}

/* 0x001373D0 */
void EnbTaskHook_NoopUpdate2(void *self_raw) {
    (void)self_raw;
}

/* 0x001373E0 */
void EnbPerfTaskNode_Noop0(void *self_raw) {
    (void)self_raw;
}

/* 0x001373F0 */
void EnbPerfTaskNode_Noop1(void *self_raw) {
    (void)self_raw;
}

/* 0x00137400 */
void EnbPerfTaskNode_Noop2(void *self_raw) {
    (void)self_raw;
}

/* 0x00137520 */
void EnbPerfCounter_Noop1(void *self_raw) {
    (void)self_raw;
}

/* 0x00137530 */
void EnbPerfCounter_Noop2(void *self_raw) {
    (void)self_raw;
}

/* 0x00137540 */
void EnbPerfCounter_Noop3(void *self_raw) {
    (void)self_raw;
}

/* 0x00137550 */
void *EnbPerfCounterTask_Destroy(void *self_raw, s16 delete_flag) {
    EnbPerfCounterTaskObj *task = self_raw;

    if (task != NULL) {
        task->vtable = kEnbPerfCounterTask_Vtable;
        task->update_hook_ptr->vtable = &kEnbPerfTaskUpdateNode_Vtable;
        task->draw_hook_ptr->vtable = &kEnbPerfTaskDrawNode_Vtable;
        task->update_hook_ptr->base_offset = (s32)((uptr)&task->update_hook - (uptr)task->update_hook_ptr);
        task->draw_hook_ptr->base_offset = (s32)((uptr)&task->draw_hook - (uptr)task->draw_hook_ptr);

        EnbPerfCounterTask_SetupHooks();

        enb_perf_free_hdr_array(&task->frame_span);
        enb_perf_free_raw_array(&task->total_counter);
        CRT____destroy_arr(task->sample_bank.samples, EnbPerfSpanArray_Destroy, (s32)sizeof(EnbPerfSpan), 20);

        EnbPerfFrameStats_Reset(&task->frame_stats);
        if (task->frame_stats.array_b.owned != 0U) {
            CRT____destroy_new_array(task->frame_stats.array_b.data, EnbBootTaskArray_Destroy);
            task->frame_stats.array_b.owned = 0U;
        }
        task->frame_stats.array_b.data = NULL;
        task->frame_stats.array_b.capacity = 0;
        enb_perf_free_hdr_array(&task->frame_stats.array_a);

        gEnbProfile_StackPtr = NULL;

        if (delete_flag != 0) {
            enb_perf_set_vtable(&task->update_hook, &kEnbDebugGroupBase_Vtable);
            enb_perf_set_vtable(&task->update_hook, &kEnbDebugMenuItem_Vtable);
        }
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, task);
        }
    }
    return task;
}

/* 0x00137790 */
s32 EnbPerfCounterTask_Slot03(void *task_raw) {
    EnbPerfCounterTask *task = task_raw;
    return EnbPerfCounterTask_DispatchPhase(task, 1);
}

/* 0x001377A0 */
s32 EnbPerfCounterTask_Slot02(void *task_raw) {
    EnbPerfCounterTask *task = task_raw;
    return EnbPerfCounterTask_DispatchPhase(task, 0);
}

/* 0x001377B0 */
void EnbPerfCounterTask_OnUpdate(void *task_raw) {
    EnbPerfCounterTask *task = task_raw;
    EnbPerfCounterTask_TickUpdate(task);
    EnbPerfCounterTask_InitLabels(task);
}

/* 0x001377E0 */
s32 EnbPerfCounterTask_Slot06(void *task_raw) {
    EnbPerfCounterTask *task = task_raw;
    return EnbPerfCounterTask_DispatchPhase(task, 4);
}

/* 0x001377F0 */
void EnbPerfCounterTask_Slot05(void *task_raw) {
    EnbPerfCounterTask *task = task_raw;
    EnbPerfCounterTask_DispatchPhase(task, 3);
    EnbPerfFrameStats_ClearFlags(&task->frame_stats);
}

/* 0x00137820 */
s32 EnbPerfCounterTask_Slot04(void *task_raw) {
    EnbPerfCounterTask *task = task_raw;
    return EnbPerfCounterTask_DispatchPhase(task, 2);
}

/* 0x00137C30 */
s32 EnbProfile_TimerIntcHandler(s32 cause) {
    (void)cause;
    gEnbProfile_TimerOverflowCount += 1U;
    EE_T0_MODE |= 0x400U;
    return (s32)gEnbProfile_TimerOverflowCount;
}
