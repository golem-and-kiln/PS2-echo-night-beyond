#ifndef RENDER_VMD_PACKET_STATE_H
#define RENDER_VMD_PACKET_STATE_H

#include "types/all_types.h"

void EnbVmd_EmitPrimVifDma(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, const EnbVmdVifStreamDesc *stream);
void EnbVmd_EmitMeshSortPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdMesh *mesh, EnbVmdMeshPacket *mesh_pkt);
void *EnbVmdMeshPacket_Destroy(void *self_raw, s16 delete_flag);
s32 EnbVmd_AllocSortPacketArray(void *arr_raw, s32 count, const char *fmt, ...);
void EnbVmd_FlushBucketedSortPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdMesh *mesh, EnbVmdMeshPacket *mesh_pkt);
void EnbVmd_CollectMeshPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor);
s32 EnbVmd_AllocMeshPacketArray(void *arr_raw, s32 count, const char *fmt, ...);
void *EnbVmdMeshPacket_Construct(void *self_raw);
void EnbVmd_EmitMaterialBlendParams(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat);
void EnbVmd_BindMaterialGsPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat, u8 slot_tag, u8 prim_flag);
void EnbVmd_BindMaterialGsSimple(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat, u8 slot_tag, u8 prim_flag);
void EnbVmd_SubmitMaterialPackets(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat);
void EnbVmd_EmitBoneTransformVectors(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor);
void EnbVmd_PrepareBoneMatrixTable(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor);
s32 EnbVmd_AllocBonePtrArray(void *arr_raw, s32 count, const char *fmt, ...);
void EnbVmd_PreloadMeshTextures(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor);
void EnbVmd_EmitEnvSetupPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor);

#endif /* RENDER_VMD_PACKET_STATE_H */
