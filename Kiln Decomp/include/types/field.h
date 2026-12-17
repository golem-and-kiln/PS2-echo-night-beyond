#ifndef TYPES_FIELD_H
#define TYPES_FIELD_H

#include "common.h"
#include "types/objects.h"
#include "types/boot.h"
#include "types/core.h"

typedef struct EnbSceneSlotRecord {
    u8 slot_bytes[0x78];
} EnbSceneSlotRecord;

typedef struct EnbWorldSlotBank {
    u8 bank_header[0x1C];
    EnbSceneSlotRecord *slot_array;
} EnbWorldSlotBank;

typedef struct EnbWorldManager {
    u8 manager_header[0xB0];
    EnbWorldSlotBank slot_bank;
} EnbWorldManager;

typedef struct EnbSceneSlotAccessor {
    const void *vtable_address;
    u32 reserved_word_04;
    u32 reserved_word_08;
    EnbSceneSlotRecord *slot_record;
} EnbSceneSlotAccessor;

typedef struct EnbSceneSlotContainer {
    u32 container_header[4];
    EnbSceneSlotRecord *slot_records;
} EnbSceneSlotContainer;

STATIC_ASSERT(sizeof(EnbSceneSlotRecord) == 0x78, "EnbSceneSlotRecord size mismatch");


/* Scene StayData array entry (0x1C bytes on PS2). */
typedef struct EnbStayDataEntry {
    EnbOwnedMemBuf buffer;
    u32 state_word;
    u8 reserved_14[8];
} EnbStayDataEntry;

/* Scene resource / GS texture slot record (0x78 bytes on PS2, layout-compatible with EnbSceneSlotRecord). */
typedef struct EnbSceneResourceEntry {
    const void *vtable;
    u32 reserved_04;
    void *raw_data_ptr;
    u32 reserved_0c;
    u32 tex_meta_words[4];
    u64 tex0_reg;
    u64 tex1_or_pal_reg;
    s32 width;
    s32 height;
    s32 tbw;
    s32 psm;
    EnbOwnedMemBuf mem_buf;
    char name[32];
    void *gst_header;
    u32 reserved_74;
} EnbSceneResourceEntry;

typedef EnbSceneResourceEntry EnbTextureSlot;

/* Scene manifest entry from resource.txt / staydata list (0x34 bytes on PS2). */
typedef struct EnbSceneManifestEntry {
    u8 index;
    u8 past_flag;
    char map_name[16];
    char pgb_name[16];
    u8 reserved_22[2];
    EnbOwnedMemBuf desc_buf;
} EnbSceneManifestEntry;

/* Scene ID -> scene info entry (0x20 bytes on PS2). */
typedef struct EnbSceneIdEntry {
    char scene_id[16];
    EnbOwnedMemBuf scene_name_buf;
} EnbSceneIdEntry;

typedef struct EnbManifestBucket {
    s32 key;
    void *handler_obj;
} EnbManifestBucket;

typedef struct EnbSceneManifest {
    u8 header_bytes[0x18];
    EnbManifestBucket *buckets;
    s32 bucket_count;
    s32 bucket_capacity;
    EnbArrayStorage entry_storage;
    u8 tail_bytes[4];
} EnbSceneManifest;

typedef struct EnbSceneResourceDatabase {
    const void *vtable;
    EnbOwnedMemBuf primary_buf;
    u8 reserved_14[0x0C];
    s32 entry_count;
    EnbSceneResourceEntry *entries;
    s32 entry_capacity;
    u8 owned;
    u8 reserved_2d[3];
    u32 reserved_30;
    EnbOwnedMemBuf aux_buf;
} EnbSceneResourceDatabase;

typedef struct EnbSceneLoaderBaseVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
    void (*cleanup)(void *self);
} EnbSceneLoaderBaseVtable;

typedef struct EnbManifestHandlerVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*init)(void *self);
    void (*shutdown)(void *self);
} EnbManifestHandlerVtable;

typedef struct EnbManifestHandlerObj {
    const EnbManifestHandlerVtable *vtable;
} EnbManifestHandlerObj;

typedef struct EnbSceneDataLoader {
    const void *vtable;
    const EnbSceneLoaderBaseVtable *base_vtable;
    EnbOwnedMemBuf base_buf_08;
    EnbOwnedMemBuf base_buf_18;
    EnbOwnedMemBuf base_buf_28;
    EnbOwnedMemBuf base_buf_38;
    u32 loader_word_48;
    u8 sub_archive_4c[0x30];
    u8 sub_table_7c[0x74];
    u8 stream_slots[8][0x110];
    EnbOwnedMemBuf loader_buf_970;
    u8 reserved_980[0x20];
    EnbDynArrayPtr ptr_array_9a0;
    u8 sub_list_9bc[0x1C];
    EnbOwnedMemBuf loader_buf_9d8;
    u8 reserved_9e8[0x20];
    EnbArrayStorage extra_storage_a08;
    EnbOwnedMemBuf loader_buf_a14;
    u32 reserved_a24;
    EnbOwnedMemBuf loader_buf_a28;
} EnbSceneDataLoader;

typedef union EnbIniTextStreamUnion {
    EnbTextStreamStorage text_stream;
    EnbByteQueueStorage byte_queue;
    u8 raw_bytes[0x218];
} EnbIniTextStreamUnion;

typedef struct EnbIniTextParser {
    EnbIniTextStreamUnion stream;
    u32 status_word;
    EnbOwnedMemBuf tail_buf;
    u8 reserved_22c[0x100];
} EnbIniTextParser;


/* Super-Wave B Types (field.h) */

/* StayData entry containing header word and owned buffer at +0x04 (0x20 bytes on PS2). */
typedef struct EnbStayDataNode {
    u32 header_00;
    EnbOwnedMemBuf mem_buf;
    u8 tail_14[0x0C];
} EnbStayDataNode;

/* Opaque sub-objects cleaned up during EnbStayDataSet teardown (0x0C bytes each on PS2). */
typedef struct EnbStaySubObj {
    const void *vtable;
    u8 reserved_04[0x08];
} EnbStaySubObj;

/* StayData resource container embedded at +0xB40 of EnbEcho3App (0x94 bytes on PS2). */
typedef struct EnbStayDataSet {
    const void *vtable;
    EnbArrayStorage owned_bufs;
    EnbArrayStorage resource_entries;
    void *stay_res_tag;
    u8 reserved_20[0x08];
    EnbArrayStorage scene_ids;
    EnbArrayStorage manifest_entries;
    EnbStayDataNode stay_node;
    EnbOwnedMemBuf work_buf;
    EnbStaySubObj sub_bb0;
    EnbStaySubObj sub_bbc;
    EnbStaySubObj sub_bc8;
} EnbStayDataSet;

typedef struct EnbSceneLinkArray {
    u32 header_word;
    const s32 *scene_ids;
    s32 count;
} EnbSceneLinkArray;

typedef struct EnbSceneFogRenderColor {
    f32 color_f[4];
    s32 ambient_words[4];
    f32 density;
} EnbSceneFogRenderColor;

typedef struct EnbSceneAmbientVtable {
    u32 reserved_00[6];
    u8 (*is_cam_override)(void *self);
} EnbSceneAmbientVtable;

typedef struct EnbSceneAmbientState {
    u8 no_fog_rgb[4];
    u8 reserved_04[0x5C];
    u8 fog_rgb[4];
    u8 cam_no_fog_rgb[4];
    u8 cam_fog_rgb[4];
    const EnbSceneAmbientVtable *vtable;
} EnbSceneAmbientState;

typedef struct EnbSceneFogParams {
    EnbVec4f color_keyframes[4];
    u8 ambient_rgb[3];
    u8 pad_43;
    u8 cam_ambient_rgb[3];
    u8 pad_47[9];
    f32 lerp_color[4];
    s32 color_u32[4];
    f32 density_70;
    u32 pad_74[3];
    f32 cur_level;
    f32 start_density;
    f32 target_density;
    f32 elapsed_time;
    f32 fade_duration;
    s32 level_tier;
} EnbSceneFogParams;

typedef struct EnbSceneFogController {
    EnbSceneFogParams params;
    u8 reserved_98[8];
    u8 blended_ambient_rgb[4];
    u8 blended_cam_ambient_rgb[4];
    EnbSceneAmbientState *ambient_target;
} EnbSceneFogController;

typedef struct EnbSceneDispatchVtable {
    u32 reserved_00[4];
    void (*apply_env)(void *self, s32 level_off, u32 flags, s32 p3, s32 p4);
} EnbSceneDispatchVtable;

typedef struct EnbSceneDispatchObj {
    const EnbSceneDispatchVtable *vtable;
} EnbSceneDispatchObj;

typedef struct EnbSceneInstance {
    u8 head[0x4B68];
    char id_str[0x204];
    u8 audio_pool[0x10];
    EnbSceneDispatchObj **dispatch_items;
    s32 dispatch_count;
    u8 mid[0x1C];
    EnbSceneFogParams fog_params;
} EnbSceneInstance;

typedef struct EnbWorldTrackGroup {
    const void *vtable;
    u32 reserved_04;
    const void *sub_vtable;
    u32 reserved_0c;
    u32 track_state;
} EnbWorldTrackGroup;

typedef struct EnbGhostStateEntry {
    const void *vtable;
    u8 head_04[0x0C];
    EnbArrayStorage array_a;
    const void *sub_vtable;
    u8 mid_20[0x0C];
    EnbArrayStorage array_b;
} EnbGhostStateEntry;

typedef struct EnbGhostVmdController {
    const void *vtable;
    u8 body[0x13C];
} EnbGhostVmdController;

typedef struct EnbGhostActiveMgr {
    const void *vtable;
    u32 reserved_04;
    EnbArrayStorage sfx_array;
    const void *sub_vtable_14;
    EnbArrayStorage chan_array_18;
    EnbArrayStorage vmd_handle_array_24;
    u8 handle_slot_30[0x0C];
    u8 active_slot_3c[0x1C];
} EnbGhostActiveMgr;

typedef struct EnbSceneVmdEffectObj {
    const void *vtable;
    u8 model_slot_sub_04[0x28];
    u8 track_container_2c[0x0C];
    u8 anim_slot_38[0x10];
    u8 body_48[0xC8];
    EnbTextureSlot tex_slot_110;
    u8 pad_tex_110[0x28];
    EnbOwnedMemBuf entry_buf_150;
} EnbSceneVmdEffectObj;

typedef struct EnbSceneVmdModelSlot {
    EnbSceneDataLoader loader;
    EnbSceneVmdEffectObj effect_obj;
} EnbSceneVmdModelSlot;

typedef struct EnbGhostModelBind {
    const void *vtable;
    u8 body[0x54];
    const void *sub_vtable;
} EnbGhostModelBind;

typedef struct EnbGhostEffectTable {
    const void *vtable;
    const void *sub_vtable;
    u32 reserved_08;
    u32 table_state;
} EnbGhostEffectTable;

typedef struct EnbGhostEffectHolder {
    const void *vtable;
    EnbGhostEffectTable effect_table;
    u8 track_node_2c[0xAE8];
    const void *vtable_b14;
    const void *vtable_b18;
    u32 effect_state;
    u8 mid_b24[0x14];
    const void *sub_b38;
} EnbGhostEffectHolder;

typedef struct EnbGhostModelNode {
    const void *vtable;
    EnbSceneDataLoader loader;
    const void *sub_vtable_974;
    u8 mid_978[0x1C];
    const void *sub_vtable_994;
    u8 sound_slot_998[0x38];
    const void *sub_vtable_9d0;
} EnbGhostModelNode;

typedef struct EnbGhostRenderUnit {
    const void *vtable;
    EnbSceneDataLoader loader;
    const void *sub_vtable_984;
    u8 mid_988[0x24];
    u8 ref_handle_9ac[0x04];
    u8 ui_slot_9b0[4];
    u8 ui_elem_9b4[0x0C];
    u8 ui_node_9c0[0x0C];
    u8 ui_node_9cc[0x0C];
    u8 ui_ptr_9d8[0x0C];
    u8 trail_node_9e4[0x20];
} EnbGhostRenderUnit;

typedef struct EnbGhostPathChain {
    const void *vtable;
    u8 body[0x24];
} EnbGhostPathChain;

typedef struct EnbGhostLightRig {
    const void *vtable;
    EnbGhostPathChain path_chains[0xFF];
    u8 pad_27dc[0x14];
    u8 ui_slot_27f0[4];
    u8 ui_elem_27f4[0x0C];
    u8 ui_node_2800[0x0C];
    u8 ui_node_280c[0x0C];
    u8 ui_ptr_2818[0x0C];
    u8 trail_node_2824[0x20];
} EnbGhostLightRig;

typedef struct EnbMapObjSlot {
    u8 head[0x10];
    EnbArrayStorage data_array;
} EnbMapObjSlot;

typedef struct EnbMapObjSubGroup {
    const void *vtable;
    u8 head[0x0C];
    EnbArrayStorage data_array;
} EnbMapObjSubGroup;

typedef struct EnbMapEnvGroup {
    const void *vtable;
    EnbArrayStorage array_04;
    EnbArrayStorage array_10;
    EnbArrayStorage array_1c;
    EnbArrayStorage array_28;
    EnbArrayStorage array_34;
    EnbArrayStorage array_40;
    EnbArrayStorage array_4c;
} EnbMapEnvGroup;

typedef struct EnbGhostRenderGroup {
    EnbSceneDataLoader loader;
    u8 mid_860[0x110];
    EnbSceneVmdEffectObj effect_obj_970;
    EnbSceneVmdEffectObj effect_obj_c08;
    u8 tail_d90[0x20];
} EnbGhostRenderGroup;

typedef struct EnbGhostLayout {
    const void *vtable;
    u8 head_04[0xAC];
    u8 tail_b0[0xF0];
    u8 rig_sub_1a0[0xA0];
    EnbGhostLightRig light_rig_240;
    u8 mid_2a84[0x183C];
    u8 render_chan_42c0[0x18];
    u8 shadow_group_42d8[0x24];
    u8 light_list_42fc[0x24];
    u8 light_rig_sub_4320[0x810];
    u32 marker_4b30;
    EnbOwnedMemBuf buf_4b34;
    const void *layer_vtable_4b44;
    u8 layer_head_4b48[0x30];
    EnbArrayStorage slot_arrays_4b78[2];
    EnbArrayStorage name_arrays_4b90[2];
    EnbArrayStorage light_node_4ba8;
    EnbArrayStorage render_sub_4bb4;
    u8 env_stream_4bc0[0xB4];
    const void *sub_vtable_4c74;
    EnbArrayStorage array_4c78;
    u8 pad_4c84[0x10];
    EnbArrayStorage array_4c94;
    EnbArrayStorage array_4ca0;
    EnbMapObjSubGroup sub_group_4cac;
    u8 pad_4cc8[0x8C];
    EnbArrayStorage array_4d54;
    EnbArrayStorage array_4d60;
    u8 handle_4d6c[0x0C];
    const void *sub_vtable_4d78;
    u8 pad_4d7c[0x0C];
    EnbArrayStorage array_4d88;
    u8 pad_4d94[0xBC];
    const void *sub_vtable_4e50;
    const void *sub_vtable_4e54;
} EnbGhostLayout;

typedef struct EnbWorldDocCache {
    u32 header;
    u8 body[0x10];
} EnbWorldDocCache;

typedef struct EnbWorld {
    const void *vtable;
    EnbReverbController reverb_ctrl;
    u8 track_sub_10[0x18];
    EnbWorldTrackGroup track_group;
    EnbGhostModelNode model_node;
    EnbGhostModelBind model_bind;
    EnbGhostEffectHolder effect_holder;
    EnbGhostRenderUnit render_unit;
    u8 track_slot_20f0[0x70];
    const void *scene_array_vtable_2160;
    EnbArrayStorage scene_array;
    EnbManifestHandlerObj *active_scene_ptr;
    const void *state_list_vtable_2188;
    EnbGhostStateEntry ghost_state_2198;
    u8 state_list_21d0[0x50];
    EnbArrayStorage vmd_ctrl_array_2220;
    u8 scene_mgr_tail_222c[0x54];
    u8 sound_chan_2280[4];
    EnbArrayStorage trail_slot_2284;
    EnbVoiceBankSlot voice_bank_2290;
    EnbAudioEmitterHolder emitter_holder_22d4;
    const void *sub_vtable_22f4;
    const void *sub_vtable_22f8;
    u32 grid_state;
    u32 world_state;
    struct EnbWorldDocCache *doc_cache;
    const void *scene_ref_vtable_238c;
    const void *scene_ref_vtable_2394;
    u32 ref_state;
} EnbWorld;


/* Super-Wave C Types (field.h) */

/* SwC c1 */
typedef union EnbSceneArchiveSlot {
    const void *vtable;
    u8 raw[0x30];
} EnbSceneArchiveSlot;

typedef struct EnbSceneLoaderTableSub {
    u8 reserved_00[0x24];
    EnbArrayStorage res_array;
    EnbOwnedMemBuf res_buf;
    u8 reserved_40[0x34];
} EnbSceneLoaderTableSub;

typedef union EnbSceneLoaderSubObj {
    const void *vtable;
    const EnbSceneLoaderBaseVtable *ops;
} EnbSceneLoaderSubObj;

typedef struct EnbSceneArchiveObj {
    const void *vtable;
} EnbSceneArchiveObj;

typedef struct EnbStayDataSetObj {
    const void *vtable;
    EnbArrayStorage owned_bufs;
    EnbArrayStorage resource_entries;
    u8 stay_res_tag[8];
    u8 reserved_20[0x08];
    EnbArrayStorage scene_ids;
    EnbArrayStorage manifest_entries;
    EnbStayDataNode stay_node;
    EnbOwnedMemBuf work_buf;
    EnbArrayStorage sub_bb0;
    EnbArrayStorage sub_bbc;
    EnbArrayStorage sub_bc8;
} EnbStayDataSetObj;

typedef struct EnbStayIdArrayObj {
    const void *vtable;
    u32 reserved_04;
    const void *sub_vtable;
    u32 reserved_0c;
} EnbStayIdArrayObj;

/* SwC c3 */
typedef struct EnbGhostObjVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
    s32 (*dispatch_slot10)(void *self, s32 p1, s32 p2, s32 p3, s32 p4);
} EnbGhostObjVtable;

typedef struct EnbGhostObj {
    const EnbGhostObjVtable *vtable;
} EnbGhostObj;

typedef struct EnbGhostActorSubVtable {
    u32 reserved_00[4];
    void (*update)(void *self, f32 dt);
    u32 reserved_14[6];
    const char *(*get_name)(void *self);
    u32 reserved_30;
    s32 (*get_id)(const void *self);
    u32 reserved_38[4];
    void (*draw_debug)(void *self, s32 x, s32 y);
    u32 reserved_4c;
} EnbGhostActorSubVtable;

typedef struct EnbGhostEventAreaA {
    u8 data[8];
} EnbGhostEventAreaA;

typedef struct EnbGhostEventAreaB {
    u8 data[20];
} EnbGhostEventAreaB;

typedef struct EnbGhostRouteTable {
    u8 head_00[0x48];
    EnbGhostEventAreaA entries_a[2];
    EnbGhostEventAreaB entries_b[2];
} EnbGhostRouteTable;

typedef struct EnbGhostRenderHook {
    const void *vtable;
    const void *sub_vtable;
    u8 tail_08[0x0C];
} EnbGhostRenderHook;

typedef struct EnbGhostSub1A8 {
    const void *vtable;
    const void *sub_vtable;
    void *owner_cursor;
    void *mgr_link;
    u32 state_10;
    u8 tail_14[0x14];
} EnbGhostSub1A8;

typedef struct EnbGhostActor {
    const void *vtable;
    const void *sub_vtable;
    u32 reserved_08;
    void *type_id_0c;
    void *scene_10;
    EnbRefCountedTarget *ref_target_14;
    s32 ghost_id_18;
    EnbName32 name_1c;
    EnbGhostRouteTable *route_tbl_3c;
    f32 speed_scale_40;
    EnbGhostEventAreaA *event_a_44;
    EnbGhostEventAreaB *event_b_48;
    u32 pad_4c;
    u8 sub_50[0x90];
    EnbArrayStorage mi3_array_e0;
    EnbGhostObj *vmd_ctrl_ec;
    EnbArrayStorage sound_array_f0;
    u32 pad_fc;
    u8 sub_100[0x70];
    EnbVec3f pos_170;
    u8 pad_17c[0x14];
    EnbGhostRenderHook render_hook_190;
    EnbGhostObj *model_obj_1a4;
    EnbGhostSub1A8 sub_1a8;
} EnbGhostActor;

typedef struct EnbGhostVmdModel {
    const void *vtable;
    const void *sound_slot_vtable;
    EnbArrayStorage sound_sub;
    u8 sound_slot[0x18];
    u8 pad_2c[0x90];
    u8 packet_sub[0x164];
    const void *vmd_temp_vtable;
    u8 pad_224[0x28];
    u8 vmd_pkt_arr[0x0C];
    u8 owned_buf[0x10];
    u8 vmd_pkt_list[0x10C];
    const void *vmd_slot_sub_vtable;
    u8 pad_378[0x08];
    const void *vmd_track_sub_vtable;
    u8 pad_384[0x7C];
    u8 filter_400[0x20];
    const void *rig_sub_vtable;
} EnbGhostVmdModel;

typedef struct EnbGhostFilterObj {
    const void *vtable;
    u8 pad_04[0x0C];
    u8 sub_10[0x08];
    u8 sub_18[0x58];
    u8 sub_70[0x60];
} EnbGhostFilterObj;

typedef struct EnbGhostSceneObj {
    const void *vtable;
    u32 reserved_04;
    EnbGhostFilterObj filter_08;
    EnbOwnedMemBuf mem_buf;
    const void *tail_vtable;
    u32 pad_ec;
    const void *scene_sub_a_vtable;
    const void *scene_sub_b_vtable;
    u32 reserved_f8;
    void *link_fc;
    u8 pad_100[0x4C];
    void *type_id_14c;
} EnbGhostSceneObj;

typedef struct EnbGhostDebugWriter {
    u8 raw[0x18];
} EnbGhostDebugWriter;

typedef struct EnbGhostTableEntry {
    EnbItemTableEntry base;
    s32 ghost_res_id;
} EnbGhostTableEntry;

typedef struct EnbGhostByteArray {
    const void *vtable;
    s8 *items;
    s32 count;
    s32 capacity;
    EnbArrayStorage storage;
} EnbGhostByteArray;

typedef struct EnbGhostResManager {
    const void *vtable;
    const void *ref_list_vtable_04;
    void *owner_cursor_08;
    void *reserved_0c;
    u32 state_10;
    u8 tail_14[0x10];
} EnbGhostResManager;

typedef struct EnbGhostIterPair {
    s32 *id_ptr;
    s8 *flag_ptr;
} EnbGhostIterPair;

typedef struct EnbGhostManager {
    const void *vtable;
    u32 state_04;
    void *world_or_scene_08;
    EnbGhostResManager *res_mgr_0c;
    EnbDynArrayS32 id_array_10;
    EnbGhostByteArray flag_array_2c;
    EnbDynArrayPtr actor_array_48;
} EnbGhostManager;

/* SwC c4 */
typedef struct EnbPtrPair {
    void *first;
    void *second;
} EnbPtrPair;

typedef struct EnbAnchorVtable {
    u32 reserved_00[16];
    void *(*get_data)(void *self);
} EnbAnchorVtable;

typedef struct EnbSoundAnchorNode {
    const EnbAnchorVtable *vtable;
    u8 pad_04[0x2C];
    EnbVec3f pos;
} EnbSoundAnchorNode;

typedef struct EnbWorldAppRef {
    u8 pad_00[0x90C];
    u8 voice_init[4];
} EnbWorldAppRef;

typedef struct EnbWorldSub18Target {
    u8 pad_00[0x5C];
    void *value_5c;
} EnbWorldSub18Target;

typedef struct EnbWorldSub18Holder {
    u8 pad_00[0x18];
    EnbWorldSub18Target *inner_18;
} EnbWorldSub18Holder;

typedef struct EnbSceneLoadArgs {
    char scene_name[16];
    void *sfx_mgr;
} EnbSceneLoadArgs;

typedef struct EnbSceneFmtStr {
    char text[0x10];
} EnbSceneFmtStr;

typedef struct EnbWorldSpawnPoseOut {
    s32 spawn_id;
    EnbMat44 mat;
} EnbWorldSpawnPoseOut;

typedef struct EnbSceneMsgVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c;
    s32 (*dispatch_msg)(void *self, u32 packed_msg, s32 param1, s32 param2, s32 param3);
    u32 reserved_14[11];
    void *(*on_render_pass)(void *self, void *render_ctx);
    u32 reserved_44[2];
    s32 (*get_id)(void *self);
    u32 reserved_50;
    void *(*get_link_target)(void *self);
    void *(*get_anchor_obj)(void *self);
    u32 reserved_5c[4];
    void (*on_activate)(void *self);
    void (*on_event)(void *self, void *arg);
} EnbSceneMsgVtable;

typedef struct EnbScenePoseDesc {
    EnbVec4f pos;
    EnbVec3f rot;
    f32 pad_1c;
} EnbScenePoseDesc;

typedef struct EnbSceneFogMsg {
    s32 scene_id;
    s32 level;
    s32 save_flag;
} EnbSceneFogMsg;

typedef struct EnbSceneSoundMsg {
    s32 target_id;
    s32 base_sfx_id;
    s32 rand_range;
    s32 interrupt_flag;
} EnbSceneSoundMsg;

typedef struct EnbSceneVoiceSlotOwner {
    u8 pad_00[0x24];
    s32 bank_id;
} EnbSceneVoiceSlotOwner;

typedef struct EnbSceneAnchorNode {
    const EnbSceneMsgVtable *vtable;
    u8 pad_04[0x2C];
    EnbVec3f pos;
} EnbSceneAnchorNode;

typedef struct EnbGhostDispatchObj {
    const EnbSceneMsgVtable *vtable;
    u8 pad_04[0x0C];
    void *owner_10;
} EnbGhostDispatchObj;

typedef struct EnbGhostVoiceTarget {
    const EnbSceneMsgVtable *vtable;
    u8 pad_04[0x0C];
    void *scene_ptr;
    u8 pad_14[0x28];
    EnbSceneVoiceSlotOwner *owner_ptr;
    u8 pad_40[0xC0];
    EnbVec3f pos;
} EnbGhostVoiceTarget;

typedef struct EnbSceneDoorInfo {
    u8 pad_00[8];
    char name[32];
} EnbSceneDoorInfo;

typedef struct EnbSceneDoor {
    const EnbSceneMsgVtable *vtable;
    u8 pad_04[0x14];
    EnbSceneDoorInfo *info;
    u8 pad_1c[0xE4];
    EnbVec3f pos;
    u8 pad_10c[0x54];
} EnbSceneDoor;

typedef struct EnbSceneSpawnPoint {
    EnbVec3f pos;
    u8 tail_0c[0x14];
} EnbSceneSpawnPoint;

typedef struct EnbSceneSpawnEntry {
    EnbVec3f pos;
    u8 pad_0c[0x08];
    char name[0x3C];
} EnbSceneSpawnEntry;

typedef struct EnbSceneNavData {
    u8 pad_00[0x34];
    EnbSceneSpawnPoint *points;
    s32 point_count;
    u32 pad_3c;
    EnbSceneSpawnEntry *entries;
    s32 entry_count;
} EnbSceneNavData;

typedef struct EnbMapObjGroupNode {
    const void *vtable;
    const void *sub_vtable_04;
    u32 link_word_08;
    void *type_desc;
    u32 link_word_10;
    EnbRefCountedTarget *ref_target;
    EnbMapObjSubGroup sub_group;
} EnbMapObjGroupNode;

typedef struct EnbMapEnvLayerA {
    const void *vtable;
    char name_32[0x20];
    char id_str[0x10];
    EnbArrayStorage link_slots[2];
    EnbArrayStorage name_slots[2];
    EnbArrayStorage render_groups;
    EnbArrayStorage env_groups;
    EnbOwnedMemBuf mem_buf;
    u8 tail_8c[0x20];
} EnbMapEnvLayerA;

typedef struct EnbMapEnvLayerB {
    const void *vtable;
    EnbArrayStorage items;
} EnbMapEnvLayerB;

typedef struct EnbMapEnvLayerC {
    const void *vtable;
    u32 base_data_word;
    u32 base_count;
    u32 base_owned_word;
    void *entries_data;
    u32 entries_capacity;
    u8 owned_18;
    u8 pad_19[3];
} EnbMapEnvLayerC;

typedef struct EnbMapEnvLayerD {
    const void *vtable;
    u8 pad_04[0x0C];
    EnbArrayStorage items;
} EnbMapEnvLayerD;

typedef struct EnbGhostModelSub42B0 {
    const void *vtable_00;
    const void *vtable_04;
    u32 unit_a_data;
    u32 unit_a_capacity;
    u8 unit_a_owned;
    u8 pad_11[7];
    const void *vtable_18;
    const void *vtable_1c;
    const void *vtable_20;
    u32 unit_b_state_a;
    u32 unit_b_state_b;
    u32 unit_b_state_c;
    u32 unit_b_data;
    u32 unit_b_capacity;
    u8 unit_b_owned;
    u8 pad_39[3];
    u8 light_rig_3c[0x34];
} EnbGhostModelSub42B0;

typedef struct EnbGhostModelSystem {
    u8 draw_camera[0xA0];
    u8 camera_extra[0xF0];
    u8 zorder_table[0xA0];
    const void *path_vtable;
    EnbGhostPathChain path_chains[255];
    u8 pad_2a0c[0x14];
    u8 zorder_tail[0x1880];
    EnbGhostModelSub42B0 sub_42b0;
} EnbGhostModelSystem;

typedef struct EnbGhostSub4E60 {
    u8 pad_00[0x1C];
    f32 scale_1c;
    u8 active_flag;
    u8 pad_21[0x13];
    u8 dirty_flag;
    u8 pad_35[0x0B];
    void *debug_folder_4ea0;
    u8 pad_44[0x0C];
} EnbGhostSub4E60;

typedef struct EnbGhostDrawHookNode {
    const void *vtable;
    u8 pad_04[0x0C];
} EnbGhostDrawHookNode;

typedef struct EnbGhostStreamRefSlot {
    const void *vtable;
    u8 pad_04[0x08];
} EnbGhostStreamRefSlot;

typedef struct EnbGhostExtra4CE0 {
    u8 pad_00[0x0C];
    u32 vec0_w_bits;
    u8 tail_10[0x64];
} EnbGhostExtra4CE0;

typedef struct EnbGhostFogWrap {
    u32 header_flags;
    u32 clear_rgba;
    u8 fog_data[0x7C];
} EnbGhostFogWrap;

typedef struct EnbGhostSceneState {
    const EnbSceneMsgVtable *vtable;
    u8 pad_04[0x0C];
    EnbGhostModelSystem model_sys;
    u8 target_pool[0x810];
    u8 file_mgr_handle[0x14];
    EnbMapEnvLayerA env_layer_a;
    EnbGhostFogWrap fog_wrap_4bf0;
    EnbMapEnvLayerB env_layer_b;
    EnbSceneNavData *nav_data;
    s32 nav_count;
    EnbSceneDoor *doors;
    s32 door_count;
    EnbArrayStorage array_4c94;
    EnbArrayStorage array_4ca0;
    EnbMapObjGroupNode obj_group;
    EnbGhostExtra4CE0 extra_4ce0;
    EnbArrayStorage array_4d54;
    EnbArrayStorage array_4d60;
    u32 debug_handle_head;
    u32 debug_handle_tail;
    u32 debug_handle_state;
    EnbMapEnvLayerC env_layer_c;
    u8 pad_4d94[0x0C];
    EnbSceneFogParams fog_params;
    u8 pad_4e38[0x18];
    EnbGhostDrawHookNode draw_hook_4e50;
    EnbGhostSub4E60 tail_4e60;
} EnbGhostSceneState;

typedef struct EnbWorldVoiceSub {
    const EnbSceneMsgVtable *vtable;
    u8 pad_04[0x0C];
    EnbGhostSceneState *bound_scene;
    u8 pad_14[0x28];
    EnbSceneVoiceSlotOwner *owner_ptr;
    u8 pad_40[0xC0];
    EnbVec3f emitter_pos;
    u8 tail_10c[0x2044];
} EnbWorldVoiceSub;

typedef struct EnbWorldPtrVec {
    const void *vtable;
    const void *storage_vtable;
    void **data;
    s32 count;
    s32 capacity;
    void *inline_buf[32];
} EnbWorldPtrVec;

typedef struct EnbWorldSceneSlotA {
    const void *vtable;
} EnbWorldSceneSlotA;

typedef struct EnbWorldSceneSlotB {
    const void *vtable;
} EnbWorldSceneSlotB;

typedef struct EnbWorldSceneSlotC {
    const void *vtable;
    void *data;
    s32 count;
    s32 capacity;
    void *inline_buf[16];
} EnbWorldSceneSlotC;

typedef struct EnbWorldSceneRef {
    const void *vtable;
    u8 active_flag;
    u8 pad_05[3];
    EnbWorldSceneSlotC slot_08;
} EnbWorldSceneRef;

typedef struct EnbAudioSlotBase {
    const void *vtable;
} EnbAudioSlotBase;

typedef struct EnbWorldAudioVoiceSub {
    const void *vtable;
    u32 pad_04[3];
    void *data;
    s32 count;
    u8 owned;
    u8 pad_19[3];
} EnbWorldAudioVoiceSub;

typedef struct EnbWorldAudioEmitterSub {
    const void *vtable;
    u32 header_words[3];
    void *data;
    s32 count;
    u8 owned;
    u8 pad_19[3];
} EnbWorldAudioEmitterSub;

typedef struct EnbWorldAudioSub38 {
    EnbWorldAudioVoiceSub voice;
    EnbWorldAudioEmitterSub emitter;
} EnbWorldAudioSub38;

typedef struct EnbWorldAudioSub10 {
    u32 slot_data_word;
    u32 slot_capacity;
    u8 slot_owned;
    u8 pad_09[3];
    EnbWorldAudioSub38 sub_0c;
} EnbWorldAudioSub10;

typedef struct EnbWorldAudioTailSlot {
    const void *vtable;
    const void *sub_vtable;
    void *items;
    s32 count_0c;
    s32 cap_10;
    u32 inline_buf[2];
} EnbWorldAudioTailSlot;

typedef struct EnbWorldAudioBankGroup {
    const void *vtable;
    EnbArrayStorage array_04;
    EnbWorldAudioSub10 sub_10;
    EnbWorldAudioTailSlot slot_54;
} EnbWorldAudioBankGroup;

typedef struct EnbWorldSceneMgrState {
    EnbArrayStorage array_00;
    u32 pad_0c;
    s32 spawn_id;
    u8 pad_14[0x0C];
    EnbMat44 spawn_mat;
} EnbWorldSceneMgrState;

typedef struct EnbWorldStateList {
    const void *vtable;
    u8 head_04[0x0C];
    u8 entry_10[0x38];
    u8 sub_48[0x20];
    u8 tail_68[0x30];
} EnbWorldStateList;

typedef struct EnbWorldScenePtrList {
    const void *vtable;
    struct EnbGhostSceneAccessView **items;
    s32 count;
    s32 capacity;
    struct EnbGhostSceneAccessView *inline_buf[5];
} EnbWorldScenePtrList;

typedef struct EnbWorldCore {
    const void *vtable;
    const void *sub_vtable_04;
    u32 pad_08;
    u32 pad_0c;
    EnbWorldVoiceSub voice_sub;
    EnbWorldScenePtrList scene_ptrs;
    void *sfx_mgr;
    EnbWorldStateList state_list;
    EnbWorldSceneMgrState scene_mgr;
    EnbWorldAudioBankGroup sound_core;
    EnbDocument *doc_ptr;
    EnbWorldPtrVec scene_list_22f4;
    EnbGhostSceneState *active_scene;
    EnbWorldSceneRef scene_ref;
} EnbWorldCore;

typedef struct EnbSfxActiveSlot {
    u32 pad_00;
    EnbOwnedMemBuf items;
} EnbSfxActiveSlot;

typedef struct EnbSfxManagerObj {
    const void *vtable;
    EnbArrayStorage array_04;
    EnbArrayStorage array_10;
    EnbArrayStorage array_1c;
    EnbSfxActiveSlot slot_28;
} EnbSfxManagerObj;

typedef struct EnbGhostStreamTrackNode {
    const void *vtable;
    const void *sub_vtable_04;
    u32 track_a_head;
    u32 track_a_tail;
    u32 track_a_data;
    u32 track_a_capacity;
    u8 track_a_owned;
    u8 pad_19[3];
    const void *vtable_1c;
    u32 track_b_head;
    u32 track_b_tail;
    u32 track_b_data;
    u32 track_b_capacity;
    u8 track_b_owned;
    u8 pad_31[3];
    u8 tail_34[0x08];
} EnbGhostStreamTrackNode;

typedef struct EnbGhostStateSub {
    const void *vtable;
    void *data;
    s32 count;
    s32 capacity;
    u32 inline_buf[4];
} EnbGhostStateSub;

typedef struct EnbGhostStateEntryInit {
    const void *vtable;
    u32 primary_head_a;
    u32 primary_head_b;
    u32 primary_head_c;
    u32 array_a_data;
    u32 array_a_capacity;
    u8 array_a_owned;
    u8 pad_19[3];
    const void *sub_vtable_1c;
    u32 secondary_head_a;
    u32 secondary_head_b;
    u32 secondary_head_c;
    u32 array_b_data;
    u32 array_b_capacity;
    u8 array_b_owned;
    u8 pad_35[3];
} EnbGhostStateEntryInit;

typedef struct EnbGhostSoundPairSub {
    u8 pad_00[0x30];
    EnbWorldAudioTailSlot slot_30;
    u8 pad_4c[0x08];
} EnbGhostSoundPairSub;

typedef struct EnbMi3ObjVtable {
    u32 reserved_00[4];
    void (*destroy_inner)(void *self);
} EnbMi3ObjVtable;

typedef struct EnbMi3ObjSlot {
    const EnbMi3ObjVtable *vtable;
} EnbMi3ObjSlot;

typedef struct EnbGhostEffectTableCore {
    const void *vtable;
    const void *sub_vtable_04;
    u32 sub_state_word;
    u32 table_state;
    u8 pad_10[0x0C];
    EnbMi3ObjSlot mi3_obj_1c;
    u8 mem_buf_20[0x10];
    u8 mem_buf_30[0x10];
    u8 mem_buf_40[0x10];
    u8 mem_buf_50[0x10];
    u32 pad_60;
    u8 archive_64[0x30];
    u8 table_94[0x74];
    u8 stream_slots_108[8][0x110];
    u8 sound_slot_988[4];
    u8 sound_sub_98c[0x0C];
    u8 pad_998[0x13C];
} EnbGhostEffectTableCore;

typedef struct EnbGhostEffectHolder10 {
    const void *vtable;
    u8 pad_04[0x0C];
} EnbGhostEffectHolder10;

typedef struct EnbGhostRenderUnit1690 {
    const void *vtable;
    u8 inner_04[0x980];
} EnbGhostRenderUnit1690;

typedef struct EnbGhostModelBundle {
    const void *vtable;
    const void *sub_vtable_04;
    u32 link_word_08;
    void *type_desc;
    u32 link_word_10;
    EnbRefCountedTarget *ref_target;
    EnbWorldTrackGroup track_group;
    u8 pad_2c[0x54];
    const void *ui_vtable_80;
    const void *ui_sub_84;
    u8 ui_loader_88[0x96C];
    u8 ui_archive_9f4[0x20];
    u8 ui_track_a14[0x3C];
    u8 ui_sub_a50[0x30];
    EnbGhostModelBind model_bind_a80;
    u8 pad_adc[0x14];
    EnbGhostEffectHolder10 effect_holder_af0;
    EnbGhostEffectTableCore effect_table_b00;
    EnbGhostSoundPairSub sound_pair_15d4;
    u8 sub_1628[0x68];
    EnbGhostRenderUnit1690 render_unit_1690;
    u8 stay_sub_2014[0x20];
    u8 ref_list_2034[0x0C];
    u8 viewport_2040[0xA0];
    EnbArrayStorage trail_slots_20e0;
    u8 tail_20ec[4];
} EnbGhostModelBundle;

typedef struct EnbGhostDrawRef {
    void *target;
    u8 pad_04[0x0C];
    EnbVec4f pos;
    void *hit_a;
    void *hit_b;
} EnbGhostDrawRef;

typedef struct EnbGhostRayQuery {
    void *target;
    u8 pad_04[0x18];
    f32 scale_1c;
    u8 pad_20[0x0C];
    f32 scale_2c;
    u8 hit_flag;
    u8 pad_31[3];
    void *hit_a;
    u8 pad_38[0x08];
    EnbVec3f out_pos;
    f32 scale_4c;
    s32 hit_idx;
    void *hit_b;
    u8 pad_58[8];
} EnbGhostRayQuery;


/* Super-Wave D Types (field.h) */

/* SwD c1 */
typedef struct EnbGhostLightColor {
    union {
        u32 rgba;
        struct {
            u8 r;
            u8 g;
            u8 b;
            u8 a;
        } ch;
    };
} EnbGhostLightColor;

typedef struct EnbGhostLightEntry {
    const void *vtable;
    u32 reserved_04[3];
    EnbMat44 mat;
    s32 slot_id;
    EnbGhostLightColor color;
    u32 reserved_58[2];
} EnbGhostLightEntry;

typedef struct EnbGhostLightListObj {
    const void *vtable;
    const void *sub_vtable;
    EnbGhostLightEntry *entries;
    s32 capacity;
    u8 owned;
    u8 pad_11[3];
    s32 count;
    u8 reserved_18[0x0C];
} EnbGhostLightListObj;

typedef struct EnbGhostShadowItem {
    const void *vtable;
    u32 reserved_04[3];
    EnbMat44 mat;
    f32 start_angle;
    f32 end_angle;
    f32 radius;
    f32 half_height;
    u32 rgba;
    u32 reserved_64[3];
} EnbGhostShadowItem;

typedef struct EnbGhostShadowAllocSlot {
    EnbGhostShadowItem *data;
    s32 capacity;
    u8 owned;
    u8 pad_09[3];
} EnbGhostShadowAllocSlot;

typedef struct EnbGhostShadowArraySub {
    const void *vtable;
    EnbGhostShadowItem *items;
    s32 count;
    s32 capacity;
    EnbGhostShadowAllocSlot alloc;
} EnbGhostShadowArraySub;

typedef struct EnbGhostShadowGroupObj {
    const void *vtable;
    const void *sub_vtable;
    EnbGhostShadowArraySub array_sub;
} EnbGhostShadowGroupObj;

typedef struct EnbGhostRenderQuad {
    const void *vtable;
    EnbVec3f p0;
    EnbVec3f p1;
    EnbGhostLightColor color;
} EnbGhostRenderQuad;

typedef struct EnbGhostRenderChannelObj {
    const void *vtable;
    const void *sub_vtable;
    EnbGhostRenderQuad *entries;
    s32 capacity;
    u8 owned;
    u8 pad_11[3];
    s32 count;
} EnbGhostRenderChannelObj;

/* SwD c2 */
/* Super-Wave D Cluster C2: Ghost Manipulator & Sound/VMD Subtypes */

typedef struct EnbGhostRangeOut {
    f32 distance;
    EnbVec4f dir;
} EnbGhostRangeOut;

typedef struct EnbGhostRangeLeaf {
    u8 pad_00[0x08];
    f32 max_z;
} EnbGhostRangeLeaf;

typedef struct EnbGhostRangeSub {
    u8 pad_00[0x38];
    const EnbGhostRangeLeaf *sub_38;
} EnbGhostRangeSub;

typedef struct EnbGhostVmdNodeList {
    u8 pad_00[0xB8];
    const EnbGhostRangeSub *sub_b8;
} EnbGhostVmdNodeList;

typedef struct EnbGhostTargetInfo {
    EnbVec4f pos;
    void *ref_obj;
    u8 active;
    u8 pad_11[3];
    f32 min_dist;
    f32 active_dist;
    f32 max_dist;
} EnbGhostTargetInfo;

typedef struct EnbGhostManipAreaA {
    f32 radius;
    f32 half_height;
} EnbGhostManipAreaA;

typedef struct EnbGhostManipAreaB {
    f32 min_angle;
    f32 max_angle;
    f32 sight_range;
    f32 box_width;
    f32 box_height;
} EnbGhostManipAreaB;

typedef struct EnbGhostManipRouteTable {
    u8 pad_00[0x28];
    f32 min_dist;
    f32 max_dist;
    f32 active_dist;
    f32 step_dist;
    u8 pad_38[0x10];
    EnbGhostManipAreaA event_a_entry;
    u8 pad_50[0x08];
    EnbGhostManipAreaB event_b_entry;
    u8 pad_6c[0x14];
    f32 bounds[6];
} EnbGhostManipRouteTable;

typedef struct EnbGhostRenderMatrixPair {
    EnbMat44 local_mtx;
    EnbMat44 world_mtx;
    u8 dirty_flag;
    u8 pad_81[3];
} EnbGhostRenderMatrixPair;

typedef struct EnbGhostTransformParams {
    EnbVec3f rotation;
    EnbVec3f translation;
} EnbGhostTransformParams;

typedef struct EnbGhostManipModelVtable {
    u32 reserved_00[7];
    void (*slot_1c)(void *self, s32 param);
    u32 reserved_20[12];
    f32 (*get_range_dist)(void *self);
    u32 reserved_54[2];
    void (*apply_transform)(void *self, const EnbMat44 *local_mtx, const EnbMat44 *world_mtx, s32 flag);
    u32 reserved_60[13];
    s32 (*is_hidden)(void *self);
    u32 reserved_98[3];
    void (*step_model)(void *self, f32 dt);
} EnbGhostManipModelVtable;

typedef struct EnbGhostManipModelObj {
    const EnbGhostManipModelVtable *vtable;
} EnbGhostManipModelObj;

typedef struct EnbGhostSlot18Vtable {
    u32 reserved_00[6];
    s32 (*slot_18)(void *self, void *arg);
    void (*slot_1c)(void *self, s32 param);
} EnbGhostSlot18Vtable;

typedef struct EnbGhostSlot18Target {
    const EnbGhostSlot18Vtable *vtable;
} EnbGhostSlot18Target;

typedef struct EnbGhostManipCamVtable {
    u32 reserved_00[2];
    void (*submit_cam)(void *self, void *render_ctx);
    u32 reserved_0c;
    s32 (*is_in_view)(void *self, void *actor);
    u32 reserved_14[2];
    s32 (*is_alt_bounds)(void *self);
} EnbGhostManipCamVtable;

typedef struct EnbGhostManipCamObj {
    const EnbGhostManipCamVtable *vtable;
} EnbGhostManipCamObj;

typedef struct EnbGhostManipRenderCtx {
    u8 pad_00[0x60];
    EnbMat44 view_mtx;
} EnbGhostManipRenderCtx;

typedef struct EnbGhostModelRefProbe {
    const void *table_ptr;
    void *model_obj;
} EnbGhostModelRefProbe;

typedef struct EnbGhostManipVmdNode {
    u8 pad_00[0x30];
    EnbVec3f pos;
} EnbGhostManipVmdNode;

typedef struct EnbGhostManipVmdCtrl {
    u8 pad_00[0x08];
    EnbGhostManipVmdNode *target_node;
    u8 pad_0c[0x1C];
    const EnbGhostManipVmdNode *bone_pose;
    u8 pad_2c[0x04];
    u8 state_byte;
    u8 pad_31[0x2FF];
    const EnbGhostVmdNodeList *range_root;
} EnbGhostManipVmdCtrl;

typedef struct EnbGhostVisibilityHookVtable {
    u32 reserved_00[17];
    void (*set_flag)(void *self, s32 enabled);
} EnbGhostVisibilityHookVtable;

typedef struct EnbGhostVisibilityHook {
    const EnbGhostVisibilityHookVtable *vtable;
    const void *sub_vtable_or_obj;
    const void *pos_ref;
    f32 min_range;
    f32 max_range;
} EnbGhostVisibilityHook;

typedef struct EnbGhostManipHook {
    const void *vtable;
    const void *sub_vtable;
    const EnbVec3f *pos_ptr;
    f32 radius;
    f32 half_height;
} EnbGhostManipHook;

typedef struct EnbGhostSoundKeyNode {
    u8 stride;
    u8 value;
} EnbGhostSoundKeyNode;

typedef struct EnbGhostSoundEvalCursor {
    EnbGhostSoundKeyNode *cur_node;
    EnbGhostSoundKeyNode *end_node;
    u8 changed_flag;
    u8 pad_09[3];
} EnbGhostSoundEvalCursor;

typedef struct EnbGhostSoundSlot {
    u32 pad_00;
    u32 active_flag;
    u32 pad_08;
    f32 timer;
    u8 mode;
    u8 loop_flag;
    u8 pad_12[2];
} EnbGhostSoundSlot;

typedef struct EnbGhostSoundRefVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    void (*clear)(void *self);
    void (*release)(void *self);
} EnbGhostSoundRefVtable;

typedef struct EnbGhostSoundRefHandle {
    const EnbGhostSoundRefVtable *vtable;
    void *buf_ptr;
    void *end_ptr;
    u8 owned_flag;
    u8 pad_0d[3];
} EnbGhostSoundRefHandle;

typedef struct EnbGhostManipScene {
    u8 pad_00[0x4CAC];
    u8 target_mgr_4cac[0x1B4];
    u8 tail_4e60[0x10];
} EnbGhostManipScene;

typedef struct EnbGhostManipActorVtable {
    u32 reserved_00[4];
    s32 (*can_step_sound)(void *self, void *actor);
    u32 reserved_14[14];
    s32 (*get_id)(void *self);
    u32 reserved_50[3];
    s32 (*can_interact)(void *self);
    u32 reserved_60[2];
    s32 (*should_draw)(void *self);
    u32 reserved_6c[4];
    s32 (*check_visibility)(void *self, const EnbVec3f *pos);
} EnbGhostManipActorVtable;

typedef struct EnbGhostManipActor {
    const EnbGhostManipActorVtable *vtable;
    const void *sub_vtable;
    u32 flags;
    void *type_id_0c;
    EnbGhostManipScene *scene;
    void *ref_target_14;
    s32 ghost_id;
    char name_str[32];
    const EnbGhostManipRouteTable *route_tbl;
    f32 speed_scale;
    const EnbGhostManipAreaA *event_a;
    const EnbGhostManipAreaB *event_b;
    u32 pad_4c;
    EnbMat44 local_mtx;
    EnbMat44 world_mtx;
    u32 state_flags_d0;
    u8 pad_d4[0x0C];
    EnbArrayStorage mi3_array;
    void *vmd_ctrl;
    EnbGhostSoundSlot *sound_slots;
    s32 sound_slot_count;
    u8 sound_pad[0x48];
    EnbMat44 probe_mtx;
    u8 dirty_flag;
    u8 pad_181[0x0F];
    EnbGhostManipHook range_hook;
    void *model_obj;
} EnbGhostManipActor;

typedef struct EnbGhostSetupConfig {
    u8 pad_00[0x38];
    const void *sound_cfg;
} EnbGhostSetupConfig;

typedef struct EnbGhostSubFlagHolder {
    u8 pad_00[0x08];
    EnbGhostManipActor *owner;
} EnbGhostSubFlagHolder;

typedef struct EnbGhostSceneSubAObj {
    const void *vtable;
    u8 pad_04[0x0C];
    u32 count;
    const void *sub_vtable;
} EnbGhostSceneSubAObj;

typedef struct EnbGhostRelaySub480 {
    u8 pad_00[0x30];
    void *mtx_ptr;
} EnbGhostRelaySub480;

typedef struct EnbGhostRelayTargetVtable {
    u32 reserved_00[2];
    void (*update_pose)(void *self, void *sub);
} EnbGhostRelayTargetVtable;

typedef struct EnbGhostRelayTarget {
    const EnbGhostRelayTargetVtable *vtable;
    u8 pad_04[0x47C];
    EnbGhostRelaySub480 *sub_480;
} EnbGhostRelayTarget;

typedef struct EnbGhostU32Array {
    u32 *items;
    s32 count;
    u32 capacity;
} EnbGhostU32Array;

typedef struct EnbGhostU8Array {
    u8 *items;
    s32 count;
    u32 capacity;
} EnbGhostU8Array;

typedef struct EnbGhostU32Buf {
    void **items;
    s32 count;
    u32 capacity;
} EnbGhostU32Buf;

/* SwD c3 */
/* Super-Wave D Cluster C3 Types (field.h) */

typedef struct EnbHitTriVertex {
    s16 vertex_idx;
    s16 edge_flags;
} EnbHitTriVertex;

typedef struct EnbHitTriangle {
    EnbHitTriVertex verts[3];
    u32 pad_0c;
    s16 normal_idx;
    u8 mat_idx;
    u8 pad_13;
} EnbHitTriangle;

typedef struct EnbHitNormalPlane {
    EnbVec3f normal_vec;
    u8 axis_perm[4];
} EnbHitNormalPlane;

typedef union EnbHitSurfaceSlot {
    const char *name_ptr;
    u32 surface_id;
} EnbHitSurfaceSlot;

typedef union EnbHitEventSlot {
    const char *event_str;
    s32 event_id;
} EnbHitEventSlot;

typedef struct EnbHitMaterial {
    EnbHitSurfaceSlot surface;
    EnbHitEventSlot event_info;
} EnbHitMaterial;

typedef struct EnbHitBspNode {
    u16 tri_count;
    u16 flags_02;
    union {
        struct EnbHitBspNode *right;
        void *right_raw;
    };
    union {
        struct EnbHitBspNode *extra;
        void *extra_raw;
    };
    union {
        EnbHitTriangle *next_0c;
        void *next_raw;
    };
    u8 bounds_10[0x40];
    EnbHitTriangle triangles[1];
} EnbHitBspNode;

typedef struct EnbHitMesh {
    u8 reserved_00[0x44];
    EnbHitBspNode *bsp_root;
    s32 vert_count;
    EnbVec4f *verts;
    s32 plane_count;
    EnbHitNormalPlane *planes;
    s32 color_count;
    u32 *colors;
} EnbHitMesh;

typedef struct EnbHitModelHeader {
    u32 magic;
    u8 reserved_04[0x08];
    s32 material_count;
    s32 mesh_count;
    u8 reserved_14[0x0C];
    EnbHitMaterial *materials;
    EnbHitMesh *meshes;
    u32 relocated;
} EnbHitModelHeader;

typedef struct EnbHitDrawCtx {
    const EnbHitModelHeader *model;
    const EnbMat44 *vis_matrices;
    s32 mesh_idx;
    u8 mesh_vis;
    u8 pad_0d[3];
} EnbHitDrawCtx;

typedef struct EnbGhostExtra4CE0Box {
    EnbMat44 dir_mat;
    EnbVec4f color_vecs[3];
} EnbGhostExtra4CE0Box;

typedef struct EnbGhostTypeDesc {
    s32 vtable_word;
    s32 ref_count;
    s32 tag;
    s32 sound_id;
    u8 timeout_armed;
    u8 keepalive_flag;
    u8 pad_12[2];
} EnbGhostTypeDesc;

typedef struct EnbGhostSubsysEntry {
    const void *vtable;
    u8 body_04[0x1C];
} EnbGhostSubsysEntry;

typedef struct EnbGhostSubsys {
    const void *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[8];
    EnbArrayStorage entries;
    u8 reserved_1c[0xC48];
    u32 state_flags;
    u8 reserved_c68[0x0C];
    void *type_id_c74;
} EnbGhostSubsys;

typedef struct EnbSceneTable7cObj {
    u8 reserved_00[0x24];
    EnbArrayStorage entries_24;
    EnbOwnedMemBuf mem_buf_30;
} EnbSceneTable7cObj;

typedef struct EnbGhostWorldSubBase {
    const void *vtable;
    EnbOwnedMemBuf mem_buf_04;
    u8 reserved_14[0x1C];
} EnbGhostWorldSubBase;

typedef struct EnbGhostWorldRegionNode {
    const void *vtable;
    EnbOwnedMemBuf mem_buf_04;
    u8 reserved_14[0x1C];
    EnbSceneTable7cObj table_30;
    EnbArrayStorage entries_70;
    u8 reserved_7c[0x230];
    EnbSceneArchiveObj stream_2ac;
    u8 reserved_2b0[0x114];
    EnbSceneArchiveObj sub_3c4;
    u8 reserved_3c8[8];
    EnbOwnedMemBuf mem_buf_3d0;
    EnbArrayStorage entries_3e0;
} EnbGhostWorldRegionNode;

typedef struct EnbGhostCamWrapper {
    const void *vtable;
    u32 reserved_04;
    EnbGhostWorldRegionNode node_08;
} EnbGhostCamWrapper;

/* SwD c4 */
/* ---- Super-Wave D C4 Types (Field / Scene) ---- */
typedef struct EnbProfileScopeToken {
    u32 opaque[4];
} EnbProfileScopeToken;

typedef struct EnbGhostSceneObjVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    s32 (*load_file)(void *self, const char *path);
    u32 reserved_10[4];
    void (*step_frame)(void *self);
    u32 reserved_24;
    void (*step_anim)(void *self, f32 dt);
    u32 reserved_2c[6];
    const char *(*get_name)(void *self);
    u32 reserved_48[7];
    void (*apply_map_env)(void *self, void *model_sys, void *renderer);
    void (*set_spawn_pose)(void *self, const void *pose_desc);
    void (*on_attach)(void *self, void *scene);
    void (*on_detach)(void *self, void *scene);
    void (*step_fixed)(void *self, f32 dt);
} EnbGhostSceneObjVtable;

typedef struct EnbSceneMsgSlotObj {
    const EnbGhostSceneObjVtable *vtable;
    u32 reserved_04[3];
    void *owner_scene;
} EnbSceneMsgSlotObj;

typedef struct EnbGhostSubNodeBase {
    const void *vtable;
    void *owner;
    u32 reserved_08;
    u32 reserved_0c;
    u32 reserved_10;
} EnbGhostSubNodeBase;

typedef struct EnbGhostLoaderSubVtable {
    u32 reserved_00[4];
    void (*destroy)(void *self);
} EnbGhostLoaderSubVtable;

typedef struct EnbGhostTrailNodeVtable {
    u32 reserved_00[4];
    void (*init)(void *self);
} EnbGhostTrailNodeVtable;

typedef struct EnbGhostRenderSlotNode {
    const void *vtable;
    u32 reserved_04[3];
    const void *trail_node_vtable;
    u32 ui_elem_slot[3];
    u32 ui_node_a[3];
    u32 ui_node_b[3];
    u32 ui_ptr_slot[3];
    u32 storage_slot[3];
    u8 tail_50[0x60];
} EnbGhostRenderSlotNode;

typedef struct EnbGhostSceneObjRoot {
    const void *vtable;
    const void *sub_vtable;
    void *type_desc;
    u32 reserved_0c;
    EnbRefCountedTarget *ref_target;
    u8 ref_pad[0x0C];
    u32 reserved_20;
    u32 reserved_24;
    u8 active_flag;
    u8 pad_29[3];
    const void *loader_sub_vtable;
    u8 loader_sub_data[0x14];
    const void *sound_slot_vtable;
    u32 sound_sub_48;
    u32 sound_word_4c;
    u8 sound_flag_50;
    u8 pad_51[3];
    u8 mi3_player[0x14];
    const void *sound_slot_tail_vtable;
    u32 sound_word_6c;
    const void *sound_ref_vtable;
    u8 tail_74[0x4C];
    EnbArrayStorage mi3_array;
    u8 pad_cc[0x58];
    EnbGhostSubNodeBase sub_node_c;
    EnbGhostSubNodeBase sub_node_d;
    u8 sub_node_d_pad[4];
    EnbGhostSubNodeBase sub_node_b;
    EnbGhostSubNodeBase vmd_filter;
    u32 tail_state;
} EnbGhostSceneObjRoot;

typedef struct EnbPtrArrayCursor {
    const void *vtable;
    void **items;
    s32 count;
    s32 capacity;
} EnbPtrArrayCursor;

typedef struct EnbGhostTargetPoolHead {
    u8 pad_00[0x18];
    s32 render_count;
    u8 tail_1c[0x7F4];
} EnbGhostTargetPoolHead;

typedef struct EnbGhostRenderCamItem {
    u32 reserved_00;
    u8 sub_04[0x1C];
    EnbVec4f world_pos;
    f32 scale_2c;
} EnbGhostRenderCamItem;

typedef struct EnbGhostAudioTagNode {
    const void *vtable;
    void *model_sys_ptr;
} EnbGhostAudioTagNode;

typedef struct EnbSceneEmitterHandle {
    void *active_handle;
    u32 emitter_state;
    u32 emitter_param;
} EnbSceneEmitterHandle;

typedef struct EnbSceneFogProfile {
    union {
        u32 ambient_rgba;
        u8 ambient_bytes[4];
    };
    union {
        u32 clear_rgba;
        u8 clear_bytes[4];
    };
    s32 contrast_lo;
    s32 contrast_hi_a;
    s32 contrast_hi_b;
    s32 contrast_max;
    EnbVec4f fog_keyframes[4];
    union {
        u32 fog_back_rgba;
        u8 fog_back_bytes[4];
    };
    union {
        u32 cam_fog_color_u32;
        u8 cam_fog_bytes[4];
    };
    u32 ambient_copy_rgba;
    union {
        u32 cam_ambient_rgba;
        u8 cam_ambient_bytes[4];
    };
    union {
        u32 cam_ambient_fog_lv1_rgba;
        u8 cam_ambient_lv1_bytes[4];
    };
    u8 flags_byte;
    u8 pad_6d[3];
    u8 mirror_exists;
    u8 pad_71[3];
    EnbVec3f mirror_pos;
    s32 mirror_plane_id;
} EnbSceneFogProfile;

typedef struct EnbSceneRefHandle {
    const void *vtable;
    void *target;
    u8 pad_08[8];
} EnbSceneRefHandle;

typedef struct EnbMonitorCamSlot {
    u8 raw[0x1480];
} EnbMonitorCamSlot;

typedef struct EnbSceneFogCtrlView {
    EnbSceneFogParams params;
    void *ambient_target;
    u8 pad_8c[0x14];
    u8 blended_ambient_rgb[4];
    u8 blended_cam_ambient_rgb[4];
    u8 tail_a8[8];
} EnbSceneFogCtrlView;

typedef struct EnbMapEnvLayerView {
    const void *vtable;
    char name_32[0x20];
    char id_str[0x10];
    EnbArrayStorage link_slots[2];
    EnbArrayStorage name_slots[2];
    EnbArrayStorage render_groups;
    EnbArrayStorage env_groups;
    union {
        void *res_dir;
        u8 mem_buf_raw[4];
    };
    s32 mem_buf_count;
    u8 mem_buf_tail[8];
    u8 fmg_bank[0x20];
} EnbMapEnvLayerView;

typedef struct EnbMapEnvLinkNode {
    u8 raw[0x96C];
} EnbMapEnvLinkNode;

typedef struct EnbMapEnvModelSlot {
    u8 raw[0xEA0];
} EnbMapEnvModelSlot;

typedef struct EnbSceneIniBufferObj {
    union {
        EnbIniTextParser parser;
        struct {
            const void *stream_vtable;
            u8 pad_04[0x328];
        };
        struct {
            const void *parser_vtable;
            u8 pad_parser_04[0x218];
            union {
                EnbOwnedMemBuf buf;
                const void *raw_vt;
            } aux_buf;
            u8 pad_parser_22c[0x100];
        };
    };
    u8 pad_32c[4];
    u8 file_buf[0x200];
} EnbSceneIniBufferObj;

typedef struct EnbSceneMapLayoutEntry {
    s32 kind;
    s32 model_id;
    char map_name[0x10];
    char name[0x20];
    s32 msg_id;
    s32 msg_id_cam;
    EnbVec3f pos;
    EnbVec3f ang;
    f32 scale_w;
    u8 event_check_flags;
    u8 pad_59[3];
    s32 event_check_mode;
    EnbVec3f area_offset;
    f32 area_radius;
    f32 area_height;
    f32 min_angle;
    f32 max_angle;
    f32 accept_dist;
    f32 accept_dist_cam;
    s32 ctrl_id;
    u8 tail_84[0x18];
} EnbSceneMapLayoutEntry;

typedef struct EnbSceneCharaLayoutEntry {
    s32 model_id;
    char name[0x20];
    s32 damage_value;
    EnbVec3f pos;
    EnbVec3f ang;
    f32 damage_radius;
    f32 dead_radius;
    u32 pad_48;
    union {
        s32 ctrl_id;
        void *ctrl_ptr;
    };
} EnbSceneCharaLayoutEntry;

typedef struct EnbSceneCamLayoutEntry {
    char name[0x20];
    EnbVec3f pos;
    EnbVec3f ang;
    f32 zoom;
    f32 zoom_min;
    f32 zoom_max;
    f32 ang_x_min;
    f32 ang_x_max;
    f32 ang_y_min;
    f32 ang_y_max;
    s32 ctrl_id;
    u8 tail_58[0x18];
} EnbSceneCamLayoutEntry;

typedef struct EnbSceneMonitorLayoutEntry {
    EnbVec3f pos;
    s32 res_count;
    EnbArrayStorage res_names;
    u8 tail_1c[4];
} EnbSceneMonitorLayoutEntry;

typedef struct EnbSceneEntrance {
    char comment[0x20];
    EnbVec3f pos;
    f32 rot_y;
    char exit_scene_name[0x10];
    s32 exit_entrance_id;
    f32 scale_w;
    u8 tail_48[0x08];
} EnbSceneEntrance;

typedef struct EnbSceneStandPos {
    char name[0x20];
    EnbVec3f pos;
    EnbVec3f ang;
    s32 pos_id;
    f32 scale_w;
    u8 tail_40[0x10];
} EnbSceneStandPos;

typedef struct EnbSceneLayoutData {
    const void *vtable;
    EnbArrayStorage map_parts;
    EnbArrayStorage objects;
    EnbArrayStorage charas;
    EnbArrayStorage cameras;
    EnbArrayStorage monitors;
    EnbArrayStorage entrances;
    EnbArrayStorage stand_pos;
} EnbSceneLayoutData;

typedef struct EnbSceneObjectAudioRef {
    u8 pad_00[0x5C];
    s32 ctrl_id;
    u8 pad_60[0x40];
} EnbSceneObjectAudioRef;

typedef struct EnbSceneCharaAudioRef {
    u8 pad_00[0x10];
    char name[0x20];
    u8 pad_30[0x20];
} EnbSceneCharaAudioRef;


/* Super-Wave E Types (field.h) */

/* SwE c1 */
/* ---- Super-Wave E C1 Types (Field) ---- */
typedef struct EnbGhostRegionEntryBase {
    const void *vtable;
} EnbGhostRegionEntryBase;

typedef struct EnbGhostTable7cSub {
    const void *vtable;
    u32 header_state_a;
    u32 header_state_b;
    EnbOwnedMemBuf mem_buf_0c;
    EnbArrayStorage entries_1c;
    u32 tail_state_a;
    u32 tail_state_b;
} EnbGhostTable7cSub;

typedef struct EnbGhostCamAuxNode {
    const void *vtable;
    EnbOwnedMemBuf mem_buf_04;
    u8 reserved_14[0x5C];
    EnbChannelDescriptor channel_70;
    u8 reserved_7c[0x230];
    EnbInlineByteStream stream_2ac;
    u8 reserved_300[0xC4];
    EnbGhostTable7cSub sub_3c4;
    u8 reserved_3f4[0x11C];
    u8 rect_510[0x10];
} EnbGhostCamAuxNode;

typedef struct EnbGhostCamAuxObj {
    const void *vtable;
    u32 reserved_04;
    EnbGhostCamAuxNode node_08;
} EnbGhostCamAuxObj;

typedef struct EnbGhostWorldRegionNodeExt {
    const void *vtable;
    EnbOwnedMemBuf mem_buf_04;
    u8 reserved_14[0x3C];
    u32 node_state_word;
    EnbArrayStorage entries_54;
    EnbOwnedMemBuf mem_buf_60;
} EnbGhostWorldRegionNodeExt;

typedef struct EnbGhostDrawSubObj {
    const void *vtable;
    const void *draw_base_vtable;
} EnbGhostDrawSubObj;

typedef struct EnbGhostActorQueryVtable {
    void *reserved_00[20];
    s32 (*query_state)(void *self, s32 mode);
} EnbGhostActorQueryVtable;

typedef struct EnbGhostActorQueryObj {
    const EnbGhostActorQueryVtable *vtable;
    u32 query_state_word;
    u8 flags_08;
    u8 pad_09[3];
} EnbGhostActorQueryObj;

typedef struct EnbMonitorCamSlotArrayHost {
    EnbMonitorCamSlot *slots;
} EnbMonitorCamSlotArrayHost;

typedef struct EnbMonitorSceneHost {
    u8 reserved_00[0x4CA0];
    EnbMonitorCamSlot *monitor_cams;
    s32 monitor_cam_count;
} EnbMonitorSceneHost;

typedef struct EnbMonitorWorldState {
    u8 reserved_00[0x2220];
    u8 sub_2220[0x10];
    u32 active_cam_tag_2230;
    u8 pad_2234[0x0C];
    EnbMat44 active_cam_mat_2240;
} EnbMonitorWorldState;

/* SwE c2 */
/* Super-Wave E Cluster C2: Stay Resource Loader, Archive & Typed Arrays */
typedef struct EnbStayResSubObjVtable {
    u32 reserved_00[3];
    void (*load_or_bind)(void *self, const void *arg);
} EnbStayResSubObjVtable;

typedef struct EnbStayResSubSlotView {
    const EnbStayResSubObjVtable *vtable;
} EnbStayResSubSlotView;

typedef struct EnbDebugDrawSlotView {
    const void *vtable;
    u8 pad_04[0x14];
} EnbDebugDrawSlotView;

typedef struct EnbSceneNameBufView {
    const void *vtable;
    u32 reserved_04;
    u32 reserved_08;
    u8 active_0c;
    u8 pad_0d[3];
    char text[32];
} EnbSceneNameBufView;

typedef struct EnbStaySlotB0View {
    const void *vtable;
    u32 header_state_a;
    u32 header_state_b;
    EnbOwnedMemBuf buf_0c;
    void *data_1c;
    s32 count_20;
    u8 owned_24;
    u8 pad_25[3];
    void *tail_ptr;
    u32 tail_state;
} EnbStaySlotB0View;

typedef struct EnbStayResHolderView {
    const void *vtable;
    EnbArrayStorage owned_bufs;
    EnbSceneNameBufView tex_buf;
    EnbStaySubObj sub_40;
    u8 pad_4c[0x24];
    u8 table_70[0x40];
    EnbStaySubObj sub_b0;
    EnbOwnedMemBuf buf_bc;
    EnbArrayStorage region_entries;
    u8 pad_ec[0x08];
} EnbStayResHolderView;

typedef struct EnbStayFogDataView {
    const void *vtable;
    EnbSceneNameBufView entry_a;
    EnbSceneNameBufView entry_b;
} EnbStayFogDataView;

typedef struct EnbStayAssetStoreView {
    const void *vtable;
    EnbArrayStorage owned_bufs;
    EnbArrayStorage textures;
    void *sound_param;
    void *doc_factory;
    void *world_data;
    EnbArrayStorage scene_ids;
    u8 scene_manifest[0x20];
    EnbStayResHolderView *stay_res;
    void *stay_fog;
    EnbSceneDataLoader *stay_loader;
    EnbOwnedMemBuf fog_clut_buf;
    EnbArrayStorage dbg_models;
    EnbArrayStorage dbg_shaders;
    EnbArrayStorage dbg_menus;
} EnbStayAssetStoreView;

typedef struct EnbStayTypedBufArrayView {
    const void *vtable;
    u8 pad_04[0x0C];
    void *items;
    s32 count;
    u8 owned;
    u8 pad_19[3];
} EnbStayTypedBufArrayView;

typedef struct EnbStayDualArrayPairView {
    EnbStayTypedBufArrayView primary;
    EnbStayTypedBufArrayView secondary;
} EnbStayDualArrayPairView;

typedef struct EnbStayDocFactoryView {
    u8 slot_00[0x0C];
    u8 slot_0c[0x0C];
    u8 slot_18[0x0C];
    u8 arr_24[0x1C];
    u8 arr_40[0x1C];
    EnbStayDualArrayPairView arr_pair_5c;
} EnbStayDocFactoryView;

typedef struct EnbDocGridSetView {
    const void *vtable;
    const void *slot_vtable;
    void *slot_items;
    s32 slot_count;
    s32 slot_capacity;
    u32 inline_slots[32];
} EnbDocGridSetView;

typedef struct EnbStayFogClutBlockView {
    u8 first_half[0x400];
    u8 second_half[0x400];
} EnbStayFogClutBlockView;

typedef struct EnbStayWorldDataView {
    const void *vtable;
    EnbDocGridSetView grid_set;
    EnbStayDualArrayPairView key_map;
    EnbStayDualArrayPairView pose_map;
    EnbStayFogClutBlockView fog_clut;
} EnbStayWorldDataView;

typedef struct EnbSceneStreamSlotVtable {
    u32 reserved_00[4];
    void (*init_slot)(void *self);
} EnbSceneStreamSlotVtable;

typedef struct EnbSceneStreamSlotView {
    const EnbSceneStreamSlotVtable *vtable;
    u8 pad_04[0x08];
    u32 slot_array_data;
    u32 slot_array_capacity;
    u8 slot_array_owned;
    u8 pad_15[0x17];
    u32 pkt_array_data;
    u32 pkt_array_capacity;
    u8 pkt_array_owned;
    u8 pad_35[3];
    EnbOwnedMemBuf buf_38;
    u32 pkt_list_data;
    u32 pkt_list_capacity;
    u8 pkt_list_owned;
    u8 pad_51[7];
    u8 render_opts[0xAC];
    u8 slot_enabled;
    u8 pad_105[0x0B];
} EnbSceneStreamSlotView;

typedef struct EnbSceneAniSub48View {
    const void *vtable;
    u32 chunk_container_word;
    u32 motion_slot_word_a;
    u32 motion_slot_word_b;
    u32 cim_count;
    u32 cim_table_word;
    u32 group_masks_word;
    u32 group_mask_count;
    u32 clip_entries_word;
    u32 clip_count;
    u32 plpm_table_word;
    u32 plpm_count;
} EnbSceneAniSub48View;

typedef struct EnbSceneModelResRefView {
    void *res_data;
    u32 state;
    u8 active;
    u8 pad_09[3];
} EnbSceneModelResRefView;

typedef struct EnbSceneLoaderBaseView {
    const void *vtable;
    EnbOwnedMemBuf base_bufs[4];
    const EnbHitModelHeader *empty_hit_hdr;
    EnbSceneAniSub48View ani_48;
    u8 pad_78[0x20];
    u32 sub_98;
    u32 sub_9c;
    u32 sub_a0;
    u32 sub_a4;
    EnbOwnedMemBuf buf_a8;
    EnbSceneModelResRefView res_refs[4];
    u32 stream_state;
    EnbSceneStreamSlotView stream_slots[8];
    EnbSceneNameBufView name_970;
    EnbStayDualArrayPairView pair_9a0;
    EnbSceneNameBufView name_9d8;
    EnbArrayStorage storage_a08;
    EnbOwnedMemBuf buf_a14;
    EnbOwnedMemBuf buf_a28;
    u32 tail_a38[2];
} EnbSceneLoaderBaseView;

typedef struct EnbEnvTexDescExtView {
    u8 pad_00[0x08];
    void *tm2_data;
    u8 pad_0c[0x08];
    u32 clut_offset;
    u8 pad_18[0x0A];
    u16 tex_psm_word;
    u16 pad_24;
    u8 clut_psm_byte;
} EnbEnvTexDescExtView;

typedef struct EnbEnvSceneTexHolderView {
    u8 pad_00[0x1E0];
    EnbEnvTexDescExtView fog_tex_desc;
} EnbEnvSceneTexHolderView;

typedef struct EnbEnvRootExtView {
    u8 pad_00[0x10];
    EnbEnvSceneTexHolderView *scene_tex_holder;
} EnbEnvRootExtView;

typedef struct EnbStayIniParserInnerView {
    const void *ini_vtable;
    u8 ini_stream_body[0x214];
} EnbStayIniParserInnerView;

typedef struct EnbStayIniScopeView {
    EnbStayIniParserInnerView parser;
    EnbOwnedMemBuf mem_buf;
} EnbStayIniScopeView;

/* SwE c3 */
typedef struct EnbCamLayoutRawEntry {
    u32 reserved_00;
    char name[32];
    u8 reserved_24[0x18];
    f32 scale_w;
    u8 reserved_40[0x30];
} EnbCamLayoutRawEntry;

typedef struct EnbCharaLayoutRawEntry {
    u32 reserved_00;
    char name[32];
    u8 reserved_24[0x18];
    f32 scale_w;
    u8 reserved_40[0x10];
} EnbCharaLayoutRawEntry;

typedef struct EnbMapLayoutRawEntry {
    u32 reserved_00;
    char map_name[16];
    char name[32];
    u8 reserved_34[0x18];
    f32 pos_w;
    u8 reserved_50[0x4C];
    f32 tail_w;
} EnbMapLayoutRawEntry;

typedef struct EnbCallbackRelayObj {
    u32 reserved_00[3];
    void *target;
    void *callback;
} EnbCallbackRelayObj;

typedef struct EnbPtrArrayView {
    const void *vtable;
    u8 flags_04[4];
    u32 reserved_08;
    void **items;
    s32 count;
    s32 capacity;
} EnbPtrArrayView;

typedef struct EnbGhostSceneObjEntry {
    u8 raw[0x160];
} EnbGhostSceneObjEntry;

typedef struct EnbGhostSceneObjArrayView {
    EnbGhostSceneObjEntry *data;
    s32 count;
    s32 capacity;
} EnbGhostSceneObjArrayView;

typedef struct EnbBaseSceneDestructible {
    const EnbSceneLoaderBaseVtable *vtable;
} EnbBaseSceneDestructible;

typedef struct EnbSceneDispatchBase {
    const void *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[0x2C];
} EnbSceneDispatchBase;

typedef struct EnbSceneDispatchMgr {
    EnbSceneDispatchBase base;
    void *scenes[5];
    EnbDocument *doc_ptr;
} EnbSceneDispatchMgr;

typedef struct EnbGhostRegionEntryA {
    const void *vtable;
    u8 reserved_04[0x74];
} EnbGhostRegionEntryA;

typedef struct EnbStaySceneSlotList {
    const void *vtable;
    u32 reserved_04;
    EnbGhostRegionEntryA entries[2];
} EnbStaySceneSlotList;

typedef struct EnbFromLogoSceneObj {
    EnbSceneDispatchBase base;
    EnbFromLogoBindSlot bind_slot_2c;
    EnbStayDataEntry stay_entry_30;
    EnbFileSystemHandleObj fs_handle_44;
} EnbFromLogoSceneObj;

typedef struct EnbMovieSceneObj {
    EnbSceneDispatchBase base;
    EnbOwnedMemBuf mem_buf_18;
} EnbMovieSceneObj;

typedef struct EnbTitleSceneFlagsView {
    u8 reserved_00[0x30];
    u32 mode_flag;
} EnbTitleSceneFlagsView;

typedef struct EnbStayDataTailSub {
    const void *vtable;
    u32 emitter_state;
    const void *sub_vtable;
} EnbStayDataTailSub;

typedef struct EnbStayDataFullSub {
    const void *vtable;
    u8 reserved_04[0xC64];
    u8 tail_root[0x30];
    EnbStayDataTailSub tail;
    EnbVoiceMemory voice_memories[2];
    u8 reserved_ce0[0x20];
    void *stream_slots;
    s32 stream_count;
    u8 stream_owned;
    u8 pad_d09[3];
} EnbStayDataFullSub;

typedef struct EnbMainGameSceneMgrObj {
    EnbSceneDispatchBase base;
    EnbStayDataFullSub stay_sub_34;
} EnbMainGameSceneMgrObj;

typedef struct EnbSceneArchiveSlotView {
    const void *vtable;
    u32 reserved_04;
    u32 motion_slot_word_a;
    u32 motion_slot_word_b;
    u32 cim_count;
    u32 reserved_14;
    u32 group_masks_word;
    u32 group_mask_count;
    u32 clip_entries_word;
    u32 clip_count;
    u32 plpm_table_word;
    u32 plpm_count;
} EnbSceneArchiveSlotView;


/* Super-Wave F Types (field.h) */

/* SwF c2 */
/* ---- Super-Wave F C2 Types (Field GhostObjGroup) ---- */
typedef struct EnbGhostTargetSpan {
    const void *vtable;        /* +0x00 */
    EnbGhostTargetInfo *items; /* +0x04 */
    s32 count;                 /* +0x08 */
    s32 capacity;              /* +0x0C */
} EnbGhostTargetSpan;

typedef struct EnbGhostTargetArray {
    EnbGhostTargetInfo *items; /* +0x00 */
    s32 capacity;              /* +0x04 */
    u8 owned;                  /* +0x08 */
    u8 pad_09[3];              /* +0x09 */
} EnbGhostTargetArray;

typedef struct EnbGhostObjGroup {
    u8 reserved_00[0x18];               /* +0x00 */
    EnbGhostTargetSpan targets;         /* +0x18 */
    EnbGhostTargetArray target_storage; /* +0x28 */
} EnbGhostObjGroup;


/* ---- Super-Wave F C2 Types (Field SceneObj VM & Node) ---- */
typedef struct EnbSceneObjPowerParams {
    EnbVec3f center; /* +0x00 */
    u8 pad_0c[8];    /* +0x0C */
    f32 radius;      /* +0x14 */
    f32 base_power;  /* +0x18 */
    f32 half_height; /* +0x1C */
} EnbSceneObjPowerParams;

typedef struct EnbSceneObjTargetBox {
    EnbVec3f pos;     /* +0x00 */
    u8 pad_0c[4];     /* +0x0C */
    f32 min_y_margin; /* +0x10 */
    f32 radius;       /* +0x14 */
} EnbSceneObjTargetBox;

typedef struct EnbSceneObjSubStream {
    u8 *base_ptr; /* +0x00 */
    u8 *cursor;   /* +0x04 */
} EnbSceneObjSubStream;

typedef struct EnbSceneObjVmStream {
    u32 header_00;     /* +0x00 */
    u8 *base_ptr;      /* +0x04 */
    u8 *cursor;        /* +0x08 */
    u8 pad_0c[0x2C];   /* +0x0C */
    s32 phase;         /* +0x38 */
    s32 sub_step;      /* +0x3C */
    u32 pad_40;        /* +0x40 */
    u8 cmd_queue[0x20];/* +0x44 */
} EnbSceneObjVmStream;

typedef struct EnbSceneObjSubSlotVtable {
    u32 reserved_00[5];
    void (*set_sub_flag)(void *self, u8 a0, s32 a1_bool); /* +0x14 */
} EnbSceneObjSubSlotVtable;

typedef struct EnbSceneObjSubSlot {
    const EnbSceneObjSubSlotVtable *vtable; /* +0x00 */
    u32 active_flag;                        /* +0x04 */
    u32 pad_08;                             /* +0x08 */
    f32 timer;                              /* +0x0C */
    u8 mode;                                /* +0x10 */
    u8 loop_flag;                           /* +0x11 */
    u8 pad_12[2];                           /* +0x12 */
} EnbSceneObjSubSlot;

typedef struct EnbSceneObjKeyframeIter {
    const void *vtable;   /* +0x00 */
    const u8 *end_node;   /* +0x04 */
    const u8 *cur_node;   /* +0x08 */
    u8 changed_flag;      /* +0x0C */
    u8 pad_0d[3];         /* +0x0D */
} EnbSceneObjKeyframeIter;

typedef struct EnbSceneObjCallbackPair {
    const void *vtable; /* +0x00 */
    void *target_obj;   /* +0x04 */
} EnbSceneObjCallbackPair;

typedef struct EnbSceneObjFilterPair {
    s32 base_val;  /* +0x00 */
    s32 target_val;/* +0x04 */
} EnbSceneObjFilterPair;

typedef struct EnbSceneNodePos {
    u8 pad_00[0x30]; /* +0x00 */
    EnbVec3f pos;    /* +0x30 */
} EnbSceneNodePos;

typedef struct EnbSceneObjModelVtable {
    u32 reserved_00[18];
    const EnbSceneNodePos *(*find_node)(void *self, s32 node_idx); /* +0x48 */
} EnbSceneObjModelVtable;

typedef struct EnbSceneObjModel {
    const EnbSceneObjModelVtable *vtable;
} EnbSceneObjModel;

typedef struct EnbSceneObjEntityVtable {
    u32 reserved_00[4];
    void (*dispatch_msg)(void *self, s32 a1, s32 msg_id, s32 a3, s32 a4); /* +0x10 */
    void (*slot_14)(void *self);                                           /* +0x14 */
    void (*slot_18)(void *self);                                           /* +0x18 */
    void (*slot_1c)(void *self, s32 enabled);                              /* +0x1C */
    void (*slot_20)(void *self, s32 enabled);                              /* +0x20 */
    u32 reserved_24[3];
    void (*slot_30)(void *self, s32 a0, s32 a1);                           /* +0x30 */
    void (*set_pair_f32)(void *self, s32 slot, f32 a, f32 b);              /* +0x34 */
    s32 (*check_cond)(void *self, s32 arg);                                /* +0x38 */
    EnbSceneObjSubSlot *(*get_sub_slot)(void *self);                       /* +0x3C */
    void *(*get_ref_obj)(void *self);                                      /* +0x40 */
    void *(*get_name)(void *self);                                         /* +0x44 */
    s32 (*slot_48)(void *self, s32 arg);                                   /* +0x48 */
    s32 (*get_id)(void *self);                                             /* +0x4C */
    void *(*get_entity)(void *self);                                       /* +0x50 */
    EnbSceneObjModel *(*get_model)(void *self);                            /* +0x54 */
    s32 (*step_target)(void *self, s32 target_id, f32 p0, f32 p1, f32 p2); /* +0x58 */
    u32 reserved_5c;                                                       /* +0x5C */
    void (*slot_60)(void *self, s32 a0, s32 a1);                           /* +0x60 */
} EnbSceneObjEntityVtable;

typedef struct EnbSceneObjNodeVtable {
    u32 reserved_00[21];
    u8 (*eval_flag_range)(void *self, f32 a0, f32 a1, f32 a2, f32 a3); /* +0x54 */
} EnbSceneObjNodeVtable;

typedef struct EnbSceneObjModelHandle {
    const void *vtable;  /* +0x00 */
    u8 *flags_ptr;       /* +0x04 */
} EnbSceneObjModelHandle;

typedef struct EnbSceneObjEntity {
    const EnbSceneObjEntityVtable *vtable; /* +0x000 */
    struct EnbSceneObjEntity *owner;       /* +0x004 */
    u8 flags_08;                           /* +0x008 */
    u8 pad_09[3];                          /* +0x009 */
    u32 reserved_0c;                       /* +0x00C */
    EnbSceneInstance *scene_inst;          /* +0x010 */
    s32 state_14;                          /* +0x014 */
    s32 base_idx_18;                       /* +0x018 */
    u8 reserved_1c[0x5C];                  /* +0x01C */
    u8 filter_slot_78[0x60];               /* +0x078 */
    char filter_tag_d8[0x40];              /* +0x0D8 */
    u8 reserved_118[0x58];                 /* +0x118 */
    EnbVec3f fallback_pos;                 /* +0x170 */
} EnbSceneObjEntity;

typedef struct EnbSceneObjDispatcherVtable {
    u32 reserved_00[3];
    s32 (*exec_sub)(void *self, void *sub_stream);                 /* +0x0C */
    u32 reserved_10[5];
    void (*slot_24)(void *self, s32 a0, s32 a1, void *owner);      /* +0x24 */
    u32 reserved_28;                                               /* +0x28 */
    void (*slot_2c)(void *self, s32 a0);                           /* +0x2C */
    void (*slot_30)(void *self, s32 a0, s32 a1_bool);              /* +0x30 */
    s32 (*slot_34)(void *self, u32 op_word);                       /* +0x34 */
    void (*slot_38)(void *self, s32 a0_bool);                      /* +0x38 */
    void (*slot_3c)(void *self);                                   /* +0x3C */
} EnbSceneObjDispatcherVtable;

typedef struct EnbSceneObjDispatcher {
    const EnbSceneObjDispatcherVtable *vtable; /* +0x00 */
    EnbSceneObjEntity *scene_obj;              /* +0x04 */
} EnbSceneObjDispatcher;


/* ---- Super-Wave F C2 Types (Field SceneObj Glue Ops) ---- */
typedef struct EnbSceneObjCmdMsg {
    u32 reserved_00; /* +0x00 */
    s32 target_id;   /* +0x04 */
    u32 reserved_08; /* +0x08 */
    u16 cmd_id;      /* +0x0C */
    u16 pad_0e;      /* +0x0E */
    s32 payload[4];  /* +0x10 */
} EnbSceneObjCmdMsg;

typedef struct EnbSceneObjSoundStreamReq {
    s32 enable;       /* +0x00 */
    s32 trigger_flag; /* +0x04 */
    s32 slot_idx;     /* +0x08 */
} EnbSceneObjSoundStreamReq;

typedef struct EnbSceneObjSfxMsg {
    s32 mode;        /* +0x00 */
    EnbVec3f pos;    /* +0x04 */
    EnbVec3f rot_deg;/* +0x10 */
} EnbSceneObjSfxMsg;

typedef struct EnbSceneObjTaskVmVtable {
    u32 reserved_00[4];
    u8 (*dispatch_msg)(void *self, s32 a1, s32 msg_id, s32 a3, s32 a4); /* +0x10 */
} EnbSceneObjTaskVmVtable;

typedef struct EnbSceneObjTaskVmView {
    const EnbSceneObjTaskVmVtable *vtable; /* +0x00 */
} EnbSceneObjTaskVmView;

typedef struct EnbSceneObjWorldEntity {
    u8 reserved_00[0x2034]; /* +0x0000 */
    u8 emitter_2034[0x10];  /* +0x2034 */
} EnbSceneObjWorldEntity;

typedef struct EnbSceneObjSub08Vtable {
    u32 reserved_00[4];
    s32 (*slot_10)(void *self); /* +0x10 */
} EnbSceneObjSub08Vtable;

typedef struct EnbSceneObjAdapterNode {
    const void *vtable;                /* +0x00 */
    u32 reserved_04;                   /* +0x04 */
    const EnbSceneObjSub08Vtable *sub_08_vt; /* +0x08 */
} EnbSceneObjAdapterNode;

typedef struct EnbSceneObjMatrixVtable {
    u32 reserved_00[16];
    const EnbMat44 *(*get_matrix)(void *self);          /* +0x40 */
    void *(*get_emitter_ctx)(void *self, s32 mode_arg); /* +0x44 */
} EnbSceneObjMatrixVtable;

typedef struct EnbSceneObjAdapterObj {
    const void *vtable;   /* +0x00 */
    const void *base_obj; /* +0x04 */
} EnbSceneObjAdapterObj;


/* ---- Super-Wave F C2 Types (Field SceneObj ViewProbe & CtrlCore) ---- */
typedef struct EnbSceneObjPlayerView {
    u8 reserved_00[0x1570]; /* +0x0000 */
    EnbVec3f pos;           /* +0x1570 */
} EnbSceneObjPlayerView;

typedef struct EnbSceneObjPoseModelVtable {
    u32 reserved_00[16];
    const EnbMat44 *(*get_matrix)(void *self); /* +0x40 */
} EnbSceneObjPoseModelVtable;

typedef struct EnbSceneObjPoseModel {
    const EnbSceneObjPoseModelVtable *vtable; /* +0x00 */
} EnbSceneObjPoseModel;

typedef struct EnbSceneObjProbeEntityVtable {
    u32 reserved_00[16];
    const EnbMat44 *(*get_matrix)(void *self);       /* +0x40 */
    u32 reserved_44[3];
    void *(*get_entity)(void *self);                 /* +0x50 */
    EnbSceneObjPoseModel *(*get_model)(void *self);  /* +0x54 */
} EnbSceneObjProbeEntityVtable;

typedef struct EnbSceneObjProbeEntity {
    const EnbSceneObjProbeEntityVtable *vtable; /* +0x00 */
    u32 reserved_04;                            /* +0x04 */
    u8 flags_08;                                /* +0x08 */
    u8 pad_09[3];                               /* +0x09 */
} EnbSceneObjProbeEntity;

typedef struct EnbSceneObjTypeSlot {
    u32 reserved_00; /* +0x00 */
    s32 ref_count;   /* +0x04 */
} EnbSceneObjTypeSlot;

typedef struct EnbSceneObjTypeOwner {
    u32 reserved_00[4];           /* +0x00 */
    void *scene_id_tag;           /* +0x10 */
} EnbSceneObjTypeOwner;

typedef struct EnbSceneObjTypeHolder {
    u32 reserved_00;              /* +0x00 */
    EnbSceneObjTypeOwner *owner;  /* +0x04 */
    u32 reserved_08;              /* +0x08 */
    EnbSceneObjTypeSlot *type_0c; /* +0x0C */
} EnbSceneObjTypeHolder;

typedef struct EnbSceneObjTypeHost {
    u32 reserved_00;              /* +0x00 */
    EnbSceneObjTypeHolder *holder;/* +0x04 */
} EnbSceneObjTypeHost;

typedef struct EnbSceneObjCmdOp {
    s32 op_or_end;   /* +0x00 */
    s32 arg_04;      /* +0x04 */
    u16 mode;        /* +0x08 */
    u16 action;      /* +0x0A */
    u32 reserved_0c; /* +0x0C */
} EnbSceneObjCmdOp;

typedef struct EnbSceneObjStateDesc {
    s32 state_id;      /* +0x00 */
    s32 filter_off;    /* +0x04 */
    s32 msg_table_off; /* +0x08 */
    u32 reserved_0c[5];/* +0x0C */
} EnbSceneObjStateDesc;

typedef struct EnbSceneObjStateEntry {
    const EnbSceneObjCmdOp *cmds;    /* +0x00 */
    const EnbSceneObjStateDesc *descs;/* +0x04 */
    s32 code;                        /* +0x08 */
    u32 reserved_0c;                 /* +0x0C */
} EnbSceneObjStateEntry;

typedef struct EnbSceneObjStateScript {
    u32 reserved_00[2];             /* +0x00 */
    EnbSceneObjStateEntry entries[1];/* +0x08 */
} EnbSceneObjStateScript;

typedef struct EnbSceneObjMsgRange {
    u32 type_hi;     /* +0x00 */
    u32 type_lo;     /* +0x04 */
    s32 min_frame;   /* +0x08 */
    s32 max_frame;   /* +0x0C */
    s32 payload_off; /* +0x10 */
    u32 reserved_14[3];/* +0x14 */
} EnbSceneObjMsgRange;

typedef struct EnbSceneObjHandlerVtable {
    u32 reserved_00[3];
    void (*on_msg)(void *self, const void *msg_pair); /* +0x0C */
    u32 reserved_10[6];
    void (*on_eval)(void *self);                      /* +0x28 */
} EnbSceneObjHandlerVtable;

typedef struct EnbSceneObjHandler {
    const EnbSceneObjHandlerVtable *vtable; /* +0x00 */
} EnbSceneObjHandler;

typedef struct EnbSceneObjJudge {
    u8 flags_00;                            /* +0x00 */
    u8 pad_01[3];                           /* +0x01 */
    s32 owner_id;                           /* +0x04 */
    s32 cur_state;                          /* +0x08 */
    s32 prev_state;                         /* +0x0C */
    const u8 *script_base;                  /* +0x10 */
    const EnbSceneObjStateEntry *active_entry; /* +0x14 */
    u8 filter_slot[0x58];                   /* +0x18 */
    u8 bind_slot[0x58];                     /* +0x70 */
    EnbSceneObjHandler *handler;            /* +0xC8 */
    const EnbSceneObjMsgRange *msg_ranges;  /* +0xCC */
} EnbSceneObjJudge;

typedef struct EnbSceneObjJudgeParam {
    s32 expected_val; /* +0x00 */
    u32 reserved_04;  /* +0x04 */
    u32 reserved_08;  /* +0x08 */
    s32 target_code;  /* +0x0C */
} EnbSceneObjJudgeParam;

typedef struct EnbSceneObjJudgeKey {
    s32 expected_val; /* +0x00 */
    u32 reserved_04;  /* +0x04 */
    u32 reserved_08;  /* +0x08 */
    u16 key_hi;       /* +0x0C */
    u16 pad_0e;       /* +0x0E */
} EnbSceneObjJudgeKey;

/* SwF c3 */
/* ---- Super-Wave F C3 Types (Field / Target Pool & Nodes) ---- */
typedef struct EnbGhostTargetNodeConfig {
    f32 flicker_chance;                    /* +0x00 */
    f32 flicker_hold_min;                  /* +0x04 */
    f32 flicker_hold_range;                /* +0x08 */
    f32 flicker_min_scale;                 /* +0x0C */
    s32 pulse_mode;                        /* +0x10 */
    f32 pulse_period;                      /* +0x14 */
    f32 pulse_amp;                         /* +0x18 */
    f32 range_scale_base;                  /* +0x1C */
    u32 reserved_20[2];                    /* +0x20 */
    s32 door_id;                           /* +0x28 */
    f32 door_fade_time;                    /* +0x2C */
} EnbGhostTargetNodeConfig;

typedef struct EnbGhostTargetLightDesc {
    f32 color_r;                           /* +0x00 */
    f32 color_g;                           /* +0x04 */
    f32 color_b;                           /* +0x08 */
    u8 diffuse_flag;                       /* +0x0C */
    u8 specular_flag;                      /* +0x0D */
    u8 pad_0e[2];                          /* +0x0E */
    EnbVec4f pos;                          /* +0x10 */
    f32 near_start;                        /* +0x20 */
    f32 near_end;                          /* +0x24 */
    f32 far_start;                         /* +0x28 */
    f32 far_end;                           /* +0x2C */
    u8 reserved_30[0x0C];                  /* +0x30 */
    EnbGhostTargetNodeConfig *cfg;         /* +0x3C */
} EnbGhostTargetLightDesc;

typedef struct EnbGhostTargetNode {
    const void *vtable;                    /* +0x00 */
    u32 reserved_04[3];                    /* +0x04 */
    EnbVec4f color;                        /* +0x10 */
    EnbVec4f pos;                          /* +0x20 */
    const EnbGhostTargetLightDesc *desc;   /* +0x30 */
    u8 state_mode;                         /* +0x34 */
    u8 pad_35[3];                          /* +0x35 */
    f32 timer_38;                          /* +0x38 */
    f32 duration_3c;                       /* +0x3C */
    f32 pulse_phase;                       /* +0x40 */
    f32 active_range;                      /* +0x44 */
    f32 aux_48;                            /* +0x48 */
    f32 aux_4c;                            /* +0x4C */
} EnbGhostTargetNode;

typedef struct EnbDrawTargetNodeSlot {
    EnbGhostTargetNode *nodes;             /* +0x00 */
    s32 count;                             /* +0x04 */
    u8 owned;                              /* +0x08 */
    u8 pad_09[3];                          /* +0x09 */
} EnbDrawTargetNodeSlot;

typedef struct EnbGhostVmdLightHeader {
    u8 reserved_00[0x28];                  /* +0x00 */
    const EnbGhostTargetLightDesc *lights; /* +0x28 */
    s16 light_count;                       /* +0x2C */
    u8 pad_2e[2];                          /* +0x2E */
} EnbGhostVmdLightHeader;

typedef struct EnbDrawTargetPool {
    const void *vtable;                    /* +0x000 */
    EnbGhostTargetNode *slots[128];        /* +0x004 */
    EnbGhostTargetNode *active_slots[128]; /* +0x204 */
    s32 active_count;                      /* +0x404 */
    u32 reserved_408;                      /* +0x408 */
    u32 reserved_40c;                      /* +0x40C */
    EnbSpanFrustumState frustums[2];       /* +0x410 */
    u8 primary_frustum_enabled;            /* +0x7B0 */
    u8 secondary_frustum_active;           /* +0x7B1 */
    u8 primary_frustum_override;           /* +0x7B2 */
    u8 reserved_7b3[0x4D];                 /* +0x7B3 */
    void *alloc_list_800;                  /* +0x800 */
    u8 reserved_804[0x0C];                 /* +0x804 */
} EnbDrawTargetPool;

typedef struct EnbDebugAllocVtable {
    u32 reserved_00[3];                    /* +0x00 */
    void (*free_block)(void *self, void *ptr); /* +0x0C */
} EnbDebugAllocVtable;

typedef struct EnbDebugAllocHost {
    const EnbDebugAllocVtable *vtable;     /* +0x00 */
} EnbDebugAllocHost;

/* SwF c4 */
/* ---- Super-Wave F C4 Types (Field / Hit Probes / Ghost Hook) ---- */
typedef struct EnbHitScaleObj {
    u8 reserved_00[0x0C]; /* +0x00 */
    f32 scale;            /* +0x0C */
} EnbHitScaleObj;

typedef struct EnbVmdHitBoundsArg {
    u8 reserved_00[0x10]; /* +0x00 */
    u32 bone_mat_count;   /* +0x10 */
    u32 bone_mats_word;   /* +0x14 */
} EnbVmdHitBoundsArg;

typedef struct EnbCoreEnvHitView {
    u8 reserved_00[0x94]; /* +0x00 */
    void *hit_state_94;   /* +0x94 */
} EnbCoreEnvHitView;

typedef struct EnbHitZOrderEntry {
    void *tag_obj;       /* +0x00 */
    EnbVec3f pos;        /* +0x04 */
    EnbVec3f bounds_pos; /* +0x10 */
    f32 w_one;           /* +0x1C */
} EnbHitZOrderEntry;

typedef struct EnbHitCullNode {
    u8 active;     /* +0x00 */
    u8 pad_01[3];  /* +0x01 */
    EnbVec3f pos;  /* +0x04 */
} EnbHitCullNode;

typedef struct EnbHitProbeObj {
    const void *vtable;     /* +0x00 */
    const void *sub_vtable; /* +0x04 */
    void **span_ctrl;       /* +0x08 */
    void *hit_data;         /* +0x0C */
} EnbHitProbeObj;

typedef struct EnbHitRayResult {
    EnbVec3f dir; /* +0x00 */
    f32 w_one;    /* +0x0C */
    f32 dist;     /* +0x10 */
    u32 hit_flags;/* +0x14 */
} EnbHitRayResult;

typedef struct EnbHitSphereResult {
    f32 t_min;     /* +0x00 */
    f32 t_max;     /* +0x04 */
    u32 hit_flags; /* +0x08 */
} EnbHitSphereResult;

typedef struct EnbHitProbeCallbackSlot {
    const void *vtable; /* +0x00 */
} EnbHitProbeCallbackSlot;

typedef struct EnbHitSphereCallbackBuf {
    u8 reserved_00[0x10]; /* +0x00 */
    EnbVec3f hit_pos;     /* +0x10 */
    u8 reserved_1c[0x08]; /* +0x1C */
    u32 hit_flags;        /* +0x24 */
} EnbHitSphereCallbackBuf;

typedef struct EnbGhostRenderHookView {
    const void *vtable;    /* +0x00 */
    const void *sub_vtable;/* +0x04 */
    const EnbVec3f *pos_ref;/* +0x08 */
    f32 radius;            /* +0x0C */
    f32 half_height;       /* +0x10 */
} EnbGhostRenderHookView;

typedef struct EnbGhostCylPushResult {
    EnbCylCollider push; /* +0x00..+0x1F */
    u32 clear_word_20;   /* +0x20 */
} EnbGhostCylPushResult;

/* Ghost camera preset vector entry (0x14 bytes, pointer-free on PS2). */
typedef struct EnbGhostCamPresetEntry {
    EnbVec3f vec;
    u32 flags_0c;
    u32 flags_10;
} EnbGhostCamPresetEntry;

#endif /* TYPES_FIELD_H */
