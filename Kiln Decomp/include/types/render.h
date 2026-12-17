#ifndef TYPES_RENDER_H
#define TYPES_RENDER_H

#include "common.h"
#include "types/objects.h"

typedef struct EnbGifQuad {
    u64 lo_qword;
    u32 zero_word;
    u32 hi_word;
} EnbGifQuad;

typedef struct EnbGifTag {
    u64 lo;
    u64 hi;
} EnbGifTag;

typedef struct EnbGifStreamCursor {
    u32 base_address;
    u64 *write_ptr;
} EnbGifStreamCursor;

typedef struct EnbDmaVifPacketHeader {
    u64 dma_tag;
    u32 vif_nop;
    u32 vif_direct;
} EnbDmaVifPacketHeader;

typedef struct EnbPoint2i {
    s32 x;
    s32 y;
} EnbPoint2i;

typedef struct EnbRect2i {
    s32 x;
    s32 y;
    s32 width;
    s32 height;
} EnbRect2i;

typedef struct EnbPacketCursor {
    u32 tag_base;
    EnbGifQuad *write_ptr;
} EnbPacketCursor;

typedef struct EnbQuadTuple {
    u32 word_x;
    u32 word_y;
    u32 word_z;
    u32 word_w;
} EnbQuadTuple;

typedef struct EnbQuadWriterCursor {
    u32 base_address;
    EnbQuadTuple *write_cursor;
} EnbQuadWriterCursor;

typedef struct EnbQuadWordBlock {
    u32 word_0;
    u32 word_1;
    u32 word_2;
    u32 word_3;
} EnbQuadWordBlock;

typedef struct EnbRgbaByteColor {
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
} EnbRgbaByteColor;

typedef struct EnbQuadStreamWriter {
    u32 base_address;
    EnbQuadWordBlock *write_cursor;
} EnbQuadStreamWriter;

typedef struct EnbRenderChainBinding {
    const void *primary_vtable;
    const void *secondary_vtable;
    u32 owner_handle;
    u32 status_word;
} EnbRenderChainBinding;

typedef struct EnbSpriteDrawConfig {
    const void *vtable_address;
    s32 texture_slot;
    s32 clut_slot;
    s32 material_slot;
    u32 blend_mode;
    u32 draw_priority;
    u8 color_red;
    u8 color_green;
    u8 color_blue;
    u8 color_alpha;
} EnbSpriteDrawConfig;

typedef struct EnbParticlePoolController {
    const void *vtable_address;
    u32 primary_param;
    u8 enabled_flag;
    u8 dirty_flag;
    u8 controller_padding[2];
    u32 reserved_words[4];
    u32 secondary_param;
} EnbParticlePoolController;

typedef struct EnbPaletteSlotEntry {
    u8 slot_bytes[0x10];
} EnbPaletteSlotEntry;

typedef struct EnbPaletteLookupBank {
    u8 bank_storage[0xA08];
    EnbPaletteSlotEntry *entries;
    u32 entry_count;
} EnbPaletteLookupBank;

STATIC_ASSERT(sizeof(EnbGifQuad) == 0x10, "EnbGifQuad size mismatch");
STATIC_ASSERT(sizeof(EnbGifTag) == 0x10, "EnbGifTag size mismatch");
STATIC_ASSERT(sizeof(EnbDmaVifPacketHeader) == 0x10, "EnbDmaVifPacketHeader size mismatch");
STATIC_ASSERT(sizeof(EnbQuadTuple) == 0x10, "EnbQuadTuple size mismatch");
STATIC_ASSERT(sizeof(EnbQuadWordBlock) == 0x10, "EnbQuadWordBlock size mismatch");
STATIC_ASSERT(sizeof(EnbRgbaByteColor) == 0x04, "EnbRgbaByteColor size mismatch");
STATIC_ASSERT(sizeof(EnbPaletteSlotEntry) == 0x10, "EnbPaletteSlotEntry size mismatch");
STATIC_ASSERT(sizeof(EnbPoint2i) == 0x08, "EnbPoint2i size mismatch");
STATIC_ASSERT(sizeof(EnbRect2i) == 0x10, "EnbRect2i size mismatch");


typedef struct EnbGsTexDesc {
    u8 *tex_data;      /* +0x00 (pixel payload at +0x20) */
    u8 pad_04[0x08];   /* +0x04 */
    u32 clut_offset;   /* +0x0C */
    u8 pad_10[0x08];   /* +0x10 */
    u64 tex0;          /* +0x18 (PS2 GS TEX0 bitfield) */
    u8 pad_20[0x08];   /* +0x20 */
    s32 upload_width;  /* +0x28 */
    s32 upload_height; /* +0x2C */
    s32 upload_dbw;    /* +0x30 */
    s32 upload_psm;    /* +0x34 */
} EnbGsTexDesc;

typedef struct EnbBndNode {
    u32 tag_word;
    u32 reserved_04;
    u32 reserved_08;
    const char *file_path;
    void *file_data;
    s32 file_size;
    struct EnbBndNode *next;
} EnbBndNode;

typedef struct EnbFileSystemVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
    u32 reserved_10;
    s32 (*load_file)(void *self, EnbOwnedMemBuf *dst_buf, const char *path, s32 flags);
} EnbFileSystemVtable;

typedef struct EnbFileSystemObj {
    const EnbFileSystemVtable *vtable;
} EnbFileSystemObj;

typedef struct EnbTextureBank {
    u32 vram_tbp_words[8];
    s32 entry_count;
    EnbTextureSlot *entries;
    s32 entry_capacity;
    u8 owned;
    u8 reserved_2d[3];
    EnbOwnedMemBuf aux_buf;
} EnbTextureBank;

typedef struct EnbGstHeader {
    u32 reserved_00[3];
    u32 clut_gif_offset;
    u32 clut_data_offset;
    u8 is_tm2_fallback;
    u8 reserved_15[3];
    u32 tex_gif_offset;
    u32 reserved_1c;
    u32 tex_data_offset;
    u32 clut_pal_offset;
    u32 tex_extra_offset;
    u32 reserved_2c[16];
    u8 embedded_tex_header[4];
} EnbGstHeader;

typedef struct EnbVmdMaterialParam {
    s32 mode;
    f32 value;
} EnbVmdMaterialParam;

typedef struct EnbVmdMaterial {
    EnbVec4f ambient_or_vec0;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    f32 reserved_1c;
    EnbVec4f specular_or_vec2;
    EnbVec4f emissive_or_vec3;
    u8 reserved_40[0x10];
    const char *name;
    u8 reserved_54[8];
    EnbVmdMaterialParam *param;
} EnbVmdMaterial;

typedef struct EnbVmdMesh {
    u8 reserved_00[0x18];
    u16 texture_index;
    u16 material_index;
    u32 reserved_1c[9];
} EnbVmdMesh;

typedef struct EnbVmdHeader {
    u8 reserved_00[0x0C];
    s16 bone_count;
    s16 reserved_0e;
    s16 material_count;
    u16 reserved_12;
    void *bones;
    void *bone_names;
    EnbVmdMaterial *materials;
    u8 reserved_20[4];
    u32 model_magic;
    u8 reserved_28[4];
    s32 mesh_count;
    void *mesh_meta;
    EnbVmdMesh *meshes;
    u32 *model_magic_ptr;
} EnbVmdHeader;

typedef struct EnbVmdData {
    EnbVmdHeader *header;
} EnbVmdData;

typedef struct EnbVmdVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    s32 (*calc_packet_size)(void *self, void *model_pos, void *render_opts);
    u32 reserved_10;
    u32 reserved_14;
    void (*build_mesh_mask)(void *self, void *ctx);
    u32 reserved_1c;
    void (*apply_bone_matrix)(void *self, void *mat_out, void *bone_data);
    u32 (*get_model_magic)(void *self);
    u32 reserved_28;
    u32 reserved_2c;
    u32 reserved_30;
    void (*emit_material_blend)(void *self, void *cursor, void *mat);
    void (*bind_material_gs)(void *self, void *cursor, void *mat, u8 slot_tag, u8 prim_flag);
    u32 reserved_3c;
    void (*begin_draw)(void *self, void *ctx, void *cursor);
    void (*end_draw)(void *self, void *ctx, void *cursor);
    void (*prepare_dma)(void *self, void *ctx, void *cursor);
    void (*submit_material)(void *self, void *mat, void *cursor);
    u32 reserved_50;
    u32 reserved_54;
    void (*submit_dma_tail)(void *self, void *ctx, void *cursor);
    void (*select_draw_mode)(void *self, void *ctx, void *model_pos, s32 mode);
    void (*render_pass)(void *self, void *ctx, void *model_pos, void *render_opts);
    u32 reserved_64;
    void (*render)(void *self, void *ctx, void *model_pos, void *render_opts);
} EnbVmdVtable;

typedef struct EnbVmdObject {
    const EnbVmdVtable *vtable;
    EnbVmdData *vmd_data;
    EnbSceneResourceDatabase *tex_bank;
    u32 packet_start_addr;
    u32 packet_end_addr;
    u32 reserved_14;
    u32 reserved_18;
    u32 dma_prog_addr;
    u32 render_state_20;
    u32 render_state_24;
    u32 render_state_28;
    EnbMat44 **bone_matrices;
    u8 reserved_30[0x0C];
    u32 mesh_mask[4];
    u8 reserved_4c[8];
    u32 render_flags;
    u8 hud_tex_flags[8];
    u8 render_opts_60[0x24];
    u32 vu1_fog_mat_addr;
    u32 vu1_fog_flags_addr;
    u32 vu1_fog_proj_addr;
    u32 vu1_fog_near_addr;
    u32 vu1_fog_color_addr;
    u32 reserved_98;
    u32 vu1_env_vecs_addr;
    u32 reserved_a0;
    u32 vu1_fog_far_addr;
    u32 vu1_fog_light_addr;
    u32 reserved_ac;
    u32 vu1_material_addr;
    u8 reserved_b4[0x30];
    u32 vu1_blend_addr;
    u32 vu1_tex_addr;
    u32 vu1_tex_alt1_addr;
    u32 vu1_tex_alt2_addr;
    u32 vu1_tex_alt3_addr;
    u8 reserved_f8[0x0C];
    u8 dry_run_flag;
    u8 reserved_105[3];
} EnbVmdObject;

typedef struct EnbVmdDryRunObject {
    const void *vtable;
    u8 reserved_04[8];
    u32 start_addr;
    u32 end_addr;
    u32 reserved_14;
    u8 owned_18;
    u8 reserved_19[0x13];
    u32 reserved_2c;
    u32 reserved_30;
    u8 owned_34;
    u8 reserved_35[3];
    EnbOwnedMemBuf scratch_buf_38;
    u32 reserved_48;
    u32 reserved_4c;
    u8 owned_50;
    u8 reserved_51[7];
    u8 render_opts[0xAC];
    u8 dry_run_flag;
    u8 reserved_105[7];
} EnbVmdDryRunObject;

typedef struct EnbRenderPassEnv {
    u8 reserved_00[0x90];
    EnbSpanController fog_span;
    u8 reserved_1c0[8];
    u32 pass_flags;
    u8 reserved_1cc[4];
} EnbRenderPassEnv;

typedef struct EnbRenderPassEnvRegs {
    u8 reserved_00[0xE0];
    f32 fog_rgb[3];
    u8 reserved_ec[0x24];
    EnbVec4f env_vec0;
    EnbVec4f env_vec1;
    u8 reserved_130[0x60];
    f32 fog_light_params[5];
    u8 reserved_1a4[0x2C];
} EnbRenderPassEnvRegs;

typedef struct EnbRenderTarget {
    u8 reserved_00[0x410];
    EnbRenderPassEnv passes[2];
    u8 secondary_active;
    u8 primary_active;
    u8 force_primary_only;
    u8 reserved_7b3[5];
} EnbRenderTarget;

typedef struct EnbRenderContext {
    u8 reserved_00[0x04];              /* +0x000 */
    f32 render_scale_04;               /* +0x004 */
    u8 reserved_08[0x58];              /* +0x008 */
    EnbMat44 proj_matrix;              /* +0x060 */
    u8 reserved_a0[0x60];              /* +0x0A0 */
    EnbVec4f ambient_vec;              /* +0x100 */
    EnbGifStreamCursor *gif_cursor;    /* +0x110 */
    u8 reserved_114[0x0C];             /* +0x114 */
    EnbMat44 view_matrix;              /* +0x120 */
    u8 reserved_160[0x88];             /* +0x160 */
    EnbRenderTarget *render_target;    /* +0x1E8 */
    void *light_array;                 /* +0x1EC */
    void *light_list;                  /* +0x1F0 */
    u8 reserved_1f4[0x0C];             /* +0x1F4 */
    void *clamp_ptr;                   /* +0x200 */
    u8 reserved_204[0x18C];            /* +0x204 */
    s32 clip_rect[4];                  /* +0x390 */
    s32 fog_origin_i[3];               /* +0x3A0 */
    u8 reserved_3ac[0x14];             /* +0x3AC */
    EnbMat44 world_view_matrix_3c0;    /* +0x3C0 */
    u8 reserved_400[0x40];             /* +0x400 */
    EnbMat44 light_env_matrix_440;     /* +0x440 */
    u32 reserved_480;                  /* +0x480 */
    s32 pool_slot_arg3;                /* +0x484 */
} EnbRenderContext;

typedef struct EnbMaterialBlendData {
    u8 reserved_00[4];
    s32 fade_count;
    EnbVec4f *mat_vec_08;
    f32 fade_scale;
    EnbMat44 *env_mat_10;
    u8 reserved_14[0x14];
    s32 active_flag;
} EnbMaterialBlendData;

typedef struct EnbVmdDrawMaterial {
    u8 reserved_00[0x0C];
    f32 fade_factor_0c;
    f32 fade_factor_10;
    u8 reserved_14[8];
    f32 spec_weight_1c;
    const char **tex_name_ptr;
    u8 reserved_24[4];
    u8 blend_alpha_byte;
    u8 reserved_29[3];
    EnbMaterialBlendData *blend_data;
    u64 gs_alpha_64;
    u8 fade_disable_flag;
    u8 reserved_39[3];
    f32 *alpha_ptr;
    char name[12];
} EnbVmdDrawMaterial;

typedef struct EnbMapEnvSystem {
    u8 reserved_00[0x37C];
    u8 *hud_env_base;
} EnbMapEnvSystem;


/* Super-Wave B Types (render.h) */

typedef struct EnbFileSystemExVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
    u32 reserved_10;
    s32 (*load_file)(void *self, EnbOwnedMemBuf *dst_buf, const char *path, s32 flags);
    s32 (*file_exists)(void *self, const char *path);
} EnbFileSystemExVtable;

typedef struct EnbRenderFbSlot {
    u8 pad_00[0x10];
    u16 fbp_word;
    u8 pad_12[0x16];
} EnbRenderFbSlot;

typedef struct EnbRenderFbRegs {
    EnbRenderFbSlot slots[2];
    u8 pad_50[0x10];
    u16 zbp_primary;
    u8 pad_62[0xEE];
    u16 zbp_secondary;
} EnbRenderFbRegs;

typedef struct EnbVramRenderCtxView {
    u8 reserved_00[0x110];
    EnbGifStreamCursor *gif_cursor;
    EnbRenderFbRegs *fb_regs;
    s32 active_fb_idx;
    u8 reserved_11c[0xC4];
    s32 gs_offset_x;
    s32 gs_offset_y;
    EnbRenderTarget *render_target;
    u8 reserved_1ec[0x14];
    EnbRenderTarget *viewport_target;
} EnbVramRenderCtxView;

typedef struct EnbVramViewer {
    const struct EnbTweakerFolderVtable *vtable;
    u8 panel_base[0x50];
    const void *folder_vtable;
    u8 folder_storage[0x410];
    u8 visible;
    u8 pad_469[3];
    s32 pos_x;
    s32 pos_y;
    s32 disp_w;
    s32 disp_h;
    s32 tex_w;
    s32 tex_h;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_alpha;
    s32 tbp_mode;
    s32 tbp;
    s32 psm;
    u8 color_comp;
    u8 tex_func;
    u8 pad_496[10];
    s32 cbp;
    s32 cpsm;
    u8 clut_mode;
    u8 clut_load_ctrl;
    u8 csa;
    u8 tail_pad;
} EnbVramViewer;

typedef struct EnbVmdVu1Layout {
    u32 addr_00;
    u32 addr_04;
    u32 addr_08;
    u32 addr_0c;
    u32 addr_10;
    u32 addr_14;
    u32 addr_18;
    u32 addr_1c;
    u32 addr_20;
    u32 addr_24;
    u32 addr_28;
    u32 vu1_fog_mat_addr;
    u32 vu1_fog_flags_addr;
    u32 vu1_fog_proj_addr;
    u32 vu1_fog_near_addr;
    u32 vu1_fog_color_addr;
    u32 addr_40;
    u32 vu1_env_vecs_addr;
    u32 addr_48;
    u32 vu1_fog_far_addr;
    u32 vu1_fog_light_addr;
    u32 addr_54;
    u32 vu1_material_addr;
    u32 addr_5c;
    u32 addr_60;
    u32 addr_64;
    u32 addr_68;
    u32 addr_6c;
    u32 addr_70;
    u32 addr_74;
    u32 addr_78;
    u32 addr_7c;
    u32 addr_80;
    u32 addr_84;
    u32 addr_88;
    u32 vu1_tex_addr;
    u32 vu1_tex_alt1_addr;
    u32 vu1_tex_alt2_addr;
    u32 vu1_tex_alt3_addr;
    u32 vu1_tex_extra_addr;
    u32 vu1_tail_addr;
    u32 vu1_end_addr;
    u32 vu1_stride_words;
} EnbVmdVu1Layout;

STATIC_ASSERT(sizeof(EnbVmdVu1Layout) == 0xAC, "EnbVmdVu1Layout size mismatch");

typedef struct EnbVmdPacketCursor {
    void *base_ptr;
    u64 *write_ptr;
    void *limit_ptr;
    u8 owned;
    u8 pad_0d[3];
} EnbVmdPacketCursor;

typedef struct EnbVmdPrimNode {
    u8 reserved_00[0x08];
    struct EnbVmdPrimNode *next;
    u8 reserved_0c[0x20];
    EnbVmdDrawMaterial *mat;
} EnbVmdPrimNode;

typedef struct EnbVmdSubmeshSpan {
    s32 index;
    EnbVmdPrimNode *cur_prim;
    EnbVmdPrimNode *prim_head;
    s32 prim_count;
} EnbVmdSubmeshSpan;

typedef struct EnbVmdSortPacket {
    const void *vtable;
    void *dma_data_04;
    struct EnbVmdSortPacket *next_08;
    u32 flags_0c;
    struct EnbVmdSortPacket *next_10;
    struct EnbVmdSortPacket *next_14;
    s32 sort_key;
    u64 *packet_ptr;
    void *owner_obj;
    void *mesh_ptr;
    void *model_pos;
} EnbVmdSortPacket;

typedef struct EnbVmdMeshPacket {
    const void *vtable;
    EnbVmdSortPacket *sort_packets;
    s32 sort_count;
    u8 owned;
    u8 pad_0d[3];
    u32 prim_count;
    u32 dma_addr;
    u8 tex_group_id;
    u8 pad_19[3];
} EnbVmdMeshPacket;

typedef struct EnbVmdCtrlVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    s32 (*calc_packet_size)(void *self, void *model_pos, void *render_opts, s32 max_bytes);
    void (*reset_state)(void *self);
    void (*init_mesh_masks)(void *self, void *cursor);
    void (*build_mesh_mask)(void *self, void *cursor);
    void (*collect_render_masks)(void *self, void *cursor);
    void (*apply_bone_matrix)(void *self, void *cursor_or_mat, void *bone_data);
    void (*emit_all_batches)(void *self, void *cursor);
    void (*build_mesh_packets)(void *self, void *cursor, void *mesh_ptr, EnbVmdMeshPacket *mesh_pkt);
    void (*emit_sort_packets)(void *self, void *cursor, void *mesh_ptr, EnbVmdMeshPacket *mesh_pkt);
    void (*emit_mesh_draw)(void *self, void *cursor, const void *prim_pkt);
    void (*emit_material_blend)(void *self, void *cursor, EnbVmdDrawMaterial *mat);
    void (*bind_material_gs)(void *self, void *cursor, EnbVmdDrawMaterial *mat, u8 slot_tag, u8 prim_flag);
    void (*emit_prim_gs_tail)(void *self, void *cursor, EnbVmdDrawMaterial *mat, u8 slot_tag, u8 prim_flag);
    void (*begin_draw)(void *self, EnbRenderContext *render_ctx, void *cursor);
    void (*end_draw)(void *self, EnbRenderContext *render_ctx, void *cursor);
    void (*prepare_dma)(void *self, EnbRenderContext *render_ctx, void *cursor);
    void (*submit_material)(void *self, EnbRenderContext *render_ctx, void *cursor, EnbVmdData *vmd_data, void *mat_or_mesh, u8 slot_tag);
    void (*emit_env_setup)(void *self, EnbRenderContext *render_ctx, void *cursor, EnbVmdData *vmd_data, void *model_pos);
    void (*emit_light_setup)(void *self, EnbRenderContext *render_ctx, void *cursor, EnbVmdData *vmd_data);
    void (*submit_dma_tail)(void *self, EnbRenderContext *render_ctx, void *cursor);
    void (*select_draw_mode)(void *self, EnbRenderContext *render_ctx, void *model_pos, s32 mode);
    void (*render_pass)(void *self, EnbRenderContext *render_ctx, void *cursor, void *prim_pkt, void *render_opts);
    void (*emit_split_prim)(void *self, EnbRenderContext *render_ctx, void *cursor, void *prim_pkt, s32 pass_flag);
    void (*render)(void *self, EnbRenderContext *render_ctx, void *model_pos, void *render_opts);
    void (*no_op_6c)(void);
    void (*hud_slot_noop)(void);
    void (*emit_custom_prim)(void *self, EnbRenderContext *render_ctx, void *cursor, void *prim_pkt);
} EnbVmdCtrlVtable;

typedef struct EnbVmdCtrlObject {
    const EnbVmdCtrlVtable *vtable;
    EnbVmdData *vmd_data;
    void *render_opts_arg;
    EnbVmdPacketCursor packet_cursor;
    u32 dma_prog_addr;
    u32 render_state_20;
    u32 render_state_24;
    u32 render_state_28;
    EnbMat44 **bone_matrices;
    s32 bone_count;
    u8 owned_bones;
    u8 pad_35[3];
    EnbOwnedMemBuf scratch_buf_38;
    EnbVmdMeshPacket *mesh_packets;
    s32 mesh_packet_count;
    u8 owned_mesh_packets;
    u8 pad_51[3];
    u32 render_flags;
    EnbVmdVu1Layout vu1;
    u8 dry_run_flag;
    u8 pad_105[3];
    u32 pass_mode;
    u8 dirty_10c;
    u8 pad_10d[3];
} EnbVmdCtrlObject;

typedef struct EnbVmdDebugLightSnapshot {
    u8 header_00[0x20];
    EnbMat44 mats[4];
    EnbVec4f tail_vec;
} EnbVmdDebugLightSnapshot;

/* ==== Renamed/retyped globals from c1_globals_rename.json ==== */

typedef struct EnbVmdTexGroupRef {
    u8 reserved_00[0x18];
    u32 *group_id_ptr;
} EnbVmdTexGroupRef;

typedef struct EnbVmdQueuedTexEntry {
    u8 reserved_00[0x08];
    EnbGsTexDesc tex_desc;
    u8 reserved_40[0x10];
    char name[0x20];
    EnbVmdTexGroupRef *tex_group_ref;
} EnbVmdQueuedTexEntry;

typedef struct EnbVmdTexQueue {
    u32 reserved_00;
    s32 count;
} EnbVmdTexQueue;

typedef struct EnbVmdModelExtra {
    u32 sub_mode;
    const char *model_path;
} EnbVmdModelExtra;

typedef struct EnbVmdDynArray {
    void *data;
    s32 count;
    u8 owned;
    u8 pad[3];
} EnbVmdDynArray;

typedef struct EnbVmdTexEntry {
    const char *name;
    u32 reserved_04[3];
} EnbVmdTexEntry;

typedef struct EnbVmdHeaderExt {
    EnbVmdHeader base;
    const EnbVmdTexEntry *tex_entries;
} EnbVmdHeaderExt;


typedef struct EnbVmdMeshExt {
    EnbVmdMesh base;
    s32 prim_count;
    EnbVmdPrimNode *prim_head;
    u16 tri_count_48;
    u16 pad_4a;
    void *bounds_4c;
    u32 reserved_50[2];
    void *prim_list_58;
    u32 pad_5c;
} EnbVmdMeshExt;

typedef struct EnbVmdVifStreamDesc {
    u32 header_words[4];
    u32 uv_addr;
    u32 norm_addr;
    u32 color_addr;
    u32 weight_addr;
    u32 extra_addr;
    u32 skin_addr;
} EnbVmdVifStreamDesc;

typedef struct EnbHudBufVtable {
    void *reserved_00[3];
    void (*flush_hud)(void *self, EnbRenderContext *render_ctx);
} EnbHudBufVtable;

typedef struct EnbHudBufObj {
    const EnbHudBufVtable *vtable;
} EnbHudBufObj;

typedef struct EnbRect4i {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} EnbRect4i;

typedef struct EnbDrawChainHead {
    const void *link_vtable_a;
    u8 is_linked;
    u8 reserved_05[3];
    const void *link_vtable_b;
    void *tail_cursor;
    u32 node_count;
    u32 max_nodes;
    u8 reserved_18[0x14];
} EnbDrawChainHead;

typedef struct EnbDrawOrderNode {
    u32 reserved_00;
    void *payload;
    struct EnbDrawOrderNode *next;
    u32 reserved_0c;
    u32 priority;
} EnbDrawOrderNode;

typedef struct EnbDrawZOrderTable {
    const void *vtable;
    EnbDrawOrderNode *nodes;
    s32 node_capacity;
    u32 reserved_0c;
    EnbDrawOrderNode **bucket_heads;
    s32 bucket_head_capacity;
    u32 reserved_18;
    void *bucket_extra;
    s32 bucket_extra_capacity;
    u8 reserved_24[0x10];
    s32 *bucket_counts;
    s32 bucket_count_capacity;
    u32 reserved_3c;
    s32 node_count;
} EnbDrawZOrderTable;

typedef struct EnbDrawPacketBuffer {
    u64 *base_ptr;
    u64 *write_ptr;
    u64 *end_ptr;
    u32 reserved_0c;
    EnbOwnedMemBuf mem_buf;
} EnbDrawPacketBuffer;

typedef struct EnbScreenQuadPass {
    const void *vtable;
    s32 blend_alpha;
    u32 tint_word_08;
    u32 tint_word_0c;
    u32 tint_word_10;
} EnbScreenQuadPass;

typedef struct EnbScreenAlphaPass {
    const void *vtable;
    s32 alpha_value;
} EnbScreenAlphaPass;

typedef struct EnbScreenTintPass {
    const void *vtable;
    f32 tint_param;
} EnbScreenTintPass;

typedef struct EnbDrawCore {
    const void *vtable;
    EnbDrawChainHead chain_head;
    EnbDrawZOrderTable zorder;
    u8 reserved_74[0x28C];
    EnbDrawPacketBuffer main_packet_bufs[2];
    union {
        struct {
            u32 state_340;
            EnbScreenQuadPass quad_pass;
        };
        EnbOwnedMemBuf dtor_buf_340;
    };
    u32 flags_358;
    void *particle_mgr;
    u32 start_timer_ticks;
    EnbScreenAlphaPass alpha_pass;
    EnbScreenTintPass tint_pass;
    u8 tint_active_flag;
    u8 reserved_375[3];
    u32 frame_sync_state;
    void *vmd_mgr;
    u8 pal_video_flag;
    u8 reserved_381[3];
    EnbDrawPacketBuffer dma_packet_bufs[3];
    f32 aspect_ratio;
    s32 max_order_buckets;
    u8 is_active;
    u8 is_paused;
    u8 reserved_3ee[2];
} EnbDrawCore;

typedef struct EnbScreenTexDesc {
    u64 tex0;
    u64 clut_or_misc;
    s32 width;
    s32 height;
    EnbRect4i viewport_rect;
    union {
        u32 clear_rgba;
        f32 scale_x;
    };
    u32 reserved_2c;
    EnbVec4f origin_pos;
} EnbScreenTexDesc;

typedef struct EnbScreenImage {
    const void *vtable;
    s32 is_ready;
    s32 width;
    s32 height;
    u32 reserved_10;
    EnbOwnedMemBuf mem_buf;
} EnbScreenImage;

typedef struct EnbDrawDispEnv {
    u64 frame_reg;
    u64 frame_addr;
    u64 zbuf_reg;
    u64 zbuf_addr;
    u64 xyoffset_reg;
    u64 xyoffset_addr;
    u64 scissor_reg;
    u64 scissor_addr;
    u8 reserved_40[0xB0];
} EnbDrawDispEnv;

typedef struct EnbDrawDispEnvPair {
    u8 reserved_00[0x60];
    EnbDrawDispEnv field_even;
    EnbDrawDispEnv field_odd;
} EnbDrawDispEnvPair;

typedef struct EnbDrawCamera {
    f32 fov_rad;
    f32 aspect_scale;
    f32 fog_coeff;
    f32 viewport_cx;
    f32 viewport_cy;
    f32 view_scale;
    u8 reserved_18[8];
    EnbMat44 view_mat;
    EnbMat44 cam_mat;
} EnbDrawCamera;

typedef struct EnbDrawEnvSub {
    u32 reserved_00;
    f32 near_z;
    f32 far_z;
    s32 screen_width;
    s32 screen_height;
} EnbDrawEnvSub;

typedef struct EnbDrawEnvView {
    u32 reserved_00;
    EnbDrawEnvSub *sub_view;
} EnbDrawEnvView;

typedef struct EnbDrawTexBinding {
    u64 header_00;
    EnbGsTexDesc gs_tex;
} EnbDrawTexBinding;

typedef struct EnbDrawLightRig {
    EnbVec4f dirs[3];
    EnbMat44 colors;
} EnbDrawLightRig;

typedef struct EnbDrawViewport {
    EnbDrawCamera camera;
    EnbVec4f light_dirs[3];
    EnbVec4f light_colors[3];
    EnbVec4f ambient_color;
    EnbGifStreamCursor *gif_cursor;
    EnbDrawDispEnvPair *disp_env_pair;
    s32 active_field_idx;
    u8 reserved_11c[4];
    EnbMat44 work_mat_120;
    EnbMat44 work_mat_160;
    EnbMat44 work_mat_1a0;
    s32 gs_offset_x;
    s32 gs_offset_y;
    EnbRenderTarget *render_target;
    void *fog_state_ptr;
    u32 state_flags_1f0;
    u8 reserved_1f4[0x0C];
    EnbScreenTexDesc *tex_stack_top;
    u8 reserved_204[0x0C];
    EnbScreenTexDesc tex_stack[4];
    EnbMat44 view_mat;
    EnbMat44 view_proj_mat;
    u8 reserved_390[0x30];
    EnbMat44 world_screen_mat;
    EnbMat44 proj_mat;
    EnbMat44 screen_mat;
    u32 frame_counter_480;
    u32 reserved_484;
    u8 is_initialized;
    u8 reserved_489[7];
} EnbDrawViewport;

typedef struct EnbScreenFadeParams {
    u32 reserved_00;
    f32 alpha_cur;
    f32 alpha_step;
    u32 packed_rgba;
    u32 target_rgba;
} EnbScreenFadeParams;

typedef struct EnbScreenQuadColors {
    u32 colors[4];
} EnbScreenQuadColors;

typedef struct EnbScreenQuadUv {
    s32 u[4];
    s32 v[4];
} EnbScreenQuadUv;

typedef struct EnbDrawMemSlot12 {
    void *data;
    u32 capacity;
    u8 owned;
    u8 reserved_09[3];
} EnbDrawMemSlot12;

typedef struct EnbDrawViewportBase {
    const void *vtable;
    EnbDrawMemSlot12 slots[5];
} EnbDrawViewportBase;

typedef struct EnbDrawProjectionParams {
    f32 near_z;
    f32 far_z;
    f32 aspect_ratio;
    f32 scale_x;
    f32 scale_y;
    f32 center_x;
    f32 center_y;
} EnbDrawProjectionParams;


/* Super-Wave C Types (render.h) */

/* SwC c1 */
typedef union EnbSceneVmdSlot {
    const void *vtable;
    EnbVmdCtrlObject ctrl;
    EnbVmdDryRunObject dry;
} EnbSceneVmdSlot;

typedef struct EnbSceneLoaderBaseObj {
    union {
        const EnbSceneLoaderBaseVtable *base_vtable;
        const void *base_vtable_raw;
    };
    EnbOwnedMemBuf base_buf_08;
    EnbOwnedMemBuf base_buf_18;
    EnbOwnedMemBuf base_buf_28;
    EnbOwnedMemBuf base_buf_38;
    u32 loader_word_48;
    EnbSceneArchiveSlot sub_archive_4c;
    EnbSceneLoaderTableSub sub_table_7c;
    EnbSceneVmdSlot stream_slots[8];
} EnbSceneLoaderBaseObj;

typedef struct EnbMapEnvZOrderStub {
    const void *vtable;
    EnbArrayStorage ui_elem;
    EnbArrayStorage ui_node_a;
    EnbArrayStorage ui_node_b;
    EnbArrayStorage ui_ptr;
    EnbArrayStorage array_64;
} EnbMapEnvZOrderStub;

typedef struct EnbMapEnvSystemFull {
    const void *vtable;
    EnbDrawChainHead chain_head;
    EnbMapEnvZOrderStub zorder;
    u8 reserved_70[0x290];
    EnbDrawPacketBuffer main_packet_bufs[2];
    u32 state_340;
    EnbScreenQuadPass quad_pass;
    u32 flags_358;
    void *particle_mgr;
    u32 start_timer_ticks;
    EnbScreenAlphaPass alpha_pass;
    EnbScreenTintPass tint_pass;
    u8 tint_active_flag;
    u8 reserved_375[3];
    u32 frame_sync_state;
    void *vmd_mgr;
    u8 pal_video_flag;
    u8 reserved_381[3];
    EnbDrawPacketBuffer dma_packet_bufs[3];
} EnbMapEnvSystemFull;

typedef struct EnbDrawLinkHead {
    const void *vtable;
    u8 is_linked;
    u8 pad_05[3];
    const void *sub_vtable;
    void *tail_cursor;
} EnbDrawLinkHead;

/* SwC c3 */
typedef struct EnbDrawOrderPayloadVtable {
    u32 reserved_00[3];
    void (*flush)(void *self, void *render_ctx);
} EnbDrawOrderPayloadVtable;

typedef struct EnbDrawOrderPayload {
    const EnbDrawOrderPayloadVtable *vtable;
} EnbDrawOrderPayload;

typedef struct EnbDrawOrderNodeEx {
    const void *vtable;
    void *payload;
    struct EnbDrawOrderNodeEx *next;
    struct EnbDrawOrderNodeEx *sort_next;
    s32 priority;
} EnbDrawOrderNodeEx;

typedef struct EnbDrawZOrderContext {
    const void *vtable;
    EnbDrawMemSlot12 nodes_slot;
    EnbDrawMemSlot12 heads_slot;
    EnbDrawMemSlot12 tails_slot;
    EnbDrawMemSlot12 flags_slot;
    EnbDrawMemSlot12 counts_slot;
    s32 node_count;
    s32 bucket_count;
    s32 max_priority_plus2;
    s32 max_priority;
    f32 z_min;
    f32 z_max;
    f32 max_priority_f32;
    f32 z_range;
    EnbMat44 proj_mat;
} EnbDrawZOrderContext;

typedef struct EnbDrawTargetSub {
    const void *vtable;
    u32 state_04;
    u8 reserved_08[0x0C];
    EnbOwnedMemBuf mem_buf;
} EnbDrawTargetSub;


/* Super-Wave D Types (render.h) */

/* SwD c1 */
typedef struct EnbDrawZOrderVtable {
    u32 reserved_00[3];
    void (*flush)(void *self, void *viewport_raw);
} EnbDrawZOrderVtable;

typedef struct EnbGsDispEnvReg {
    u64 pmode;
    u64 smode2;
    u64 dispfb;
    u64 display;
    u64 bgcolor;
} EnbGsDispEnvReg;

typedef struct EnbGsDrawEnvReg {
    u64 frame_reg;
    u64 frame_addr;
    u64 zbuf_reg;
    u64 zbuf_addr;
    u64 xyoffset_reg;
    u64 xyoffset_addr;
    u64 scissor_reg;
    u64 scissor_addr;
    u8 reserved_40[0x60];
    u8 clear_rgba[16];
    u8 reserved_b0[0x40];
} EnbGsDrawEnvReg;

typedef struct EnbGsDrawEnvTailReg {
    u64 frame_reg;
    u64 frame_addr;
    u64 zbuf_reg;
    u64 zbuf_addr;
    u64 xyoffset_reg;
    u64 xyoffset_addr;
    u64 scissor_reg;
    u64 scissor_addr;
    u8 reserved_40[0x60];
    u8 clear_rgba[16];
    u8 reserved_b0[0x30];
} EnbGsDrawEnvTailReg;

typedef struct EnbGsDBuffReg {
    EnbGsDispEnvReg disp[2];
    u64 giftag[2];
    EnbGsDrawEnvReg draw0;
    EnbGsDrawEnvTailReg draw1;
} EnbGsDBuffReg;

typedef struct EnbDrawCoreView {
    const void *vtable;
    const void *chain_vtable_a;
    u8 chain_locked;
    u8 pad_09[3];
    const void *chain_vtable_b;
    void **chain_items;
    s32 chain_count;
    u8 reserved_18[0x18];
    const EnbDrawZOrderVtable *zorder_vtable;
    EnbDrawOrderNode *zorder_nodes;
    s32 zorder_capacity;
    u32 zorder_reserved_3c;
    EnbDrawOrderNode **zorder_bucket_heads;
    s32 zorder_head_cap;
    u32 zorder_reserved_48;
    void *zorder_extra;
    s32 zorder_extra_cap;
    u8 zorder_reserved_54[0x10];
    s32 *zorder_bucket_counts;
    s32 zorder_count_cap;
    u32 zorder_reserved_6c;
    s32 zorder_node_count;
    u8 reserved_74[0x5C];
    EnbGsDBuffReg dbuff;
    EnbDrawPacketBuffer main_packet_bufs[2];
    u32 active_buf_idx;
    const void *quad_vtable;
    f32 fade_alpha;
    f32 max_fade_alpha;
    u32 quad_word_0c;
    u32 quad_word_10;
    u32 active_field_idx;
    void *particle_mgr;
    u32 start_timer_ticks;
    EnbScreenAlphaPass alpha_pass;
    EnbScreenTintPass tint_pass;
    u8 tint_active_flag;
    u8 pad_375[3];
    EnbScreenImage *capture_img;
    void *vmd_mgr;
    u8 copy_mode_flag;
    u8 pad_381[3];
    EnbDrawPacketBuffer dma_packet_bufs[3];
    f32 aspect_ratio;
    s32 max_order_buckets;
    u8 prev_copy_mode_flag;
    u8 force_deflicker;
    u8 pad_3ee[2];
} EnbDrawCoreView;

/* SwD c3 */
/* Super-Wave D Cluster C3 Types (render.h) */

typedef struct EnbCoreEnvClutRoot {
    u8 reserved_00[0x64];
    const u8 *clut_base_table;
} EnbCoreEnvClutRoot;

typedef struct EnbBndNamedNode {
    const char *tag_name;
    u32 reserved_04;
    u32 reserved_08;
    const char *file_path;
    void *file_data;
    s32 file_size;
    struct EnbBndNode *next;
} EnbBndNamedNode;

typedef struct EnbModelDispatchVtable {
    void *reserved_00;
    void *reserved_04;
    s32 (*slot_08)(void *self, void *item_raw);
} EnbModelDispatchVtable;

typedef struct EnbModelDispatchStubObj {
    const EnbModelDispatchVtable *vtable;
} EnbModelDispatchStubObj;

typedef struct EnbModelFlag08StubObj {
    u32 reserved_00;
    u32 reserved_04;
    u8 flags_08;
    u8 pad_09[3];
} EnbModelFlag08StubObj;

typedef struct EnbDebugTextWriterStorage {
    u8 raw_bytes[0x30];
} EnbDebugTextWriterStorage;

typedef struct EnbGhostCamCtrl {
    const void *vtable;
    const void *sub_vtable_04;
    u32 reserved_08;
    void *type_id_0c;
    EnbSceneInstance *scene_obj;
    u32 ref_target_14;
    EnbSceneArchiveObj unused_18;
    f32 pitch;
    f32 yaw;
    f32 fov_scale;
    EnbGhostCamDrawSlot cam_draw_28;
    EnbRect4i screen_rect;
    u8 reserved_48[0xD90];
    EnbGhostCamView cam_view_dd8;
    const EnbGhostCamPreset *preset;
    void *type_ec8;
    void *type_ecc;
    s8 state_ed0;
    s8 state_ed1;
    u8 pad_ed2[2];
    EnbGhostCamFile cam_file;
    EnbGhostCamAxisSmoother axis_x_142c;
    EnbGhostCamAxisSmoother axis_y_1440;
    u8 reserved_1454[0x0C];
    EnbVec4f ray_hit_pos;
    u32 flags_1470;
} EnbGhostCamCtrl;

typedef struct EnbGhostCamRayQuery {
    const void *vtable;
    EnbSceneInstance *scene_obj;
    u8 reserved_08[0x08];
    EnbVec4f hit_origin;
    EnbVec4f hit_dir;
    u8 reserved_30[0x04];
    u8 hit_flag;
    u8 pad_35[0x0B];
    EnbVec4f vec_40;
    u32 hit_slot_id;
    EnbGhostActorNameVtable **hit_actor;
    u32 actor_override_word;
} EnbGhostCamRayQuery;

/* SwD c4 */
/* ---- Super-Wave D C4 Types (Render) ---- */
typedef struct EnbDrawRendererVtable {
    u32 reserved_00[2];
    void (*begin_frame)(void *self, void *viewport);
    u32 reserved_0c[3];
    u8 (*is_cam_mode)(void *self);
    u32 reserved_1c;
    void (*end_frame)(void *self, void *viewport);
} EnbDrawRendererVtable;

typedef struct EnbDrawRendererObj {
    const EnbDrawRendererVtable *vtable;
} EnbDrawRendererObj;

typedef struct EnbDrawRendererRawObj {
    const void *vtable;
} EnbDrawRendererRawObj;

typedef struct EnbDrawViewportFogState {
    u8 raw_bytes[0x24];
} EnbDrawViewportFogState;

typedef struct EnbDrawViewportView {
    EnbDrawCamera camera;
    EnbVec4f light_dirs[3];
    EnbVec4f light_colors[3];
    EnbVec4f ambient_color;
    EnbGifStreamCursor *gif_cursor;
    EnbDrawDispEnvPair *disp_env_pair;
    s32 active_field_idx;
    u8 reserved_11c[4];
    EnbMat44 work_mat_120;
    EnbMat44 work_mat_160;
    EnbMat44 work_mat_1a0;
    s32 gs_offset_x;
    s32 gs_offset_y;
    void *render_target_ptr;
    void *fog_state_ptr;
    u32 state_flags_1f0;
    u8 reserved_1f4[0x0C];
    EnbScreenTexDesc *tex_stack_top;
    u8 reserved_204[0x0C];
    EnbScreenTexDesc tex_stack[4];
    EnbMat44 view_mat;
    EnbMat44 view_proj_mat;
    EnbDrawViewportFogState fog_state_390;
    u8 reserved_3b4[0x0C];
    EnbMat44 world_screen_mat;
    EnbMat44 proj_mat;
    EnbMat44 screen_mat;
    void *tail_4e60_ptr;
    void *model_sys_240_ptr;
    u8 is_initialized;
    u8 reserved_489[7];
} EnbDrawViewportView;

typedef struct EnbGhostZOrderVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    void (*flush)(void *self, void *viewport);
} EnbGhostZOrderVtable;

typedef struct EnbGhostModelFlags {
    u8 reserved_00[2];
    u8 bucket_2_enabled;
    u8 bucket_3_enabled;
    u8 reserved_04[3];
    u8 bucket_7_enabled;
} EnbGhostModelFlags;

typedef struct EnbGhostZOrderMain {
    const EnbGhostZOrderVtable *vtable;
    u8 reserved_04[0x24];
    EnbGhostModelFlags *flags_28;
    u8 reserved_2c[8];
    struct EnbGhostTargetPoolHead *target_pool_34;
    u8 reserved_38[0x10];
    s32 order_val_48;
    u8 reserved_4c[0x14];
    EnbMat44 view_mat_60;
} EnbGhostZOrderMain;

typedef struct EnbGhostZOrderSubView {
    const EnbGhostZOrderVtable *vtable;
    u8 reserved_04[0x44];
    s32 order_val_48;
    u8 reserved_4c[0x14];
    EnbMat44 view_mat_60;
} EnbGhostZOrderSubView;

typedef struct EnbGhostModelLightSub {
    u8 reserved_00[4];
    u8 node_04[0x14];
} EnbGhostModelLightSub;

typedef struct EnbGhostModelLightSubC {
    u8 reserved_00[4];
    u8 node_04[0x0C];
} EnbGhostModelLightSubC;

typedef struct EnbGhostModelSub42B0View {
    const void *vtable_00;
    const void *vtable_04;
    u32 channel_param_a;
    u32 channel_param_b;
    EnbGhostModelLightSub sub_a;
    EnbGhostModelLightSub sub_b;
    u8 reserved_40[0x0C];
    EnbGhostModelLightSubC sub_c;
    u8 reserved_5c[0x14];
} EnbGhostModelSub42B0View;

typedef struct EnbGhostModelSysView {
    EnbDrawCamera cam;
    u8 cam_extra[0xF0];
    EnbGhostZOrderMain zorder_main;
    u8 zorder_aux[0x27F0];
    EnbGhostZOrderSubView sub_2a20;
    u8 tail_2ac0[0x17F0];
    EnbGhostModelSub42B0View sub_42b0;
} EnbGhostModelSysView;

typedef struct EnbGhostExtraLightRigView {
    union {
        EnbDrawLightRig light_rig;
        struct {
            u8 pad_00[0x30];
            EnbVec4f shadow_color_a;
            EnbVec4f shadow_color_b;
            EnbVec4f shadow_color_c;
            EnbVec4f fog_clear_color;
        };
    };
    void *zorder_render_node;
} EnbGhostExtraLightRigView;

typedef struct EnbGhostSceneView {
    const void *vtable;
    u8 pad_04[0x0C];
    EnbGhostModelSysView model_sys;
    union {
        EnbGhostTargetPoolHead target_pool_head;
        struct {
            u8 pad_4320[0x410];
            u8 env_sub_4730[0x400];
        };
    };
    u8 file_mgr_handle[0x14];
    EnbMapEnvLayerA env_layer_a;
    EnbSceneFogProfile fog_wrap;
    EnbMapEnvLayerB env_layer_b;
    void *map_parts_objs;
    s32 map_parts_count;
    void *map_objects;
    s32 map_object_count;
    EnbArrayStorage chara_layout_list;
    EnbArrayStorage monitor_layout_list;
    EnbSceneMsgSlotObj obj_group;
    u8 obj_group_tail[0x20];
    EnbGhostExtraLightRigView extra_light_rig;
    EnbArrayStorage chara_array;
    EnbArrayStorage monitor_cam_array;
    EnbSceneEmitterHandle emitter_handle;
    EnbPtrArrayCursor dispatch_cursor;
    EnbArrayStorage dispatch_storage;
    u8 pad_4d94[0x0C];
    EnbSceneFogCtrlView fog_ctrl;
    u8 draw_hook[0x10];
    u8 tail_sub[0x20];
    f32 step_elapsed;
    u8 pad_4e84[0x1C];
    void *debug_folder;
    u8 pad_4ea4[0x0C];
} EnbGhostSceneView;

typedef struct EnbWorldDrawOrderTarget {
    void *primary_flag;
    void *secondary_flag;
} EnbWorldDrawOrderTarget;


/* Super-Wave E Types (render.h) */

/* SwE c1 */
/* ---- Super-Wave E C1 Types (Render) ---- */
typedef struct EnbGhostCamRayQueryExt {
    const void *vtable;
    EnbSceneInstance *scene_obj;
    u8 reserved_08[0x08];
    EnbVec4f hit_origin;
    EnbVec4f hit_dir;
    f32 inv_dist;
    u8 hit_flag;
    u8 pad_35[0x0B];
    EnbVec4f vec_40;
    u32 hit_slot_id;
    void *hit_actor;
    void *actor_override;
} EnbGhostCamRayQueryExt;

typedef struct EnbMonitorPipTexSlot {
    EnbRect4i tex_rect;
    EnbVec2f uv_min;
    EnbVec2f uv_max;
} EnbMonitorPipTexSlot;

typedef struct EnbVec2i {
    s32 x;
    s32 y;
} EnbVec2i;

typedef struct EnbScreenLayoutEntry {
    u8 reserved_00[0x14];
    u32 layer_14;
} EnbScreenLayoutEntry;

typedef struct EnbGhostCamDrawSlotExt {
    const void *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[0x08];
} EnbGhostCamDrawSlotExt;

typedef struct EnbGhostCamCtrlExt {
    const void *vtable;
    const void *sub_vtable_04;
    u32 reserved_08;
    void *type_id_0c;
    EnbSceneInstance *scene_obj;
    EnbRefCountedTarget *ref_target_14;
    EnbSceneArchiveObj unused_18;
    u32 unused_1c;
    u32 unused_20;
    f32 unused_24_f;
    EnbGhostCamDrawSlotExt cam_draw_28;
    EnbRect4i screen_rect;
    u8 reserved_48[0xD90];
    EnbGhostCamView cam_view_dd8;
    const EnbGhostCamPresetExt *preset;
    void *type_ec8;
    void *type_ecc;
    s8 state_ed0;
    s8 state_ed1;
    u8 pad_ed2[2];
    EnbGhostCamFile cam_file;
    EnbGhostCamAxisSmoother axis_x_142c;
    EnbGhostCamAxisSmoother axis_y_1440;
    u8 reserved_1454[0x0C];
    EnbVec4f ray_hit_pos;
    u32 flags_1470;
} EnbGhostCamCtrlExt;

/* SwE c2 */
/* Super-Wave E Cluster C2: Print Overlay Slot & System Views */
typedef struct EnbPrintFontSlotView {
    EnbGsTexDesc tex_desc;
    EnbOwnedMemBuf tex_buf;
    EnbOwnedMemBuf font_data_buf;
    u8 draw_ctx_storage[0xD8];
} EnbPrintFontSlotView;

typedef struct EnbPrintSystemView {
    const void *vtable;
    f32 cursor_x;
    f32 cursor_y;
    u32 text_color_rgba;
    u32 reserved_10;
    u8 overlay_active;
    u8 overlay_dirty;
    u8 pad_16[2];
    EnbOwnedMemBuf shared_buf;
    u32 active_line_idx;
    u8 overlay_enabled;
    u8 pad_2d[3];
    EnbPrintFontSlotView slots[2];
    s32 active_font_idx;
    f32 font_scale;
    EnbDrawPacketBuffer lines[2];
} EnbPrintSystemView;

/* SwE c3 */
typedef struct EnbModelEmptyResSlot {
    const void *vtable;
    void *data;
    u8 owned;
    u8 pad_09[3];
} EnbModelEmptyResSlot;

typedef struct EnbGhostRenderSub78 {
    u8 reserved_00[0x20];
    u32 entry_count;
    u32 entries_addr;
    u32 entry_capacity;
    u8 owned;
    u8 pad_2d[3];
    const void *buf_vtable;
    void *buf_data;
    u32 buf_size;
    u8 buf_owned;
    u8 pad_3d[3];
} EnbGhostRenderSub78;

typedef struct EnbGhostRenderEffectSlot {
    u8 prefix_00[0x188];
    EnbVmdCtrlObject vmd_ctrl;
} EnbGhostRenderEffectSlot;

typedef struct EnbRenderMatrixTarget {
    u8 reserved_00[0x20];
    EnbMat44 *matrix_ptr;
} EnbRenderMatrixTarget;

typedef struct EnbRenderMatrixCtx {
    u32 reserved_00;
    EnbRenderMatrixTarget *target;
} EnbRenderMatrixCtx;

/* SwE c4 */
/* ---- Super-Wave E C4 Types (Render Screen Filter) ---- */
typedef struct EnbFilterRectF32 {
    f32 x0; /* +0x00 */
    f32 y0; /* +0x04 */
    f32 x1; /* +0x08 */
    f32 y1; /* +0x0C */
} EnbFilterRectF32;

typedef struct EnbDispatchListVtable {
    u32 reserved_00[4];
    void (*slot_10)(void *self, s32 ctx_a, s32 tag, void *arg3, void *unused_arg4);
} EnbDispatchListVtable;

typedef struct EnbDispatchListItem {
    const EnbDispatchListVtable *vtable;
} EnbDispatchListItem;

typedef struct EnbDispatchListObj {
    u32 reserved_00[2];
    EnbDispatchListItem **items;
    s32 count;
} EnbDispatchListObj;

typedef struct EnbScreenSlotTexInfo {
    u8 reserved_00[0x18]; /* +0x00 */
    u64 tex0_reg;         /* +0x18 */
    u64 tex1_reg;         /* +0x20 */
} EnbScreenSlotTexInfo;

typedef struct EnbScreenClearLayer {
    s32 offset_x_fixed;  /* +0x00 */
    s32 span_px;         /* +0x04 */
    s32 life_fixed;      /* +0x08 */
    s32 max_alpha_fixed; /* +0x0C */
    s32 alpha_vel_fixed; /* +0x10 */
    s32 alpha_fixed;     /* +0x14 */
    s32 vel_x_fixed;     /* +0x18 */
    u8 phase;            /* +0x1C */
    u8 pad_1d[3];        /* +0x1D */
} EnbScreenClearLayer;

typedef struct EnbScreenTexLayer {
    s32 offset_x_fixed;  /* +0x00 */
    s32 span_px;         /* +0x04 */
    s32 life_fixed;      /* +0x08 */
    s32 max_alpha_fixed; /* +0x0C */
    s32 alpha_vel_fixed; /* +0x10 */
    s32 alpha_fixed;     /* +0x14 */
    s32 vel_x_fixed;     /* +0x18 */
    u8 phase;            /* +0x1C */
    u8 pad_1d[3];        /* +0x1D */
    f32 uv_u;            /* +0x20 */
    f32 uv_v;            /* +0x24 */
} EnbScreenTexLayer;

typedef struct EnbScreenScanLayer {
    s32 y_start;          /* +0x00 */
    s32 height;           /* +0x04 */
    s32 intensity;        /* +0x08 */
    s32 rand_mode;        /* +0x0C */
    s32 timer;            /* +0x10 */
    s32 target_intensity; /* +0x14 */
    u8 phase;             /* +0x18 */
    u8 pad_19[3];         /* +0x19 */
} EnbScreenScanLayer;

typedef struct EnbScreenFilterConfig {
    s32 clear_layer_count;  /* +0x00 */
    s32 clear_spawn_chance; /* +0x04 */
    s32 clear_span_min;     /* +0x08 */
    s32 clear_span_max;     /* +0x0C */
    s32 clear_life_min;     /* +0x10 */
    s32 clear_life_max;     /* +0x14 */
    s32 clear_vel_x_min;    /* +0x18 */
    s32 clear_vel_x_max;    /* +0x1C */
    s32 clear_x_min;        /* +0x20 */
    s32 clear_x_max;        /* +0x24 */
    s32 clear_y_min;        /* +0x28 */
    s32 clear_y_max;        /* +0x2C */
    s32 clear_max_alpha;    /* +0x30 */
    s32 clear_hold_life;    /* +0x34 */
    u32 pad_38[2];          /* +0x38 */
    s32 tex_layer_count;    /* +0x40 */
    s32 tex_spawn_chance_a; /* +0x44 */
    s32 tex_spawn_chance_b; /* +0x48 */
    s32 tex_life_min;       /* +0x4C */
    s32 tex_life_max;       /* +0x50 */
    s32 tex_hold_life_min;  /* +0x54 */
    s32 tex_hold_life_max;  /* +0x58 */
    s32 tex_vel_x_min;      /* +0x5C */
    s32 tex_vel_x_max;      /* +0x60 */
    s32 tex_alpha_vel_min;  /* +0x64 */
    s32 tex_alpha_vel_max;  /* +0x68 */
    s32 tex_span_min;       /* +0x6C */
    s32 tex_span_max;       /* +0x70 */
    u32 pad_74[3];          /* +0x74 */
    u8 mono_flag;           /* +0x80 */
    u8 pad_81[7];           /* +0x81 */
    s32 clear_alpha_min;    /* +0x88 */
    s32 clear_alpha_max;    /* +0x8C */
    s32 scan_layer_count;   /* +0x90 */
    f32 scan_scale;         /* +0x94 */
    s32 scan_height_max;    /* +0x98 */
    s32 scan_decay_max;     /* +0x9C */
    u32 tail_words[12];     /* +0xA0 */
} EnbScreenFilterConfig;

typedef struct EnbFilterEnvView {
    u8 reserved_00[0x44];                       /* +0x00 */
    const s32 *sub_metrics_44;                  /* +0x44 */
    u8 reserved_48[0x9C];                       /* +0x48 */
    const EnbScreenFilterConfig *filter_cfg_e4; /* +0xE4 */
} EnbFilterEnvView;

typedef struct EnbScreenFilterState {
    const void *vtable_mi;              /* +0x000 */
    const void *vtable_draw;            /* +0x004 */
    u8 fade_mode;                       /* +0x008 */
    u8 pad_09[3];                       /* +0x009 */
    s32 active_flags;                   /* +0x00C */
    EnbRect4i draw_rect;                /* +0x010 */
    u64 clear_color_reg;                /* +0x020 */
    s32 clear_alpha;                    /* +0x028 */
    f32 reserved_2c;                    /* +0x02C */
    EnbScreenClearLayer clear_layers[24]; /* +0x030 */
    EnbScreenTexLayer tex_layers[32];   /* +0x330 */
    EnbScreenScanLayer scan_layers[5];  /* +0x830 */
    s32 env_params_a[4];                /* +0x8BC */
    EnbScreenFilterConfig config;       /* +0x8CC */
    void *noise_param_ptr;              /* +0x99C */
    f32 falloff_a[32];                  /* +0x9A0 */
    f32 falloff_b[25];                  /* +0xA20 */
    u8 pad_a84[0x124];                  /* +0xA84 */
    f32 scan_profile[65];               /* +0xBA8 */
    u8 reserved_cac[0x3C];              /* +0xCAC */
} EnbScreenFilterState;

typedef struct EnbNoiseTexVtable {
    u32 reserved_00[7];
    void (*slot_1C)(void *self, EnbDrawViewport *viewport);
} EnbNoiseTexVtable;

typedef struct EnbNoiseTexObj {
    const EnbNoiseTexVtable *vtable; /* +0x00 */
    u8 reserved_04[0x0C];            /* +0x04 */
    EnbRect4i tex_rect;              /* +0x10 */
} EnbNoiseTexObj;

typedef struct EnbScreenNoiseLayer {
    EnbNoiseTexObj *tex_obj; /* +0x00 */
    u32 prng_seed;           /* +0x04 */
    u8 mode;                 /* +0x08 */
    u8 pad_09[3];            /* +0x09 */
    s32 reserved_0c;         /* +0x0C */
    f32 alpha_scale;         /* +0x10 */
    s32 step_counter;        /* +0x14 */
    f32 fade_val;            /* +0x18 */
} EnbScreenNoiseLayer;


/* Super-Wave F Types (render.h) */

/* SwF c1 */
/* ---- Super-Wave F C1 Types (Render) ---- */
typedef struct EnbGhostDestructibleVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
} EnbGhostDestructibleVtable;

typedef struct EnbGhostDestructibleObj {
    const void *vtable;
} EnbGhostDestructibleObj;

typedef struct EnbGhostOwnedPtrHolder {
    EnbGhostDestructibleObj *obj;
} EnbGhostOwnedPtrHolder;

typedef struct EnbWorldStepTimer {
    const void *vtable;
    f32 elapsed;
    f32 max_duration;
} EnbWorldStepTimer;

typedef struct EnbGhostCamViewFilter {
    EnbScreenFilterState *filter_state;
    s32 active_flag;
    u8 phase;
    u8 pad_09[3];
    f32 max_weight;
    f32 cur_weight;
    f32 elapsed;
    f32 duration;
    EnbScreenFilterConfig config;
} EnbGhostCamViewFilter;

typedef struct EnbColorLerpState {
    const void *vtable;
    f32 elapsed;
    f32 duration;
    u32 cur_rgba;
    u32 target_rgba;
    f32 extra_val;
    u8 ease_mode;
    u8 pad_19[3];
} EnbColorLerpState;

typedef struct EnbValuePairLerpState {
    const void *vtable_mi;
    const void *vtable_draw;
    f32 remaining;
    f32 duration;
    s32 start_a;
    s32 start_b;
    s32 target_a;
    s32 target_b;
    s32 cur_a;
    s32 cur_b;
    u8 blur_enable_a;
    u8 blur_enable_b;
    u8 pad_2a[2];
} EnbValuePairLerpState;

typedef EnbValuePairLerpState EnbGhostBlurState;

typedef struct EnbScalarTimerState {
    const void *vtable;
    f32 elapsed;
    f32 duration;
} EnbScalarTimerState;

typedef struct EnbGhostFeedbackPass {
    const void *vtable;
    f32 elapsed;
    f32 duration;
    u8 reserved_0c[0x0C];
    u8 show_vram_flag;
    u8 pad_19[3];
    s32 alpha_override;
} EnbGhostFeedbackPass;

typedef struct EnbEnvTintTargetParams {
    f32 offset_x;
    f32 offset_y;
    s32 alpha_val;
    s32 unused_0c;
    s32 blend_mode;
    s32 flag_val;
} EnbEnvTintTargetParams;

typedef struct EnbVmdNearClipView {
    u32 header_word;
    f32 near_plane;
} EnbVmdNearClipView;

typedef struct EnbCoreEnvTintView {
    u32 header_00;
    const EnbVmdNearClipView *near_clip_view;
    u8 reserved_08[0x8C];
    const EnbEnvTintTargetParams *tint_params_0;
    u8 reserved_98[0xAC];
    const EnbEnvTintTargetParams *tint_params_1;
} EnbCoreEnvTintView;

typedef struct EnbGhostTintOverlayState {
    const void *vtable_mi;
    const void *vtable_draw;
    s32 enabled_flag;
    u8 env_mode;
    u8 pad_0d[0x43];
    f32 cur_wave_a;
    u32 reserved_54;
    s32 rand_seed_idx;
    s32 rand_range;
    u8 reserved_60[0x28];
    s32 env_copy[48];
    s32 step_count;
    f32 blur_f0;
    f32 blur_f1;
    s32 blend_alpha;
    f32 cur_wave_b;
    s32 tail_5c;
    f32 phase_accum;
    u32 tail_64;
} EnbGhostTintOverlayState;

typedef struct EnbGhostFlareState {
    const void *vtable;
    f32 elapsed;
    f32 duration;
    u32 cur_rgba;
    u32 target_rgba;
    f32 extra_val;
    u8 ease_mode;
    u8 pad_19[3];
    s32 tail_word;
} EnbGhostFlareState;

typedef struct EnbRenderPassFlareView {
    u8 reserved_00[0xE0];
    EnbVec3f view_origin;
    u32 pad_ec;
    EnbVec3f flare_pos;
    u32 pad_fc;
} EnbRenderPassFlareView;

typedef struct EnbStripOverlayDesc {
    u32 tex0_low;
    u32 tex_psm;
    s32 mode;
    u32 pad_0c;
    u64 test_reg;
    u64 tex1_reg;
    u64 tex0_reg;
    u64 alpha_reg;
    u64 frame_reg;
    u8 mono_flag;
    u8 pad_39[3];
    u32 color_word;
    u64 color_reg;
    EnbRect4i tex_rect;
    EnbRect4i uv_rect;
    EnbRect4i dst_rect;
    s32 z_val;
} EnbStripOverlayDesc;

typedef struct EnbTaskCounterNode {
    const void *vtable;
    char name[16];
} EnbTaskCounterNode;

typedef struct EnbVmdPrimBox {
    s16 origin_xyz[3];
    u16 pad_06;
    s16 min_xyz[3];
    s16 max_xyz[3];
} EnbVmdPrimBox;

typedef struct EnbVmdPrimScaleHeader {
    u8 reserved_00[0x20];
    f32 prim_scale;
} EnbVmdPrimScaleHeader;

typedef struct EnbVmdBoundsHeaderRef {
    const EnbVmdPrimScaleHeader *scale_hdr;
} EnbVmdBoundsHeaderRef;

typedef struct EnbRenderContextClipView {
    u8 reserved_00[0x60];
    EnbMat44 proj_matrix;
    u8 reserved_a0[0x148];
    EnbRenderTarget *target;
    u8 reserved_1ec[0x14];
    EnbScreenTexDesc *tex_top;
    u8 reserved_204[0x10C];
    EnbMat44 screen_clip_mat;
} EnbRenderContextClipView;

typedef struct EnbVmdPassEnvFloatView {
    u8 reserved_00[0x180];
    f32 scale_180;
} EnbVmdPassEnvFloatView;

typedef union EnbMutBytePtrView {
    const void *ro_ptr;
    void *rw_void;
    u8 *rw_u8;
    f32 *rw_f32;
} EnbMutBytePtrView;

/* SwF c3 */
/* ---- Super-Wave F C3 Types (Render / Shadow & Ghost FX) ---- */
#ifndef ENB_GS_NEUTRAL_RGB
#define ENB_GS_NEUTRAL_RGB 0x00808080U
#endif
#ifndef ENB_GS_ALPHA_OPAQUE
#define ENB_GS_ALPHA_OPAQUE 0x80U
#endif

typedef struct EnbShadowLightSlot {
    const void *vtable;                    /* +0x00 */
    f32 dist;                              /* +0x04 */
    u32 flags_08;                          /* +0x08 */
    u32 flags_0c;                          /* +0x0C */
    EnbVec4f dir_vec;                      /* +0x10 */
    EnbVec4f diffuse_color;                /* +0x20 */
    EnbVec4f specular_color;               /* +0x30 */
    EnbGhostTargetNode *target_node;       /* +0x40 */
    u32 reserved_44[3];                    /* +0x44 */
} EnbShadowLightSlot;

struct EnbGhostRenderNode;

typedef struct EnbGhostPassAdapter {
    const void *vtable;                    /* +0x00 */
    struct EnbGhostRenderNode *owner_04;   /* +0x04 */
    const void *sub_vtable;                /* +0x08 */
    u32 reserved_0c;                       /* +0x0C */
} EnbGhostPassAdapter;

typedef struct EnbGhostRenderPassVtable {
    u32 reserved_00[4];                    /* +0x00 */
    void (*fn_10)(void *self);             /* +0x10 */
    void (*fn_14)(void *self, void *arg);  /* +0x14 */
} EnbGhostRenderPassVtable;

typedef struct EnbGhostRenderSubVtable {
    u32 reserved_00[3];
    void (*on_draw_overlay)(void *self, void *render_ctx); /* +0x0C */
    void (*on_clear_vram)(void *self, void *render_ctx, void *arg); /* +0x10 */
} EnbGhostRenderSubVtable;

typedef struct EnbGhostRenderPassModel {
    u8 reserved_000[0xB8];                 /* +0x000 */
    const void *vmd_data_b8;               /* +0x0B8 */
    u8 reserved_0bc[0x8B4];                /* +0x0BC */
    u8 sub_mesh_a[0x188];                  /* +0x970 */
    u8 tex_slot_af8[0x110];                /* +0xAF8 */
    u8 sub_mesh_b[0x188];                  /* +0xC08 */
    u8 tex_slot_d90[0x100];                /* +0xD90 */
} EnbGhostRenderPassModel;

typedef struct EnbGhostRenderNode {
    const EnbGhostRenderPassVtable *vtable;    /* +0x000 */
    u8 reserved_004[0x0C];                     /* +0x004 */
    const EnbGhostRenderSubVtable *sub_vtable; /* +0x010 */
    s32 sub14_head;                            /* +0x014 */
    u8 reserved_018[0x0C];                     /* +0x018 */
    s32 sub_slot_a_24;                         /* +0x024 */
    s32 sub_slot_b_28;                         /* +0x028 */
    u8 reserved_02c[0x0C];                     /* +0x02C */
    f32 sub_scale_38;                          /* +0x038 */
    u8 reserved_03c[0x8C];                     /* +0x03C */
    u8 alt_env_flag_c8;                        /* +0x0C8 */
    u8 reserved_0c9[0x267];                    /* +0x0C9 */
    EnbGhostRenderPassModel *model_ptr_330;    /* +0x330 */
    s32 pass_state_a;                          /* +0x334 */
    s32 pass_state_b;                          /* +0x338 */
    f32 param_f_33c;                           /* +0x33C */
    f32 param_f_340;                           /* +0x340 */
    f32 param_f_344;                           /* +0x344 */
    f32 param_f_348;                           /* +0x348 */
    f32 param_f_34c;                           /* +0x34C */
    EnbRect4i tex_rect_350;                    /* +0x350 */
    EnbRect4i disp_rect_360;                   /* +0x360 */
    s32 tex_z_370;                             /* +0x370 */
    u8 sub_pass_374[0x5C];                     /* +0x374 */
    s32 span_3d0;                              /* +0x3D0 */
    f32 span_base_3d4;                         /* +0x3D4 */
    s32 span_3d8;                              /* +0x3D8 */
    s32 span_3dc;                              /* +0x3DC */
    s32 span_count_a_3e0;                      /* +0x3E0 */
    s32 span_count_b_3e4;                      /* +0x3E4 */
    f32 span_alpha_scale_3e8;                  /* +0x3E8 */
    f32 span_step_3ec;                         /* +0x3EC */
    u8 reserved_3f0[0x20];                     /* +0x3F0 */
    EnbVec4f color_410;                        /* +0x410 */
    u8 reserved_420[0x44];                     /* +0x420 */
    f32 scale_464;                             /* +0x464 */
    const EnbMat44 *world_mat_468;             /* +0x468 */
    void *fog_state_46c;                       /* +0x46C */
} EnbGhostRenderNode;

typedef struct EnbGhostBoneArray {
    u8 reserved_00[0x24];                 /* +0x00 */
    s32 bone_count;                        /* +0x24 */
    EnbMat44 *mats;                        /* +0x28 */
} EnbGhostBoneArray;

typedef struct EnbGhostViewportSub480 {
    u8 reserved_00[0x30];                 /* +0x00 */
    const EnbMat44 *base_mat_30;           /* +0x30 */
} EnbGhostViewportSub480;

typedef struct EnbGhostPacketSub {
    u8 raw_bytes[0x170];                   /* +0x000..+0x16F */
} EnbGhostPacketSub;

typedef struct EnbGhostQuadBlitCmd {
    s32 tex_w_or_page;                     /* +0x00 */
    s32 tex_h_or_psm;                      /* +0x04 */
    s32 mode_08;                           /* +0x08 */
    s32 pad_0c;                            /* +0x0C */
    u64 tex0_10;                           /* +0x10 */
    u64 reg_60_18;                         /* +0x18 */
    u64 test_reg_20;                       /* +0x20 */
    u64 alpha_reg_28;                      /* +0x28 */
    u64 reserved_30;                       /* +0x30 */
    u8 mono_flag;                          /* +0x38 */
    u8 pad_39[3];                          /* +0x39 */
    u32 rgba_3c;                           /* +0x3C */
    s32 z_40;                              /* +0x40 */
    EnbPoint2i v0_pos_44;                  /* +0x44 */
    EnbPoint2i v1_pos_4c;                  /* +0x4C */
    EnbPoint2i uv0_54;                     /* +0x54 */
    EnbPoint2i uv1_5c;                     /* +0x5C */
    EnbPoint2i clip0_64;                   /* +0x64 */
    EnbPoint2i clip1_6c;                   /* +0x6C */
} EnbGhostQuadBlitCmd;

#define ENB_GS_NEUTRAL_RGB         0x00808080U
#define ENB_GS_ALPHA_SHIFT         24U
#define ENB_GS_RGBA_NEUTRAL(a)     (ENB_GS_NEUTRAL_RGB | (((u32)(a) & 0xFFU) << ENB_GS_ALPHA_SHIFT))
#define ENB_TIMER_FADE_WHITE       (0x00FFFFFFU | (0x80U << 24U))

typedef struct EnbGhostVmdPresetKey {
    f32 scale_a;                           /* +0x00 */
    f32 scale_b;                           /* +0x04 */
    f32 scale_c;                           /* +0x08 */
    s32 tag_word;                          /* +0x0C */
    s32 int_a;                             /* +0x10 */
    s32 int_b;                             /* +0x14 */
    f32 scale_d;                           /* +0x18 */
    f32 scale_e;                           /* +0x1C */
} EnbGhostVmdPresetKey;

typedef struct EnbGhostVmdVecKey {
    f32 x;                                 /* +0x00 */
    f32 y;                                 /* +0x04 */
    f32 z;                                 /* +0x08 */
    s32 tag;                               /* +0x0C */
} EnbGhostVmdVecKey;

typedef struct EnbGhostEnvMetrics134 {
    f32 dur_default_00;                    /* +0x00 */
    f32 phase5_dur_04;                     /* +0x04 */
    u8 reserved_08[0x04];                  /* +0x08 */
    f32 init_val_0c;                       /* +0x0C */
    f32 thr_a_0c;                          /* +0x10 */
    f32 thr_b_14;                          /* +0x14 */
    f32 thr_c_18;                          /* +0x18 */
    u8 reserved_1c[0x04];                  /* +0x1C */
    s32 k0_int_b_20;                       /* +0x20 */
    s32 k0_int_a_24;                       /* +0x24 */
    f32 k0_scale_e_28;                     /* +0x28 */
    f32 k0_scale_b_2c;                     /* +0x2C */
    f32 k0_scale_d_30;                     /* +0x30 */
    s32 k1_int_b_34;                       /* +0x34 */
    s32 k1_int_a_38;                       /* +0x38 */
    f32 k1_scale_e_3c;                     /* +0x3C */
    f32 k1_scale_b_40;                     /* +0x40 */
    f32 k1_scale_d_44;                     /* +0x44 */
    s32 k2_int_b_48;                       /* +0x48 */
    s32 k2_int_a_4c;                       /* +0x4C */
    f32 k2_scale_e_50;                     /* +0x50 */
    f32 k2_scale_b_54;                     /* +0x54 */
    f32 k2_scale_d_58;                     /* +0x58 */
    f32 pass_scale_5c;                     /* +0x5C */
    u8 reserved_60[0x08];                  /* +0x60 */
    f32 pass_blend_68;                     /* +0x68 */
    u8 reserved_6c[0x0C];                  /* +0x6C */
    f32 gate_a_78;                         /* +0x78 */
    f32 gate_b_7c;                         /* +0x7C */
    f32 gate_c_80;                         /* +0x80 */
    f32 gate_d_84;                         /* +0x84 */
    f32 gate_rate_88;                      /* +0x88 */
} EnbGhostEnvMetrics134;

typedef struct EnbGhostEnvFilterCfg {
    u8 reserved_00[0x18];                  /* +0x00 */
    EnbGhostVmdVecKey key_18;              /* +0x18 */
    EnbGhostVmdVecKey key_28;              /* +0x28 */
    u8 reserved_38[0x20];                  /* +0x38 */
    f32 tint_r_58;                         /* +0x58 */
    f32 tint_g_5c;                         /* +0x5C */
    f32 tint_b_60;                         /* +0x60 */
    f32 light_y_64;                        /* +0x64 */
    f32 light_z_68;                        /* +0x68 */
    f32 mode3_val_6c;                      /* +0x6C */
    f32 mode2_val_70;                      /* +0x70 */
    EnbVec4f init_color_74;                /* +0x74 */
    u8 reserved_84[0x28];                  /* +0x84 */
    f32 mode4_val_ac;                      /* +0xAC */
    f32 mode5_val_b0;                      /* +0xB0 */
} EnbGhostEnvFilterCfg;

typedef struct EnbGhostEnvView {
    u8 reserved_00[0x94];                  /* +0x00 */
    const EnbGhostEnvFilterCfg *filter_cfg_94; /* +0x94 */
    u8 reserved_98[0x9C];                  /* +0x98 */
    const EnbGhostEnvMetrics134 *metrics_134;  /* +0x134 */
    u8 reserved_138[0x0C];                 /* +0x138 */
    const EnbGhostEnvFilterCfg *alt_filter_cfg_144; /* +0x144 */
} EnbGhostEnvView;

typedef struct EnbGhostVmdEnvelope {
    u8 reserved_00[0x08];                  /* +0x00 */
    s32 preset_id;                         /* +0x08 */
    u8 reserved_0c[0x44];                  /* +0x0C */
    EnbGhostVmdPresetKey out_key;          /* +0x50 */
    f32 time_70;                           /* +0x70 */
    f32 init_val_74;                       /* +0x74 */
    f32 time_78;                           /* +0x78 */
    u8 state_7c;                           /* +0x7C */
    u8 pad_7d[3];                          /* +0x7D */
} EnbGhostVmdEnvelope;

typedef struct EnbGhostVmdInterp {
    u8 mode_00;                            /* +0x00 */
    u8 pad_01[3];                          /* +0x01 */
    s32 phase_flag_04;                     /* +0x04 */
    f32 cur_val_08;                        /* +0x08 */
    f32 a_start_0c;                        /* +0x0C */
    f32 a_end_10;                          /* +0x10 */
    f32 cur_val_14;                        /* +0x14 */
    f32 b_start_18;                        /* +0x18 */
    f32 b_end_1c;                          /* +0x1C */
    f32 interp_t_20;                       /* +0x20 */
    f32 interp_dur_24;                     /* +0x24 */
    EnbGhostVmdVecKey keys[6];             /* +0x28 */
    s32 toggle_idx_88;                     /* +0x88 */
} EnbGhostVmdInterp;

/* SwF c4 */
/* ---- Super-Wave F C4 Types (Particle System & Passes) ---- */
struct EnbDebugPanelView;

typedef struct EnbHitZOrderOwner {
    u8 reserved_00[0x08];       /* +0x00 */
    EnbDrawZOrderTable zorder_main; /* +0x08 */
    EnbDrawZOrderTable zorder_alt;  /* secondary zorder table */
} EnbHitZOrderOwner;

typedef union EnbConstPtrConv {
    const void *ro;
    void *rw;
} EnbConstPtrConv;

typedef struct EnbParticleEnvView {
    u8 reserved_00[0xD4]; /* +0x00 */
    const f32 *proj_ptr;  /* +0xD4 */
} EnbParticleEnvView;

typedef struct EnbParticleWorkSlot {
    union {
        struct {
            u32 base_addr;
            u32 write_addr;
            u32 end_addr;
            u32 active_flag;
        };
        struct {
            u64 *base_ptr;
            u64 *write_ptr;
            u64 *end_ptr;
            u32 state_flag;
        };
    };
} EnbParticleWorkSlot;

typedef struct EnbParticleDmaPair {
    u64 *base_ptr;  /* +0x00 */
    u64 *write_ptr; /* +0x04 */
    u64 *end_ptr;   /* +0x08 */
    u32 state_flag; /* +0x0C */
} EnbParticleDmaPair;

typedef struct EnbParticleBlockDesc {
    void *slot_a;                        /* +0x00 */
    void *slot_b;                        /* +0x04 */
    struct EnbParticleBlockDesc *block_base; /* +0x08 */
    struct EnbParticleBlockDesc *next_block; /* +0x0C */
    struct EnbParticleBlockDesc *prev_block; /* +0x10 */
    u32 reserved_14;                     /* +0x14 */
    u8 sub_flags[0x0C];                  /* +0x18 */
    u32 reserved_24;                     /* +0x24 */
    u32 active_count;                    /* +0x28 */
} EnbParticleBlockDesc;

typedef struct EnbParticleSlotA {
    u32 active_flag;                  /* +0x00 */
    u32 timer_word;                   /* +0x04 */
    u32 slot_param;                   /* +0x08 */
    EnbParticleBlockDesc *owner_block;/* +0x0C */
} EnbParticleSlotA;

typedef struct EnbParticleSlotB {
    EnbVec4f vec_00; /* +0x00 */
    EnbVec4f vec_10; /* +0x10 */
} EnbParticleSlotB;

typedef struct EnbParticleDefaultParams {
    EnbVec4f vec_00; /* +0x00 */
    EnbVec4f vec_10; /* +0x10 */
    EnbVec4f vec_20; /* +0x20 */
    s32 col_r;       /* +0x30 */
    s32 col_g;       /* +0x34 */
    s32 col_b;       /* +0x38 */
    s32 col_a;       /* +0x3C */
    s32 life;        /* +0x40 */
    s32 param_44;    /* +0x44 */
    s32 param_48;    /* +0x48 */
    s32 param_4c;    /* +0x4C */
    s32 param_50;    /* +0x50 */
    f32 scale;       /* +0x54 */
} EnbParticleDefaultParams;

typedef struct EnbParticlePassVtable {
    u32 reserved_00[2];                                    /* +0x00 */
    void (*slot_08)(void *pass);                           /* +0x08 */
    u32 reserved_0c[5];                                    /* +0x0C */
    void (*slot_20)(void *pass, struct EnbDebugPanelView *parent);/* +0x20 */
} EnbParticlePassVtable;

typedef struct EnbParticlePassHeader {
    const EnbParticlePassVtable *vtable; /* +0x00 */
    u32 reserved_04[2];                  /* +0x04 */
    s32 slot_id;                         /* +0x0C */
} EnbParticlePassHeader;

typedef struct EnbParticleQuadPass {
    const EnbParticlePassVtable *vtable; /* +0x00 */
    f32 lod_dist;                        /* +0x04 */
    u32 reserved_08;                     /* +0x08 */
    s32 slot_id;                         /* +0x0C */
    s32 param_10;                        /* +0x10 */
    f32 param_14;                        /* +0x14 */
    f32 param_18;                        /* +0x18 */
    s32 param_1c;                        /* +0x1C */
    s32 param_20;                        /* +0x20 */
    s32 param_24;                        /* +0x24 */
    s32 param_28;                        /* +0x28 */
} EnbParticleQuadPass;

typedef struct EnbParticleSpritePass {
    const EnbParticlePassVtable *vtable; /* +0x00 */
    u32 reserved_04[2];                  /* +0x04 */
    s32 slot_id;                         /* +0x0C */
} EnbParticleSpritePass;

typedef struct EnbParticleBeamPass {
    const EnbParticlePassVtable *vtable; /* +0x00 */
    u32 reserved_04[2];                  /* +0x04 */
    s32 slot_id;                         /* +0x0C */
    f32 scale_10;                        /* +0x10 */
} EnbParticleBeamPass;

typedef struct EnbParticleMgr {
    const void *vtable;              /* +0x000 */
    EnbDrawPacketBuffer packet_bufs[2]; /* +0x004 */
    u32 active_buf_idx;              /* +0x044 */
    u8 state_48[0x0C];               /* +0x048 */
    u32 reserved_54;                 /* +0x054 */
    EnbParticleWorkSlot nodes_a[40]; /* +0x058 */
    u32 reserved_2d8;                /* +0x2D8 */
    EnbParticleWorkSlot nodes_b[4];  /* +0x2DC */
    u32 active_count_31c;            /* +0x31C */
    void *scratch_buf_a;             /* +0x320 */
    void *scratch_buf_b;             /* +0x324 */
    EnbParticleDmaPair *dma_pairs;   /* +0x328 */
    u32 active_dma_idx;              /* +0x32C */
    EnbOwnedMemBuf pool_buf_a;       /* +0x330 */
    EnbOwnedMemBuf pool_buf_b;       /* +0x340 */
    u8 *pool_mem_a;                  /* +0x350 */
    u8 *pool_mem_b;                  /* +0x354 */
    u32 reserved_358;                /* +0x358 */
    u8 rendered_flag;                /* +0x35C */
    u8 pad_35d[3];                   /* +0x35D */
    u32 active_slots[40];            /* +0x360 */
    EnbParticlePassHeader *passes[3];/* +0x400 */
    u8 debug_wireframe;              /* +0x40C */
    u8 debug_enabled;                /* +0x40D */
    u8 channel_enabled[40];          /* +0x40E */
    u8 pad_436[2];                   /* +0x436 */
} EnbParticleMgr;

typedef struct EnbParticleEmitterParams {
    u8 reserved_00[0x28]; /* +0x00 */
    f32 time_start;       /* +0x28 */
    f32 time_end;         /* +0x2C */
} EnbParticleEmitterParams;

typedef struct EnbParticleEmitterDesc {
    u8 reserved_00[0x30];             /* +0x00 */
    EnbParticleEmitterParams *params; /* +0x30 */
} EnbParticleEmitterDesc;

typedef struct EnbParticleSlotMetrics {
    u8 reserved_00[0x2C]; /* +0x00 */
    f32 scale_2c;         /* +0x2C */
} EnbParticleSlotMetrics;

typedef struct EnbParticleSlotOwner {
    u8 reserved_00[0x30];         /* +0x00 */
    EnbParticleSlotMetrics *metrics; /* +0x30 */
} EnbParticleSlotOwner;

typedef struct EnbParticleEmitter {
    u8 reserved_00[0x10];               /* +0x00 */
    EnbVec4f vec_10;                    /* +0x10 */
    EnbVec4f vec_20;                    /* +0x20 */
    u8 reserved_30[0x10];               /* +0x30 */
    EnbVec4f vec_40;                    /* +0x40 */
    u32 flag_3c_clear;                  /* +0x50 */
    u8 reserved_54[0x08];               /* +0x54 */
    u32 emit_param;                     /* +0x5C */
    u8 reserved_60[0x1C];               /* +0x60 */
    u32 emit_counter;                   /* +0x7C */
    EnbParticleBlockDesc *block;        /* +0x80 */
    u32 reserved_84;                    /* +0x84 */
    s32 active_count_88;                /* +0x88 */
    s32 active_count_8c;                /* +0x8C */
    u8 reserved_90[0x02];               /* +0x90 */
    u8 dirty_flag_a;                    /* +0x92 */
    u8 dirty_flag_b;                    /* +0x93 */
    u8 reserved_94[0x0C];               /* +0x94 */
    u32 step_dt_bits;                   /* +0xA0 */
    EnbDrawPacketBuffer packet_bufs[2]; /* +0xA4 */
    u32 active_buf_idx;                 /* +0xE4 */
    u8 reserved_e8[0x30];               /* +0xE8 */
    EnbParticleSlotOwner **slot_table;  /* +0x118 */
    s32 slot_idx;                       /* +0x11C */
} EnbParticleEmitter;

typedef struct EnbParticleChunk {
    EnbParticleSlotA *data_a;             /* +0x00 */
    EnbParticleSlotB *data_b;             /* +0x04 */
    u32 cap_08;                           /* +0x08 */
    struct EnbParticleChunk *next;        /* +0x0C */
    EnbVec4f vec_10;                      /* +0x10 */
    u32 phase_20;                         /* +0x20 */
    u32 count;                            /* +0x24 */
    u8 bit_idx;                           /* +0x28 */
    u8 pad_29[3];                         /* +0x29 */
    EnbParticleEmitterDesc *emitter_desc; /* +0x2C */
} EnbParticleChunk;

typedef struct EnbParticleBatchHeader {
    u32 total_count;        /* +0x00 */
    u32 reserved_04[3];     /* +0x04 */
    EnbParticleChunk *head; /* +0x10 */
} EnbParticleBatchHeader;

typedef struct EnbParticleTexHeaderArg {
    s32 slot_id;          /* +0x00 */
    u8 reserved_04[0x0C]; /* +0x04 */
    EnbVec3f pos;         /* +0x10 */
} EnbParticleTexHeaderArg;

#endif /* TYPES_RENDER_H */
