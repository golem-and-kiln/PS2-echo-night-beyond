#ifndef SAVE_DOC_PERSIST_H
#define SAVE_DOC_PERSIST_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 EnbDocPersist_ReadStageFromCore(EnbDocCore *core, EnbDocSaveStage *stage);
s32 EnbDocPersist_LoadSaveDataIni(EnbDocCore *core, EnbDocSaveStage *stage);
s32 EnbDocPersist_ExportFromCore(void *core_raw, void *stage_raw);
s32 EnbDocPersist_WriteMemosAndFlagsToCore(EnbDocCore *core, const EnbDocSaveStage *stage);
s32 EnbDocPersist_WriteWorldSlotsToCore(EnbDocCore *core, const EnbDocSaveStage *stage);
void EnbDocPersist_ImportIntoCore(void *core_raw, const void *stage_raw);
s32 EnbDocCore_InitFromSaveDataIni(void *core_raw, const char *ini_path);

#ifdef __cplusplus
}
#endif

#endif /* SAVE_DOC_PERSIST_H */
