#include "field/scene_switch_ops.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_ensure_default_pad_sprite(void) {
    if (gEnbGp_State_31 == 0) {
        void *cfg_raw = gEnbGp_State_30;
        EnbPadSpriteCfg_Construct(cfg_raw);
        if (gEnbPad_DefaultSpriteCfgInit == 0U) {
            const void *def_vt_raw = kEnbPadDefaultSprite_Vtable;
            EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
            gEnbPad_DefaultSpriteCfg.vtable_address = def_vt_raw;
            Crt_InternalHelper_103(
                &gEnbPad_DefaultSpriteCfg,
                EnbPadDefaultSprite_Destroy,
                gEnbBss_Buffer_316);
            gEnbPad_DefaultSpriteCfgInit = 1U;
        }
        EnbPadSpriteCtrl_AttachSprite(cfg_raw, &gEnbPad_DefaultSpriteCfg, 0, 0);
        Crt_InternalHelper_103(cfg_raw, EnbPadSpriteCfg_BaseDestroy, gEnbBss_Buffer_315);
        gEnbGp_State_31 = 1;
    }
}

/* 0x001CD800 */
void EnbSceneSwitch_StepFadeAndDraw(void *sw_raw, void *sprite_cfg_raw, f32 dt) {
    EnbSceneSwitch *sw = sw_raw;
    EnbDrawSystem *draw_sys = gEnbDraw_ActiveCorePtr;
    const void *fade_ctrl_raw = &draw_sys->fade_ctrl;
    s32 phase = sw->phase_28;

    if (phase == 1) {
        if (EnbScalarPair_IsFirstAtOrAboveSecond(fade_ctrl_raw) != 0) {
            sw->phase_28 = 3;
        }
        if (sw->active_10 != NULL && sw->fade_out_enable_25 != 0U) {
            enb_ensure_default_pad_sprite();
            sw->active_10->vtable->step_draw(sw->active_10, gEnbGp_State_30, dt);
        }
        return;
    }

    if (phase == 2) {
        if (EnbScalarPair_IsFirstAtOrAboveSecond(fade_ctrl_raw) != 0) {
            sw->phase_28 = 0;
        }
        if (sw->active_10 != NULL && sw->fade_in_enable_24 != 0U) {
            enb_ensure_default_pad_sprite();
            sw->active_10->vtable->step_draw(sw->active_10, gEnbGp_State_30, dt);
        }
        return;
    }

    if (phase != 0 && phase != 3) {
        return;
    }

    if (sw->delay_frames_18 != 0) {
        sw->delay_frames_18--;
        if (sw->delay_frames_18 == 0) {
            u32 fade_in_rgba = 0x00010101U;

            if (sw->active_10 != NULL) {
                sw->active_10->vtable->on_pause(sw->active_10);
                sw->active_10->vtable->on_exit(sw->active_10);
                if (sw->active_10->owner_0c != NULL) {
                    sw->active_10->owner_0c = NULL;
                }
            }

            sw->active_10 = sw->next_14;
            if (sw->active_10 != NULL) {
                sw->active_10->owner_0c = sw;
                sw->active_10->vtable->on_attach(sw->active_10);
                sw->active_10->vtable->on_resume(sw->active_10);
                sw->phase_28 = 2;
                EnbScreenFadeParams_Start(&draw_sys->fade_ctrl, &fade_in_rgba, sw->fade_in_dur_1c);
            }
        }
    }

    if (sw->delay_frames_18 == 0 && sw->active_10 != NULL) {
        sw->active_10->vtable->step_draw(sw->active_10, sprite_cfg_raw, dt);
    }
}

/* 0x001CDBA0 */
const char *EnbSceneMgrMain_GetTypeName(void) {
    const void *raw = kEnbRoData_Table_2102;
    return raw;
}

/* 0x001CDBB0 */
void EnbSceneNode_ClearOwner(void *unused_raw, void *node_raw) {
    EnbSceneStackNode *node = node_raw;
    (void)unused_raw;

    if (node->owner_0c != NULL) {
        node->owner_0c = NULL;
    }
}

/* 0x001CDBD0 */
void EnbSceneNode_SetOwner(void *owner_raw, void *node_raw) {
    EnbSceneStackNode *node = node_raw;
    node->owner_0c = owner_raw;
}

/* 0x001CDBE0 */
const char *EnbSceneMgrA_GetExtTypeName(void) {
    const void *raw = kEnbRoData_Table_2100;
    return raw;
}

/* 0x001CDBF0 */
s32 EnbGhostCamSub_SendCmd(void *sub, s32 cmd) {
    EnbGhostCamSubNode *node = sub;
    EnbGhostCamSubOwner *owner = node->owner_0c;
    s32 msg_word = (s32)((node->sub_id_08 & 0xFFFFU) | 0x04010000U);

    if (owner != NULL) {
        if (owner->vtable->handle_msg(owner, cmd, msg_word, NULL, 0) != 0) {
            return 1;
        }
    }
    if (node->owner_0c != NULL && node->owner_0c->parent_0c != NULL) {
        EnbGhostCamSubOwner *parent = node->owner_0c->parent_0c;
        return parent->vtable->handle_msg(parent, cmd, msg_word, NULL, 0);
    }
    return 0;
}

/* 0x001CDCB0 */
s32 EnbGhostCamSub_QueryState(void *sub, s32 cmd, void *out) {
    EnbGhostCamSubNode *node = sub;
    EnbGhostCamSubOwner *owner = node->owner_0c;

    if (owner != NULL) {
        s32 msg_word = (s32)(((u32)cmd & 0xFFFFU) | 0x004E0000U);
        if (owner->vtable->handle_msg(owner, (s32)node->sub_id_08, msg_word, out, 0) != 0) {
            return 1;
        }
    }
    return 0;
}

/* 0x001CDD20 */
void EnbSceneDrawSlot_EnqueueActive(void *slot_raw) {
    u8 *slot = slot_raw;
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 1U, slot + 4);
}

/* 0x001CDE90 */
const char *EnbSceneDrawSlot_GetTypeName(void) {
    return kEnbStr_Text_26;
}

/* 0x001CDEA0 */
const char *EnbSceneGroup_GetFallbackTag(void) {
    const void *raw = kEnbRoData_Table_2098;
    return raw;
}

/* 0x001CDEB0 */
void EnbSceneDrawSlot_ClearState(void *slot_raw) {
    EnbSceneSwitch *sw = slot_raw;
    sw->active_10 = NULL;
    sw->next_14 = NULL;
    sw->delay_frames_18 = 0;
    sw->fade_in_dur_1c = 0.0f;
    sw->fade_out_dur_20 = 0.0f;
    sw->phase_28 = 0;
}

/* 0x001CDED0 */
void EnbSceneMgrA_ExtNoOp02(void) {
}

/* 0x001CDEE0 */
void EnbSceneMgrA_ExtNoOp03(void) {
}

/* 0x001CDEF0 */
void EnbSceneMgrA_ExtNoOp04(void) {
}

/* 0x001CDF00 */
EnbGhostCamPresetEntry *EnbGhostCamView_RemovePresetAt(void *arr_raw, s32 index) {
    EnbGhostCamPresetArrayView *arr = arr_raw;
    s32 i;

    if (arr->count_08 <= 0) {
        return &arr->items_04[arr->count_08];
    }

    arr->count_08--;
    for (i = index; i < arr->count_08; i++) {
        arr->items_04[i] = arr->items_04[i + 1];
    }
    return &arr->items_04[index];
}

/* 0x001CDFC0 */
s32 EnbSceneMgrA_ShutdownThunk(void *sub_raw, s32 mode) {
    u8 *sub = sub_raw;
    void *mgr_raw = sub - 4;
    return EnbSceneMgrA_ShutdownSubsystems(mgr_raw, mode);
}

/* 0x001CDFD0 */
void EnbSceneMgrA_ExtSlot01Thunk(void *sub_raw) {
    u8 *sub = sub_raw;
    EnbSceneMgrExt_NoOpSlot08(sub - 4);
}

/* 0x001CDFE0 */
void *EnbSceneMgrA_ExtDestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *sub = sub_raw;
    return EnbSceneMgrA_ExtDestroy(sub - 4, delete_flag);
}

/* 0x001CDFF0 */
void *EnbSceneStateBase_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *sub = sub_raw;
    return EnbSceneStateBase_Destroy(sub - 4, delete_flag);
}

/* 0x001CE000 */
s32 EnbGhostScene_DispatchRenderThunk(void *sub_raw, void *render_ctx) {
    u8 *sub = sub_raw;
    return EnbGhostScene_DispatchRender(sub - 4, render_ctx);
}

/* 0x001CE010 */
void *EnbSceneMgrA_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *sub = sub_raw;
    return EnbSceneMgrA_Destroy(sub - 4, delete_flag);
}
