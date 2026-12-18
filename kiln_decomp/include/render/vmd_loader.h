#ifndef RENDER_VMD_LOADER_H
#define RENDER_VMD_LOADER_H

/* VMD model header relocation, bind-pose matrix construction, and magic validation. */

#include "common.h"
#include "types/all_types.h"

#define ENB_VMD_MAGIC_V1 0x10000711U
#define ENB_VMD_MAGIC_V2 0x10000818U
#define ENB_VMD_MAGIC_V3 0x10000819U
#define ENB_VMD_ASSERT_LINE 0x0D

typedef struct EnbVmdModelRef {
    void *header;
    f32 inv_scale;
    u8 warn_flag;
    u8 pad_09[3];
} EnbVmdModelRef;

typedef struct EnbVmdRawExtraSlot {
    void *data_ptr;
    u32 reserved_04[3];
} EnbVmdRawExtraSlot;

typedef struct EnbVmdRawTexEntry {
    u8 reserved_00[0x38];
    void *sub_data_a;
    void *sub_data_b;
} EnbVmdRawTexEntry;

typedef struct EnbVmdRawBoneSlot {
    u8 reserved_00[0x20];
    void *tex_name_ptr;
    void *sub_data_ptr;
    u32 reserved_28;
    const f32 *blend_params;
    u32 reserved_30[3];
    s32 *shader_id_ptr;
} EnbVmdRawBoneSlot;

typedef struct EnbVmdRawPrimSub {
    u16 reserved_00;
    u16 reserved_02;
    u16 reserved_04;
    u16 flags_06;
} EnbVmdRawPrimSub;

typedef struct EnbVmdRawPrimNode {
    u8 reserved_00[3];
    u8 sub_count;
    void *bounds_ptr;
    struct EnbVmdRawPrimNode *next;
    EnbVmdRawPrimSub *sub_items;
    void *uv_data;
    void *norm_data;
    void *color_data;
    void *weight_data;
    void *extra_data;
    void *skin_data;
    void *run_next;
    void *tex_desc;
} EnbVmdRawPrimNode;

typedef struct EnbVmdRawMeshNode {
    void *bounds_ptr;
    void *prim_head;
    struct EnbVmdRawMeshNode *child_08;
    struct EnbVmdRawMeshNode *child_0c;
} EnbVmdRawMeshNode;

typedef struct EnbVmdRawMatNode {
    EnbVec4f pos;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    f32 reserved_1c;
    EnbVec4f scale;
    u32 reserved_30;
    s16 parent_idx;
    u16 reserved_36;
    u32 reserved_38;
    void *bounds_3c;
    s32 prim_count;
    EnbVmdRawPrimNode *prim_head;
    u32 reserved_48;
    void *bounds_4c;
    const char *name;
    u32 reserved_54;
    EnbVmdRawMeshNode *mesh_tree;
    void *param;
} EnbVmdRawMatNode;

typedef struct EnbVmdRawFileHeader {
    u32 magic;
    char *model_name;
    u32 reserved_08;
    s16 bone_count;
    s16 reserved_0e;
    s16 material_count;
    s16 reserved_12;
    EnbVmdRawBoneSlot *bones;
    void *bone_names;
    EnbVmdRawMatNode *materials;
    f32 unit_scale;
    u32 reserved_24;
    EnbVmdRawTexEntry *tex_entries;
    s16 tex_entry_count;
    s16 extra_count;
    void *mesh_meta;
    u32 reserved_34;
    void *meshes;
    EnbVmdRawExtraSlot *extra_slots;
} EnbVmdRawFileHeader;

f32 EnbVmd_GetMeshDepthOffset(const void *vmd_data, s16 bone_idx);
void EnbVmd_ScalePackedVec3i(const void *vmd_data, EnbVec3f *out_vec, const s16 *packed_vec);
void EnbVmd_BuildBoneMatrix(void *out_mat, const void *bone_data, const EnbMat44 *ident);
void EnbModelRef_UpdateBindMatrices(void *slot_raw, EnbMat44 *mats, s32 count, void *param);
s32 EnbModelRef_Load(void *slot_raw, void *res_data);
s32 EnbVmd_RelocateMeshNode(void *slot_raw, const void *base_ptr, void *node_raw);
void *EnbVmd_RelocateOffsetA(void **field_ptr, const void *base_ptr);
void *EnbVmd_RelocateOffsetB(void **field_ptr, const void *base_ptr);
void *EnbVmd_RelocateOffsetC(void **field_ptr, const void *base_ptr);
u8 EnbVmd_RelocateHeader(void *slot_raw, void *vmd_data);
u8 EnbVmd_IsValidModelMagic(const void *vmd_data);

#endif /* RENDER_VMD_LOADER_H */
