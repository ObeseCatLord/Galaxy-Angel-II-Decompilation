// orig mugen-1 0x16ff48, eigou-1 0x173c18, eigou-2 0x170a68; cluster C01729
// Resolve the scene value, then count its keyed record entries for the supplied selection and signed index.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

int32_t C01729(gptr<void> self, int32_t key, int64_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (key < 0) return 0;
    const uint32_t selected = C01675(self, static_cast<uint64_t>(static_cast<int64_t>(key)));
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t holderGlobal = 0x2e8fc0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t holderGlobal = 0x2f7074u;
#else
    constexpr uint32_t holderGlobal = 0x2ea070u;
#endif
    const uint32_t holder = load<uint32_t>(holderGlobal);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(holder))));
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5], static_cast<uint64_t>(static_cast<int64_t>(key)));
    const uint64_t selection = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(selected)));
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[6], selection);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[7], static_cast<uint64_t>(index));
    return Game_CountEntriesOfKeyedRecord_C01812(gptr<void>(holder), key, selection, index);
}
GA2_END_DISC_NS
#endif
