#ifndef ENB_FIELD_WORLD_SCENE_DTORS_H
#define ENB_FIELD_WORLD_SCENE_DTORS_H

#include "common.h"
#include "types/all_types.h"

/* 0x00155B00 */
void *EnbGhostCamCtrl_Construct(void *ctrl_raw);
/* 0x00155C70 */
void *EnbGhostCamWrapper_Destroy(void *self_raw, s16 delete_flag);
/* 0x00155D50 */
void *EnbGhostWorldRegionNode_Destroy(void *node_raw, s16 delete_flag);
/* 0x00155F20 */
void *EnbGhostWorldSubBase_Destroy(void *sub_raw, s16 delete_flag);
/* 0x00155FF0 */
void *EnbSceneTable7c_Destroy(void *self_raw, s16 delete_flag);

#endif
