#include "enb_port_hooks.h"
#include "enb_menu_mouse.h"
#include "enb_ps2_layouts.h"
#include "ps2_recomp_pc_hooks.h"
#include "ps2_runtime_macros.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

extern "C" {
#include "eeregs.h"
#include "port/controls.h"
#include "port/debug.h"
#include "port/host.h"
#include "port/overlay.h"
#include "port/platform.h"
#include "port/savestate.h"
#include "port/settings.h"
}

namespace
{
    constexpr uint32_t ENB_FUNC_SWAP_DBUFF        = 0x001046F8u;
    constexpr uint32_t ENB_FUNC_VIEW_SCREEN_MAT   = 0x00107158u;
    constexpr uint32_t ENB_FUNC_ECHO3_APP_STEP    = 0x00131700u;
    constexpr uint32_t ENB_FUNC_LOGO_STEP         = 0x001DE100u;
    constexpr uint32_t ENB_FUNC_PLAYER_CTRL_STEP  = 0x001E38B0u;
    constexpr uint32_t ENB_FUNC_TITLE_MENU_UPDATE = 0x001E4F30u;
    constexpr uint32_t ENB_FUNC_PSS_POLL_SKIP     = 0x00267420u;
    constexpr uint32_t ENB_FUNC_PSS_INIT_CTX      = 0x0026A770u;
    constexpr uint32_t ENB_FUNC_PAUSE_ON_UPDATE   = 0x0026E200u;
    constexpr uint32_t ENB_TITLE_OFS_PANEL_MODE   = 0x068Cu;
    constexpr uint32_t ENB_ADDR_PSS_CTX_PTR       = 0x002A4424u;
    constexpr uint32_t ENB_PSS_OFS_CLEAR_RGBA_PTR = 0x0178u;

    std::atomic<uint32_t> g_enb_frame_counter{0u};
    std::atomic<uint32_t> g_last_app_step_frame{0u};
    std::atomic<uint32_t> g_last_logo_frame{0u};
    std::atomic<uint32_t> g_last_player_ctrl_frame{0u};
    std::atomic<uint32_t> g_last_title_push_start_frame{0u};
    std::atomic<uint32_t> g_last_movie_frame{0u};
    std::atomic<uint32_t> g_last_pause_frame{0u};
    std::atomic<bool>     g_movie_allow_skip{false};

    bool g_cutscene_skip_active = false;
    int  g_cutscene_skip_gameplay_streak = 0;
    double g_cutscene_skip_start_s = 0.0;
    int  g_post_skip_suppress_frames = 0;

    float g_mouse_yaw_pending = 0.0f;
    float g_mouse_pitch_pending = 0.0f;
    float g_stick_yaw_pending = 0.0f;
    float g_stick_pitch_pending = 0.0f;

    PS2Runtime::RecompiledFunction s_origSwapDBuff       = nullptr;
    PS2Runtime::RecompiledFunction s_origAppRunStep      = nullptr;
    PS2Runtime::RecompiledFunction s_origLogoStep        = nullptr;
    PS2Runtime::RecompiledFunction s_origPlayerCtrlStep  = nullptr;
    PS2Runtime::RecompiledFunction s_origTitleMenuUpdate = nullptr;
    PS2Runtime::RecompiledFunction s_origPssPollSkip     = nullptr;
    PS2Runtime::RecompiledFunction s_origPssInitCtx      = nullptr;
    PS2Runtime::RecompiledFunction s_origPauseUpdate     = nullptr;

    inline PS2Runtime::RecompiledFunction lookupTableSlot(uint32_t addr) noexcept
    {
        if (addr < g_ps2RecompiledFunctionTableBase || addr >= g_ps2RecompiledFunctionTableEnd || (addr & 3u) != 0u)
            return nullptr;
        const uint32_t idx = (addr - g_ps2RecompiledFunctionTableBase) >> 2;
        if (idx >= g_ps2RecompiledFunctionTableSlotCount)
            return nullptr;
        return g_ps2RecompiledFunctionTable[idx];
    }

    inline void installAndSaveOriginal(enb_port_hooks::HookInstaller installer,
                                       uint32_t addr,
                                       PS2Runtime::RecompiledFunction wrapper,
                                       PS2Runtime::RecompiledFunction *savedOut) noexcept
    {
        PS2Runtime::RecompiledFunction orig = lookupTableSlot(addr);
        if (orig && savedOut)
        {
            *savedOut = orig;
            installer(addr, wrapper);
        }
    }

    float readGuestF32(const uint8_t *rdram, uint32_t addr) noexcept
    {
        const uint32_t off = addr & PS2_RAM_MASK;
        if (off + 4u > PS2_RAM_SIZE)
            return 0.0f;
        float f = 0.0f;
        std::memcpy(&f, rdram + off, sizeof(f));
        return f;
    }

    float wrapRadians(float a) noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        constexpr float kTwoPi = 6.28318530717958647692f;
        while (a > kPi)
            a -= kTwoPi;
        while (a < -kPi)
            a += kTwoPi;
        return a;
    }

    struct GifPacketArg
    {
        int path;
        const uint64_t *qwords;
        size_t bytes;
    };

    void dmacGifSendCb(void *arg)
    {
        const auto *p = static_cast<const GifPacketArg *>(arg);
        port_gs_gif(p->path, p->qwords, p->bytes);
    }

    void sendGifMarker(uint64_t reg, uint64_t value) noexcept
    {
        alignas(16) uint64_t pkt[4] = {
            1ull | (1ull << 15) | (1ull << 60),
            0xEull,
            value,
            reg,
        };
        GifPacketArg arg{2, pkt, sizeof(pkt)};
        port_dmac_call(dmacGifSendCb, &arg);
    }

    void tickFrameCommon(uint8_t *rdram) noexcept
    {
        g_enb_frame_counter.fetch_add(1u, std::memory_order_relaxed);
        ps2_port_hooks::refreshViewScreenMatricesIfChanged(rdram);

        if (port_mpeg_state_busy() == nullptr)
            g_movie_allow_skip.store(false, std::memory_order_relaxed);

        if (g_post_skip_suppress_frames > 0)
            --g_post_skip_suppress_frames;

        if (g_cutscene_skip_active)
        {
            if (enb_port_hooks::isInGameplay(rdram))
                ++g_cutscene_skip_gameplay_streak;
            else
                g_cutscene_skip_gameplay_streak = 0;

            if (g_cutscene_skip_gameplay_streak >= 2 ||
                (port_mpeg_state_busy() != nullptr) ||
                ((port_wall_seconds() - g_cutscene_skip_start_s) >= 45.0))
            {
                g_cutscene_skip_active = false;
                g_cutscene_skip_gameplay_streak = 0;
                g_post_skip_suppress_frames = 6;
                port_set_cutscene_skip(0);
            }
        }

        const int inGameplay = enb_port_hooks::isInGameplay(rdram) ? 1 : 0;
        float yawDelta = 0.0f;
        float pitchDelta = 0.0f;
        if (inGameplay)
        {
            port_controls_keep_gameplay();
            (void)port_controls_take_camera_recenter();
            (void)port_controls_take_gameplay_wheel();

            if (port_controls_is_modern() && port_settings.camera_mode >= 1)
            {
                g_mouse_yaw_pending = wrapRadians(g_mouse_yaw_pending + g_stick_yaw_pending);
                g_mouse_pitch_pending = std::clamp(g_mouse_pitch_pending + g_stick_pitch_pending, -1.0f, 1.0f);
            }
            g_stick_yaw_pending = 0.0f;
            g_stick_pitch_pending = 0.0f;

            if (port_mouse_look(1, &yawDelta, &pitchDelta))
            {
                g_mouse_yaw_pending = wrapRadians(g_mouse_yaw_pending + yawDelta);
                g_mouse_pitch_pending = std::clamp(g_mouse_pitch_pending + pitchDelta, -1.0f, 1.0f);
            }
        }
        else
        {
            (void)port_mouse_look(0, &yawDelta, &pitchDelta);
            (void)port_controls_take_gameplay_wheel();
            (void)port_controls_take_camera_recenter();
            g_mouse_yaw_pending = 0.0f;
            g_mouse_pitch_pending = 0.0f;
            g_stick_yaw_pending = 0.0f;
            g_stick_pitch_pending = 0.0f;
        }

        enb_menu_mouse::onFrameEnd(rdram);
    }

    void hookSwapDBuff(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        tickFrameCommon(rdram);
        if (s_origSwapDBuff)
            s_origSwapDBuff(rdram, ctx, runtime);
    }

    void hookViewScreenMatrix(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        (void)runtime;
        const uint32_t destAddr = getRegU32(ctx, 4);
        const uint32_t sp = getRegU32(ctx, 29);
        const float farz = readGuestF32(rdram, sp);
        ps2_port_hooks::applyViewScreenMatrix(rdram,
                                              destAddr,
                                              ctx->f[12],
                                              ctx->f[13],
                                              ctx->f[14],
                                              ctx->f[15],
                                              ctx->f[16],
                                              ctx->f[17],
                                              ctx->f[18],
                                              ctx->f[19],
                                              farz);
        ctx->pc = getRegU32(ctx, 31);
    }

    void hookAppRunStep(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        g_last_app_step_frame.store(curFrame, std::memory_order_relaxed);
        Widescreen_Mark(PORT_WIDESCREEN_3D);
        if (s_origAppRunStep)
            s_origAppRunStep(rdram, ctx, runtime);
    }

    void hookLogoStep(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        g_last_logo_frame.store(curFrame, std::memory_order_relaxed);
        const uint32_t retAddr = getRegU32(ctx, 31);
        Widescreen_Mark(PORT_WIDESCREEN_2D);
        if (s_origLogoStep)
            s_origLogoStep(rdram, ctx, runtime);
        if (ctx->pc == retAddr)
            Widescreen_Mark(PORT_WIDESCREEN_3D);
    }

    void hookPlayerCtrlStep(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        g_last_player_ctrl_frame.store(curFrame, std::memory_order_relaxed);
        if (s_origPlayerCtrlStep)
            s_origPlayerCtrlStep(rdram, ctx, runtime);
    }

    void hookTitleMenuUpdate(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const uint32_t menuAddr = getRegU32(ctx, 4);
        const int32_t panelMode = (menuAddr != 0u) ? enb_rdram_read_s32(rdram, menuAddr, ENB_TITLE_OFS_PANEL_MODE) : 1;
        if (panelMode == 0)
        {
            const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
            g_last_title_push_start_frame.store(curFrame, std::memory_order_relaxed);
        }
        if (s_origTitleMenuUpdate)
            s_origTitleMenuUpdate(rdram, ctx, runtime);
    }

    void hookPssInitContext(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (s_origPssInitCtx)
            s_origPssInitCtx(rdram, ctx, runtime);
        if (getRegS32(ctx, 2) != 0)
        {
            // memory_heap.c fills fresh allocations with 0xAA, leaving clear_rgba_ptrs[0..3]
            // as 0xAAAAAAAA until frame 0 finishes BuildClearPacket. Zero them before RunLoop polls.
            const EnbGuestPtr32 pssCtxAddr = enb_rdram_read_u32(rdram, ENB_ADDR_PSS_CTX_PTR, 0u);
            if (pssCtxAddr != 0u)
            {
                for (uint32_t i = 0u; i < 4u; ++i)
                    enb_rdram_write_u32(rdram, pssCtxAddr, ENB_PSS_OFS_CLEAR_RGBA_PTR + i * 4u, 0u);
            }
        }
    }

    void hookPssPollSkip(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        (void)rdram;
        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        g_last_movie_frame.store(curFrame, std::memory_order_relaxed);
        g_movie_allow_skip.store(true, std::memory_order_relaxed);
        if (s_origPssPollSkip)
            s_origPssPollSkip(rdram, ctx, runtime);
    }

    void hookPauseUpdate(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        g_last_pause_frame.store(curFrame, std::memory_order_relaxed);
        const uint32_t retAddr = getRegU32(ctx, 31);
        Widescreen_Mark(PORT_WIDESCREEN_2D);
        if (s_origPauseUpdate)
            s_origPauseUpdate(rdram, ctx, runtime);
        if (ctx->pc == retAddr)
            Widescreen_Mark(PORT_WIDESCREEN_3D);
    }
} // namespace

extern "C" void Widescreen_Mark(int what)
{
    if (!port_widescreen())
        return;
    sendGifMarker(PORT_GS_REG_WIDESCREEN, static_cast<uint64_t>(static_cast<uint32_t>(what)));
}

extern "C" uint32_t enb_game_frame_counter(void)
{
    return g_enb_frame_counter.load(std::memory_order_relaxed);
}

extern "C" int enb_is_in_gameplay_c(void)
{
    return enb_port_hooks::isInGameplay(ee_ram) ? 1 : 0;
}

extern "C" void er_game_readout(PortGameReadout *out)
{
    if (!out)
        return;
    std::memset(out, 0, sizeof(*out));
    out->frame = g_enb_frame_counter.load(std::memory_order_relaxed);

    const uint32_t curFrame = out->frame;
    const uint32_t logoFrame = g_last_logo_frame.load(std::memory_order_relaxed);
    const uint32_t movieFrame = g_last_movie_frame.load(std::memory_order_relaxed);
    const uint32_t pauseFrame = g_last_pause_frame.load(std::memory_order_relaxed);
    const uint32_t playerFrame = g_last_player_ctrl_frame.load(std::memory_order_relaxed);
    if (pauseFrame != 0u && (curFrame - pauseFrame) <= 2u)
        out->menu = 2; // Paused
    else if ((logoFrame != 0u && (curFrame - logoFrame) <= 2u) ||
             (movieFrame != 0u && (curFrame - movieFrame) <= 2u))
        out->menu = 1; // Intro / Movie
    else if (playerFrame != 0u && (curFrame - playerFrame) <= 2u)
        out->menu = 0; // Gameplay
    else
        out->menu = 3; // Title / Menu / Transition

    const EnbGuestPtr32 appPtr = enb_rdram_read_u32(ee_ram, ENB_ADDR_APP_INSTANCE_PTR, 0u);
    if (appPtr != 0u)
    {
        out->status = static_cast<unsigned>(enb_rdram_read_u8(ee_ram, appPtr, ENB_APP_OFS_QUIT_FLAG));
        const uint32_t appFrames = enb_rdram_read_u32(ee_ram, appPtr, ENB_APP_OFS_TOTAL_FRAME_COUNT);
        if (appFrames > 0u)
            out->frame = appFrames;
    }
}

namespace enb_port_hooks
{
    void installHooks(HookInstaller installer)
    {
        if (!installer)
            return;

        installAndSaveOriginal(installer, ENB_FUNC_SWAP_DBUFF, hookSwapDBuff, &s_origSwapDBuff);
        installer(ENB_FUNC_VIEW_SCREEN_MAT, hookViewScreenMatrix);
        installAndSaveOriginal(installer, ENB_FUNC_ECHO3_APP_STEP, hookAppRunStep, &s_origAppRunStep);
        installAndSaveOriginal(installer, ENB_FUNC_LOGO_STEP, hookLogoStep, &s_origLogoStep);
        installAndSaveOriginal(installer, ENB_FUNC_PLAYER_CTRL_STEP, hookPlayerCtrlStep, &s_origPlayerCtrlStep);
        installAndSaveOriginal(installer, ENB_FUNC_TITLE_MENU_UPDATE, hookTitleMenuUpdate, &s_origTitleMenuUpdate);
        installAndSaveOriginal(installer, ENB_FUNC_PSS_POLL_SKIP, hookPssPollSkip, &s_origPssPollSkip);
        installAndSaveOriginal(installer, ENB_FUNC_PSS_INIT_CTX, hookPssInitContext, &s_origPssInitCtx);
        installAndSaveOriginal(installer, ENB_FUNC_PAUSE_ON_UPDATE, hookPauseUpdate, &s_origPauseUpdate);

        enb_menu_mouse::installHooks(installer);
    }

    bool isInGameplay(const uint8_t *rdram) noexcept
    {
        (void)rdram;
        if (port_mpeg_state_busy() != nullptr)
            return false;

        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        const uint32_t playerFrame = g_last_player_ctrl_frame.load(std::memory_order_relaxed);
        const uint32_t pauseFrame = g_last_pause_frame.load(std::memory_order_relaxed);
        const uint32_t logoFrame = g_last_logo_frame.load(std::memory_order_relaxed);
        const uint32_t movieFrame = g_last_movie_frame.load(std::memory_order_relaxed);

        if (playerFrame == 0u || (curFrame - playerFrame) > 2u)
            return false;
        if ((pauseFrame != 0u && (curFrame - pauseFrame) <= 2u) ||
            (logoFrame != 0u && (curFrame - logoFrame) <= 2u) ||
            (movieFrame != 0u && (curFrame - movieFrame) <= 2u))
            return false;
        return true;
    }

    bool isInCutscene(const uint8_t *rdram) noexcept
    {
        (void)rdram;
        return false;
    }

    bool isIntroOrCreditsSkipAllowed() noexcept
    {
        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        const uint32_t movieFrame = g_last_movie_frame.load(std::memory_order_relaxed);
        const uint32_t logoFrame = g_last_logo_frame.load(std::memory_order_relaxed);
        if (port_mpeg_state_busy() != nullptr || (movieFrame != 0u && (curFrame - movieFrame) <= 4u))
            return g_movie_allow_skip.load(std::memory_order_relaxed) || (movieFrame != 0u && (curFrame - movieFrame) <= 4u);
        return logoFrame != 0u && (curFrame - logoFrame) <= 2u;
    }

    bool isOnTitleScreen() noexcept
    {
        if (port_mpeg_state_busy() != nullptr)
            return false;
        return !isInGameplay(ee_ram) && !isIntroOrCreditsSkipAllowed();
    }

    bool isOnPushStartScreen() noexcept
    {
        if (port_mpeg_state_busy() != nullptr)
            return false;
        const uint32_t curFrame = g_enb_frame_counter.load(std::memory_order_relaxed);
        const uint32_t titleFrame = g_last_title_push_start_frame.load(std::memory_order_relaxed);
        return titleFrame != 0u && (curFrame - titleFrame) <= 2u;
    }

    void applyModernPadHooks(uint8_t *rdram, uint8_t *padBuf) noexcept
    {
        if (!padBuf || padBuf[0] != 0u)
            return;

        enb_menu_mouse::applyPadHooks(rdram, padBuf);

        if (!isInGameplay(rdram))
            return;

        if (port_controls_is_modern() && port_settings.camera_mode >= 1)
        {
            const float rx = (static_cast<float>(padBuf[4]) - 128.0f) / 127.0f;
            const float ry = (static_cast<float>(padBuf[5]) - 128.0f) / 127.0f;
            const float mag = std::sqrt(rx * rx + ry * ry);
            const float dz = std::clamp(port_settings.deadzone, 0.05f, 0.40f);
            if (mag > dz)
            {
                const float norm = std::clamp((mag - dz) / (1.0f - dz), 0.0f, 1.0f);
                const float curved = std::pow(norm, 1.35f);
                const float ux = rx / mag;
                const float uy = ry / mag;
                const float scale =
                    0.055f * std::clamp(static_cast<float>(port_controls_mouse_sensitivity()), 0.25f, 4.0f);
                const float xSign = port_controls_invert_x() ? -1.0f : 1.0f;
                const float ySign = port_controls_mouse_invert() ? 1.0f : -1.0f;
                g_stick_yaw_pending = wrapRadians(g_stick_yaw_pending + ux * xSign * curved * scale);
                g_stick_pitch_pending =
                    std::clamp(g_stick_pitch_pending + uy * ySign * curved * scale, -1.0f, 1.0f);
            }
        }
    }
} // namespace enb_port_hooks
