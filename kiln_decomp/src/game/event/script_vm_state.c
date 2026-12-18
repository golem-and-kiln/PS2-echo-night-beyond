#include "event/script_vm_state.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"
#include <string.h>

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static s32 enb_vm_state_read_s32(EnbEventScriptVm *vm) {
    s32 val = 0;
    memcpy(&val, vm->pc, sizeof(val));
    vm->pc += sizeof(val);
    return val;
}

static u32 enb_vm_state_read_u32(EnbEventScriptVm *vm) {
    u32 val = 0U;
    memcpy(&val, vm->pc, sizeof(val));
    vm->pc += sizeof(val);
    return val;
}

s32 EnbScriptVm_OpWaitInputBit(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    (void)host;
    if (vm->wait_active == 0U) {
        u32 bound_a = enb_vm_state_read_u32(vm);
        u32 bound_b = enb_vm_state_read_u32(vm);
        u32 min_frames = (bound_b < bound_a) ? bound_b : bound_a;
        u32 max_frames = (bound_b < bound_a) ? bound_a : bound_b;
        f32 frame_sec = EnbBits_U32ToF32(0x3C888889U);
        f32 min_sec = (f32)(s32)min_frames * frame_sec;
        f32 max_sec = (f32)(s32)max_frames * frame_sec;
        f32 inv_32k = EnbBits_U32ToF32(0x38000000U);
        s32 r;
        f32 *slot;

        gEnbBss_Buffer_242 = (s32)((u32)gEnbBss_Buffer_242 * 0x41C64E6DU + 0x3039U);
        r = (gEnbBss_Buffer_242 >> 16) & 0x7FFF;
        slot = EnbScriptVm_IndexF32(vm->wait_timers, 0);
        *slot = min_sec + (((max_sec - min_sec) * (f32)r) * inv_32k);
        vm->wait_active += 1U;
        vm->wait_ticks = 0U;
        return 0;
    }

    {
        f32 *slot = EnbScriptVm_IndexF32(vm->wait_timers, 0);
        return (vm->wait_elapsed < *slot) ? 0 : 1;
    }
}

s32 EnbScriptVm_OpWaitAnyPad(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    (void)host;
    if (vm->wait_active == 0U) {
        u32 btn_mask = enb_vm_state_read_u32(vm);
        u32 *slot = EnbGhostStride_AddWordIndex(&vm->pad_wait_slot, 0);

        *slot = btn_mask;
        vm->wait_active += 1U;
        vm->wait_ticks = 0U;
        return 0;
    }

    {
        u32 *slot = EnbGhostStride_AddWordIndex(&vm->pad_wait_slot, 0);
        u32 held = gEnbPad_SpriteCtrlPtr->pad_input.buttons_down;
        return ((held & *slot) != 0U) ? 1 : 0;
    }
}

s32 EnbScriptVm_OpClearWaitFlag(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 off = enb_vm_state_read_s32(vm);

    (void)host;
    vm->pc = vm->code_base + off;
    return 1;
}

s32 EnbScriptVm_OpYieldReturn(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 ret_off;
    s32 loop_count;

    (void)host;
    vm->stack_sp += 1;
    ret_off = *(vm->stack_sp - 1);
    vm->stack_sp += 1;
    loop_count = *(vm->stack_sp - 1);

    if (loop_count > 0) {
        loop_count -= 1;
    }
    if (loop_count != 0) {
        vm->stack_head_ptr = (u32)(uptr)(vm->stack_sp - 1);
        *(vm->stack_sp - 1) = loop_count;
        vm->stack_sp -= 1;
        *vm->stack_sp = ret_off;
        vm->pc = vm->code_base + ret_off;
    }
    return 1;
}

s32 EnbScriptVm_ResetStack(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 loop_count = enb_vm_state_read_s32(vm);
    s32 ret_off;

    (void)host;
    vm->stack_sp -= 1;
    *vm->stack_sp = loop_count;
    ret_off = (s32)(vm->pc - vm->code_base);
    vm->stack_sp -= 1;
    *vm->stack_sp = ret_off;
    return 1;
}

s32 EnbScriptVm_AdvancePc(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 off;

    (void)host;
    if (vm->stack_sp == vm->stack_base) {
        return 2;
    }
    off = *vm->stack_sp;
    vm->stack_sp += 1;
    vm->pc = vm->code_base + off;
    return 1;
}

s32 EnbScriptVm_FetchImmU32(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 target_off = enb_vm_state_read_s32(vm);
    s32 ret_off = (s32)(vm->pc - vm->code_base);

    (void)host;
    vm->stack_sp -= 1;
    *vm->stack_sp = ret_off;
    vm->pc = vm->code_base + target_off;
    return 1;
}

s32 EnbScriptVm_NextRandRange(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    (void)host;
    if (vm->wait_active == 0U) {
        s32 frames = enb_vm_state_read_s32(vm);
        f32 frame_sec = EnbBits_U32ToF32(0x3C888889U);
        f32 *slot = EnbScriptVm_IndexF32(vm->wait_timers, 0);

        *slot = frame_sec * (f32)frames;
        vm->wait_active += 1U;
        vm->wait_ticks = 0U;
        return 0;
    }

    {
        f32 *slot = EnbScriptVm_IndexF32(vm->wait_timers, 0);
        return (vm->wait_elapsed < *slot) ? 0 : 1;
    }
}

s32 EnbScriptVm_SeedRng(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    (void)host;
    vm->pc += 4;
    return 1;
}

static s16 enb_vm_state_read_s16(EnbEventScriptVm *vm) {
    s16 val = 0;
    memcpy(&val, vm->pc, sizeof(val));
    vm->pc += sizeof(val);
    return val;
}

s32 EnbScriptVm_RegisterHostSlots(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 x = (s32)enb_vm_state_read_s16(vm);
    s32 y = (s32)enb_vm_state_read_s16(vm);
    s32 msg_arg = enb_vm_state_read_s32(vm);
    const void *fmt_raw = kEnbRoData_Table_2021;
    const char *fmt = fmt_raw;

    EnbOverlay_DrawStatusText(gEnbDebug_OverlayDrawSysPtr, fmt, (f64)x, (f64)y, msg_arg);
    (void)host;
    return 1;
}

s32 EnbScriptVm_IsNotHalted(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    (void)host;
    (void)vm;
    return 1;
}

s32 EnbScriptVm_InitContext(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    (void)host;
    (void)vm;
    return 2;
}

s32 EnbScriptVm_Destroy(void *host_raw, const void *vm_raw) {
    const EnbEventScriptVm *vm = vm_raw;
    u32 cmd = vm->state_tag;
    u16 hi_word = (u16)(cmd >> 16);
    u16 op_idx = (u16)(cmd & 0xFFFFU);

    if (hi_word == 0U && op_idx < 0x21U) {
        u8 *ptmf_base = gEnbBss_Buffer_243;
        void *ptmf_entry = ptmf_base + ((u32)op_idx * 12U);
        return (s32)CRT____ptmf_scall(host_raw, vm_raw, ptmf_entry);
    }
    return 0;
}

f32 *EnbScriptVm_IndexF32(f32 *arr, s32 idx) {
    return arr + idx;
}
