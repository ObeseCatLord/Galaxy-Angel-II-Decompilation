#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x179bd8, mugen-1 0x1848d0, mugen-2 0x17b678, eigou-1 0x1887f0, eigou-2 0x1853f0; cluster C02051
// CUnitOCTrick clears its cached member when no referenced word remains in range, then performs the old crest update.
void CUnitOCTrick_vfn_2(::ga2::gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 31u);
    ::ga2::store<float>(frame.addr() + 0x18u, ::ga2::g_env.ctx->f[20]);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCached = 0x338u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCached = 0x398u;
#else
    constexpr uint32_t kCached = 0x378u;
#endif
    const uint32_t cached = ::ga2::load<uint32_t>(self.addr + kCached);
    if (cached != 0u && Game_NoElementWord48InRange_C02048(self) != 0u)
        ::ga2::store<uint32_t>(self.addr + kCached, 0u);
    CUnitOldCrest_vfn_2(self, dt);
}
GA2_END_DISC_NS
