#ifndef FIELD_SCENE_LOADER_DTORS_H
#define FIELD_SCENE_LOADER_DTORS_H

#include "common.h"
#include "types/all_types.h"

void *EnbStaySubObjA_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneDataLoader_BaseCleanupDestroy(void *self_raw, s16 delete_flag);
void *EnbVmdMeshPktArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbVmdMeshPktList_Destroy(void *self_raw, s16 delete_flag);
void EnbVmdMeshPacket_DestroyElem(void *elem, s16 delete_flag);
void EnbVmdSortPacket_DtorElem(void *elem, s16 delete_flag);
void *EnbSceneStreamSlotAlt3_Destroy(void *self_raw, s16 delete_flag);
void *EnbVmdObject_Destroy(void *self_raw, s16 delete_flag);
void *EnbStaySubObjB_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneLoaderSubObj_Destroy(void *self_raw, s16 delete_flag);
void *EnbStaySubObjC_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostHandleSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneArchive4c_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneArchiveBuf_Destroy(void *self_raw, s16 delete_flag);

#endif /* FIELD_SCENE_LOADER_DTORS_H */
