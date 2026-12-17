/* Scene layout INI loader and standpos/entrance array builders. */

#include <stdarg.h>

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

static const char *enb_ini_default_u8_arg(sptr imm_val) {
    union {
        sptr imm;
        const char *str;
    } arg;

    arg.imm = imm_val;
    return arg.str;
}

static void enb_layout_copy_str(char *dst, const char *src, s32 max_len) {
    if (src != NULL) {
        CRT__strncpy(dst, src, (size_t)max_len);
        dst[max_len] = '\0';
    } else {
        dst[0] = '\0';
    }
}

static f32 enb_wrap_angle_pi(f32 deg) {
    f32 rad = deg * kEnbMath_DegToRadF32;
    f32 wrapped = rad - (kEnbMath_TwoPiF32 * (f32)(s32)(rad / kEnbMath_TwoPiF32));

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static void enb_load_mapparts_section(EnbSceneIniBufferObj *ini, EnbSceneLayoutData *layout) {
    s32 count = EnbIniParser_GetS32(&ini->parser, kEnbStr_MAPPARTS_HEADER, kEnbStr_MAPPARTS_NUM);
    s32 i;

    EnbScene_AllocMapLayoutArray(&layout->map_parts, count, kEnbStr_m_aMapLayout);
    for (i = 0; i < count; i++) {
        EnbSceneMapLayoutEntry *entries = layout->map_parts.data;
        EnbSceneMapLayoutEntry *entry = &entries[i];
        EnbName32 section_tag;
        const char *str_val;

        EnbName32_FormatArg(&section_tag, kEnbStr_MAPPARTS_d, i);
        EnbIniParser_SelectSection(&ini->parser, kEnbStr_MAPPARTS_d_2, i);

        entry->kind = 0;
        entry->model_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_MODELID);

        str_val = EnbIniParser_GetString(&ini->parser, kEnbStr_MAP, kEnbStr_NAME);
        enb_layout_copy_str(entry->map_name, str_val, 15);

        str_val = EnbIniParser_GetString(&ini->parser, section_tag.text, kEnbStr_NAME);
        enb_layout_copy_str(entry->name, str_val, 31);

        entry->pos.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_X, NULL, 0.0f);
        entry->pos.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Y, NULL, 0.0f);
        entry->pos.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Z, NULL, 0.0f);
        entry->ang.x = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_X, NULL, 0.0f));
        entry->ang.y = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y, NULL, 0.0f));
        entry->ang.z = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Z, NULL, 0.0f));
        entry->ctrl_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_CTRL_ID);

        entry->event_check_flags = 3U;
        entry->event_check_mode = 0;
        entry->area_radius = 0.0f;
        entry->area_height = 0.0f;
        entry->area_offset.x = 0.0f;
        entry->area_offset.y = 0.0f;
        entry->area_offset.z = 0.0f;
        entry->min_angle =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_MIN_ANGLE, NULL, ENB_LAYOUT_MIN_ANGLE_DEFAULT_DEG) *
            kEnbMath_DegToRadF32;
        entry->max_angle =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_MAX_ANGLE, NULL, ENB_LAYOUT_MAX_ANGLE_DEFAULT_DEG) *
            kEnbMath_DegToRadF32;
        entry->accept_dist =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_ACCEPT_DIST, NULL, ENB_LAYOUT_ACCEPT_DIST_DEFAULT_F32);
        entry->accept_dist_cam =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_ACCEPT_DIST_CA, NULL, ENB_LAYOUT_ACCEPT_DIST_DEFAULT_F32);
    }
}

static void enb_load_object_section(EnbSceneIniBufferObj *ini, EnbSceneLayoutData *layout) {
    s32 count = EnbIniParser_GetS32(&ini->parser, kEnbStr_OBJECT_HEADER, kEnbStr_OBJECT_NUM);
    s32 i;

    EnbScene_AllocMapLayoutArray(&layout->objects, count, kEnbStr_m_aMapLayout);
    for (i = 0; i < count; i++) {
        EnbSceneMapLayoutEntry *entries = layout->objects.data;
        EnbSceneMapLayoutEntry *entry = &entries[i];
        EnbName32 section_tag;
        const char *str_val;
        u8 chk;

        EnbName32_FormatArg(&section_tag, kEnbStr_OBJECT_d, i);
        EnbIniParser_SelectSection(&ini->parser, kEnbStr_OBJECT_d_2, i);

        entry->kind = 1;
        entry->model_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_MODELID);

        str_val = EnbIniParser_GetString(&ini->parser, kEnbStr_SceneDebugEmpty, kEnbStr_TYPE);
        enb_layout_copy_str(entry->map_name, str_val, 15);

        str_val = EnbIniParser_GetString(&ini->parser, section_tag.text, kEnbStr_NAME);
        enb_layout_copy_str(entry->name, str_val, 31);

        entry->msg_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_MSG_ID);
        entry->msg_id_cam = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_MSG_ID_CAM);
        entry->pos.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_X, NULL, 0.0f);
        entry->pos.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Y, NULL, 0.0f);
        entry->pos.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Z, NULL, 0.0f);
        entry->ang.x = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_X, NULL, 0.0f));
        entry->ang.y = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y, NULL, 0.0f));
        entry->ang.z = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Z, NULL, 0.0f));
        entry->ctrl_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_CTRL_ID);

        entry->event_check_flags = 0U;
        chk = EnbIniParser_GetU8(&ini->parser, enb_ini_default_u8_arg(1), kEnbStr_EVENTCHECK_PLAYER);
        entry->event_check_flags |= (chk != 0U) ? 1U : 0U;
        chk = EnbIniParser_GetU8(&ini->parser, enb_ini_default_u8_arg(1), kEnbStr_EVENTCHECK_CAM);
        entry->event_check_flags |= (chk != 0U) ? 2U : 0U;
        chk = EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_EVENTCHECK_IGNORE_MAP);
        entry->event_check_mode = (chk != 0U) ? 2 : 1;

        entry->area_radius =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_RADIUS, NULL, ENB_LAYOUT_EVENT_RADIUS_DEFAULT_F32);
        entry->area_height =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_HEIGHT, NULL, ENB_LAYOUT_EVENT_HEIGHT_DEFAULT_F32);
        entry->area_offset.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_OFFSET_X, NULL, 0.0f);
        entry->area_offset.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_OFFSET_Y, NULL, 0.0f);
        entry->area_offset.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_OFFSET_Z, NULL, 0.0f);
        entry->min_angle =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_MIN_ANGLE, NULL, ENB_LAYOUT_MIN_ANGLE_DEFAULT_DEG) *
            kEnbMath_DegToRadF32;
        entry->max_angle =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_MAX_ANGLE, NULL, ENB_LAYOUT_MAX_ANGLE_DEFAULT_DEG) *
            kEnbMath_DegToRadF32;
        entry->accept_dist =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_ACCEPT_DIST, NULL, ENB_LAYOUT_ACCEPT_DIST_DEFAULT_F32);
        entry->accept_dist_cam =
            EnbIniParser_GetF32(&ini->parser, kEnbStr_EVENTAREA_ACCEPT_DIST_CA, NULL, ENB_LAYOUT_ACCEPT_DIST_DEFAULT_F32);

        while (entry->min_angle < (ENB_LAYOUT_MIN_ANGLE_DEFAULT_DEG * kEnbMath_DegToRadF32)) {
            entry->min_angle += ENB_LAYOUT_CAM_ANGLE_WRAP_DEG * kEnbMath_DegToRadF32;
            entry->max_angle += ENB_LAYOUT_CAM_ANGLE_WRAP_DEG * kEnbMath_DegToRadF32;
        }
    }
}

static void enb_load_chara_section(EnbSceneIniBufferObj *ini, EnbSceneLayoutData *layout) {
    s32 count = EnbIniParser_GetS32(&ini->parser, kEnbStr_CHARA_HEADER, kEnbStr_CHARA_NUM);
    s32 i;

    EnbScene_AllocCharaLayoutArray(&layout->charas, count, kEnbStr_m_aCharaLayout);
    for (i = 0; i < count; i++) {
        EnbSceneCharaLayoutEntry *entries = layout->charas.data;
        EnbSceneCharaLayoutEntry *entry = &entries[i];
        EnbName32 section_tag;
        const char *str_val;

        EnbName32_FormatArg(&section_tag, kEnbStr_CHARA_d, i);
        EnbIniParser_SelectSection(&ini->parser, kEnbStr_CHARA_d_2, i);

        entry->model_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_MODELID);
        entry->dead_radius = EnbIniParser_GetF32(&ini->parser, kEnbStr_DEAD_RADIUS, NULL, 0.0f);
        entry->damage_radius = EnbIniParser_GetF32(&ini->parser, kEnbStr_DAMAGE_RADIUS, NULL, 0.0f);
        entry->damage_value = (s32)EnbIniParser_GetF32(&ini->parser, kEnbStr_DAMAGE_VALUE, NULL, 0.0f);

        str_val = EnbIniParser_GetString(&ini->parser, section_tag.text, kEnbStr_NAME);
        enb_layout_copy_str(entry->name, str_val, 31);

        entry->pos.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_X, NULL, 0.0f);
        entry->pos.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Y, NULL, 0.0f);
        entry->pos.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Z, NULL, 0.0f);
        entry->ang.x = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_X, NULL, 0.0f));
        entry->ang.y = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y, NULL, 0.0f));
        entry->ang.z = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Z, NULL, 0.0f));
        entry->ctrl_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_CTRL_ID);
    }
}

static void enb_load_camera_section(EnbSceneIniBufferObj *ini, EnbSceneLayoutData *layout) {
    s32 count = EnbIniParser_GetS32(&ini->parser, kEnbStr_CAMERA_HEADER, kEnbStr_MONITORING_CAMERA_NUM);
    s32 i;

    EnbScene_AllocCamLayoutArray(&layout->cameras, count, kEnbStr_m_aCamLayout);
    for (i = 0; i < count; i++) {
        EnbSceneCamLayoutEntry *entries = layout->cameras.data;
        EnbSceneCamLayoutEntry *entry = &entries[i];
        EnbName32 section_tag;
        const char *str_val;

        EnbName32_FormatArg(&section_tag, kEnbStr_CAMERA_d, i);
        EnbIniParser_SelectSection(&ini->parser, kEnbStr_MONITORING_CAMERA_d, i);

        str_val = EnbIniParser_GetString(&ini->parser, section_tag.text, kEnbStr_NAME);
        enb_layout_copy_str(entry->name, str_val, 31);

        entry->pos.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_X, NULL, 0.0f);
        entry->pos.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Y, NULL, 0.0f);
        entry->pos.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Z, NULL, 0.0f);
        entry->ang.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_X, NULL, 0.0f) * kEnbMath_DegToRadF32;
        entry->ang.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y, NULL, 0.0f) * kEnbMath_DegToRadF32;
        entry->ang.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Z, NULL, 0.0f) * kEnbMath_DegToRadF32;
        entry->zoom = EnbIniParser_GetF32(&ini->parser, kEnbStr_ZOOM, NULL, 0.0f);
        entry->ang_x_min = EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_X_MIN, NULL, 0.0f) * kEnbMath_DegToRadF32;
        entry->ang_x_max = EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_X_MAX, NULL, 0.0f) * kEnbMath_DegToRadF32;
        entry->ang_y_min = EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y_MIN, NULL, 0.0f) * kEnbMath_DegToRadF32;
        entry->ang_y_max = EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y_MAX, NULL, 0.0f) * kEnbMath_DegToRadF32;
        entry->zoom_min = EnbIniParser_GetF32(&ini->parser, kEnbStr_ZOOM_MIN, NULL, 0.0f);
        entry->zoom_max = EnbIniParser_GetF32(&ini->parser, kEnbStr_ZOOM_MAX, NULL, 0.0f);
        entry->ctrl_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_CTRL_ID);
    }
}

static void enb_load_monitor_section(EnbSceneIniBufferObj *ini, EnbSceneLayoutData *layout) {
    s32 count;
    s32 i;

    EnbIniParser_SelectSection(&ini->parser, kEnbStr_MONITOR_HEADER, 0);
    (void)EnbIniParser_GetF32(&ini->parser, kEnbStr_VERSION_2, NULL, 0.0f);
    count = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_MONITOR_NUM);
    EnbScene_AllocMonitorArray(&layout->monitors, count, kEnbStr_m_aMonitor);

    for (i = 0; i < count; i++) {
        EnbSceneMonitorLayoutEntry *entries = layout->monitors.data;
        EnbSceneMonitorLayoutEntry *entry = &entries[i];
        char unused_buf[16];
        s32 res_count;
        s32 j;

        EnbIniParser_SelectSection(&ini->parser, kEnbStr_MONITOR_d, i);
        entry->pos.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_X, NULL, 0.0f);
        entry->pos.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Y, NULL, (f32)i);
        entry->pos.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Z, NULL, 0.0f);

        res_count = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_SCENE_NUM_2);
        enb_layout_copy_str(unused_buf, kEnbStr_ReverbDefaultEmpty, 15);
        EnbScene_AllocMonitorResNames(&entry->res_names, res_count, kEnbStr_Monitor_d_aResName, i);

        for (j = 0; j < res_count; j++) {
            char (*res_names)[128] = entry->res_names.data;
            const char *val;

            EnbString_Format(unused_buf, kEnbStr_SCENE_d_2, j);
            val = EnbIniParser_GetString(&ini->parser, kEnbStr_SceneDebugEmpty, unused_buf);
            enb_layout_copy_str(res_names[j], val, 127);
        }
    }
}

static void enb_load_entrance_section(EnbSceneIniBufferObj *ini, EnbSceneLayoutData *layout) {
    s32 count = EnbIniParser_GetS32(&ini->parser, kEnbStr_ENTRANCE_HEADER, kEnbStr_ENTRANCE_NUM);
    s32 i;

    EnbScene_AllocEntranceArray(&layout->entrances, count, kEnbStr_m_aEntrance);
    for (i = 0; i < count; i++) {
        EnbSceneEntrance *entries = layout->entrances.data;
        EnbSceneEntrance *entry = &entries[i];
        char comment_default[64];
        const char *str_val;

        EnbIniParser_SelectSection(&ini->parser, kEnbStr_ENTRANCE_d, i);
        enb_layout_copy_str(comment_default, kEnbStr_EmptyDebugLabel, 63);
        EnbSceneEntry_FormatIndexedName(comment_default, kEnbStr_Pos_d, i);

        str_val = EnbIniParser_GetString(&ini->parser, comment_default, kEnbStr_COMMENT);
        enb_layout_copy_str(entry->comment, str_val, 31);

        entry->pos.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_X, NULL, 0.0f);
        entry->pos.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Y, NULL, 0.0f);
        entry->pos.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Z, NULL, 0.0f);
        entry->rot_y = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y, NULL, 0.0f));

        str_val = EnbIniParser_GetString(&ini->parser, kEnbStr_SceneDebugEmpty, kEnbStr_EXIT_SCENE_NAME);
        enb_layout_copy_str(entry->exit_scene_name, str_val, 15);
        entry->exit_entrance_id = (s32)EnbIniParser_GetU8(&ini->parser, NULL, kEnbStr_EXIT_ENTRANCE);
    }
}

static void enb_load_standpos_section(EnbSceneIniBufferObj *ini, EnbSceneLayoutData *layout) {
    s32 count = EnbIniParser_GetS32(&ini->parser, kEnbStr_STANDPOS_HEADER, kEnbStr_STANDPOS_NUM);
    s32 i;

    EnbScene_AllocStandPosArray(&layout->stand_pos, count, kEnbStr_m_aStandPos);
    for (i = 0; i < count; i++) {
        EnbSceneStandPos *entries = layout->stand_pos.data;
        EnbSceneStandPos *entry = &entries[i];
        const char *str_val;

        EnbIniParser_SelectSection(&ini->parser, kEnbStr_STANDPOS_d, i);
        str_val = EnbIniParser_GetString(&ini->parser, kEnbStr_Unnamed, kEnbStr_NAME);
        enb_layout_copy_str(entry->name, str_val, 31);

        entry->pos.x = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_X, NULL, 0.0f);
        entry->pos.y = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Y, NULL, 0.0f);
        entry->pos.z = EnbIniParser_GetF32(&ini->parser, kEnbStr_POS_Z, NULL, 0.0f);
        entry->ang.x = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_X, NULL, 0.0f));
        entry->ang.y = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Y, NULL, 0.0f));
        entry->ang.z = enb_wrap_angle_pi(EnbIniParser_GetF32(&ini->parser, kEnbStr_ANG_Z, NULL, 0.0f));
        entry->pos_id = (s32)EnbIniParser_GetU8(&ini->parser, enb_ini_default_u8_arg(-1), kEnbStr_POS_ID);
    }
}

s32 EnbSceneLayout_LoadLayoutIni(void *layout_raw, const char *ini_path) {
    EnbSceneLayoutData *layout = layout_raw;
    EnbSceneIniBufferObj ini;

    ini.stream_vtable = kEnbIniParser_StreamVtable;
    EnbTextStreamStorage_Reset(&ini.parser.stream.text_stream);
    ini.parser_vtable = kEnbIniParser_Vtable;
    ini.aux_buf.raw_vt = kEnbSceneLinkCursor_Vtable;
    ini.aux_buf.buf.data = NULL;
    ini.aux_buf.buf.size = 0U;
    ini.aux_buf.buf.owned = 0U;
    ini.aux_buf.raw_vt = kEnbReverbIniBuf_Vtable;
    EnbIniTextParser_ResetCursor(&ini.parser);

    EnbIniParser_OpenFile(&ini.parser, ini_path, 1);

    enb_load_mapparts_section(&ini, layout);
    enb_load_object_section(&ini, layout);
    enb_load_chara_section(&ini, layout);
    enb_load_camera_section(&ini, layout);
    enb_load_monitor_section(&ini, layout);
    enb_load_entrance_section(&ini, layout);
    enb_load_standpos_section(&ini, layout);

    ini.parser_vtable = kEnbIniParser_Vtable;
    ini.aux_buf.raw_vt = kEnbReverbIniBuf_Vtable;
    EnbOwnedMemBuf_Clear(&ini.aux_buf.buf);
    ini.aux_buf.raw_vt = kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf_Clear(&ini.aux_buf.buf);
    ini.stream_vtable = kEnbIniParser_StreamVtable;
    EnbByteQueueStorage_Reset(&ini.parser.stream.byte_queue);
    return 1;
}

s32 EnbScene_AllocStandPosArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        if (arr->data != NULL) {
            u8 *raw_ptr = arr->data;

            EnbMemoryArena_Delete(raw_ptr - 16);
        }
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *mem;

        va_start(ap, fmt);
        enb_layout_copy_str(tag_buf, kEnbStr_Empty, 31);
        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 32U, fmt, ap);
            tag_buf[31] = '\0';
        } else {
            tag_buf[0] = '\0';
        }
        va_end(ap);

        mem = EnbMemoryArena_OpNew((u32)((count * ENB_LAYOUT_ENTRY_SIZE_BYTES) + 16), tag_buf);
        CRT____construct_new_array(mem, EnbSceneStandPos_Construct, NULL, ENB_LAYOUT_ENTRY_SIZE_BYTES, count);
        arr->data = mem;
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

void *EnbSceneStandPos_Construct(void *pos_raw) {
    EnbSceneStandPos *pos = pos_raw;

    pos->scale_w = 1.0f;
    enb_layout_copy_str(pos->name, kEnbStr_Empty, 31);
    return pos;
}

char *EnbSceneEntry_FormatIndexedName(char *dst, const char *fmt, ...) {
    va_list ap;

    if (fmt != NULL) {
        va_start(ap, fmt);
        SCE__vsnprintf(dst, ENB_LAYOUT_INDEXED_NAME_LEN, fmt, ap);
        va_end(ap);
        dst[ENB_LAYOUT_INDEXED_NAME_LEN - 1] = '\0';
    } else {
        dst[0] = '\0';
    }
    return dst;
}

s32 EnbScene_AllocEntranceArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        if (arr->data != NULL) {
            u8 *raw_ptr = arr->data;

            EnbMemoryArena_Delete(raw_ptr - 16);
        }
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *mem;

        va_start(ap, fmt);
        enb_layout_copy_str(tag_buf, kEnbStr_Empty, 31);
        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 32U, fmt, ap);
            tag_buf[31] = '\0';
        } else {
            tag_buf[0] = '\0';
        }
        va_end(ap);

        mem = EnbMemoryArena_OpNew((u32)((count * ENB_LAYOUT_ENTRY_SIZE_BYTES) + 16), tag_buf);
        CRT____construct_new_array(mem, EnbSceneEntrance_Construct, NULL, ENB_LAYOUT_ENTRY_SIZE_BYTES, count);
        arr->data = mem;
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

void *EnbSceneEntrance_Construct(void *entry_raw) {
    EnbSceneEntrance *entry = entry_raw;

    entry->scale_w = 1.0f;
    enb_layout_copy_str(entry->comment, kEnbStr_Empty, 31);
    enb_layout_copy_str(entry->exit_scene_name, kEnbStr_ReverbDefaultEmpty, 15);
    return entry;
}
