/* Scene resource.txt and property.txt loaders, fog profile init, and standpos lookup. */

#include <stdarg.h>
#include <string.h>

#include "field/scene_resource_loader.h"
#include "field/scene_layout_loader.h"
#include "globals.h"
#include "game_protos.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_res_copy_str(char *dst, const char *src, s32 max_len) {
    if (src != NULL) {
        CRT__strncpy(dst, src, (size_t)max_len);
        dst[max_len] = '\0';
    } else {
        dst[0] = '\0';
    }
}

static void enb_res_init_ini_parser(EnbSceneIniBufferObj *ini) {
    ini->stream_vtable = kEnbIniParser_StreamVtable;
    EnbTextStreamStorage_Reset(&ini->parser.stream.text_stream);
    ini->parser_vtable = kEnbIniParser_Vtable;
    ini->aux_buf.raw_vt = kEnbSceneLinkCursor_Vtable;
    ini->aux_buf.buf.data = NULL;
    ini->aux_buf.buf.size = 0U;
    ini->aux_buf.buf.owned = 0U;
    ini->aux_buf.raw_vt = kEnbReverbIniBuf_Vtable;
    EnbIniTextParser_ResetCursor(&ini->parser);
}

static void enb_res_cleanup_ini_parser(EnbSceneIniBufferObj *ini) {
    ini->parser_vtable = kEnbIniParser_Vtable;
    ini->aux_buf.raw_vt = kEnbReverbIniBuf_Vtable;
    EnbOwnedMemBuf_Clear(&ini->aux_buf.buf);
    ini->aux_buf.raw_vt = kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf_Clear(&ini->aux_buf.buf);
    ini->stream_vtable = kEnbIniParser_StreamVtable;
    EnbByteQueueStorage_Reset(&ini->parser.stream.byte_queue);
}

void EnbMapEnvLayer_Cleanup(void *layer) {
    EnbMapEnvLayerView *env = layer;
    s32 i;

    for (i = 0; i < 2; i++) {
        EnbArrayStorage *slot = &env->link_slots[i];

        if (slot->owned != 0U) {
            CRT____destroy_new_array3(
                slot->data,
                EnbSceneDataLoader_BaseCleanupDestroy,
                EnbWorld_DeleteArrayElemSlot0,
                0);
            slot->owned = 0U;
        }
        slot->data = NULL;
        slot->capacity = 0;
    }

    for (i = 0; i < 2; i++) {
        EnbArrayStorage *slot = &env->name_slots[i];

        if (slot->owned != 0U) {
            EnbMemoryArena_Delete(slot->data);
            slot->owned = 0U;
        }
        slot->data = NULL;
        slot->capacity = 0;
    }

    if (env->render_groups.owned != 0U) {
        CRT____destroy_new_array3(
            env->render_groups.data,
            EnbGhostLayout_Destroy,
            EnbWorld_DeleteArrayElemSlot0,
            0);
        env->render_groups.owned = 0U;
    }
    env->render_groups.data = NULL;
    env->render_groups.capacity = 0;

    if (env->env_groups.capacity > 0) {
        EnbWorldCore *world = gEnbWorld_ActiveInstance;
        void *sound_core = &world->sound_core;
        EnbSceneLayoutData *main_layout = env->env_groups.data;
        EnbSceneObjectAudioRef *obj_arr = main_layout->objects.data;
        EnbSceneCharaAudioRef *cam_arr = main_layout->cameras.data;
        s32 k;

        for (k = 0; k < main_layout->objects.capacity; k++) {
            EnbWorldSoundCore_UnbindBankId(sound_core, obj_arr[k].ctrl_id);
        }
        for (k = 0; k < main_layout->cameras.capacity; k++) {
            s32 env_id = 0;

            SCE__sscanf(cam_arr[k].name, kEnbStr_c_e_03d_2, &env_id);
            EnbWorldSoundChannel_ReleaseGhost(sound_core, env_id);
        }
    }

    if (env->env_groups.owned != 0U) {
        CRT____destroy_new_array3(
            env->env_groups.data,
            EnbMapEnvGroup_Destroy,
            EnbWorld_DeleteArrayElemSlot0,
            0);
        env->env_groups.owned = 0U;
    }
    env->env_groups.data = NULL;
    env->env_groups.capacity = 0;
}

s32 EnbMapEnvLayer_LoadResourceTxt(void *layer_raw, const char *scene_name) {
    EnbMapEnvLayerView *layer = layer_raw;
    char scene_copy[16];
    char res_path[272];
    char layout_path[256];
    char fmg_path[272];
    const char *section_tags[2];
    EnbSceneIniBufferObj ini;
    const char *scene_title;
    s32 i;
    s32 layout_count;
    EnbSceneLayoutData *layouts;

    enb_res_copy_str(scene_copy, kEnbStr_ReverbDefaultEmpty, 15);
    CRT__strcpy(scene_copy, scene_name);
    EnbPathStatic_Format(res_path, 1, kEnbStr_scene_s_resource_txt_2, scene_copy);

    EnbMapEnvLayer_Cleanup(layer);
    enb_res_init_ini_parser(&ini);
    EnbIniParser_OpenFile(&ini.parser, res_path, 1);

    CRT__strcpy(layer->id_str, scene_name);
    EnbIniParser_SelectSection(&ini.parser, kEnbStr_SCENE_INFO_2, 0);
    scene_title = EnbIniParser_GetString(&ini.parser, res_path, kEnbStr_SCENENAME_2);
    enb_res_copy_str(layer->name_32, scene_title, 31);

    section_tags[0] = kEnbWorld_ResourceSectionTags[0];
    section_tags[1] = kEnbWorld_ResourceSectionTags[1];

    for (i = 0; i < 2; i++) {
        if (EnbIniParser_SelectSection(&ini.parser, section_tags[i], 0) != 0) {
            s32 count = (s32)EnbIniParser_GetU8(&ini.parser, NULL, kEnbStr_DATANUM_2);
            s32 j;

            EnbMapEnvLayer_LoadCharaModels(&layer->link_slots[i], count, section_tags[i]);
            EnbDynArrayName32_AllocStorage(&layer->name_slots[i], count, kEnbStr_s_NAME, section_tags[i]);

            for (j = 0; j < count; j++) {
                char key_buf[8];
                char rel_path[64];
                char full_path[272];
                const char *entry_name;
                EnbSceneMsgSlotObj *node;
                EnbMapEnvLinkNode *nodes;

                enb_res_copy_str(key_buf, kEnbStr_EmptyName8, 7);
                enb_res_copy_str(rel_path, kEnbStr_EmptyDebugLabel, 63);
                EnbFileIni_FormatKey8(key_buf, kEnbStr_DATA_d_2, j);
                entry_name = EnbIniParser_GetString(&ini.parser, kEnbStr_SceneDebugEmpty, key_buf);
                enb_res_copy_str(rel_path, entry_name, 63);

                EnbPathStatic_Format(full_path, 1, rel_path);
                nodes = layer->link_slots[i].data;
                {
                    void *node_raw = &nodes[j];

                    node = node_raw;
                }
                node->vtable->load_file(node, full_path);
            }
        }
    }

    EnbMapEnvLayer_AllocLinkNodes(layer, &layer->render_groups, &ini.parser, kEnbStr_CHARA_MDL);

    EnbIniParser_SelectSection(&ini.parser, kEnbStr_MAP_LAYOUT, 0);
    EnbFilePath_FormatSafe(&ini.file_buf, res_path);
    layout_count = (s32)EnbIniParser_GetU8(&ini.parser, NULL, kEnbStr_DATANUM_2);
    EnbMapEnvLayer_AllocCharaEntries(&layer->env_groups, layout_count, kEnbStr_m_aSceneLayout);

    layouts = layer->env_groups.data;
    for (i = 0; i < layout_count; i++) {
        char key_buf[8];
        const char *rel_ini;

        enb_res_copy_str(key_buf, kEnbStr_EmptyName8, 7);
        EnbFileIni_FormatKey8(key_buf, kEnbStr_DATA_d_2, i);
        EnbPath_StripFileName(layout_path);
        rel_ini = EnbIniParser_GetString(&ini.parser, kEnbStr_SceneDebugEmpty, key_buf);
        if (rel_ini != NULL) {
            size_t cur_len = strlen(layout_path);
            s32 rem = 255 - (s32)cur_len;

            if (rem > 0) {
                CRT__strncpy(layout_path + cur_len, rel_ini, (size_t)rem);
            }
            layout_path[255] = '\0';
        } else {
            layout_path[0] = '\0';
        }
        EnbSceneLayout_LoadLayoutIni(&layouts[i], layout_path);
    }

    if (layer->env_groups.capacity > 0) {
        EnbSceneLayoutData *main_layout = layer->env_groups.data;
        EnbWorldCore *world = gEnbWorld_ActiveInstance;
        void *sound_core = &world->sound_core;
        EnbSceneObjectAudioRef *obj_arr = main_layout->objects.data;
        EnbSceneCharaAudioRef *cam_arr = main_layout->cameras.data;
        s32 k;

        for (k = 0; k < main_layout->objects.capacity; k++) {
            EnbWorldSoundCore_BindBankId(sound_core, obj_arr[k].ctrl_id);
        }
        for (k = 0; k < main_layout->cameras.capacity; k++) {
            s32 env_id = 0;

            SCE__sscanf(cam_arr[k].name, kEnbStr_c_e_03d_2, &env_id);
            EnbWorldSoundChannel_RegisterGhost(sound_core, env_id);
        }
    }

    enb_res_copy_str(scene_copy, kEnbStr_ReverbDefaultEmpty, 15);
    CRT__strcpy(scene_copy, scene_name);
    EnbPathStatic_Format(fmg_path, 1, kEnbStr_scene_s_objdesc_fmg, scene_copy);
    EnbFmgTextBank_Load(&layer->res_dir, fmg_path, NULL);
    enb_res_cleanup_ini_parser(&ini);
    return 1;
}

s32 EnbMapEnvLayer_AllocCharaEntries(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        CRT____destroy_new_array3(
            arr->data,
            EnbMapEnvGroup_Destroy,
            EnbWorld_DeleteArrayElemSlot0,
            0);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *mem;

        va_start(ap, fmt);
        CRT__strncpy(tag_buf, kEnbStr_Empty, 31U);
        tag_buf[31U] = '\0';
        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 32U, fmt, ap);
            tag_buf[31U] = '\0';
        } else {
            tag_buf[0] = '\0';
        }
        va_end(ap);

        mem = EnbMemoryArena_OpNew((u32)((count * (s32)sizeof(EnbMapEnvGroup)) + 16), tag_buf);
        CRT____construct_new_array(
            mem,
            EnbMapEnvGroupEntry_Construct,
            EnbMapEnvGroup_Destroy,
            (s32)sizeof(EnbMapEnvGroup),
            count);
        arr->data = mem;
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

void *EnbMapEnvGroupEntry_Construct(void *entry_raw) {
    EnbMapEnvGroup *entry = entry_raw;

    entry->vtable = &kEnbMapEnvGroup_Vtable;
    entry->array_04.data = NULL;
    entry->array_04.capacity = 0;
    entry->array_04.owned = 0U;
    entry->array_10.data = NULL;
    entry->array_10.capacity = 0;
    entry->array_10.owned = 0U;
    entry->array_1c.data = NULL;
    entry->array_1c.capacity = 0;
    entry->array_1c.owned = 0U;
    entry->array_28.data = NULL;
    entry->array_28.capacity = 0;
    entry->array_28.owned = 0U;
    entry->array_34.data = NULL;
    entry->array_34.capacity = 0;
    entry->array_34.owned = 0U;
    entry->array_40.data = NULL;
    entry->array_40.capacity = 0;
    entry->array_40.owned = 0U;
    entry->array_4c.data = NULL;
    entry->array_4c.capacity = 0;
    entry->array_4c.owned = 0U;
    return entry;
}

void EnbGhostFogWrap_Construct(void *fog_wrap) {
    EnbSceneFogProfile *prof = fog_wrap;
    s32 i;

    prof->ambient_rgba = ENB_FOG_DEFAULT_AMBIENT_RGBA;
    prof->clear_rgba = ENB_FOG_DEFAULT_CLEAR_RGBA;
    prof->contrast_lo = ENB_FOG_DEFAULT_CONTRAST_LO;
    prof->contrast_hi_a = ENB_FOG_DEFAULT_CONTRAST_HI;
    prof->contrast_hi_b = ENB_FOG_DEFAULT_CONTRAST_HI;
    prof->contrast_max = ENB_FOG_DEFAULT_CONTRAST_MAX;
    prof->ambient_copy_rgba = ENB_FOG_DEFAULT_AMBIENT_RGBA;

    for (i = 0; i < 4; i++) {
        prof->fog_keyframes[i].x = 0.0f;
        prof->fog_keyframes[i].y = 0.0f;
        prof->fog_keyframes[i].z = 0.0f;
        prof->fog_keyframes[i].w = 0.0f;
    }

    prof->fog_back_rgba = ENB_FOG_DEFAULT_BACK_RGBA;
    prof->flags_byte = (u8)((prof->flags_byte & ~3U));
    prof->mirror_exists = 0U;
    prof->mirror_plane_id = 0;
    prof->mirror_pos.x = 0.0f;
    prof->mirror_pos.y = 0.0f;
    prof->mirror_pos.z = 0.0f;
}

s32 EnbGhostFogWrap_LoadPropertyTxt(void *fog_wrap_raw, const char *path) {
    EnbSceneFogProfile *prof = fog_wrap_raw;
    EnbSceneIniBufferObj ini;
    EnbFileSystemObj *fs;
    const void *fs_vt_raw;
    const EnbFileSystemExVtable *fs_vt;
    u8 val;

    enb_res_init_ini_parser(&ini);
    EnbGhostFogWrap_Construct(prof);

    fs = *gEnbFileSystem_ActivePtr;
    fs_vt_raw = fs->vtable;
    fs_vt = fs_vt_raw;
    if (fs_vt->file_exists(fs, path) == 0) {
        enb_res_cleanup_ini_parser(&ini);
        return 0;
    }

    EnbIniParser_OpenFile(&ini.parser, path, 1);
    EnbIniParser_SelectSection(&ini.parser, kEnbStr_SceneProperty, 0);

    EnbIniParser_ReadRgb3(&ini.parser, kEnbStr_d_d_d, &prof->ambient_bytes[0], &prof->ambient_bytes[1], &prof->ambient_bytes[2], kEnbStr_AmbientColor);
    prof->ambient_copy_rgba = prof->ambient_rgba;
    prof->cam_ambient_rgba = prof->ambient_rgba;
    prof->cam_ambient_fog_lv1_rgba = prof->ambient_rgba;

    EnbIniParser_ReadRgb3(&ini.parser, kEnbStr_d_d_d, &prof->ambient_bytes[0], &prof->ambient_bytes[1], &prof->ambient_bytes[2], kEnbStr_AmbientColorFogLv1);
    EnbIniParser_ReadRgb3(&ini.parser, kEnbStr_d_d_d, &prof->cam_ambient_bytes[0], &prof->cam_ambient_bytes[1], &prof->cam_ambient_bytes[2], kEnbStr_CamAmbientColor);
    EnbIniParser_ReadRgb3(&ini.parser, kEnbStr_d_d_d, &prof->cam_ambient_lv1_bytes[0], &prof->cam_ambient_lv1_bytes[1], &prof->cam_ambient_lv1_bytes[2], kEnbStr_CamAmbientColorFogLv1);
    EnbIniParser_ReadRgb3(&ini.parser, kEnbStr_d_d_d, &prof->clear_bytes[0], &prof->clear_bytes[1], &prof->clear_bytes[2], kEnbStr_BackColor);

    EnbIniParser_ReadS32Pair(&ini.parser, kEnbStr_d_d, &prof->contrast_lo, &prof->contrast_hi_a, kEnbStr_HeartMaxContrast);
    EnbIniParser_ReadS32Pair(&ini.parser, kEnbStr_d_d, &prof->contrast_hi_b, &prof->contrast_max, kEnbStr_GhostAppearContrast);

    EnbIniParser_ReadF32Quad(&ini.parser, kEnbStr_f_f_f_f, &prof->fog_keyframes[0].x, &prof->fog_keyframes[0].y, &prof->fog_keyframes[0].z, &prof->fog_keyframes[0].w, kEnbStr_FogLevel0);
    EnbIniParser_ReadF32Quad(&ini.parser, kEnbStr_f_f_f_f, &prof->fog_keyframes[1].x, &prof->fog_keyframes[1].y, &prof->fog_keyframes[1].z, &prof->fog_keyframes[1].w, kEnbStr_FogLevel1);
    EnbIniParser_ReadF32Quad(&ini.parser, kEnbStr_f_f_f_f, &prof->fog_keyframes[2].x, &prof->fog_keyframes[2].y, &prof->fog_keyframes[2].z, &prof->fog_keyframes[2].w, kEnbStr_FogLevel2);
    EnbIniParser_ReadF32Quad(&ini.parser, kEnbStr_f_f_f_f, &prof->fog_keyframes[3].x, &prof->fog_keyframes[3].y, &prof->fog_keyframes[3].z, &prof->fog_keyframes[3].w, kEnbStr_FogLevel3);

    EnbIniParser_ReadRgb3(&ini.parser, kEnbStr_d_d_d, &prof->fog_back_bytes[0], &prof->fog_back_bytes[1], &prof->fog_back_bytes[2], kEnbStr_FogColor);
    prof->cam_fog_color_u32 = prof->fog_back_rgba;
    EnbIniParser_ReadRgb3(&ini.parser, kEnbStr_d_d_d, &prof->cam_fog_bytes[0], &prof->cam_fog_bytes[1], &prof->cam_fog_bytes[2], kEnbStr_CamFogColor);

    if (prof->fog_keyframes[0].x == 0.0f && prof->fog_keyframes[0].y == 0.0f &&
        prof->fog_keyframes[0].z == 0.0f && prof->fog_keyframes[0].w == 0.0f) {
        prof->fog_keyframes[0].x = prof->fog_keyframes[1].x + ENB_FOG_FALLBACK_X0_OFFSET;
        prof->fog_keyframes[0].y = prof->fog_keyframes[1].y + ENB_FOG_FALLBACK_X0_OFFSET;
        prof->fog_keyframes[0].w = ENB_FOG_FALLBACK_Z_SCALE * prof->fog_keyframes[1].w;
        prof->fog_keyframes[0].z = prof->fog_keyframes[0].w - ENB_FOG_FALLBACK_Z_BIAS;
    }

    val = EnbIniParser_GetU8(&ini.parser, NULL, kEnbStr_LowGravity);
    prof->flags_byte = (u8)((prof->flags_byte & ~1U) | (val & 1U));

    val = EnbIniParser_GetU8(&ini.parser, NULL, kEnbStr_NoAir);
    prof->flags_byte = (u8)((prof->flags_byte & ~2U) | ((val & 1U) << 1));

    val = EnbIniParser_GetU8(&ini.parser, NULL, kEnbStr_Cold);
    prof->flags_byte = (u8)((prof->flags_byte & ~4U) | ((val & 1U) << 2));

    val = EnbIniParser_GetU8(&ini.parser, NULL, kEnbStr_MirrorExist);
    prof->mirror_exists = (val != 0U) ? 1U : 0U;

    EnbIniParser_ReadVec3f(&ini.parser, kEnbStr_f_f_f_2, &prof->mirror_pos.x, &prof->mirror_pos.y, &prof->mirror_pos.z, kEnbStr_MirrorPos);
    prof->mirror_plane_id = (s32)EnbIniParser_GetU8(&ini.parser, NULL, kEnbStr_MirrorPlane);

    enb_res_cleanup_ini_parser(&ini);
    return 1;
}

void *EnbSceneLayout_FindStandPosById(void *layout_raw, s32 pos_id) {
    EnbSceneLayoutData *layout = layout_raw;
    EnbSceneStandPos *entries = layout->stand_pos.data;
    EnbSceneStandPos *end = entries + layout->stand_pos.capacity;
    EnbSceneStandPos *cur;

    for (cur = entries; cur != end; cur++) {
        if (cur->pos_id == pos_id) {
            return cur;
        }
    }
    return NULL;
}
