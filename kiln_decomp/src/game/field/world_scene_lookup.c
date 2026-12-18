/* World scene manager slot lookup helpers and camera transform evaluator. */

#include "field/world_scene_lookup.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static EnbWorldSceneSlotEntry *enb_world_find_free_slot(const EnbWorldSceneSlotPool *pool) {
    void *sentinel_raw = kEnbTypeId_DefaultSentinel;
    s32 i;

    for (i = 0; i < pool->count; i++) {
        EnbWorldSceneSlotEntry *slot = &pool->items[i];

        if (slot->ref_count <= 0 && slot->active_state < 0) {
            return slot;
        }
    }
    return sentinel_raw;
}

static void *enb_world_bind_lookup_slot(
    void **out_slot,
    EnbWorldSceneSlotEntry *slot,
    s32 matched) {
    void *sentinel_raw = kEnbTypeId_DefaultSentinel;
    EnbWorldSceneSlotEntry *bound;

    if (matched == 0) {
        slot = sentinel_raw;
    }

    *out_slot = slot;
    bound = *out_slot;
    bound->ref_count += 1;
    return bound;
}

/* 0x001CA250 */
void *EnbWorldSceneMgr_LookupByName(
    void *out_ref,
    void *mgr,
    s32 msg_tag,
    void *target_name,
    void *owner_id) {
    const EnbWorldSceneSlotPool *pool = mgr;
    EnbWorldSceneSlotEntry *slot = enb_world_find_free_slot(pool);
    s32 matched = slot->vtable->lookup_mut(slot, msg_tag, target_name, owner_id);

    return enb_world_bind_lookup_slot(out_ref, slot, matched);
}

/* 0x001CA320 */
void *EnbWorldSceneMgr_LookupConstByName(
    void *out_ref,
    void *mgr,
    s32 msg_tag,
    void *target_name,
    void *owner_id) {
    const EnbWorldSceneSlotPool *pool = mgr;
    EnbWorldSceneSlotEntry *slot = enb_world_find_free_slot(pool);
    s32 matched = slot->vtable->lookup_const(slot, msg_tag, target_name, owner_id);

    return enb_world_bind_lookup_slot(out_ref, slot, matched);
}

/* 0x001CAA20 */
void *EnbWorld_EvalCamTransform(void *out_xf, void *cam_obj) {
    EnbWorldCamTransformOut *dst = out_xf;
    const EnbWorldCamTargetView *cam = cam_obj;
    EnbMat44 tmp_mat;

    dst->cam_tag = cam->cam_tag;
    EnbGhostCamRegion_ExtractTarget(&tmp_mat, cam_obj);
    sceVu0CopyMatrix(&dst->mat, &tmp_mat);
    return out_xf;
}
