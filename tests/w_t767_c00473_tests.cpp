#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/data_addr_wave_t208.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kOuter = 0x00a10000u;
constexpr uint32_t kInner = 0x00a11000u;
constexpr uint32_t kManager = 0x00a12000u;
constexpr uint32_t kManagerSlot[5] = {0x002d3be4u,0x002f01e4u,0x002d56e4u,0x002fe2e4u,0x002f12a4u};
constexpr uint32_t kModeWord[5] = {0x002cfa28u,0x002ec028u,0x002d1528u,0x002fa128u,0x002ed0e8u};
constexpr uint32_t kClearWord[5] = {0x002cfa1cu,0x002ec01cu,0x002d151cu,0x002fa11cu,0x002ed0dcu};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x11a1d0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x11a250u;
#else
constexpr uint32_t kEntry = 0x11a328u;
#endif

void caseMode(int32_t mode, bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
    e.prepare();
    std::memset(mem(kOuter), 0, 0x40u);
    std::memset(mem(kInner), 0, 0x80u);
    put32(kOuter + 4u, kInner);
    put32(kInner + 8u, static_cast<uint32_t>(mode));
    put32(kInner + 0x30u, 0xfeedfaceu);

    if (mode == 1) {
        // C00465 takes its no-texture-pool exit after the real movie-position update and feed poll.
        put32(kInner + 0x1cu, 7u);
        put32(kInner + 0x20u, 7u);
        put32(kData_Word_FeedThread_t174, 0xffffffffu);
        put32(kData_TexPool_t208, 0xffffffffu);
    } else if (mode == 2) {
        // Real C00466 mode-zero exit: keep its timer manager initialized and release an empty request.
        constexpr uint32_t timer = kData_StateBlock_7f8d20 + 0x98u;
        put32(kInner + 0x2cu, 0xffffffffu);
        put32(kManagerSlot[GA2_DISC], kManager);
        put32(timer - 4u, 0u);
        put32(timer, 0x00620000u);
        put32(timer + 4u, 0x00620004u);
        put32(timer + 0x18u, 0xffffffffu);
        put32(kData_TickScaleInt, 60u);
        put32(0x00620000u, 3u);
        put32(0x00620004u, 0x1234u);
        put64(kManager + 0x10u, 0x1000u);
        put32(kModeWord[GA2_DISC], 0u);
        put32(kClearWord[GA2_DISC], 0x76543210u);
    }

    const uint32_t sp = get(e.ctx, 29u);
    invoke<&C00473>(e, guest, kEntry, gptr<void>(kOuter));
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    GA2T_CHECK(get64(sp - 0x20u) == pattern(16u));
    GA2T_CHECK(get64(sp - 0x18u) == pattern(17u));
    GA2T_CHECK(get64(sp - 0x10u) == kReturn);
    if (mode == 1) {
        GA2T_CHECK(load<uint32_t>(kInner + 0x30u) == 1u);
        GA2T_CHECK(load<uint32_t>(kData_Word_FeedEnd_t174) == 7u);
    } else {
        GA2T_CHECK(load<uint32_t>(kInner + 0x30u) == 0u);
        if (mode == 2) {
            GA2T_CHECK(load<uint32_t>(kManagerSlot[GA2_DISC]) == kManager);
            GA2T_CHECK(load<uint32_t>(kClearWord[GA2_DISC]) == 0u);
        }
    }
}

void run(bool guest)
{
    caseMode(0, guest);  // less-than-two likely exit
    caseMode(1, guest);  // frame path returns nonzero and sets completion
    caseMode(2, guest);  // C00466 returns zero and leaves completion clear
    caseMode(3, guest);  // greater-than-two exit
}
}}

namespace tests {
int runW767C00473()
{
    const int before = ::ga2test::counters().failures;
    run(false);
    run(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW767C00473);
}
GA2_END_DISC_NS
