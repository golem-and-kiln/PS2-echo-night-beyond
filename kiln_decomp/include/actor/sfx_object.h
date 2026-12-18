#ifndef ACTOR_SFX_OBJECT_H
#define ACTOR_SFX_OBJECT_H

#include "common.h"
#include "types/all_types.h"
#include "actor/sfx_types.h"

void *EnbSfxRenderer_Create(const EnbSfxDescTrackArray *desc);
void EnbSfxObject_Reset(EnbSfxObject *obj, u8 active_state);
void EnbSfxObject_DetachFromParent(EnbSfxObject *obj);
void EnbSfxEmitter_StopRecursive(void *emitter_raw, s32 recursive);
void EnbSfxObject_PrepareRender(EnbSfxObject *obj, void *render_ctx);
void EnbSfxObject_Update(EnbSfxObject *obj, f32 dt);
s32 EnbSfxObject_BindEffect(EnbSfxObject *obj, const EnbSfxEffectBindArg *arg);
void *EnbSfxObject_Destroy(void *self_raw, s16 delete_flag);

#endif /* ACTOR_SFX_OBJECT_H */
