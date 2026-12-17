#ifndef CORE_SCENE_MISC_STUBS_H
#define CORE_SCENE_MISC_STUBS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostSceneTargetPoolView {
    u8 reserved_00[0x4320];
    EnbDrawTargetPool target_pool;
} EnbGhostSceneTargetPoolView;

typedef struct EnbGhostDrawVmdHdr {
    u8 reserved_00[0x38];
    const u32 *type_tag_38;
} EnbGhostDrawVmdHdr;

typedef struct EnbGhostDrawModelPass {
    u8 reserved_00[0xB8];
    const EnbGhostDrawVmdHdr *vmd_b8;
} EnbGhostDrawModelPass;

typedef struct EnbGhostDrawModelNode {
    u8 reserved_00[0x28];
    EnbMat44 *bone_mats_28;
    u8 reserved_2c[0x04];
    u8 blend_mode_30;
    u8 reserved_31[0x2FF];
    const EnbGhostDrawModelPass *model_330;
    u8 reserved_334[0x4C];
    u8 sub_pass_a_380[0x80];
    u8 sub_pass_b_400[0x20];
    EnbHitZOrderEntry hit_entry_420;
    u8 reserved_440[0x28];
    const EnbMat44 *world_mat_468;
    const void *fog_state_46c;
} EnbGhostDrawModelNode;

/* 0x00139460..0x00139540: Tweaker property schema dispatch cases */
void EnbTweakerFolder_DispatchS8PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);
void EnbTweakerFolder_DispatchU8PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);
void EnbTweakerFolder_DispatchS16PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);
void EnbTweakerFolder_DispatchU16PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);
void EnbTweakerFolder_DispatchS32PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);
void EnbTweakerFolder_DispatchEnumPropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);
void EnbTweakerFolder_DispatchF32PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);
void EnbTweakerFolder_DispatchPtrF32PropCase(void *schema_raw, void *panel_raw, void *field_cursor, const void *prop_raw);

/* 0x00149140..0x00149180: Ghost actor target evaluation helpers */
void EnbGhostActor_SetActiveTargetInfo(void *out_info_raw, const void *actor_raw);
void EnbGhostActor_EvalConditionalTargetInfo(void *out_info_raw, void *actor_raw);

/* 0x0014B000: CDVD host read buffer commit helper */
void EnbFileCdvd_CommitReadBuffer(void *stream_raw, void *buf, s32 offset, s32 read_size, const char *alloc_tag);

/* 0x00152F70..0x00153420: Scene model unit fallback VMD slot helpers */
void EnbDrawRenderTarget_SubmitFallbackVmdSlot(
    void *render_target_raw,
    s32 slot_id,
    void *viewport_raw,
    const void *color_rgba,
    s32 flag);
void EnbModelMatrixSlot_SubmitFallbackVmdSlot(void *slot_raw, s32 slot_id, void *viewport_raw);
void *EnbModelMatrixSlot_GetFallbackVmdSlot(void *slot_raw, s32 slot_id);
void *EnbSceneModelUnit_GetFallbackVmdSlot(void *unit_raw, s32 slot_id);

/* 0x00158AF0..0x00159190: Monitor subwindow quad GIF emission helpers */
void EnbMonitorQuad_EmitTexturedBody(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val);
void EnbMonitorQuad_EmitClippedBody(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val);

/* 0x0016EBB0: VMD VU1 texture range C setup helper */
void EnbVmd_ApplyVu1RangeTypeC(void *ctrl_raw);

/* 0x0017AC50, 0x00186550, 0x001872D0, 0x001BB7F0 */
void EnbGhostScene_DestroyTargetPoolSlots(void *scene_raw, void *slot_raw);
EnbMi2MotionRef *EnbMi2MotionRef_Init(EnbMi2MotionRef *out_ref, EnbMi2MotionHeader *motion, void *shared_data);
s32 EnbMemStreamBuf_Seek(void *stream_buf, s32 pos);
void EnbGhostScene_DrawModel(
    void *vmd_ctrl,
    void *render_ctx,
    const void *pos_vec,
    const EnbMat44 *probe_mtx,
    const void *mi3_array,
    const void *tail_4e60);

#endif /* CORE_SCENE_MISC_STUBS_H */
