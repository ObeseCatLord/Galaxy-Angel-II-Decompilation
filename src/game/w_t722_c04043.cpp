#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct Config722 { uint32_t firstSlot, secondSlot, dispatchSlot, historySlot; };
#if GA2_DISC_IS(ZETTAI)
constexpr Config722 k722{0x2b68f0u, 0x2b68f4u, 0x2b6640u, 0x2d4818u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Config722 k722{0x2d2df0u, 0x2d2df4u, 0x2d2b40u, 0x2f0e6cu};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Config722 k722{0x2b83f0u, 0x2b83f4u, 0x2b8140u, 0x2d6318u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Config722 k722{0x2e0e70u, 0x2e0e74u, 0x2e0bc0u, 0x2feffcu};
#else
constexpr Config722 k722{0x2d3e70u, 0x2d3e74u, 0x2d3bc0u, 0x2f1f2cu};
#endif

uint32_t firstReady722()
{
    const gptr<void> object(load<uint32_t>(k722.firstSlot));
#if GA2_DISC_IS(ZETTAI)
    return Common_GetNotSignBit7840_C06707(object);
#else
    return Common_WordTailNonNegative(object);
#endif
}

void dispatch722(uint32_t action, uint32_t flags)
{
    const uint32_t root = load<uint32_t>(k722.dispatchSlot);
    const uint32_t object = load<uint32_t>(root);
    const uint32_t entry = load<uint32_t>(object + 0x34u) + 0x10u;
    const int16_t adjust = load<int16_t>(entry);
    const uint32_t function = load<uint32_t>(entry + 4u);
    using Fn = void(gptr<void>, uint32_t, uint32_t);
    ::ga2::call<Fn>(function,
                    gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))),
                    action, flags);
}

void ensureHistory722()
{
    uint32_t history = load<uint32_t>(k722.historySlot);
    if (history == 0u) {
        history = C00059(0x14u).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
        store<uint32_t>(k722.historySlot, history);
    }
    Game_PrintHistoryInfo_C04007(gptr<void>(history));
}
}

// orig zettai 0x1fd478, mugen-1 0x216ae0, mugen-2 0x1fef20, eigou-1 0x223518, eigou-2 0x2178c0; cluster C04043
// Poll the configured adventure control when the corresponding flags are set, then ensure and report the history manager.
void AdvMode_CAdvCtrl_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);

    const uint32_t flags = load<uint32_t>(self.addr + 0x48u);
    if ((flags & 2u) != 0u) {
        if (firstReady722() == 0u &&
            Common_HasWord4(gptr<void>(load<uint32_t>(k722.secondSlot))) == 0u) {
            dispatch722(1u, 0u);
            store<uint32_t>(self.addr + 0x4cu, 0u);
        }
    } else {
#if GA2_DISC_IS(EIGOU_2)
        if ((flags & 4u) != 0u && firstReady722() == 0u &&
            Common_HasWord4(gptr<void>(load<uint32_t>(k722.secondSlot))) == 0u) {
            dispatch722(10u, 3u);
            store<uint32_t>(self.addr + 0x4cu, 0u);
        } else if ((flags & 4u) == 0u) {
            C04042(self);
        }
#else
        C04042(self);
#endif
    }

    ensureHistory722();
}
GA2_END_DISC_NS
