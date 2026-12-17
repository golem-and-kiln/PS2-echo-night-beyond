/* Echo Night - Beyond span controller and environment metric getters. */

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
#include "core/span_controller.h"

s32 EnbSpanCtrl_IsClassTagMatch(const EnbSpanController *ctrl)
{
    return (ctrl->class_tag == ENB_SPAN_CTRL_CLASS_TAG) ? 1 : 0;
}

f32 EnbSpanCtrl_GetSpanSecondaryB(const EnbSpanController *ctrl)
{
    return ctrl->span_secondary_b;
}

f32 EnbSpanCtrl_GetSpanSecondaryA(const EnbSpanController *ctrl)
{
    return ctrl->span_secondary_a;
}

f32 EnbSpanCtrl_GetSecondRatioStartToRange(const EnbSpanController *ctrl)
{
    return ctrl->second_start / (ctrl->second_end - ctrl->second_start);
}

f32 EnbSpanCtrl_GetSecondInvRange(const EnbSpanController *ctrl)
{
    return 1.0f / (ctrl->second_end - ctrl->second_start);
}

f32 EnbSpanCtrl_GetUnitScale(void)
{
    return 1.0f;
}

f32 EnbSpanCtrl_ClampedAxisDot(const EnbSpanController *ctrl, const EnbVec3f *rhs)
{
    f32 dot = (ctrl->axis_vec.x * rhs->x) +
              (ctrl->axis_vec.y * rhs->y) +
              (ctrl->axis_vec.z * rhs->z);
    if (!(dot <= 1.0f)) {
        return 1.0f;
    }
    if (dot < 0.0f) {
        return 0.0f;
    }
    return dot;
}

f32 EnbGlobalEnv_GetViewParamB(void)
{
    return gEnbScene_DefaultEnvRootPtr->env_view->sub_metrics->metric_b;
}

f32 EnbGlobalEnv_GetViewParamA(void)
{
    return gEnbScene_DefaultEnvRootPtr->env_view->sub_metrics->metric_a;
}

f32 EnbSpanCtrl_GetFirstRatioStartToRange(const EnbSpanController *ctrl)
{
    return ctrl->first_start / (ctrl->first_end - ctrl->first_start);
}

f32 EnbSpanCtrl_GetActiveScalar(const EnbSpanController *ctrl)
{
    return (ctrl->is_active != 0U) ? ctrl->active_scalar : 0.0f;
}

f32 EnbSpanCtrl_GetFirstInvRange(const EnbSpanController *ctrl)
{
    return 1.0f / (ctrl->first_end - ctrl->first_start);
}

f32 EnbSpanCtrl_GetFirstEndOverRange(const EnbSpanController *ctrl)
{
    return 1.0f + (ctrl->first_start / (ctrl->first_end - ctrl->first_start));
}
