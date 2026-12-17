#include "actor/sfx_emitter.h"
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

static void enb_sfx_ensure_memory_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_337);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static f32 enb_sfx_wrap_angle_pi(f32 angle) {
    s32 wraps = (s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * (f32)wraps);

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static f32 enb_sfx_rand_unit_15bit(void) {
    const f32 inv_32768 = 1.0f / 32768.0f;
    u32 next_seed = ((u32)gEnbBss_Buffer_334 * 0x41C64E6DU) + 0x3039U;
    s32 sample;

    gEnbBss_Buffer_334 = (s32)next_seed;
    sample = (gEnbBss_Buffer_334 >> 16) & 0x7FFF;
    return (f32)sample * inv_32768;
}

static f32 enb_sfx_rand_range(f32 min_val, f32 max_val) {
    return min_val + ((max_val - min_val) * enb_sfx_rand_unit_15bit());
}

static const char *enb_sfx_ro_str(const u32 *tbl) {
    const void *raw = tbl;

    return raw;
}

static void enb_sfx_dispatch_pos_offset(u32 mode, EnbSfxEmitterBindArg *bind_arg, const void *cfg_raw) {
    switch (mode) {
    case 0U:
        EnbSfxBind_NoopPos(bind_arg, cfg_raw);
        break;
    case 1U:
        EnbSfxBind_AddFixedPos(bind_arg, cfg_raw);
        break;
    case 2U:
        EnbSfxBind_AddSymmetricRandomPos(bind_arg, cfg_raw);
        break;
    case 3U:
        EnbSfxBind_AddRandomRangePos(bind_arg, cfg_raw);
        break;
    default:
        break;
    }
}

static void enb_sfx_dispatch_rot_offset(u32 mode, EnbSfxEmitterBindArg *bind_arg, const void *cfg_raw) {
    switch (mode) {
    case 0U:
        EnbSfxBind_NoopRot(bind_arg, cfg_raw);
        break;
    case 1U:
        EnbSfxBind_AddFixedDegXYZ(bind_arg, cfg_raw);
        break;
    case 2U:
        EnbSfxBind_AddSymmetricRandomDegXYZ(bind_arg, cfg_raw);
        break;
    case 3U:
        EnbSfxBind_AddRandomDegRangeXYZ(bind_arg, cfg_raw);
        break;
    default:
        break;
    }
}

/* 0x001D41C0 */
void EnbSfxEmitter_ResetFields(void *emitter_raw) {
    EnbSfxEmitterState *emitter = emitter_raw;

    emitter->flags_or_ref = 0;
    emitter->obj_array.head.count = 0;
    emitter->entry_array.head.count = 0;
    CRT__memset(emitter->entries, 0, sizeof(emitter->entries));
}

/* 0x001D41E0 */
u32 EnbSfxEmitter_StepPeriodicEntry(void *emitter_raw, void *entry_raw, const void *rule_raw) {
    EnbSfxEmitterState *emitter = emitter_raw;
    EnbSfxEmitEntry *entry = entry_raw;
    const EnbSfxEmitRule *rule = rule_raw;
    const s32 zero_floor = (s32)kEnbRoData_Table_509[0];
    s32 raw_steps = (s32)((f32)rule->duration_frames - entry->timer);
    s32 steps_rem = *EnbMath_MaxS32Ptr(&raw_steps, &zero_floor);
    s32 remaining_spawns = rule->target_count - entry->spawn_count;
    s32 to_spawn = 0;

    if (steps_rem > 0) {
        f32 spawn_rate = (f32)remaining_spawns / (f32)steps_rem;
        s32 base_spawns = (s32)spawn_rate;
        f32 frac = spawn_rate - (f32)base_spawns;
        f32 roll = (f32)(SCE__rand() & 0xFF) * (1.0f / 255.0f);

        to_spawn += base_spawns;
        if (frac > roll) {
            to_spawn += 1;
        }
    } else {
        to_spawn += remaining_spawns;
    }

    if (to_spawn > 0) {
        entry->spawn_count += to_spawn;
        EnbSfxEmitter_SpawnFromEntry(emitter, entry, to_spawn);
    }

    if (entry->timer >= (f32)rule->duration_frames) {
        entry->cycle_count += 1;
        if (rule->max_cycles >= 0 && entry->cycle_count > rule->max_cycles) {
            return 0U;
        }
        entry->timer -= (f32)rule->duration_frames;
        entry->spawn_count = 0;
    }
    return 1U;
}

/* 0x001D4380 */
u32 EnbSfxEmitter_StepBurstEntry(void *emitter_raw, void *entry_raw, const void *rule_raw) {
    EnbSfxEmitEntry *entry = entry_raw;
    const EnbSfxHeaderExt *header = entry->desc->header.ptr;

    (void)rule_raw;
    if (entry->timer <= (f32)header->burst_delay) {
        return 1U;
    }
    EnbSfxEmitter_SpawnFromEntry(emitter_raw, entry, 1);
    return 0U;
}

/* 0x001D43D0 */
u32 EnbSfxEmitter_IsEmpty(const void *emitter_raw) {
    const EnbSfxEmitterState *emitter = emitter_raw;

    return (emitter->obj_array.head.count == 0) ? 1U : 0U;
}

/* 0x001D43F0 */
void EnbSfxEmitter_PrepareRender(void *emitter_raw, void *render_ctx) {
    EnbSfxEmitterState *emitter = emitter_raw;
    s32 i;

    for (i = 0; i < emitter->obj_array.head.count; i++) {
        EnbSfxObject *sfx_obj = emitter->obj_array.head.items[i];

        EnbSfxObject_PrepareRender(sfx_obj, render_ctx);
    }
}

/* 0x001D4470 */
void EnbSfxEmitter_SpawnFromEntry(void *emitter_raw, void *entry_raw, s32 spawn_count) {
    EnbSfxEmitterState *emitter = emitter_raw;
    EnbSfxEmitEntry *entry = entry_raw;
    EnbSfxEmitterBindArg bind_arg;
    s32 i;

    if (entry->parent_obj == NULL && (u8)kEnbRoData_Table_508[0] != 0U) {
        s32 keep_warn = EnbDebug_AssertPrompt(
            kEnbStr_EN3_SfxEmitter_cpp,
            0x135,
            kEnbStr_CreateSfxObject_EC_pPare);
        kEnbRoData_Table_508[0] = (keep_warn != 0) ? 1U : 0U;
    }

    bind_arg.base.scale.x = 1.0f;
    bind_arg.base.scale.y = 1.0f;
    bind_arg.base.scale.z = 1.0f;
    bind_arg.base.scale.w = 1.0f;
    bind_arg.base.pos.w = 1.0f;
    bind_arg.base.rot.w = 1.0f;
    bind_arg.base.reserved_30 = 0U;
    bind_arg.base.effect_desc = entry->desc;
    bind_arg.base.parent = entry->parent_obj;
    bind_arg.emitter = emitter;

    for (i = 0; i < spawn_count; i++) {
        EnbSfxObject *parent = entry->parent_obj;
        const EnbSfxSubData0C *sub_0c = entry->desc->sub_0c.ptr;

        bind_arg.base.pos.x = parent->pos.x;
        bind_arg.base.pos.y = parent->pos.y;
        bind_arg.base.pos.z = parent->pos.z;
        bind_arg.base.pos.w = 1.0f;
        bind_arg.base.rot.x = parent->rot.x;
        bind_arg.base.rot.y = parent->rot.y;
        bind_arg.base.rot.z = parent->rot.z;

        enb_sfx_dispatch_pos_offset(sub_0c->pos_offset_mode, &bind_arg, sub_0c->ref_0c.ptr);
        enb_sfx_dispatch_rot_offset(sub_0c->rot_offset_mode, &bind_arg, sub_0c->ref_14.ptr);
        EnbSfxEmitter_CreateEffectObject(emitter, &bind_arg);
    }
}

/* 0x001D4620 */
void *EnbSfxEmitter_CreateEffectObject(void *emitter_raw, const void *bind_arg_raw) {
    EnbSfxEmitterState *emitter = emitter_raw;
    const EnbSfxEmitterBindArg *bind_arg = bind_arg_raw;
    EnbSfxObject *sfx_obj;
    const EnbSfxEffectDesc *child_desc;
    u32 i;

    enb_sfx_ensure_memory_arena();
    sfx_obj = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 1U, 0x60, kEnbStr_SfxObj);
    if (sfx_obj != NULL) {
        EnbConstPtrConv vtable_conv;

        vtable_conv.ro = gEnbData_Table_338;
        sfx_obj->vtable = vtable_conv.rw;
        sfx_obj->pos.w = 1.0f;
        sfx_obj->scale.w = 1.0f;
        EnbSfxObject_Reset(sfx_obj, 0U);
    }
    if (sfx_obj == NULL) {
        return NULL;
    }

    if (EnbSfxObject_BindEffect(sfx_obj, &bind_arg->base) == 0) {
        sfx_obj->vtable->destroy(sfx_obj, 1);
        return NULL;
    }

    if (bind_arg->base.parent == NULL) {
        if (emitter->obj_array.head.count >= emitter->obj_array.head.capacity) {
            sfx_obj->vtable->destroy(sfx_obj, 1);
            return NULL;
        }
        emitter->obj_array.head.items[emitter->obj_array.head.count] = sfx_obj;
        emitter->obj_array.head.count += 1;
    }

    child_desc = bind_arg->base.effect_desc->ref_1c.ptr;
    while (child_desc != NULL) {
        EnbSfxEmitEntry *free_entry = NULL;

        for (i = 0U; i < 64U; i++) {
            if (emitter->entries[i].active == 0U) {
                free_entry = &emitter->entries[i];
                break;
            }
        }
        if (free_entry == NULL) {
            break;
        }
        CRT__memset(free_entry, 0, sizeof(*free_entry));
        free_entry->active = 1U;
        free_entry->desc = child_desc;
        free_entry->parent_obj = sfx_obj;
        sfx_obj->child_count_5c += 1;
        emitter->entry_array.head.items[emitter->entry_array.head.count] = free_entry;
        emitter->entry_array.head.count += 1;
        child_desc = child_desc->ref_20.ptr;
    }
    return sfx_obj;
}

/* 0x001D4870 */
void EnbSfxEmitter_Cleanup(void *emitter) {
    EnbSfxEmitterState *self = emitter;
    s32 i;

    for (i = 0; i < self->entry_array.head.count; i++) {
        EnbSfxEmitEntry *entry = self->entry_array.head.items[i];

        entry->parent_obj->child_count_5c -= 1;
        entry->parent_obj = NULL;
        entry->active = 0U;
    }
    self->entry_array.head.count = 0;

    for (i = 0; i < self->obj_array.head.count; i++) {
        EnbSfxEmitter_StopRecursive(self->obj_array.head.items[i], 1);
    }

    while (self->obj_array.head.count > 0) {
        EnbSfxObject *obj = self->obj_array.head.items[0];

        if (obj != NULL) {
            obj->vtable->destroy(obj, 1);
        }
        EnbSfxPtrArray_EraseAt(&self->obj_array, 0);
    }

    if (self->obj_array.head.count != 0 && (u8)kEnbRoData_Table_507[0] != 0U) {
        s32 keep_warn = EnbDebug_AssertPrompt(
            kEnbStr_EN3_SfxEmitter_cpp,
            0x10B,
            enb_sfx_ro_str(kEnbRoData_Table_2134),
            self->obj_array.head.count);
        kEnbRoData_Table_507[0] = (keep_warn != 0) ? 1U : 0U;
    }
}

/* 0x001D49E0 */
void EnbSfxEmitter_Update(void *emitter_raw, f32 dt) {
    EnbSfxEmitterState *emitter = emitter_raw;
    f32 dt_frames;
    s32 i = 0;

    while (i < emitter->obj_array.head.count) {
        EnbSfxObject *sfx_obj = emitter->obj_array.head.items[i];

        if (sfx_obj->child_count_5c == 0 && sfx_obj->active_4c == 2U) {
            sfx_obj->vtable->destroy(sfx_obj, 1);
            EnbSfxPtrArray_EraseAt(&emitter->obj_array, i);
        } else {
            EnbSfxObject_Update(sfx_obj, dt);
            i += 1;
        }
    }

    i = 0;
    dt_frames = 60.0f * dt;
    while (i < emitter->entry_array.head.count) {
        EnbSfxEmitEntry *entry = emitter->entry_array.head.items[i];
        u8 keep_alive = 0U;

        if (entry->active != 0U && entry->parent_obj->active_4c != 2U) {
            const EnbSfxSubData0C *sub_0c = entry->desc->sub_0c.ptr;
            u32 op_idx = sub_0c->emit_op_mode;

            entry->timer += dt_frames;
            keep_alive = (u8)(sptr)CRT____ptmf_scall(
                emitter,
                entry,
                sub_0c->ref_04.ptr,
                gEnbBss_Buffer_335 + (op_idx * 12U));
        }

        if (keep_alive != 0U) {
            i += 1;
        } else {
            entry->active = 0U;
            entry->parent_obj->child_count_5c -= 1;
            entry->parent_obj = NULL;
            EnbSfxEntryPtrArray_EraseAt(&emitter->entry_array, i);
        }
    }
}

/* 0x001D4BD0 */
void *EnbSfxBank_SpawnEmitter(
    const void *sfx_bank,
    s32 sfx_id,
    const void *pos_vec,
    const void *rot_vec,
    void *owner_raw) {
    EnbConstPtrConv emitter_conv;
    EnbSfxEmitterState *emitter;
    const EnbSfxConfigRecord *cfg;
    const EnbSfxEffectDesc *root_desc;
    const EnbSfxSubData0C *sub_0c;
    const EnbVec3f *pos = pos_vec;
    const EnbVec3f *rot = rot_vec;
    EnbSfxEmitterBindArg bind_arg;

    emitter_conv.ro = sfx_bank;
    emitter = emitter_conv.rw;
    if (emitter->obj_array.head.count >= emitter->obj_array.head.capacity) {
        return NULL;
    }

    cfg = EnbSfxDataBank_GetConfigPtr(gEnbWorld_SceneTrailMgr, (u32)sfx_id);
    if (cfg == NULL || cfg->count <= 0) {
        return NULL;
    }

    root_desc = cfg->entries[0]->desc;
    sub_0c = root_desc->sub_0c.ptr;

    bind_arg.base.pos.x = pos->x;
    bind_arg.base.pos.y = pos->y;
    bind_arg.base.pos.z = pos->z;
    bind_arg.base.pos.w = 1.0f;
    bind_arg.base.scale.x = 1.0f;
    bind_arg.base.scale.y = 1.0f;
    bind_arg.base.scale.z = 1.0f;
    bind_arg.base.scale.w = 1.0f;
    bind_arg.base.rot.x = rot->x;
    bind_arg.base.rot.y = rot->y;
    bind_arg.base.rot.z = rot->z;
    bind_arg.base.reserved_30 = (u32)(uptr)owner_raw;
    bind_arg.base.effect_desc = root_desc;
    bind_arg.base.parent = NULL;
    bind_arg.emitter = emitter;

    enb_sfx_dispatch_pos_offset(sub_0c->pos_offset_mode, &bind_arg, sub_0c->ref_0c.ptr);
    enb_sfx_dispatch_rot_offset(sub_0c->rot_offset_mode, &bind_arg, sub_0c->ref_14.ptr);
    return EnbSfxEmitter_CreateEffectObject(emitter, &bind_arg);
}

/* 0x001D4D40 */
void EnbSfxBind_AddRandomDegRangeXYZ(void *bind_arg_raw, const void *range_raw) {
    EnbSfxEmitterBindArg *bind_arg = bind_arg_raw;
    const EnbSfxRangePair3 *range = range_raw;

    bind_arg->base.rot.x = enb_sfx_wrap_angle_pi(
        bind_arg->base.rot.x + enb_sfx_rand_range(range->min_x * kEnbMath_DegToRadF32, range->max_x * kEnbMath_DegToRadF32));
    bind_arg->base.rot.y = enb_sfx_wrap_angle_pi(
        bind_arg->base.rot.y + enb_sfx_rand_range(range->min_y * kEnbMath_DegToRadF32, range->max_y * kEnbMath_DegToRadF32));
    bind_arg->base.rot.z = enb_sfx_wrap_angle_pi(
        bind_arg->base.rot.z + enb_sfx_rand_range(range->min_z * kEnbMath_DegToRadF32, range->max_z * kEnbMath_DegToRadF32));
}

/* 0x001D50D0 */
void EnbSfxBind_AddSymmetricRandomDegXYZ(void *bind_arg_raw, const void *vec_raw) {
    EnbSfxEmitterBindArg *bind_arg = bind_arg_raw;
    const EnbVec3f *deg_vec = vec_raw;
    f32 rx = deg_vec->x * kEnbMath_DegToRadF32;
    f32 ry = deg_vec->y * kEnbMath_DegToRadF32;
    f32 rz = deg_vec->z * kEnbMath_DegToRadF32;

    bind_arg->base.rot.x = enb_sfx_wrap_angle_pi(bind_arg->base.rot.x + enb_sfx_rand_range(-rx, rx));
    bind_arg->base.rot.y = enb_sfx_wrap_angle_pi(bind_arg->base.rot.y + enb_sfx_rand_range(-ry, ry));
    bind_arg->base.rot.z = enb_sfx_wrap_angle_pi(bind_arg->base.rot.z + enb_sfx_rand_range(-rz, rz));
}

/* 0x001D5450 */
void EnbSfxBind_AddFixedDegXYZ(void *bind_arg_raw, const void *vec_raw) {
    EnbSfxEmitterBindArg *bind_arg = bind_arg_raw;
    const EnbVec3f *deg_vec = vec_raw;

    bind_arg->base.rot.x = enb_sfx_wrap_angle_pi(bind_arg->base.rot.x + (deg_vec->x * kEnbMath_DegToRadF32));
    bind_arg->base.rot.y = enb_sfx_wrap_angle_pi(bind_arg->base.rot.y + (deg_vec->y * kEnbMath_DegToRadF32));
    bind_arg->base.rot.z = enb_sfx_wrap_angle_pi(bind_arg->base.rot.z + (deg_vec->z * kEnbMath_DegToRadF32));
}

/* 0x001D5670 */
void EnbSfxBind_NoopRot(void *bind_arg_raw, const void *cfg_raw) {
    (void)bind_arg_raw;
    (void)cfg_raw;
}

/* 0x001D5680 */
void EnbSfxBind_AddRandomRangePos(void *bind_arg_raw, const void *range_raw) {
    const EnbSfxRangePair3 *range = range_raw;
    EnbVec4f local_pos;

    local_pos.x = enb_sfx_rand_range(range->min_x, range->max_x);
    local_pos.y = enb_sfx_rand_range(range->min_y, range->max_y);
    local_pos.z = enb_sfx_rand_range(range->min_z, range->max_z);
    local_pos.w = 1.0f;
    EnbSfxBind_AddRotatedLocalOffset(bind_arg_raw, &local_pos);
}

/* 0x001D5790 */
void EnbSfxBind_AddSymmetricRandomPos(void *bind_arg_raw, const void *vec_raw) {
    const EnbVec3f *half_ext = vec_raw;
    EnbVec4f local_pos;

    local_pos.x = enb_sfx_rand_range(-half_ext->x, half_ext->x);
    local_pos.y = enb_sfx_rand_range(-half_ext->y, half_ext->y);
    local_pos.z = enb_sfx_rand_range(-half_ext->z, half_ext->z);
    local_pos.w = 1.0f;
    EnbSfxBind_AddRotatedLocalOffset(bind_arg_raw, &local_pos);
}

/* 0x001D58A0 */
void EnbSfxBind_AddFixedPos(void *bind_arg_raw, const void *vec_raw) {
    const EnbVec3f *offset = vec_raw;
    EnbVec4f local_pos;

    local_pos.x = offset->x;
    local_pos.y = offset->y;
    local_pos.z = offset->z;
    local_pos.w = 1.0f;
    EnbSfxBind_AddRotatedLocalOffset(bind_arg_raw, &local_pos);
}

/* 0x001D58E0 */
void EnbSfxBind_AddRotatedLocalOffset(void *bind_arg_raw, const void *offset_raw) {
    EnbSfxEmitterBindArg *bind_arg = bind_arg_raw;
    const EnbVec3f *offset = offset_raw;
    const void *id_mat_raw = kEnbStr_EmptySceneName;
    EnbMat44 rot_mat;
    EnbVec4f world_offset;

    sceVu0RotMatrixZ(rot_mat.m, id_mat_raw, bind_arg->base.rot.z);
    sceVu0RotMatrixX(rot_mat.m, rot_mat.m, bind_arg->base.rot.x);
    sceVu0RotMatrixY(rot_mat.m, rot_mat.m, bind_arg->base.rot.y);

    world_offset.x = (rot_mat.m[0][0] * offset->x) + (rot_mat.m[1][0] * offset->y) + (rot_mat.m[2][0] * offset->z);
    world_offset.y = (rot_mat.m[0][1] * offset->x) + (rot_mat.m[1][1] * offset->y) + (rot_mat.m[2][1] * offset->z);
    world_offset.z = (rot_mat.m[0][2] * offset->x) + (rot_mat.m[1][2] * offset->y) + (rot_mat.m[2][2] * offset->z);
    world_offset.w = 1.0f;

    bind_arg->base.pos.x += world_offset.x;
    bind_arg->base.pos.y += world_offset.y;
    bind_arg->base.pos.z += world_offset.z;
}

/* 0x001D59E0 */
void EnbSfxBind_NoopPos(void *bind_arg_raw, const void *cfg_raw) {
    (void)bind_arg_raw;
    (void)cfg_raw;
}

/* 0x001D59F0 */
void *EnbSfxPtrArray_EraseAt(void *arr_raw, s32 index) {
    EnbSfxPtrArrayHead *arr = arr_raw;
    s32 i;

    if (arr->count <= 0) {
        return arr->items + arr->count;
    }
    arr->count -= 1;
    for (i = index; i < arr->count; i++) {
        arr->items[i] = arr->items[i + 1];
    }
    return &arr->items[index];
}

/* 0x001D5A70 */
void *EnbSfxEntryPtrArray_EraseAt(void *arr_raw, s32 index) {
    EnbSfxPtrArrayHead *arr = arr_raw;
    s32 i;

    if (arr->count <= 0) {
        return arr->items + arr->count;
    }
    arr->count -= 1;
    for (i = index; i < arr->count; i++) {
        arr->items[i] = arr->items[i + 1];
    }
    return &arr->items[index];
}
