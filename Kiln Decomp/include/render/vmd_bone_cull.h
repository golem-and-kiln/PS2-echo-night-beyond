#ifndef ENB_RENDER_VMD_BONE_CULL_H
#define ENB_RENDER_VMD_BONE_CULL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostVmdMeshEntry {
    u8 reserved_00[0x4C];                /* +0x00 */
    const EnbVmdPrimBox *bounds_box;     /* +0x4C */
    u8 reserved_50[0x10];                /* +0x50 */
} EnbGhostVmdMeshEntry;

typedef struct EnbGhostVmdHeaderView {
    u8 reserved_00[0x10];                /* +0x00 */
    s16 mesh_count;                      /* +0x10 */
    u8 reserved_12[0x0A];                /* +0x12 */
    const EnbGhostVmdMeshEntry *meshes;  /* +0x1C */
    f32 prim_scale;                      /* +0x20 */
    u8 reserved_24[0x0C];                /* +0x24 */
    const EnbVmdPrimBox *root_box;       /* +0x30 */
    u32 *type_tag_ptr;                   /* +0x38 */
} EnbGhostVmdHeaderView;

typedef struct EnbGhostFilterCullCfgView {
    u8 reserved_00[0x70];                /* +0x00 */
    f32 mode2_bias_70;                   /* +0x70 */
    u8 reserved_74[0x2C];                /* +0x74 */
    f32 light_rgb_a0[3];                 /* +0xA0 */
    u8 reserved_ac[0x0C];                /* +0xAC */
    f32 lod_k_main_b8;                   /* +0xB8 */
    f32 lod_k_alt_bc;                    /* +0xBC */
} EnbGhostFilterCullCfgView;

typedef struct EnbGhostBoneOwnerView {
    u8 reserved_00[0x10];                /* +0x00 */
    s32 mat_count;                       /* +0x10 */
    EnbMat44 *bone_mats;                 /* +0x14 */
} EnbGhostBoneOwnerView;

typedef union EnbGhostRenderOptsArg {
    sptr count;
    void *ptr;
} EnbGhostRenderOptsArg;

typedef struct EnbGhostVmdNodeCullView {
    const EnbGhostRenderPassVtable *vtable;    /* +0x000 */
    u8 reserved_004[0x0C];                     /* +0x004 */
    const EnbGhostRenderSubVtable *sub_vtable; /* +0x010 */
    EnbGhostBoneOwnerView bone_owner_14;       /* +0x014 */
    u8 reserved_02c[0x04];                     /* +0x02C */
    s8 blend_mode_30;                          /* +0x030 */
    u8 reserved_031[0x07];                     /* +0x031 */
    f32 sub_scale_38;                          /* +0x038 */
    u8 reserved_03c[0x08];                     /* +0x03C */
    f32 lod_alpha_44;                          /* +0x044 */
    u8 reserved_048[0x80];                     /* +0x048 */
    u8 alt_env_flag_c8;                        /* +0x0C8 */
    u8 reserved_0c9[0x267];                    /* +0x0C9 */
    EnbGhostRenderPassModel *model_ptr_330;    /* +0x330 */
    s32 pass_state_a;                          /* +0x334 */
    s32 pass_state_b;                          /* +0x338 */
    u8 reserved_33c[0x34];                     /* +0x33C */
    s32 tex_z_370;                             /* +0x370 */
    u8 sub_pass_374[0x9C];                     /* +0x374 */
    EnbVec4f lod_range_410;                    /* +0x410 */
    u8 reserved_420[0x30];                     /* +0x420 */
    u32 state_flag_450;                        /* +0x450 */
    u8 reserved_454[0x10];                     /* +0x454 */
    f32 scale_464;                             /* +0x464 */
    const EnbMat44 *world_mat_468;             /* +0x468 */
    void *fog_state_46c;                       /* +0x46C */
} EnbGhostVmdNodeCullView;

s32 EnbVmdBounds_CullFrustum(
    void *node_raw,
    void *viewport_raw,
    void *sub14_raw,
    void *vec_e,
    void *vec_d,
    void *vec_c,
    void *vec_b,
    void *vec_a);

void EnbVmdBone_RenderTree(void *bone_obj, void *viewport_raw);

void EnbGhostVmdNode_DrawModel(void *node_raw, void *viewport_raw);
void EnbGhostVmdNode_SubmitSlot6(void *node_raw, void *viewport_raw);

f32 EnbVmdMesh_ComputeLodScale(void *node_raw, f32 scale, f32 factor);
void EnbVmdMesh_SetLodScale(f32 scale, f32 factor);

#endif /* ENB_RENDER_VMD_BONE_CULL_H */
