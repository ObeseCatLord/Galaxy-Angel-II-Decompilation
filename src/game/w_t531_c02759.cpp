// orig zettai 0x1acfc8, mugen-1 0x1bc700, mugen-2 0x1aea68, eigou-1 0x1c2168, eigou-2 0x1bd298; cluster C02759
// Clear the active model flag and snapshot the indexed model entry.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

void C02759()
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
#endif
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t ownerGlobal = 0x2cca6cu, listGlobal = 0x2b6640u;
    constexpr uint32_t flagField = 0x530u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t ownerGlobal = 0x2e8fbcu, listGlobal = 0x2d2b40u;
    constexpr uint32_t flagField = 0x540u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t ownerGlobal = 0x2ce58cu, listGlobal = 0x2b8140u;
    constexpr uint32_t flagField = 0x530u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t ownerGlobal = 0x2f7070u, listGlobal = 0x2e0bc0u;
    constexpr uint32_t flagField = 0x5e0u;
#else
    constexpr uint32_t ownerGlobal = 0x2ea06cu, listGlobal = 0x2d3bc0u;
    constexpr uint32_t flagField = 0x540u;
#endif
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5], 0u); // daddu a1,zero,zero
    const uint32_t owner = load<uint32_t>(ownerGlobal);
    const uint32_t flagObject = load<uint32_t>(owner + flagField);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(flagObject)))); // jal delay slot loads a0
    Game_SetFlagBit1(gptr<void>(flagObject), 0);
#if GA2_FAMILY_IS(A)
    const uint32_t index = Game_GetWord448(gptr<void>(owner));
#else
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t index = load<uint32_t>(owner + 0x4f0u);
#else
    const uint32_t index = load<uint32_t>(owner + 0x450u);
#endif
#endif
    const uint32_t list = load<uint32_t>(listGlobal);
    const uint32_t array = load<uint32_t>(list + 0x0cu);
    const uint32_t entry = load<uint32_t>(array + index * 4u);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(entry)))); // jal delay slot loads a0
    constexpr uint32_t afterSnapshot[]{0x1ad014u,0x1bc748u,0x1aeab4u,0x1c21b0u,0x1bd2e0u};
    auto &regs = ::ga2::g_env.ctx->r;
    const auto callerRa = regs[31];
    ::ga2::abi::setScalarReg(regs[31],afterSnapshot[GA2_DISC]);
    Game_SnapshotModel_C02745(gptr<void>(entry));
    regs[31] = callerRa;
}
GA2_END_DISC_NS
#endif
