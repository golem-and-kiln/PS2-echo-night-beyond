#include "event/script_vm_ops.h"
#include "event/debug_assert_prompt.h"
#include "game_protos.h"
#include "globals.h"
#include <string.h>

static u8 enb_vm_read_u8(EnbEventScriptVm *vm) {
    u8 val = *vm->pc;
    vm->pc += 1;
    return val;
}

static s32 enb_vm_read_s32(EnbEventScriptVm *vm) {
    s32 val = 0;
    memcpy(&val, vm->pc, sizeof(val));
    vm->pc += sizeof(val);
    return val;
}

static u32 enb_vm_read_u32(EnbEventScriptVm *vm) {
    u32 val = 0U;
    memcpy(&val, vm->pc, sizeof(val));
    vm->pc += sizeof(val);
    return val;
}

static EnbScriptCmpFn enb_vm_get_cmp_fn(u8 op) {
    union {
        u32 addr_word;
        EnbScriptCmpFn fn;
    } conv;

    conv.addr_word = kEnbRoData_Table_1066[op];
    return conv.fn;
}

s32 EnbScriptVm_OpReturnFlag0(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    void *flag_raw = kEnbRoData_Table_480;
    u8 *flag_bytes = flag_raw;
    (void)host;

    if (flag_bytes[0] != 0U) {
        const void *fmt_raw = kEnbRoData_Table_2020;
        const char *fmt = fmt_raw;
        s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_Script_cpp, 0x187, fmt, vm->state_tag);
        flag_bytes[0] = ((res & 0xFF) == 1) ? 1U : 0U;
    }
    return 2;
}

s32 EnbScriptVm_OpCallIndexed(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 fn_id = enb_vm_read_s32(vm);
    s32 cmd_arg = enb_vm_read_s32(vm);

    host->vtable->dispatch_event(host, fn_id, cmd_arg, NULL);
    return 1;
}

s32 EnbScriptVm_OpJumpTable32(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 fn_id = enb_vm_read_s32(vm);
    s32 cmd_arg = enb_vm_read_s32(vm);
    s32 extra_arg = enb_vm_read_s32(vm);
    union {
        sptr s;
        void *p;
    } arg_ptr;

    arg_ptr.s = extra_arg;
    host->vtable->dispatch_event(host, fn_id, cmd_arg, arg_ptr.p);
    return 1;
}

s32 EnbScriptVm_OpCallSubroutine(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 fn_id = enb_vm_read_s32(vm);
    s32 cmd_arg = enb_vm_read_s32(vm);
    s32 word_count = enb_vm_read_s32(vm);
    void *payload = (word_count != 0) ? vm->pc : NULL;

    vm->pc += word_count * 4;
    host->vtable->dispatch_event(host, fn_id, cmd_arg, payload);
    return 1;
}

s32 EnbScriptVm_OpReturnSubroutine(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    u8 op = enb_vm_read_u8(vm);
    s32 lhs = enb_vm_read_s32(vm);
    s32 rhs = enb_vm_read_s32(vm);
    s32 target_off = enb_vm_read_s32(vm);
    EnbScriptCmpFn cmp_fn = enb_vm_get_cmp_fn(op);

    (void)host;
    if (cmp_fn(lhs, rhs) != 0) {
        vm->pc = vm->code_base + target_off;
    }
    return 1;
}

s32 EnbScriptVm_OpCompareWaitFlag(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    u8 op = enb_vm_read_u8(vm);
    s32 lhs_var_id = enb_vm_read_s32(vm);
    s32 rhs_var_id = enb_vm_read_s32(vm);
    s32 target_off = enb_vm_read_s32(vm);
    s32 lhs = host->vtable->get_var(host, lhs_var_id);
    s32 rhs = host->vtable->get_var(host, rhs_var_id);
    EnbScriptCmpFn cmp_fn = enb_vm_get_cmp_fn(op);

    if (cmp_fn(lhs, rhs) != 0) {
        vm->pc = vm->code_base + target_off;
    }
    return 1;
}

s32 EnbScriptVm_OpBranchIfZero(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 dst_var = enb_vm_read_s32(vm);
    s32 imm_val = enb_vm_read_s32(vm);
    s32 cur = host->vtable->get_var(host, dst_var);

    (void)cur;
    host->vtable->set_var(host, dst_var, imm_val);
    return 1;
}

s32 EnbScriptVm_OpBranchIfNonZero(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 dst_var = enb_vm_read_s32(vm);
    s32 delta = enb_vm_read_s32(vm);
    s32 cur = host->vtable->get_var(host, dst_var);

    host->vtable->set_var(host, dst_var, cur + delta);
    return 1;
}

s32 EnbScriptVm_OpJump(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 dst_var = enb_vm_read_s32(vm);
    s32 src_var = enb_vm_read_s32(vm);
    s32 src_val = host->vtable->get_var(host, src_var);

    host->vtable->set_var(host, dst_var, src_val);
    return 1;
}

s32 EnbScriptVm_OpCallHostFn(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 flag_id = enb_vm_read_s32(vm);
    u32 raw_val = enb_vm_read_u32(vm);

    host->vtable->set_flag(host, flag_id, (raw_val != 0U) ? 1 : 0);
    return 1;
}

s32 EnbScriptVm_OpSetTimerWait(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    s32 cond_id = enb_vm_read_s32(vm);
    s32 expected = enb_vm_read_s32(vm);
    s32 target_off = enb_vm_read_s32(vm);
    s32 cond_val = (s32)(host->vtable->check_cond(host, cond_id) & 0xFFU);

    if (expected == cond_val) {
        vm->pc = vm->code_base + target_off;
    }
    return 1;
}

s32 EnbScriptVm_OpYieldOrResume(EnbEventScriptHost *host, EnbEventScriptVm *vm) {
    u32 chance_pct = enb_vm_read_u32(vm);
    s32 target_off = enb_vm_read_s32(vm);
    s32 r;
    u32 roll;

    (void)host;
    gEnbBss_Buffer_242 = (s32)((u32)gEnbBss_Buffer_242 * 0x41C64E6DU + 0x3039U);
    r = (gEnbBss_Buffer_242 >> 16) & 0x7FFF;
    roll = (u32)(s32)((f32)(r * 0x65) * EnbBits_U32ToF32(0x38000000U));
    if (roll <= chance_pct) {
        vm->pc = vm->code_base + target_off;
    }
    return 1;
}
