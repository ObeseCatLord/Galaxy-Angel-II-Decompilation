// t232: the draw of the adventure mode's text history panel. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sx232h(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x001e3618, mugen-1 0x001fbbe0, mugen-2 0x001e50c0, eigou-1 0x00206418, eigou-2 0x001fc7c0; cluster C03649
// In the states 1, 2 and 4..6 (+0x4c): draws the history entries from the node that covers the scroll position (+0xc8 / 22)
// inside a scissor rectangle. States 5 and 6 draw their own window (C03648, height +0xb8, alpha +0xc4) and use a fixed
// rectangle and a second entry pass (C03650); the others take the rectangle and alpha from interface object 4 (C03301) and
// draw nothing when it is not fading or the rectangle is empty. The lazily created history manager, handle tables and
// interface manager are built on first use (the interface manager is 0x4c bytes on eigou-1). Frame 0x90: saved scissor +0,
// node index +8, first position +0xc, alpha +0x10, four corners +0x14..+0x20, s0..s7 +0x30..+0x68, ra +0x70, f20 +0x78,
// f21 +0x80.
void Game_DrawHistoryPanel_C03649(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kInterfaceBytes = 0x4cu;
#else
    constexpr uint32_t kInterfaceBytes = 0x48u;
#endif
    const uint32_t object = self.addr;
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x48u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x38u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x58u, w114::kS5);
    w114::save(frame, 0x60u, 22u);
    w114::save(frame, 0x68u, 23u);
    w114::save(frame, 0x70u, w114::kRa);
    ::ga2::store<uint32_t>(sp + 0x80u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    ::ga2::store<uint32_t>(sp + 0x78u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));

    uint32_t state = at<uint32_t>(object + 0x4cu);
    if (!(state - 4u < 3u) && state != 1u && state != 2u)
        return;
    (void)Unknown_C04634(0u, gptr<void>(sp));
    const int32_t last = static_cast<int32_t>(at<uint32_t>(object + 0xa8u));
    const float scrolled = at<float>(object + 0xc8u);
    int32_t row = 0;
    if (!(scrolled < 0.0f))
        row = ::ga2::cvtWS(::ga2::fdivS(scrolled, ::ga2::floatFromBits(0x41b00000u))); // 22.0
    uint32_t history = at<uint32_t>(kData_Ptr_HistoryMgr_t232);
    if (history == 0u)
    {
        history = C00059(0x14u).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
        at<uint32_t>(kData_Ptr_HistoryMgr_t232) = history;
    }
    uint32_t node = Game_FindListNodeAtPosition_C03999(gptr<void>(history), row, gptr<int32_t>(sp + 8u),
                                                       gptr<int32_t>(sp + 0xcu)).addr;
    if (node == 0u)
        return;
    const uint32_t start = at<uint32_t>(sp + 0xcu);
    const float panelTop = at<float>(object + 0xacu) + ::ga2::floatFromBits(0x41c00000u); // 24.0
    state = at<uint32_t>(object + 0x4cu);
    const int32_t pixels = static_cast<int32_t>(start * 22u + 24u);
    const float scroll = at<float>(object + 0xc8u);
    const float height = at<float>(object + 0xb8u);
    float y = static_cast<float>(pixels) - scroll;
    const float windowY = panelTop - ::ga2::floatFromBits(0x40e00000u); // 7.0
    if (state - 5u < 2u)
    {
        Common_DrawFourPieceWindow_C03648(gptr<void>(object + 0x64u), ::ga2::floatFromBits(0x42e80000u), windowY,
                                          ::ga2::floatFromBits(0x43cc0000u), height, at<float>(object + 0xc4u));
        state = at<uint32_t>(object + 0x4cu);
    }
    at<uint32_t>(sp + 0x10u) = 0x3f800000u;

    int32_t left, right, top, bottom;
    if (state - 5u < 2u)
    {
        left = 0x7a;
        right = 0x209;
        top = 0x18;
        bottom = 0x1cb;
    }
    else
    {
        uint32_t tables = at<uint32_t>(kData_Ptr_HandleTables_t232);
        if (tables == 0u)
        {
            tables = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            at<uint32_t>(kData_Ptr_HandleTables_t232) = tables;
        }
        uint32_t interfaceManager = at<uint32_t>(kData_Ptr_InterfaceMgr_t232);
        if (interfaceManager == 0u)
        {
            interfaceManager = C00059(kInterfaceBytes).addr;
            AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(interfaceManager));
            at<uint32_t>(kData_Ptr_InterfaceMgr_t232) = interfaceManager;
        }
        const uint32_t handle = Game_GetTableWord4OrDefault(gptr<void>(interfaceManager), 4u);
        const uint32_t shown = HandleTable_GetValue(gptr<void>(tables), handle);
        if (Game_GetFadeLinePoints_C03301(gptr<void>(shown), gptr<void>(sp + 0x14u), gptr<void>(sp + 0x18u),
                                          gptr<void>(sp + 0x1cu), gptr<void>(sp + 0x20u), gptr<void>(sp + 0x10u)) == 0u)
            return;
        const int32_t rightBase = ::ga2::cvtWS(at<float>(sp + 0x18u));
        left = ::ga2::cvtWS(at<float>(sp + 0x14u));
        const int32_t bottomBase = ::ga2::cvtWS(at<float>(sp + 0x20u));
        top = ::ga2::cvtWS(at<float>(sp + 0x1cu));
        right = static_cast<int32_t>(static_cast<uint32_t>(rightBase) + 3u);
        bottom = static_cast<int32_t>(static_cast<uint32_t>(bottomBase) - 1u);
        if (!(left < right) || !(top < bottom))
            return;
        state = at<uint32_t>(object + 0x4cu);
    }
    const float limit = ::ga2::floatFromBits(0x43e60000u); // 460.0
    if (state - 5u < 2u)
        Game_DrawHistoryWindows_C03650(self, gptr<void>(node), static_cast<int32_t>(at<uint32_t>(sp + 8u)), last, y, limit);
    (void)Gs_SetScissor(0u, static_cast<uint32_t>(left), static_cast<uint32_t>(right), static_cast<uint32_t>(top),
                        static_cast<uint32_t>(bottom));
    float level = at<float>(sp + 0x10u) * ::ga2::floatFromBits(0x43000000u); // 128.0
    const float twoPower31 = ::ga2::floatFromBits(0x4f000000u);
    uint32_t alpha;
    if (twoPower31 <= level)
        alpha = static_cast<uint32_t>(::ga2::cvtWS(level - twoPower31)) | 0x80000000u;
    else
        alpha = static_cast<uint32_t>(::ga2::cvtWS(level));
    const uint32_t color = alpha << 24;
    if (y < limit && node != 0u && !(last < static_cast<int32_t>(at<uint32_t>(sp + 8u))))
    {
        for (;;)
        {
            const float used = Game_DrawLogEntry_C03647(self, color, gptr<void>(node), ::ga2::floatFromBits(0x42f40000u), y);
            y += used;
            node = Common_CallListNextOrNull_C04025(gptr<void>(history), gptr<gptr<void>>(node)).addr;
            const int32_t index = static_cast<int32_t>(at<uint32_t>(sp + 8u) + 1u);
            at<uint32_t>(sp + 8u) = static_cast<uint32_t>(index);
            if (!(y < limit) || node == 0u || last < index)
                break;
        }
    }
    (void)Gs_SetScissorValue(0u, ::ga2::load<uint64_t>(sp));
}
GA2_END_DISC_NS
