#ifndef TYPES_ACTOR_H
#define TYPES_ACTOR_H

#include "common.h"
#include "types/objects.h"

typedef struct EnbBaseSceneObject {
    const void *vtable_address;
} EnbBaseSceneObject;

typedef struct EnbSceneLinkCursor {
    const void *vtable_address;
    u32 head_offset;
    u32 item_count;
    u8 is_dirty;
    u8 tail_padding[3];
} EnbSceneLinkCursor;

typedef struct EnbAudioChannelAdapter {
    const void *vtable_address;
    u32 channel_param;
} EnbAudioChannelAdapter;

typedef struct EnbSceneRenderTint {
    u8 enabled_primary; /* +0x00: primary tint enabled flag (initialized to 1) */
    u8 pad_01[3];
    f32 scale_x;        /* +0x04: initialized to 1.0f */
    f32 scale_y;        /* +0x08: initialized to 1.0f */
    f32 scale_z;        /* +0x0C: initialized to 1.0f */
    u8 active_flag;     /* +0x10: initialized to 1 */
    u8 secondary_clear; /* +0x11: initialized to 0 */
    u8 pad_12[2];
    f32 blend_weight;   /* +0x14: initialized to 0.5f */
    u8 flag_a;          /* +0x18: initialized to 1 */
    u8 flag_b;          /* +0x19: initialized to 1 */
    u8 tail_padding[2];
} EnbSceneRenderTint;

typedef struct EnbSceneHandleSlot {
    u32 handle_word;    /* +0x00: cleared to 0 */
} EnbSceneHandleSlot;

typedef struct EnbSceneLinkSlot {
    u32 first_word;     /* +0x00: primary link word (cleared to 0) */
    u32 second_word;    /* +0x04: secondary link word (cleared to 0) */
    u8 active_flag;     /* +0x08: cleared to 0 */
    u8 tail_padding[3];
} EnbSceneLinkSlot;

STATIC_ASSERT(offsetof(EnbSceneRenderTint, scale_x) == 0x04, "EnbSceneRenderTint scale_x mismatch");
STATIC_ASSERT(offsetof(EnbSceneRenderTint, active_flag) == 0x10, "EnbSceneRenderTint active_flag mismatch");
STATIC_ASSERT(offsetof(EnbSceneRenderTint, blend_weight) == 0x14, "EnbSceneRenderTint blend_weight mismatch");
STATIC_ASSERT(offsetof(EnbSceneRenderTint, flag_b) == 0x19, "EnbSceneRenderTint flag_b mismatch");
STATIC_ASSERT(sizeof(EnbSceneRenderTint) == 0x1C, "EnbSceneRenderTint size mismatch");
STATIC_ASSERT(offsetof(EnbSceneLinkSlot, active_flag) == 0x08, "EnbSceneLinkSlot active_flag mismatch");
STATIC_ASSERT(sizeof(EnbSceneLinkSlot) == 0x0C, "EnbSceneLinkSlot size mismatch");


/* MI2/MI3 animation object vtable layout (0x10 bytes on PS2). */
typedef struct EnbMiObjVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
} EnbMiObjVtable;

/* Individual MI2 motion header inside an MI2 motion bank. */
typedef struct EnbMi2MotionHeader {
    u32 flags_or_magic;
    u32 reserved_04;
    s16 obj_count;
    u16 relocated_flag;
    s32 frame_count;
} EnbMi2MotionHeader;

/* Per-node animation track descriptor (0x20 bytes on PS2). */
typedef struct EnbMi2NodeDesc {
    u32 flags;
    u16 reserved_04;
    u16 parent_delta;
    s32 rot_channel_a;
    u32 reserved_0c;
    void *pos_keys;
    s32 pos_channel;
    struct EnbMi2NodeDesc *first_child;
    struct EnbMi2NodeDesc *next_sibling;
} EnbMi2NodeDesc;

/* Loaded MI2 motion bank header. */
typedef struct EnbMi2MotionFileHeader {
    u32 magic_or_flags;
    u32 motion_count;
    void *shared_data;
    u32 relocated_magic;
} EnbMi2MotionFileHeader;

/* Embedded MI2 motion bank slot (0x08 bytes on PS2). */
typedef struct EnbMi2MotionSlot {
    EnbMi2MotionFileHeader *mi2_header;
    EnbMi2MotionHeader **motions;
} EnbMi2MotionSlot;

/* Resolved MI2 clip reference (0x0C bytes on PS2). */
typedef struct EnbMi2MotionRef {
    EnbMi2MotionHeader *motion;
    EnbMi2NodeDesc *nodes;
    void *shared_data;
} EnbMi2MotionRef;

/* Keyframe track playback cursor embedded inside EnbMi3Obj (0x28 bytes on PS2). */
typedef struct EnbMi2TrackPlayer {
    f32 cur_frame;
    f32 start_frame;
    f32 end_frame;
    s32 total_frames;
    s32 node_index;
    EnbMi2MotionHeader *motion_ptr;
    EnbMi2NodeDesc *node_track_ptr;
    void *keyframe_data;
    void *cur_keyframe;
    u8 loop_flag;
    u8 pad_25[3];
} EnbMi2TrackPlayer;

typedef f32 (*EnbMi3BlendCurveFn)(f32 elapsed, f32 duration);

/* Hierarchical MI3 skeletal animation node (CMi3Obj, 0xD0 bytes on PS2). */
typedef struct EnbMi3Obj {
    const EnbMiObjVtable *vtable;
    u32 group_mask;
    u32 flags;
    f32 time_scale;
    f32 blend_timer;
    u32 reserved_14[3];
    EnbVec3f pos;
    f32 pos_w;
    EnbVec3f rot;
    f32 rot_w;
    EnbVec3f scale;
    f32 scale_w;
    EnbMat44 local_matrix;
    EnbMi2TrackPlayer anim_player;
    struct EnbMi3Obj *parent;
    struct EnbMi3Obj *first_child;
    struct EnbMi3Obj *next_sibling;
    void *bind_target;
    EnbMi3BlendCurveFn blend_curve_fn;
    u32 tail_pad;
} EnbMi3Obj;

/* Motion playback descriptor (0x18 bytes on PS2). */
typedef struct EnbMi3PlayDesc {
    u32 group_mask;
    f32 blend_time;
    u8 loop_flag;
    u8 pad_09[3];
    f32 start_frame;
    f32 end_frame;
    u32 clip_index;
} EnbMi3PlayDesc;

/* Per-node initialization binding descriptor (0x18 bytes on PS2). */
typedef struct EnbMi3BindDesc {
    const EnbMi2MotionRef *motion_ref;
    s32 node_index;
    void *bind_target;
    u32 reserved_0c;
    u32 group_mask;
    u32 reserved_14;
} EnbMi3BindDesc;

/* Multi-node MI3 animation player controller (0x18 bytes on PS2). */
typedef struct EnbMi3Player {
    const EnbMiObjVtable *vtable;
    s32 obj_count;
    EnbMi3Obj *objs;
    EnbMi2MotionSlot *motion_slot;
    s32 alloc_count;
    EnbMat44 *target_matrices;
} EnbMi3Player;

/* Sorted MI2 clip table entry (0x30 bytes on PS2). */
typedef struct EnbMi2ClipEntry {
    s32 clip_id;
    s32 loop_flag;
    u16 reserved_08;
    s16 motion_index;
    u32 group_mask;
    f32 blend_time;
    u32 start_key[2];
    u32 end_key[2];
    u32 reserved_24[3];
} EnbMi2ClipEntry;

/* MI2 chunk table entry descriptor (0x10 bytes on PS2). */
typedef struct EnbMi2ChunkDesc {
    u32 fourcc;
    void *data;
    s32 entry_count;
    u32 reserved_0c;
} EnbMi2ChunkDesc;

/* Stack iterator over relocated MI2 chunk descriptors (0x0C bytes on PS2). */
typedef struct EnbMi2ChunkIter {
    EnbMi2ChunkDesc *begin;
    EnbMi2ChunkDesc *end;
    EnbMi2ChunkDesc *cur;
} EnbMi2ChunkIter;

/* Relocatable MI2 chunk container header (0x14 bytes on PS2). */
typedef struct EnbMi2ChunkContainer {
    u32 magic;
    u32 flags;
    u32 reserved_08;
    s32 chunk_count;
    EnbMi2ChunkDesc *chunks;
} EnbMi2ChunkContainer;

/* CIM chunk payload header with relocation flag and entry pointer. */
typedef struct EnbMi2CimChunkData {
    u32 header_00;
    u8 relocated_flag;
    u8 pad_05[3];
    s32 count;
    void *entries;
} EnbMi2CimChunkData;

/* FourCC chunk relocator/handler dispatch entry (0x14 bytes on PS2). */
typedef struct EnbMi2ChunkHandlerEntry {
    u32 fourcc;
    s32 (*relocate_fn)(const EnbMi2ChunkIter *iter);
    u32 method_ptmf[3];
} EnbMi2ChunkHandlerEntry;

/* Loaded MI2 animation file container (CAniFile, 0x30 bytes on PS2). */
typedef struct EnbMi2AniFile {
    const EnbMiObjVtable *vtable;
    EnbMi2ChunkContainer *chunk_container;
    EnbMi2MotionSlot motion_slot;
    s32 cim_count;
    void *cim_table;
    u32 *group_masks;
    s32 group_mask_count;
    EnbMi2ClipEntry *clip_entries;
    s32 clip_count;
    void *plpm_table;
    s32 plpm_count;
} EnbMi2AniFile;


/* Super-Wave B Types (actor.h) */

/* Motion chunk sub-item descriptor relocated relative to EnbMi2CimChunkData (0x10 bytes on PS2). */
typedef struct EnbMi2MotionChunkItem {
    u32 tag_or_id;
    u32 flags_04;
    u32 size_or_count;
    void *payload;
} EnbMi2MotionChunkItem;

/* Motion chunk track table relocated inside CIM data (0x08 bytes on PS2). */
typedef struct EnbMi2MotionChunkEntry {
    s32 item_count;
    EnbMi2MotionChunkItem *items;
} EnbMi2MotionChunkEntry;

/* Keyframe start/end endpoint selector inside EnbMi2ClipEntry (0x08 bytes on PS2). */
typedef struct EnbMi2KeySpec {
    u8 is_frame_mode;
    u8 pad_01[3];
    f32 value;
} EnbMi2KeySpec;

/* Heap/external matrix buffer handle embedded in EnbAnimCtrl (0x0C bytes on PS2). */
typedef struct EnbMatrixArray {
    EnbMat44 *matrices;
    s32 count;
    u8 owned;
    u8 pad_09[3];
} EnbMatrixArray;

/* High-level skeletal animation controller binding MI2 file, matrix array, and MI3 player (0x2C bytes on PS2). */
typedef struct EnbAnimCtrl {
    const EnbMiObjVtable *vtable;
    EnbMatrixArray matrix_array;
    EnbMi3Player mi3_player;
    EnbMi2AniFile *ani_file;
} EnbAnimCtrl;


/* Super-Wave D Types (actor.h) */

/* SwD c2 */
/* Super-Wave D Cluster C2: Actor MI3 Dependent Ghost Helpers */

typedef struct EnbGhostVmdInitCtrl {
    u8 pad_00[0x08];
    void *sub_node_08;
    u8 pad_0c[0x0C];
    s32 item_count;
    EnbMi3Obj *root_node_1c;
} EnbGhostVmdInitCtrl;

typedef struct EnbGhostSoundSlotEntry {
    const void *vtable;
    void *buf_ptr;
    void *end_ptr;
    u8 owned_flag;
    u8 pad_0d[3];
    EnbMi3Player player;
    EnbGhostSoundRefHandle ref_handle;
} EnbGhostSoundSlotEntry;

/* SwD c3 */
/* Super-Wave D Cluster C3 Types (actor.h) */

typedef struct EnbModelResData {
    u8 reserved_00[0x04];
    const char *name;
    u8 reserved_08[0x1C];
    u32 magic_24;
    u8 reserved_28[0x0C];
    s32 node_count;
    const u32 *type_tag_ptr;
} EnbModelResData;

typedef struct EnbModelRefSlotV2 {
    const EnbModelResData *res;
    u32 inv_scale_bits;
    u8 warn_flag;
    u8 pad_09[3];
} EnbModelRefSlotV2;

typedef struct EnbSceneModelUnitVtable {
    void *reserved_00[4];
    void (*cleanup)(void *self);
    void *reserved_14[3];
    s32 (*get_vram_base)(void *self);
} EnbSceneModelUnitVtable;

typedef struct EnbSceneModelUnit {
    const EnbSceneModelUnitVtable *vtable;
    EnbOwnedMemBuf buf_04;
    EnbOwnedMemBuf buf_14;
    EnbOwnedMemBuf buf_24;
    EnbOwnedMemBuf buf_34;
    EnbHitModelHeader *hit_model;
    EnbMi2AniFile ani_file;
    EnbTextureBank tex_bank;
    EnbModelRefSlotV2 model_main;
    EnbModelRefSlotV2 model_opt;
    EnbModelRefSlotV2 model_ref;
    EnbModelRefSlotV2 model_shadow;
    EnbVmdCtrlObject *active_vmd;
    EnbVmdCtrlObject vmd_slots[8];
} EnbSceneModelUnit;

typedef struct EnbModelDrawTarget {
    u8 reserved_00[0x04];
    EnbSceneModelUnit *unit;
} EnbModelDrawTarget;

typedef struct EnbModelMatrixRenderSlot {
    u8 reserved_00[0x08];
    EnbMat44 *main_mats;
    s32 main_count;
    EnbMat44 *alt_mats;
    s32 alt_count;
    EnbSceneModelUnit *unit;
} EnbModelMatrixRenderSlot;

typedef struct EnbSceneModelSubObjVtable {
    void *reserved_00[4];
    void (*cleanup)(void *self);
    void (*init_pose)(void *self, const char *name);
} EnbSceneModelSubObjVtable;

typedef struct EnbSceneModelSubObj {
    const EnbSceneModelSubObjVtable *vtable;
    u32 reserved_04;
    EnbMat44 *main_mats;
    s32 main_count;
    EnbMat44 *alt_mats;
    s32 alt_count;
    EnbSceneModelUnit *unit;
} EnbSceneModelSubObj;

typedef struct EnbSceneModelLoadDesc {
    char model_path[256];
    s32 load_flags;
} EnbSceneModelLoadDesc;

typedef struct EnbSceneModelLoadDesc EnbSceneModelPath256;


/* Super-Wave E Types (actor.h) */

/* SwE c3 */
typedef struct EnbMi2Keyframe {
    u16 frame_time;
    u16 duration;
    s32 pos_val_idx;
    s32 pos_tan_in;
    s32 pos_tan_out;
    s32 rot_val_idx;
    s32 rot_tan_in;
    s32 rot_tan_out;
    s32 scale_val_idx;
} EnbMi2Keyframe;


/* Super-Wave F Types (actor.h) */

/* SwF c3 */
/* ---- Super-Wave F C3 Types (Actor / Ghost Scene & Matrix Nodes) ---- */
typedef struct EnbGhostClipEntry {
    s32 clip_id;                           /* +0x00 */
    s32 anim_idx;                          /* +0x04 */
    s32 link_flags;                        /* +0x08 */
    u8 reserved_0c[0x14];                  /* +0x0C */
} EnbGhostClipEntry;

typedef struct EnbGhostClipBankHeader {
    u32 flags_00;                          /* +0x00 */
    EnbGhostClipEntry *entries;            /* +0x04 */
    u32 reserved_08;                       /* +0x08 */
    u32 count_0c;                          /* +0x0C */
} EnbGhostClipBankHeader;

typedef struct EnbGhostSlotEntryRaw {
    u32 name_or_tag;                       /* +0x00 */
    u32 header_or_buf;                     /* +0x04 */
    s32 slot_mode;                         /* +0x08 */
    u32 flags_0c;                          /* +0x0C */
} EnbGhostSlotEntryRaw;

typedef struct EnbGhostSlotBankBinary {
    u32 reserved_00;                       /* +0x00 */
    u16 initialized_flag;                  /* +0x04 */
    u16 reserved_06;                       /* +0x06 */
    EnbGhostSlotEntryRaw entries[1];       /* +0x08 */
} EnbGhostSlotBankBinary;

typedef struct EnbGhostSlotLink {
    const void *bank_base;                 /* +0x00 */
    const void *active_entry;              /* +0x04 */
} EnbGhostSlotLink;

typedef struct EnbGhostSceneHostVtable {
    u32 reserved_00[4];                    /* +0x00 */
    void (*post_msg)(void *self, s32 msg_id, u32 flags, void *arg2, void *arg3); /* +0x10 */
    u32 reserved_14[12];                   /* +0x14 */
    void *(*lookup_slot_a)(void *self, s32 id); /* +0x44 */
    void *(*lookup_slot_b)(void *self, s32 id); /* +0x48 */
    void *(*get_bank_data)(void *self);    /* +0x4C */
    void *(*get_stand_host)(void *self);   /* +0x50 */
    u32 reserved_54[4];                    /* +0x54 */
    void (*step_render)(void *self, void *render_ctx); /* +0x64 */
} EnbGhostSceneHostVtable;

typedef struct EnbGhostSceneHostObj {
    const EnbGhostSceneHostVtable *vtable; /* +0x00 */
} EnbGhostSceneHostObj;

typedef struct EnbGhostActorVtable {
    u32 reserved_00[17];                   /* +0x00 */
    const char *(*get_name)(void *self);   /* +0x44 */
    void *(*get_world_link)(void *self);   /* +0x48 */
    s32 (*get_entity_id)(void *self);      /* +0x4C */
    void *(*get_layout_target)(void *self); /* +0x50 */
    EnbGhostSceneHostObj *(*get_owner_scene)(void *self); /* +0x54 */
    u32 reserved_58[3];                    /* +0x58 */
    void (*play_clip_msg)(void *self, void *msg); /* +0x64 */
    void (*apply_stand_pos)(void *self, void *pos); /* +0x68 */
} EnbGhostActorVtable;

typedef struct EnbGhostSlotOwnerVtable {
    u32 reserved_00[10];                   /* +0x00 */
    void (*on_state_change)(void *self);   /* +0x28 */
} EnbGhostSlotOwnerVtable;

typedef struct EnbGhostSlotOwner {
    const EnbGhostSlotOwnerVtable *vtable; /* +0x00 */
} EnbGhostSlotOwner;

typedef struct EnbGhostStandPosHost {
    u8 reserved_00[0x1570];                /* +0x0000 */
    EnbVec3f pos_1570;                     /* +0x1570 */
} EnbGhostStandPosHost;

typedef struct EnbGhostActorWork {
    const EnbGhostActorVtable *vtable;     /* +0x00 */
    void *bank_obj;                        /* +0x04 */
    s32 cur_state_08;                      /* +0x08 */
    s32 next_state_0c;                     /* +0x0C */
    EnbGhostSlotLink slot_link;            /* +0x10 */
    u8 ctrl_a[0x58];                       /* +0x18 */
    u8 ctrl_b[0x58];                       /* +0x70 */
    EnbGhostSlotOwner *owner_c8;           /* +0xC8 */
    const void *active_ptr_cc;             /* +0xCC */
} EnbGhostActorWork;

typedef struct EnbGhostSceneCtrlVtable {
    u32 reserved_00[17];                   /* +0x00 */
    const char *(*get_name)(void *self);   /* +0x44 */
    u32 reserved_48[2];                    /* +0x48 */
    s32 (*get_stand_id)(void *self);       /* +0x50 */
    EnbGhostSceneHostObj *(*get_scene_host)(void *self); /* +0x54 */
    u32 reserved_58[4];                    /* +0x58 */
    void (*on_stand_resolved)(void *self, void *pos); /* +0x68 */
} EnbGhostSceneCtrlVtable;

typedef struct EnbGhostSceneCtrl {
    const EnbGhostSceneCtrlVtable *vtable; /* +0x00 */
    u8 reserved_04[0x08];                  /* +0x04 */
    void *type_id_0c;                      /* +0x0C */
    EnbGhostSceneState *scene_10;          /* +0x10 */
    EnbRefCountedTarget *ref_14;           /* +0x14 */
    void *target_18;                       /* +0x18 */
    void *sub_1c;                          /* +0x1C */
} EnbGhostSceneCtrl;

typedef struct EnbGhostFilterSlot {
    EnbGhostSlotLink slot_link;            /* +0x00 */
    u8 reserved_08[0x08];                  /* +0x08 */
    EnbRefCountedTarget *ref_target;       /* +0x10 */
} EnbGhostFilterSlot;

typedef struct EnbGhostActorSubState {
    const void *vtable;                    /* +0x00 */
    const void *sub_vtable;                /* +0x04 */
    u8 flags_08;                           /* +0x08 */
    u8 pad_09[3];                          /* +0x09 */
    void *type_desc_0c;                    /* +0x0C */
    void *ref_ptr;                         /* +0x10 */
    EnbGhostSlotLink slot_link;            /* +0x14 */
} EnbGhostActorSubState;

typedef struct EnbGhostActorSlotFlags {
    u8 reserved_00[0x08];                  /* +0x00 */
    u8 flags_08;                           /* +0x08 */
    u8 pad_09[3];                          /* +0x09 */
} EnbGhostActorSlotFlags;

typedef struct EnbGhostActorFlagHolder {
    const void *vtable;                    /* +0x00 */
    EnbGhostActorSlotFlags *flags_obj;     /* +0x04 */
} EnbGhostActorFlagHolder;

typedef struct EnbGhostMatrixNode {
    EnbMat44 world_mat;                    /* +0x00 */
    EnbMat44 local_mat;                    /* +0x40 */
    struct EnbGhostMatrixNode *parent;     /* +0x80 */
    const void *vtable;                    /* +0x84 */
} EnbGhostMatrixNode;

typedef struct EnbGhostStrideHelper {
    u32 *words;                            /* +0x00 */
    u8 *bytes;                             /* +0x04 */
} EnbGhostStrideHelper;

#endif /* TYPES_ACTOR_H */
