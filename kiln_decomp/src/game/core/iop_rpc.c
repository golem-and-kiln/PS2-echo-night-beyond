/* PS2 EE-to-IOP SIF RPC client/server dispatcher and IOP heap allocation wrappers. */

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
#include <stdarg.h>
#include "core/iop_rpc.h"

static s32 EnbIopRpc_AlignBufLen(s32 raw_len) {
    s32 aligned = (raw_len + 15) & -16;

    if (aligned > (s32)ENB_IOP_RPC_BUF_SIZE) {
        aligned = (s32)ENB_IOP_RPC_BUF_SIZE;
    }
    return aligned;
}

static s32 EnbIopRpc_ReadResultWord(void) {
    s32 result = 0;

    CRT__memcpy(&result, gEnbIopRpc_TxRxBuf, sizeof(result));
    return result;
}

void EnbIopRpc_FreeIopHeap(void *iop_addr) {
    if (iop_addr != NULL) {
        Sce_InternalHelper_651(iop_addr);
    }
}

void *EnbIopRpc_AllocIopHeap(s32 size) {
    void *iop_ptr = NULL;
    s32 avail = EnbIopRpc_Call(ENB_IOP_CHAN_SYS, 1, 0, 4, ENB_IOP_CMD_ALLOC_QUERY);

    if (avail < size) {
        EnbIopRpc_Call(ENB_IOP_CHAN_SYS, 1, 0, 4, ENB_IOP_CMD_ALLOC_QUERY);
    } else {
        iop_ptr = sceSifAllocIopHeap(size);
    }
    return iop_ptr;
}

s32 EnbIopRpc_StartServerThread(void) {
    EnbEeThreadParam thread_param;
    s32 thread_id;

    if (gEnbIopRpc_ServerStarted != 0) {
        return 0;
    }
    thread_param.func = EnbIopRpc_ServerThreadEntry;
    thread_param.stack = gEnbIopRpc_ServerStack;
    thread_param.stack_size = (s32)ENB_IOP_RPC_STACK_SIZE;
    /* Note: MIPS passes &_gp in gp_reg; NULL is unused on host C builds. */
    thread_param.gp_reg = NULL;
    thread_param.initial_priority = 1;
    thread_id = (s32)CreateThread(&thread_param);
    if (thread_id >= 0) {
        StartThread(thread_id, NULL);
    }
    EnbIopRpc_Call(ENB_IOP_CHAN_SYS, 1, 0, 4, ENB_IOP_CMD_ALLOC_LOW);
    gEnbIopRpc_ServerStarted = 1;
    return 1;
}

void EnbIopRpc_RegisterHandler(s32 channel, EnbIopRpcDispatchFn handler) {
    gEnbIopRpc_Handlers[channel] = handler;
}

void *EnbIopRpc_GetTxRxBuffer(void) {
    return gEnbIopRpc_TxRxBuf;
}

s32 EnbIopRpc_CallPayload(
    s32 channel,
    s32 wait_flag,
    s32 send_size,
    s32 recv_size,
    u32 subcmd,
    const void *payload) {
    if (payload != NULL && send_size > 0) {
        CRT__memcpy(gEnbIopRpc_TxRxBuf, payload, (size_t)send_size);
    }
    return EnbIopRpc_Call(channel, wait_flag, send_size, recv_size, subcmd);
}

s32 EnbIopRpc_CallWord(s32 channel, s32 wait_flag, u32 subcmd, u32 word) {
    CRT__memcpy(gEnbIopRpc_TxRxBuf, &word, sizeof(word));
    return EnbIopRpc_Call(channel, wait_flag, 4, 4, subcmd);
}

s32 EnbIopRpc_CallEmpty(s32 channel, s32 wait_flag, u32 subcmd) {
    return EnbIopRpc_Call(channel, wait_flag, 0, 4, subcmd);
}

s32 EnbIopRpc_CallWords(s32 channel, s32 wait_flag, u32 subcmd, ...) {
    va_list args;
    s32 i;

    CRT__memset(gEnbIopRpc_TxRxBuf, 0, 0x20U);
    va_start(args, subcmd);
    for (i = 0; i < 5; i++) {
        u32 word = va_arg(args, u32);
        CRT__memcpy(gEnbIopRpc_TxRxBuf + ((size_t)i * 4U), &word, sizeof(word));
    }
    va_end(args);
    return EnbIopRpc_Call(channel, wait_flag, 0x20, 4, subcmd);
}

s32 EnbIopRpc_InitClient(void) {
    if (gEnbIopRpc_Bound == 1) {
        return 0;
    }
    gEnbIopRpc_ServerStarted = 0;
    do {
        sceSifBindRpc(&gEnbIopRpc_Client, ENB_IOP_RPC_CLIENT_SID, 0);
    } while (gEnbIopRpc_Client.serve == 0U);
    EnbIopRpc_Call(ENB_IOP_CHAN_SYS, 1, 0, 4, ENB_IOP_CMD_INIT);
    gEnbIopRpc_Bound = 1;
    return 0;
}

s32 EnbIopRpc_Call(s32 channel, s32 wait_flag, s32 send_size, s32 recv_size, u32 subcmd) {
    u32 rpc_mode = (wait_flag == 0) ? 1U : 0U;
    s32 send_aligned = EnbIopRpc_AlignBufLen(send_size);
    s32 recv_aligned = EnbIopRpc_AlignBufLen(recv_size);
    s32 timeout = ENB_IOP_RPC_POLL_LIMIT;
    u32 fn_no;

    while ((s32)sceSifCheckStatRpc(&gEnbIopRpc_Client) == 1) {
        if (timeout < 0) {
            return -1;
        }
        timeout -= 1;
    }
    fn_no = (((u32)channel & 0xFU) << 28) | (subcmd & 0x0FFFFFFFU);
    sceSifCallRpc(
        &gEnbIopRpc_Client,
        fn_no,
        rpc_mode,
        gEnbIopRpc_TxRxBuf,
        send_aligned,
        gEnbIopRpc_TxRxBuf,
        recv_aligned,
        NULL,
        NULL);
    return EnbIopRpc_ReadResultWord();
}

void *EnbIopRpc_DispatchServerRequest(u32 fn_no, const void *data, s32 size) {
    u32 channel = fn_no >> 28;
    EnbIopRpcDispatchFn handler;

    CRT__memset(gEnbIopRpc_ReplyBuf, 0, 4);
    if (channel != 0U) {
        handler = gEnbIopRpc_Handlers[channel];
        if (handler != NULL) {
            s32 reply_size = 0;
            void *reply_src = handler(fn_no & 0x0FFFFFFFU, data, size, &reply_size);

            if (reply_size > 0 && reply_src != NULL) {
                CRT__memcpy(gEnbIopRpc_ReplyBuf, reply_src, (size_t)reply_size);
            }
        }
    }
    return gEnbIopRpc_ReplyBuf;
}

void EnbIopRpc_ServerThreadEntry(void *arg) {
    EnbSifQueueData queue_data;
    EnbSifServeData serve_data;
    s32 thread_id;

    (void)arg;
    sceSifInitRpc(0);
    thread_id = (s32)GetThreadId();
    sceSifSetRpcQueue(&queue_data, thread_id);
    sceSifRegisterRpc(
        &serve_data,
        ENB_IOP_RPC_SERVER_SID,
        EnbIopRpc_DispatchServerRequest,
        gEnbIopRpc_ServerBuf,
        NULL,
        NULL,
        &queue_data);
    sceSifRpcLoop(&queue_data);
}
