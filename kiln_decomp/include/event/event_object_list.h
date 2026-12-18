#ifndef EVENT_EVENT_OBJECT_LIST_H
#define EVENT_EVENT_OBJECT_LIST_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void EnbEventObjectList_ParseCategory(
    EnbEventObjectList *list,
    EnbEventScriptBank *bank,
    u8 category,
    EnbIniTextParser *ini,
    const char *section_fmt);
void *EnbEventObjectList_GetFogLinkIds(void *list_raw, u32 key);
void *EnbDynArrayEventLink_Destroy(void *self_raw, s16 delete_flag);
EnbEventScriptEntry *EnbEventObjectList_FindScriptById(void *list_raw, s32 ctrl_id);
void EnbEventObjectList_Clear(EnbEventObjectList *list);
s32 EnbEventObjectList_LoadIni(
    void *list_raw,
    const char *event_ini_path,
    const char *fog_ini_path,
    const void *fog_tags_raw);
EnbEventScriptEntry **EnbEventScriptPtr_LowerBound(
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag);
EnbEventScriptPtrPair *EnbEventScriptPtr_EqualRange(
    EnbEventScriptPtrPair *out_pair,
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag);
EnbEventScriptEntry **EnbEventScriptPtr_UpperBound(
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag);
EnbEventScriptEntry **EnbEventScriptPtr_LowerBoundAlt(
    EnbEventScriptEntry **begin,
    EnbEventScriptEntry **end,
    EnbEventScriptEntry *const *key_ptr,
    s8 unused_flag);

#ifdef __cplusplus
}
#endif

#endif /* EVENT_EVENT_OBJECT_LIST_H */
