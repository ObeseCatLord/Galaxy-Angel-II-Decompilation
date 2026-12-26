// orig zettai 0x16c2d8, mugen-1 0x176c98, mugen-2 0x16dd78, eigou-1 0x17a958, eigou-2 0x1777b8; cluster C01871
// Pass the non-null global sound/model cache pointer to its disc-local initializer.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

void C01871()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t global = 0x2ccfacu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t global = 0x2e952cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t global = 0x2ceaccu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t global = 0x2f75dcu;
#else
    constexpr uint32_t global = 0x2ea5dcu;
#endif
    const uint32_t self = load<uint32_t>(global);
    // The original's beq delay slot copies v1 to a0 even when the pointer is zero.
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self))));
    if (self != 0u)
    {
#if GA2_FAMILY_IS(A)
        C06719(gptr<void>(self));
#else
        C00929(gptr<void>(self));
#endif
    }
}
GA2_END_DISC_NS
#endif
