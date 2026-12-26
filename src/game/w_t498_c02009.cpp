#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/guest.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kActive = 0x350u;
constexpr uint32_t kState = 0x354u;
constexpr uint32_t kVirtualSlots[] = {0x70u, 0x50u, 0x58u};
#else
constexpr uint32_t kActive = 0x330u;
constexpr uint32_t kState = 0x334u;
constexpr uint32_t kVirtualSlots[] = {0x60u, 0x48u, 0x50u};
#endif

void callUnitVirtual(uint32_t self, uint32_t slot, float dt)
{
    const uint32_t entry = load<uint32_t>(self + 8u) + slot;
    const uint32_t adjusted = self + static_cast<int32_t>(load<int16_t>(entry));
    ::ga2::call<void(gptr<void>, float)>(load<uint32_t>(entry + 4u), gptr<void>(adjusted), dt);
}
}

// orig mugen-1 0x181a80, eigou-1 0x185990, eigou-2 0x1825a0; cluster C02009
// Dispatch the old crest's active update state, using its per-disc virtual slots.
void CUnitOldCrest_vfn_4_C02009(gptr<void> self, float dt)
{
    uint32_t state;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, 31u);
        if (load<uint32_t>(self.addr + kActive) != 1u) return;
        state = load<uint32_t>(self.addr + kState);
        if (state - 3u < 3u) {
            callUnitVirtual(self.addr, kVirtualSlots[state - 3u], dt);
            return;
        }
        if (state == 7u) {
            const uint64_t ra = w114::reg(31u);
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], kAddr_CUnitOldCrest_vfn_4_C02009 + 0xbcu);
            C01961(self, dt);
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], ra);
            return;
        }
    }
    if (state == 6u) C01960(self, dt);
    else CUnit_vfn_4(self, dt);
}
GA2_END_DISC_NS
#endif
