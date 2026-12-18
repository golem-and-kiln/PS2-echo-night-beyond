#ifndef ENB_MATH_SCENE_COLLISION_H
#define ENB_MATH_SCENE_COLLISION_H

#include "types/all_types.h"

void EnbCollision_ProbeFloorTriMesh(EnbCollisionProbeCtx *probe, const void *mesh_raw);
s32 EnbCollision_FloorProbe_TestBounds(const EnbCollisionProbeCtx *probe, const void *node_raw);
s32 EnbCollision_RunFloorProbe(EnbCollisionProbeCtx *probe, void *callback, const void *root_cursor, const void *mesh_ctx);
EnbCollisionProbeCtx *EnbCollision_InitFloorProbe(const EnbCollisionProbeInit *params);

void EnbCollision_WallCylProbeTriMesh(EnbCollisionProbeCtx *probe, const void *mesh_raw);
s32 EnbCollision_WallProbe_TestBounds(const EnbCollisionProbeCtx *probe, const void *node_raw);
s32 EnbCollision_RunWallProbe(EnbCollisionProbeCtx *probe, void *callback, const void *root_cursor, const void *mesh_ctx);
EnbCollisionProbeCtx *EnbCollision_InitWallProbe(const EnbCollisionProbeInit *params);

void EnbCollision_SphereProbeTriMesh(EnbCollisionProbeCtx *probe, const void *mesh_raw);
s32 EnbCollision_SphereProbe_TestBounds(const EnbCollisionProbeCtx *probe, const void *node_raw);
s32 EnbCollision_RunSphereProbe(EnbCollisionProbeCtx *probe, void *callback, const void *root_cursor, const void *mesh_ctx);

EnbCollisionProbeCtx *EnbCollision_ResetProbeBase(EnbCollisionProbeCtx *probe);
void EnbCollision_TraverseOctree(void *probe_raw, const void *cursor_raw);

#endif
