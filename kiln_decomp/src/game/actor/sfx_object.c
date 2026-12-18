#include "actor/sfx_object.h"
#include "actor/sfx_model_render.h"
#include "actor/sfx_sprite_render.h"
#include "actor/sfx_track_eval.h"
#include "render/sfx_emitter_motion.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_sfx_obj_ensure_arena_332(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_332);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_sfx_obj_ensure_arena_333(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_333);
        gEnbMemoryArena_Initialized = 1U;
    }
}

/* 0x001D2500 */
void *EnbSfxRenderer_Create(const EnbSfxDescTrackArray *desc) {
    u32 renderer_type = desc->desc_type;

    enb_sfx_obj_ensure_arena_332();

    if (renderer_type == 1U) {
        EnbSfxModelRender *model =
            EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 1U, 0xA4, kEnbStr_SfxModel);
        if (model != NULL) {
            const void *vt_model = gEnbData_Table_333;
            const void *sub_model = gEnbData_Table_334;

            EnbSfxRenderBase_Construct(model);
            model->vtable = vt_model;
            model->sub_vtable = sub_model;
            EnbSfxVec3f_Init(&model->scale);
            EnbSfxRotVec3_Init(&model->rot);
            EnbSfxVec3f_Init(&model->rot_vel);
            EnbScreenColor_Construct(model->rgba);
            EnbSfxModelSlot_Construct(&model->model_slot);
            EnbSfxTrackList_Init(&model->track_list);
            EnbSfxTrackVec3Slot_Init(&model->track_rot_vel);
            EnbSfxTrackVec3Slot_Init(&model->track_scale);
            EnbSfxTrackRgb8Slot_Init(&model->track_rgb);
            EnbSfxTrackU8Slot_Init(&model->track_alpha);
        }
        return model;
    }

    if (renderer_type == 0x10U) {
        EnbSfxSpriteRender *sprite =
            EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 1U, 0x90, kEnbStr_SfxSprite);
        if (sprite != NULL) {
            const void *vt_sprite = gEnbData_Table_322;
            const void *sub_sprite = gEnbData_Table_323;

            EnbSfxRenderBase_Construct(sprite);
            sprite->vtable = vt_sprite;
            sprite->sub_vtable = sub_sprite;
            EnbSfxVec2f_Init(&sprite->scale_x);
            EnbSfxFloatPair_Init(&sprite->rot_z);
            EnbScreenColor_Construct(sprite->rgba);
            EnbVec4_InitWOne(&sprite->pos);
            EnbSfxTrackList_Init(&sprite->track_list);
            EnbSfxTrackFloatSlot_Init(&sprite->track_rot_vel);
            EnbSfxTrackVec2Slot_Init(&sprite->track_scale);
            EnbSfxTrackRgb8Slot_Init(&sprite->track_rgb);
            EnbSfxTrackU8Slot_Init(&sprite->track_alpha);
            EnbSfxSpriteRender_ResetRot(sprite);
        }
        return sprite;
    }

    {
        EnbSfxRenderBase *nodraw =
            EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 1U, 8, kEnbStr_SfxNoDraw);
        if (nodraw != NULL) {
            const void *vt_root = kEnbGhostVmdSlotA_Vtable;
            const void *sub_draw = kEnbDrawBase_Vtable;
            const void *vt_base = gEnbData_Table_330;
            const void *sub_base = gEnbData_Table_331;
            const void *vt_nodraw = gEnbData_Table_328;
            const void *sub_nodraw = gEnbData_Table_329;

            nodraw->vtable = vt_root;
            nodraw->sub_vtable = sub_draw;
            nodraw->vtable = vt_base;
            nodraw->sub_vtable = sub_base;
            nodraw->vtable = vt_nodraw;
            nodraw->sub_vtable = sub_nodraw;
        }
        return nodraw;
    }
}

/* 0x001D3840 */
void EnbSfxObject_Reset(EnbSfxObject *obj, u8 active_state) {
    obj->pos.x = 0.0f;
    obj->pos.y = 0.0f;
    obj->pos.z = 0.0f;
    obj->rot.x = 0.0f;
    obj->rot.y = 0.0f;
    obj->rot.z = 0.0f;
    obj->scale.x = 1.0f;
    obj->scale.y = 1.0f;
    obj->scale.z = 1.0f;
    obj->behavior_40 = NULL;
    obj->renderer_44 = NULL;
    obj->life_48 = 0.0f;
    obj->active_4c = active_state;
    obj->flags_4d &= (u8)~1U;
    obj->parent_50 = NULL;
    obj->first_child_54 = NULL;
    obj->next_sibling_58 = NULL;
    obj->child_count_5c = 0;
}

/* 0x001D38B0 */
void EnbSfxObject_DetachFromParent(EnbSfxObject *obj) {
    EnbSfxObject *parent = obj->parent_50;
    EnbSfxObject *cur;

    if (parent == NULL) {
        return;
    }

    cur = parent->first_child_54;
    if (cur == obj) {
        parent->first_child_54 = obj->next_sibling_58;
    } else {
        while (cur != NULL && cur->next_sibling_58 != NULL) {
            if (cur->next_sibling_58 == obj) {
                cur->next_sibling_58 = obj->next_sibling_58;
                break;
            }
            cur = cur->next_sibling_58;
        }
    }

    parent->child_count_5c--;
    obj->parent_50 = NULL;
    obj->next_sibling_58 = NULL;
}

/* 0x001D3930 */
void EnbSfxEmitter_StopRecursive(void *emitter_raw, s32 recursive) {
    EnbSfxObject *obj = emitter_raw;

    if (recursive != 0) {
        EnbSfxObject *child = obj->first_child_54;
        while (child != NULL) {
            EnbSfxEmitter_StopRecursive(child, 1);
            child = child->next_sibling_58;
        }
    }
    obj->life_48 = 0.0f;
    obj->active_4c = 2U;
}

/* 0x001D3A90 */
void EnbSfxObject_PrepareRender(EnbSfxObject *obj, void *render_ctx) {
    EnbSfxObject *child;

    if ((obj->flags_4d & 1U) == 0U && obj->renderer_44 != NULL) {
        obj->renderer_44->vtable->draw(obj->renderer_44, render_ctx);
    }

    for (child = obj->first_child_54; child != NULL; child = child->next_sibling_58) {
        EnbSfxObject_PrepareRender(child, render_ctx);
    }
}

/* 0x001D3C80 */
void EnbSfxObject_Update(EnbSfxObject *obj, f32 dt) {
    EnbSfxObject *child;

    if (obj->active_4c == 0U) {
        return;
    }

    if (obj->life_48 != -1.0f) {
        f32 next_life = obj->life_48 - dt;
        if (next_life <= 0.0f) {
            obj->life_48 = 0.0f;
            obj->flags_4d |= 1U;
        } else {
            obj->life_48 = next_life;
        }
    }

    if ((obj->flags_4d & 1U) != 0U) {
        obj->active_4c = 2U;
    } else {
        if (obj->behavior_40 != NULL) {
            obj->behavior_40->vtable->update(obj->behavior_40, obj, dt);
        }
        if (obj->renderer_44 != NULL) {
            obj->renderer_44->vtable->update(obj->renderer_44, &obj->pos, dt);
        }
    }

    child = obj->first_child_54;
    while (child != NULL) {
        EnbSfxObject *next = child->next_sibling_58;
        EnbSfxObject_Update(child, dt);
        if (child->child_count_5c == 0 && child->active_4c == 2U) {
            child->vtable->destroy(child, 1);
        }
        child = next;
    }
}

/* 0x001D3DE0 */
s32 EnbSfxObject_BindEffect(EnbSfxObject *obj, const EnbSfxEffectBindArg *arg) {
    const EnbSfxHeaderDesc *hdr;
    const EnbSfxDescTrackArray *render_arr;
    const void *beh_desc;
    f32 life_sec;

    obj->desc_04 = arg->effect_desc;
    obj->active_4c = 1U;
    obj->pos.x = arg->pos.x;
    obj->pos.y = arg->pos.y;
    obj->pos.z = arg->pos.z;
    obj->pos.w = 1.0f;
    obj->scale.x = arg->scale.x;
    obj->scale.y = arg->scale.y;
    obj->scale.z = arg->scale.z;
    obj->scale.w = 1.0f;
    obj->rot.x = arg->rot.x;
    obj->rot.y = arg->rot.y;
    obj->rot.z = arg->rot.z;

    obj->parent_50 = arg->parent;
    if (obj->parent_50 != NULL) {
        EnbSfxObject *parent = obj->parent_50;
        parent->child_count_5c++;
        if (parent->first_child_54 == NULL) {
            parent->first_child_54 = obj;
        } else {
            EnbSfxObject *tail = parent->first_child_54;
            while (tail->next_sibling_58 != NULL) {
                tail = tail->next_sibling_58;
            }
            tail->next_sibling_58 = obj;
        }
    }

    hdr = obj->desc_04->header.ptr;
    life_sec = (1.0f / 60.0f) * (f32)hdr->life_frames;
    obj->life_48 = (life_sec <= 0.0f) ? -1.0f : life_sec;

    render_arr = arg->effect_desc->render_desc.ptr;
    obj->renderer_44 = EnbSfxRenderer_Create(render_arr);
    if (obj->renderer_44 == NULL || obj->renderer_44->vtable->bind_desc(obj->renderer_44, arg) == 0) {
        return 0;
    }

    beh_desc = arg->effect_desc->behavior_desc.ptr;
    if (beh_desc != NULL) {
        obj->behavior_40 = EnbSfxBehavior_CreateByType(beh_desc);
        if (obj->behavior_40 == NULL || obj->behavior_40->vtable->bind_spawn(obj->behavior_40, obj, arg) == 0) {
            return 0;
        }
    }

    obj->behavior_40->vtable->update(obj->behavior_40, obj, 0.0f);
    obj->renderer_44->vtable->update(obj->renderer_44, &obj->pos, 0.0f);
    return 1;
}

/* 0x001D3FE0 */
void *EnbSfxObject_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxObject *obj = self_raw;

    if (obj != NULL) {
        const void *vt_obj = gEnbData_Table_338;
        const void *vt_root = kEnbGhostVmdSlotA_Vtable;

        obj->vtable = vt_obj;
        while (obj->first_child_54 != NULL) {
            EnbSfxObject *child = obj->first_child_54;
            child->vtable->destroy(child, 1);
        }

        if (obj->child_count_5c != 0) {
            void *warn_raw = kEnbRoData_Table_502;
            u8 *warn_flag = warn_raw;
            if (*warn_flag != 0U) {
                const void *fmt_raw = kEnbRoData_Table_2133;
                const char *fmt_str = fmt_raw;
                s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SfxObject_cpp, 0x18, fmt_str);
                *warn_flag = (((u32)keep & 0xFFU) == 1U) ? 1U : 0U;
            }
        }

        EnbSfxObject_DetachFromParent(obj);

        if (obj->behavior_40 != NULL) {
            obj->behavior_40->vtable->destroy(obj->behavior_40, 1);
        }
        if (obj->renderer_44 != NULL) {
            obj->renderer_44->vtable->destroy(obj->renderer_44, 1);
        }

        obj->vtable = vt_root;
        if (delete_flag > 0) {
            enb_sfx_obj_ensure_arena_333();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, obj);
        }
    }
    return obj;
}
