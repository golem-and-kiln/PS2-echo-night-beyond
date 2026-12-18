#ifndef CORE_SPAN_CONTROLLER_H
#define CORE_SPAN_CONTROLLER_H

#include "types/all_types.h"

s32 EnbSpanCtrl_IsClassTagMatch(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetSpanSecondaryB(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetSpanSecondaryA(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetSecondRatioStartToRange(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetSecondInvRange(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetUnitScale(void);
f32 EnbSpanCtrl_ClampedAxisDot(const EnbSpanController *ctrl, const EnbVec3f *rhs);
f32 EnbGlobalEnv_GetViewParamB(void);
f32 EnbGlobalEnv_GetViewParamA(void);
f32 EnbSpanCtrl_GetFirstRatioStartToRange(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetActiveScalar(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetFirstInvRange(const EnbSpanController *ctrl);
f32 EnbSpanCtrl_GetFirstEndOverRange(const EnbSpanController *ctrl);

#endif /* CORE_SPAN_CONTROLLER_H */
