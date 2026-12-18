#ifndef FIELD_SCENE_MGR_DTORS_H
#define FIELD_SCENE_MGR_DTORS_H

#include "common.h"
#include "types/all_types.h"

void *EnbSceneMgrB_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneMgrB_SubDerivedDestroy(void *self_raw, s16 delete_flag);
void *EnbSceneMgrB_SubBaseDestroy(void *self_raw, s16 delete_flag);
void *EnbSceneMgrB_BaseDestroy(void *self_raw, s16 delete_flag);
void *EnbSceneMgrA_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayNodeSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayNodeBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayEntrySub_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayEntryBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneMgrA_ExtDestroy(void *self_raw, s16 delete_flag);
void *EnbStayDataSet_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayListDerived_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayDataNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayIdArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayManifestBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayManifestContainer_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayDataFull_Destroy(void *self_raw, s16 delete_flag);

#endif /* FIELD_SCENE_MGR_DTORS_H */
