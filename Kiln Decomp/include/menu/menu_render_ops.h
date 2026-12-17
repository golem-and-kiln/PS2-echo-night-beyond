#ifndef ENB_MENU_RENDER_OPS_H
#define ENB_MENU_RENDER_OPS_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local internal structures (not used in exported prototypes) */

typedef struct EnbMenuPtmfVoid {
    s32 delta;
    s32 vtable_offset;
    void (*fn)(void);
} EnbMenuPtmfVoid;

typedef struct EnbMenuWidgetMeta {
    u8 reserved_00[0x18];
    s32 text_id;
    u8 reserved_1c[0x04];
    s32 default_x;
    s32 default_y;
    s32 text_off_x;
    s32 text_off_y;
    s32 font_size;
    s32 tab_cols;
} EnbMenuWidgetMeta;

typedef struct EnbMenuTexMeta {
    u8 reserved_00[0x10];
    s32 tex_id;
    s32 blend_mode;
    s16 default_w;
    s16 default_h;
    u8 reserved_1c[0x04];
    s32 uv_left;
    s32 uv_top;
    s32 uv_right;
    s32 uv_bottom;
} EnbMenuTexMeta;

typedef struct EnbMenuWidgetAnimVtable {
    u32 reserved_00[3];
    void (*get_color1)(void *self, u32 *out_rgba);
    s32 (*get_pos)(void *self, s32 *out_xy);
    void (*get_scale)(void *self, f32 *out_xy);
    void (*get_color2)(void *self, u32 *out_rgba);
    void (*get_uv)(void *self, f32 *out_uv4, const void *base_uv);
    s32 (*get_rot)(void *self, f32 *out_rot);
} EnbMenuWidgetAnimVtable;

typedef struct EnbMenuWidgetAnimHdr {
    const EnbMenuWidgetAnimVtable *vtable;
} EnbMenuWidgetAnimHdr;

typedef struct EnbMenuWidget {
    const void *vtable;
    EnbMenuWidgetMeta *meta;
    EnbMenuTexMeta *tex;
    s32 x;
    s32 y;
    u32 rgba;
    f32 scale_x;
    f32 scale_y;
    u32 text_rgba;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    f32 rot;
    s32 anchor_x;
    s32 anchor_y;
    s32 w;
    s32 h;
    EnbMenuPtmfVoid draw_cb;
    EnbMenuPtmfVoid step_cb;
    EnbMenuWidgetAnimHdr *anim_state;
    f32 anim_time;
    void *scene_res_list;
    void *camera;
    const char *text;
    const EnbDrawTexBinding *direct_tex;
} EnbMenuWidget;

typedef struct EnbMenuCameraView {
    u8 reserved_00[0x818];
    u8 freeze_step;
    u8 pad_819[3];
    s32 font_size;
    u8 reserved_820[0x40C];
    f32 label_x;
    f32 label_y;
    f32 box_rect[4];
    s32 tab_cols;
} EnbMenuCameraView;

typedef struct EnbMenuWorldMgrView {
    u8 reserved_00[0x10];
    EnbResourceDirectory dir;
    s32 entry_count_18;
} EnbMenuWorldMgrView;

typedef struct EnbMenuPoint2i {
    s32 x;
    s32 y;
} EnbMenuPoint2i;

/* Exported function prototypes */
void EnbMenuWidget_DrawRotatedQuad(void *widget_raw, void *render_ctx_raw);
void EnbMenuWidget_DrawPushRenderTarget(void *widget_raw, void *vp_raw);
void EnbMenuWidget_SetTextId(void *widget_raw, s32 text_id);
void EnbMenuWidget_GetCenterPos(const void *widget_raw, void *out_pos2);
void EnbMenuWidget_SetPosCentered(void *widget_raw, const void *center_pos2);
void EnbMenuWidget_SetSize(void *widget_raw, const void *size2);
void EnbMenuWidget_AttachCamera(void *widget_raw, void *cam_raw);
void EnbMenuWidget_DrawText(void *widget_raw, void *render_ctx_raw);
void EnbScreenLayout_ComputeRect(const void *layout, EnbRect4i *out_rect);
void EnbMenuWidget_DrawTexturedQuad(void *widget_raw, void *render_ctx_raw);
void EnbMenuWidget_EmitSpriteQuad(
    void *render_ctx_raw,
    const void *rect_f4,
    const void *min_c,
    const void *max_c,
    u32 color,
    u32 z_val,
    u8 tex_flag
);
s32 EnbMenuWidget_PrepareTexAndState(void *widget_raw, void *render_ctx_raw, u8 *out_tex_flag);
void EnbGifCursor_PushAdQword(void *cursor_raw, const u64 *val_ptr);
s32 EnbMenuRender_CheckTexChange(s32 tex_id);
void EnbMenuWidget_DrawQuadThunk(void *widget_raw, void *render_ctx_raw);
void EnbMenuWidget_StepAnimAndUpdate(void *widget_raw);
void EnbMenuWidget_StepAnimDirect(void *widget_raw);
void EnbDrawMgr_FlushDefaultTex(void *mgr);

#endif
