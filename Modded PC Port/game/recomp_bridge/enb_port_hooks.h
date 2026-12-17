#ifndef ENB_PORT_HOOKS_H
#define ENB_PORT_HOOKS_H

#include <cstdint>
#include "ps2_runtime.h"

namespace enb_port_hooks
{
    using HookInstaller = void (*)(uint32_t addr, PS2Runtime::RecompiledFunction fn);

    void installHooks(HookInstaller installer);
    bool isInGameplay(const uint8_t *rdram) noexcept;
    bool isInCutscene(const uint8_t *rdram) noexcept;
    bool isIntroOrCreditsSkipAllowed() noexcept;
    bool isOnTitleScreen() noexcept;
    bool isOnPushStartScreen() noexcept;
    void applyModernPadHooks(uint8_t *rdram, uint8_t *padBuf) noexcept;
} // namespace enb_port_hooks

extern "C" {
void Widescreen_Mark(int what);
uint32_t enb_game_frame_counter(void);
int enb_is_in_gameplay_c(void);
}

#endif /* ENB_PORT_HOOKS_H */
