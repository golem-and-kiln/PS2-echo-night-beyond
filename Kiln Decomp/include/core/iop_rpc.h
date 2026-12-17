#ifndef CORE_IOP_RPC_H
#define CORE_IOP_RPC_H

#include "types/all_types.h"

void EnbIopRpc_FreeIopHeap(void *iop_addr);
void *EnbIopRpc_AllocIopHeap(s32 size);
s32 EnbIopRpc_StartServerThread(void);
void EnbIopRpc_RegisterHandler(s32 channel, EnbIopRpcDispatchFn handler);
void *EnbIopRpc_GetTxRxBuffer(void);
s32 EnbIopRpc_CallPayload(s32 channel, s32 wait_flag, s32 send_size, s32 recv_size, u32 subcmd, const void *payload);
s32 EnbIopRpc_CallWord(s32 channel, s32 wait_flag, u32 subcmd, u32 word);
s32 EnbIopRpc_CallEmpty(s32 channel, s32 wait_flag, u32 subcmd);
s32 EnbIopRpc_CallWords(s32 channel, s32 wait_flag, u32 subcmd, ...);
s32 EnbIopRpc_InitClient(void);
s32 EnbIopRpc_Call(s32 channel, s32 wait_flag, s32 send_size, s32 recv_size, u32 subcmd);
void *EnbIopRpc_DispatchServerRequest(u32 fn_no, const void *data, s32 size);
void EnbIopRpc_ServerThreadEntry(void *arg);

#endif /* CORE_IOP_RPC_H */
