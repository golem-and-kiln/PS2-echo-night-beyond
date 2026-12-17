/* Echo Night - Beyond document save/load INI initialization and script state synchronization. */

#include <string.h>
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "save/doc_script_map.h"
#include "save/doc_persist.h"

#define ENB_DOC_INI_LINE_DEFAULT        0x178
#define ENB_DOC_MEMO_SLOT_MAX           0x82
#define ENB_DOC_AREA_BYTE_MAX           0x3C
#define ENB_DOC_FLAG_BYTE_MAX           0x1B
#define ENB_DOC_POSE_SLOT_MAX           0x8C
#define ENB_DOC_CTRL_SLOT_MAX           0xC8
#define ENB_DOC_ITEM_PAIR_MAX           0x0F
#define ENB_DOC_WORK_SLOT_MAX           0x3C
#define ENB_DOC_WORK_CTRL_BASE          0xC8
#define ENB_DOC_ITEM_GROUP_A_BASE       0x64
#define ENB_DOC_ITEM_GROUP_A_END        0xC8
#define ENB_DOC_ITEM_GROUP_PAIR_BASE    0x12C
#define ENB_DOC_ITEM_GROUP_PAIR_END     0x190
#define ENB_DOC_ITEM_GROUP_B_BASE       0x190
#define ENB_DOC_ITEM_GROUP_B_END        0x1F4
#define ENB_DOC_ITEM_GROUP_C_BASE       0x3E80
#define ENB_DOC_ITEM_GROUP_C_END        0x3EA8

static s32 enb_doc_parse_memo_tag(const char *tag_str) {
    s32 major = 0;
    s32 minor = 0;

    if (SCE__sscanf(tag_str, kEnbStr_m_03d_02d, &major, &minor) == 2) {
        return major * 100 + (minor % 100);
    }
    return 0;
}

static u32 enb_doc_pack_hi16(u32 hi_word, s32 lo_id) {
    return (hi_word << 16) | ((u32)lo_id & 0xFFFFU);
}

static void enb_doc_map_upsert(EnbDocCore *core, s32 key, s32 val) {
    EnbDocIntMapPair pair;
    s32 key_copy = key;
    s32 val_copy = val;

    EnbDocIntMap_SetOrInsert(&pair, &core->keys_a, &key_copy, &val_copy);
}

static s32 enb_doc_ini_read_ctrl_id(EnbIniTextParser *ini, const char *category, s32 idx) {
    EnbName32 sec_name;

    EnbName32_Format(&sec_name, kEnbStr_s_d_2, category, idx);
    if (EnbIniParser_SelectSection(ini, sec_name.text, 0) == 0) {
        return 0;
    }
    return (s32)EnbIniParser_GetU8(ini, NULL, kEnbStr_CtrlID);
}

s32 EnbDocPersist_ReadStageFromCore(EnbDocCore *core, EnbDocSaveStage *stage) {
    const EnbDocTemplateData *tpl = gEnbDoc_TemplateDataPtr;
    s32 i;

    CRT__memset(stage->memo_slots, 0, sizeof(stage->memo_slots));
    CRT__memset(stage->area_bytes_1258, 0, sizeof(stage->area_bytes_1258));
    CRT__memset(stage->short_flags_1154, 0, sizeof(stage->short_flags_1154));
    CRT__memset(stage->tail_flags_1294, 0, sizeof(stage->tail_flags_1294));
    CRT__memset(stage->tail_flags_1368, 0, sizeof(stage->tail_flags_1368));

    for (i = 0; i < tpl->memo_count; i++) {
        s32 memo_id = enb_doc_parse_memo_tag(tpl->memos[i].tag);
        u32 fog_key = EnbDoc_PackMemoKey((u32)memo_id);
        u32 prog_key = EnbDoc_PackProgressKey((u32)memo_id);

        stage->memo_slots[i].memo_id = (s16)memo_id;
        stage->memo_slots[i].flag_a = (s8)EnbDocCore_GetKeyValueFlagAlt(core, fog_key, 0);
        stage->memo_slots[i].flag_b = (s8)EnbDocCore_GetKeyValueFlagAlt(core, prog_key, 0);
    }

    for (i = 0; i < ENB_DOC_AREA_BYTE_MAX; i++) {
        u32 key = enb_doc_pack_hi16(0x7200U, i + 1);
        s32 val = EnbDocCore_GetKeyValueFlagAlt(core, key, 0);

        stage->area_bytes_1258[i] = (s8)(val - ENB_DOC_WORK_CTRL_BASE);
    }

    for (i = 0; i < ENB_DOC_MEMO_SLOT_MAX; i++) {
        u32 key = enb_doc_pack_hi16(0x7300U, i + 1);

        stage->short_flags_1154[i] = (s16)EnbDocCore_GetKeyValueFlagAlt(core, key, 0);
    }

    for (i = 0; i < ENB_DOC_FLAG_BYTE_MAX; i++) {
        u32 key_hi75 = enb_doc_pack_hi16(0x7500U, i + 1);
        u32 key_hi74 = enb_doc_pack_hi16(0x7400U, i + 1);

        stage->tail_flags_1294[i] = (s8)EnbDocCore_GetKeyValueFlagAlt(core, key_hi75, 0);
        stage->tail_flags_1368[i] = (s8)EnbDocCore_GetKeyValueFlagAlt(core, key_hi74, 0);
    }

    return 1;
}

static void enb_doc_ini_init(EnbIniTextParser *parser) {
    union {
        const void *ptr;
        u32 word;
    } vt_cast;

    EnbTextStreamStorage_Reset(&parser->stream.text_stream);
    vt_cast.ptr = kEnbIniParser_StreamVtable;
    parser->stream.text_stream.vtable_word = vt_cast.word;
    vt_cast.ptr = kEnbIniParser_Vtable;
    parser->stream.byte_queue.vtable_word = vt_cast.word;
    parser->tail_buf.vtable = NULL;
    parser->tail_buf.data = NULL;
    parser->tail_buf.size = 0U;
    parser->tail_buf.owned = 0U;
    EnbIniTextParser_ResetCursor(parser);
}

static void enb_doc_ini_close(EnbIniTextParser *parser) {
    const void *vt_buf = kEnbReverbIniBuf_Vtable;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    parser->tail_buf.vtable = vt_buf;
    EnbOwnedMemBuf_Clear(&parser->tail_buf);
    parser->tail_buf.vtable = vt_link;
    EnbOwnedMemBuf_Clear(&parser->tail_buf);
    parser->stream.byte_queue.vtable_word = 0U;
    EnbByteQueueStorage_Reset(&parser->stream.byte_queue);
}

s32 EnbDocPersist_LoadSaveDataIni(EnbDocCore *core, EnbDocSaveStage *stage) {
    EnbDocSaveCategoryDesc categories[3];
    EnbIniTextParser parser;
    char path_buf[256];
    EnbName32 name_buf;
    EnbName32 sec_name;
    const char *full_path;
    s32 counts[3];
    s32 work_counts[3];
    s32 cat;
    s32 ctrl_idx = 0;
    s32 pair_idx = 0;
    s32 work_idx = 0;
    s32 i;

    CRT__memset(stage->ctrl_slots, 0, sizeof(stage->ctrl_slots));
    CRT__memset(stage->entity_works, 0, sizeof(stage->entity_works));
    CRT__memset(stage->item_flags_a, 0, sizeof(stage->item_flags_a));
    CRT__memset(stage->item_pairs, 0, sizeof(stage->item_pairs));
    CRT__memset(stage->item_flags_b, 0, sizeof(stage->item_flags_b));

    enb_doc_ini_init(&parser);

    full_path = EnbPathStatic_Format(path_buf, 1, kEnbStr_staydata_EN3_SaveData_tx_2);
    if (EnbIniParser_OpenFile(&parser, full_path, 1) == 0) {
        enb_doc_ini_close(&parser);
        return 0;
    }

    for (i = 0; i < 3; i++) {
        categories[i] = kEnbDoc_LoadSaveCategories[i];
        counts[i] = 0;
        work_counts[i] = 0;
    }

    for (cat = 0; cat < 3; cat++) {
        if (EnbIniParser_SelectSection(&parser, kEnbStr_EchoNight3_SaveDataList, 0) != 0) {
            CRT__strncpy(name_buf.text, categories[cat].name, 31);
            name_buf.text[31] = '\0';
            EnbName32_Format(&name_buf, kEnbStr_sNum, categories[cat].name);
            counts[cat] = (s32)EnbIniParser_GetU8(&parser, NULL, name_buf.text);
            EnbName32_Format(&name_buf, kEnbStr_sWorkNum, categories[cat].name);
            work_counts[cat] = (s32)EnbIniParser_GetU8(&parser, NULL, name_buf.text);
        }

        for (i = 0; i < counts[cat]; i++) {
            s32 ctrl_id;

            EnbName32_Format(&sec_name, kEnbStr_s_d_2, categories[cat].name, i);
            if (EnbIniParser_SelectSection(&parser, sec_name.text, 0) == 0) {
                continue;
            }
            ctrl_id = (s32)EnbIniParser_GetU8(&parser, NULL, kEnbStr_CtrlID);
            if (ctrl_id == 0) {
                continue;
            }

            if (ctrl_idx < ENB_DOC_CTRL_SLOT_MAX) {
                stage->ctrl_slots[ctrl_idx].ctrl_id = ctrl_id;
                stage->ctrl_slots[ctrl_idx].state =
                    EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 0U), 0);
                ctrl_idx++;
            }

            if (ctrl_id >= ENB_DOC_ITEM_GROUP_A_BASE && ctrl_id < ENB_DOC_ITEM_GROUP_A_END) {
                stage->item_flags_a[ctrl_id - ENB_DOC_ITEM_GROUP_A_BASE] =
                    (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 0U), 0);
            } else if (ctrl_id >= ENB_DOC_ITEM_GROUP_PAIR_BASE && ctrl_id < ENB_DOC_ITEM_GROUP_PAIR_END) {
                if (pair_idx < ENB_DOC_ITEM_PAIR_MAX) {
                    stage->item_pairs[pair_idx].ctrl_offset = (s8)(ctrl_id - ENB_DOC_ITEM_GROUP_PAIR_BASE);
                    stage->item_pairs[pair_idx].flag_val =
                        (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 0U), 0);
                    pair_idx++;
                }
            } else if (ctrl_id >= ENB_DOC_ITEM_GROUP_B_BASE && ctrl_id < ENB_DOC_ITEM_GROUP_B_END) {
                stage->item_flags_b[ctrl_id - ENB_DOC_ITEM_GROUP_B_BASE] =
                    (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 0U), 0);
            } else if (ctrl_id >= ENB_DOC_ITEM_GROUP_C_BASE && ctrl_id < ENB_DOC_ITEM_GROUP_C_END) {
                stage->item_flags_c[ctrl_id - ENB_DOC_ITEM_GROUP_C_BASE] =
                    (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 0U), 0);
            }
        }

        for (i = 0; i < work_counts[cat]; i++) {
            s32 ctrl_id = enb_doc_ini_read_ctrl_id(&parser, categories[cat].name, i);

            if (ctrl_id != 0 && work_idx < ENB_DOC_WORK_SLOT_MAX) {
                s32 flag_pair[2];

                stage->entity_works[work_idx].ctrl_offset = (s8)(ctrl_id - ENB_DOC_WORK_CTRL_BASE);
                stage->entity_works[work_idx].flag_0 =
                    (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 0U), 0);
                stage->entity_works[work_idx].flag_1 =
                    (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 1U), 0);
                EnbDocCore_GetFlagPair(flag_pair, core, (u32)ctrl_id);
                stage->entity_works[work_idx].pair_0 = (s8)flag_pair[0];
                stage->entity_works[work_idx].pair_1 = (s16)flag_pair[1];
                stage->entity_works[work_idx].flag_4 =
                    (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 4U), 0);
                stage->entity_works[work_idx].flag_5 =
                    (s8)EnbDocCore_GetKeyValueFlagAlt(core, EnbMath_PackU16Pair((u32)ctrl_id, 5U), 0);
                work_idx++;
            }
        }
    }

    enb_doc_ini_close(&parser);
    return 1;
}

s32 EnbDocPersist_ExportFromCore(void *core_raw, void *stage_raw) {
    EnbDocCore *core = core_raw;
    EnbDocSaveStage *stage = stage_raw;
    s32 pair[2];
    s32 i;
    s32 count;

    EnbDocPersist_LoadSaveDataIni(core, stage);
    EnbDocPersist_ReadStageFromCore(core, stage);
    CRT__memset(stage->pose_slots, 0, sizeof(stage->pose_slots));

    count = core->pose_keys.count;
    if (count > ENB_DOC_POSE_SLOT_MAX) {
        count = ENB_DOC_POSE_SLOT_MAX;
    }
    for (i = 0; i < count; i++) {
        stage->pose_slots[i].key = core->pose_keys.items[i];
        stage->pose_slots[i].sample = core->pose_vals.items[i];
    }

    EnbDocCore_GetGlobalPair99(pair, core);
    stage->global_flag_a = pair[0];
    stage->global_flag_b = pair[1];
    return 1;
}

s32 EnbDocPersist_WriteMemosAndFlagsToCore(EnbDocCore *core, const EnbDocSaveStage *stage) {
    s32 i;

    for (i = 0; i < ENB_DOC_MEMO_SLOT_MAX; i++) {
        u16 memo_id = (u16)stage->memo_slots[i].memo_id;

        if (memo_id == 0U) {
            continue;
        }
        enb_doc_map_upsert(core, (s32)(((u32)0x7530U << 16) | memo_id), stage->memo_slots[i].flag_a);
        enb_doc_map_upsert(core, (s32)(((u32)0x7100U << 16) | memo_id), stage->memo_slots[i].flag_b);
    }

    for (i = 0; i < ENB_DOC_AREA_BYTE_MAX; i++) {
        s32 key = (s32)enb_doc_pack_hi16(0x7200U, i + 1);
        s32 val = (s32)stage->area_bytes_1258[i] + ENB_DOC_WORK_CTRL_BASE;

        enb_doc_map_upsert(core, key, val);
    }

    for (i = 0; i < ENB_DOC_MEMO_SLOT_MAX; i++) {
        s32 key = (s32)enb_doc_pack_hi16(0x7300U, i + 1);

        enb_doc_map_upsert(core, key, stage->short_flags_1154[i]);
    }

    for (i = 0; i < ENB_DOC_FLAG_BYTE_MAX; i++) {
        s32 key = (s32)enb_doc_pack_hi16(0x7500U, i + 1);

        enb_doc_map_upsert(core, key, stage->tail_flags_1294[i]);
    }
    enb_doc_map_upsert(core, (s32)enb_doc_pack_hi16(0x7500U, 0), ENB_DOC_FLAG_BYTE_MAX);

    for (i = 0; i < ENB_DOC_FLAG_BYTE_MAX; i++) {
        s32 key = (s32)enb_doc_pack_hi16(0x7400U, i + 1);

        enb_doc_map_upsert(core, key, stage->tail_flags_1368[i]);
    }

    return 1;
}

s32 EnbDocPersist_WriteWorldSlotsToCore(EnbDocCore *core, const EnbDocSaveStage *stage) {
    s32 i;

    for (i = 0; i < ENB_DOC_CTRL_SLOT_MAX; i++) {
        s32 ctrl_id = (s32)(u16)stage->ctrl_slots[i].ctrl_id;

        if (ctrl_id > 0) {
            enb_doc_map_upsert(core, (s32)(((u32)(u16)ctrl_id) << 16), stage->ctrl_slots[i].state);
        }
    }

    for (i = 0; i < 100; i++) {
        if (stage->item_flags_a[i] > 0) {
            enb_doc_map_upsert(
                core,
                (s32)(((u32)(u16)(i + ENB_DOC_ITEM_GROUP_A_BASE)) << 16),
                stage->item_flags_a[i]);
        }
    }

    for (i = 0; i < ENB_DOC_ITEM_PAIR_MAX; i++) {
        s32 ctrl_id = (s32)stage->item_pairs[i].ctrl_offset + ENB_DOC_ITEM_GROUP_PAIR_BASE;

        if (ctrl_id > ENB_DOC_ITEM_GROUP_PAIR_BASE) {
            enb_doc_map_upsert(core, (s32)(((u32)(u16)ctrl_id) << 16), stage->item_pairs[i].flag_val);
        }
    }

    for (i = 0; i < 15; i++) {
        if (stage->item_flags_b[i] > 0) {
            enb_doc_map_upsert(
                core,
                (s32)(((u32)(u16)(i + ENB_DOC_ITEM_GROUP_B_BASE)) << 16),
                stage->item_flags_b[i]);
        }
    }

    for (i = 0; i < 40; i++) {
        if (stage->item_flags_c[i] > 0) {
            enb_doc_map_upsert(
                core,
                (s32)(((u32)(u16)(i + ENB_DOC_ITEM_GROUP_C_BASE)) << 16),
                stage->item_flags_c[i]);
        }
    }

    for (i = 0; i < ENB_DOC_WORK_SLOT_MAX; i++) {
        const EnbDocSavedEntityWork *w = &stage->entity_works[i];
        s32 ctrl_id = (s32)w->ctrl_offset + ENB_DOC_WORK_CTRL_BASE;
        u32 base_hi;

        if (ctrl_id <= ENB_DOC_WORK_CTRL_BASE) {
            continue;
        }
        base_hi = ((u32)(u16)ctrl_id) << 16;
        enb_doc_map_upsert(core, (s32)(base_hi | 0U), w->flag_0);
        enb_doc_map_upsert(core, (s32)(base_hi | 1U), w->flag_1);
        enb_doc_map_upsert(core, (s32)(base_hi | 2U), w->pair_1);
        enb_doc_map_upsert(core, (s32)(base_hi | 3U), w->pair_0);
        enb_doc_map_upsert(core, (s32)(base_hi | 4U), w->flag_4);
        enb_doc_map_upsert(core, (s32)(base_hi | 5U), w->flag_5);
    }

    return 1;
}

void EnbDocPersist_ImportIntoCore(void *core_raw, const void *stage_raw) {
    EnbDocCore *core = core_raw;
    const EnbDocSaveStage *stage = stage_raw;
    s32 pair[2];
    s32 i;

    EnbDocCore_ClearAll(core);
    core->pose_keys.count = 0;
    core->pose_vals.count = 0;

    for (i = 0; i < ENB_DOC_POSE_SLOT_MAX; i++) {
        EnbDocPoseSample sample = stage->pose_slots[i].sample;
        s32 key = stage->pose_slots[i].key;
        s32 *begin;
        s32 *end;
        s32 *pos;
        s32 idx;

        if (key <= 0) {
            continue;
        }
        begin = EnbDynArrayS32_BeginPtr(&core->pose_keys);
        end = EnbDynArrayS32_EndPtr(&core->pose_keys);
        pos = EnbAlgo_LowerBoundS32(begin, end, &key);
        idx = (s32)(pos - EnbDynArrayS32_BeginPtr(&core->pose_keys));

        if (pos != EnbDynArrayS32_EndPtr(&core->pose_keys) && *pos == key) {
            EnbDocPoseSample_Copy(EnbDynArrayDocPose_At(&core->pose_vals, idx), &sample);
        } else {
            EnbDocPosePair pose_pair;

            EnbDynArrayS32_InsertAtIdx(&core->pose_keys, idx, &key);
            EnbDynArrayDocPose_InsertAt(&core->pose_vals, idx, &sample);
            EnbDocPosePair_Init(&pose_pair, pos, EnbDynArrayDocPose_GetData(&core->pose_vals) + idx);
        }
    }

    EnbDocPersist_WriteWorldSlotsToCore(core, stage);
    EnbDocPersist_WriteMemosAndFlagsToCore(core, stage);
    pair[0] = stage->global_flag_a;
    pair[1] = stage->global_flag_b;
    EnbDocCore_SyncGlobalProgress(core, pair);
}

s32 EnbDocCore_InitFromSaveDataIni(void *core_raw, const char *ini_path) {
    EnbDocCore *core = core_raw;
    const EnbDocTemplateData *tpl = gEnbDoc_TemplateDataPtr;
    EnbDocSaveCategoryDesc categories[4];
    EnbIniTextParser parser;
    EnbName32 name_buf;
    EnbName32 sec_name;
    s32 cat;
    s32 i;
    s32 j;

    enb_doc_ini_init(&parser);

    if (EnbIniParser_OpenFile(&parser, ini_path, 1) == 0) {
        enb_doc_ini_close(&parser);
        return 0;
    }

    for (i = 0; i < 4; i++) {
        categories[i] = kEnbDoc_InitSaveCategories[i];
    }

    for (cat = 0; cat < 4; cat++) {
        s32 entry_num = 0;
        s32 work_num = 0;

        if (EnbIniParser_SelectSection(&parser, kEnbStr_EchoNight3_SaveDataList, 0) != 0) {
            CRT__strncpy(name_buf.text, categories[cat].name, 31);
            name_buf.text[31] = '\0';
            EnbName32_Format(&name_buf, kEnbStr_sNum, categories[cat].name);
            entry_num = (s32)EnbIniParser_GetU8(&parser, NULL, name_buf.text);
            EnbName32_Format(&name_buf, kEnbStr_sWorkNum, categories[cat].name);
            work_num = (s32)EnbIniParser_GetU8(&parser, NULL, name_buf.text);
        }
        categories[cat].start_offset = entry_num;
        categories[cat].flags = work_num;
    }

    EnbDynArrayS32_ReinitWithCapacity(&core->keys_a, 0);
    EnbDynArrayS32_InitWithCapacity(&core->vals_a, 0);

    for (cat = 0; cat < 4; cat++) {
        s32 entry_num = categories[cat].start_offset;

        for (i = 0; i < entry_num; i++) {
            s32 work_total;

            EnbName32_Format(&sec_name, kEnbStr_s_d_2, categories[cat].name, i);
            if (EnbIniParser_SelectSection(&parser, sec_name.text, 0) == 0) {
                continue;
            }
            work_total = categories[cat].flags;
            for (j = 0; j < work_total; j++) {
                EnbName32 work_key;
                s32 ctrl_id;
                s32 init_val;

                CRT__strncpy(work_key.text, kEnbStr_Empty, 31);
                work_key.text[31] = '\0';
                EnbName32_Format(&work_key, kEnbStr_Work_d, j);
                ctrl_id = (s32)EnbIniParser_GetU8(&parser, NULL, kEnbStr_CtrlID);
                init_val = (s32)EnbIniParser_GetU8(&parser, NULL, work_key.text);

                if (ctrl_id == 0 && gEnbDoc_InitSaveWarnOnce != 0U) {
                    s32 choice = EnbDebug_AssertPrompt(
                        kEnbStr_EN3_Document_cpp,
                        ENB_DOC_INI_LINE_DEFAULT,
                        kEnbStr_DocInitSaveFail,
                        categories[cat].name,
                        i,
                        j);
                    gEnbDoc_InitSaveWarnOnce = (choice == 1) ? 1U : 0U;
                }
                EnbDocCore_SetKeyValue(core, (s32)(((u32)(u16)ctrl_id << 16) | ((u32)j & 0xFFFFU)), init_val);
            }
        }
    }

    EnbDynArrayS32_ReinitWithCapacity(&core->pose_keys, ENB_DOC_POSE_SLOT_MAX);
    EnbDynArrayDocPose_InitWithCapacity(&core->pose_vals, ENB_DOC_POSE_SLOT_MAX);

    for (i = 0; i < tpl->memo_count; i++) {
        s32 memo_id = enb_doc_parse_memo_tag(tpl->memos[i].tag);
        s32 fog_default = 0;

        memcpy(&fog_default, &tpl->memos[i].tag[16], sizeof(fog_default));
        EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7530U, memo_id), fog_default);
        EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7100U, memo_id), 0);
    }

    for (i = 0; i <= ENB_DOC_AREA_BYTE_MAX; i++) {
        EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7200U, i), 0);
    }
    EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(0x7200U, 0U), 1);
    EnbDocCore_SetKeyValueFlag(core, EnbMath_PackU16Pair(0x7200U, 1U), 0xF7);

    for (i = 0; i <= tpl->memo_count; i++) {
        EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7300U, i), 0);
    }

    for (i = 1; i <= ENB_DOC_FLAG_BYTE_MAX; i++) {
        EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7500U, i), 0);
        EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7400U, i), 0);
    }
    EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7500U, 0), 0);
    EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7000U, 0), 0);
    EnbDocCore_SetKeyValue(core, (s32)enb_doc_pack_hi16(0x7000U, 1), 0);

    enb_doc_ini_close(&parser);
    return 1;
}
