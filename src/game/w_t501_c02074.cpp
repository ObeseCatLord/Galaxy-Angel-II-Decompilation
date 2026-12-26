#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kDispatchTable[5] = {
    0x002cd140u, 0x002e96c8u, 0x002cec60u, 0x002f7778u, 0x002ea778u};
constexpr uint32_t kBaseReturn[5] = {0x0017af4cu, 0x00185c5cu, 0x0017c9ecu, 0x00189b7cu, 0x0018677cu};
constexpr uint32_t kIndexOffset = GA2_DISC_IS(EIGOU_1) ? 0xbb0u : (GA2_FAMILY_IS(A) ? 0x9c0u : 0xab0u);

struct RestoreF20_501
{
    uint32_t address;
    ~RestoreF20_501() { ::ga2::g_env.ctx->f[20] = load<float>(address); }
};

uint32_t adjustedSelf_501(uint32_t self, int32_t adjustment)
{
    return self + static_cast<uint32_t>(adjustment);
}
}

// orig zettai 0x17aeb0, mugen-1 0x185bc0, mugen-2 0x17c950, eigou-1 0x189ae0, eigou-2 0x1866e0; cluster C02074
// Dispatch the selected old-crest callback, then run the old-crest base update.
void CUnitOCHappy_vfn_2(gptr<void> self, float dt)
{
    const uint64_t savedRa = w114::reg(31u);
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 31u);
    ::ga2::store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
    RestoreF20_501 restore{frame.addr() + 0x10u};
    ::ga2::g_env.ctx->f[20] = dt;

    const uint32_t object = self.addr;
    if (load<uint32_t>(object + 0x160u) != 0u) {
        const uint32_t state = load<uint32_t>(object + kIndexOffset);
        const uint32_t entry = kDispatchTable[GA2_DISC] + (state << 3u);
        const int32_t outerAdjust = static_cast<int32_t>(load<int16_t>(entry));
        const int32_t slotIndex = static_cast<int32_t>(load<int16_t>(entry + 2u));
        uint32_t function = 0u;
        int32_t adjustment = outerAdjust;
        if (slotIndex < 0) {
            function = load<uint32_t>(entry + 4u);
        } else {
            const int32_t subobjectOffset = static_cast<int32_t>(load<int16_t>(entry + 4u));
            const uint32_t subobject = adjustedSelf_501(object, subobjectOffset);
            const uint32_t vtable = load<uint32_t>(subobject);
            const uint32_t slot = vtable + (static_cast<uint32_t>(slotIndex) << 3u) - 8u;
            const uint64_t targetAndAdjust = load<uint64_t>(slot);
            function = static_cast<uint32_t>(targetAndAdjust >> 32u);
            adjustment += static_cast<int32_t>(static_cast<int16_t>(targetAndAdjust & 0xffffu));
        }
        ::ga2::g_env.ctx->f[12] = dt;
        ::ga2::call<void(gptr<void>)>(function, gptr<void>(adjustedSelf_501(object, adjustment)));
    }

    ::ga2::g_env.ctx->f[12] = ::ga2::g_env.ctx->f[20];
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], kBaseReturn[GA2_DISC]);
    CUnitOldCrest_vfn_2(self, dt);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], savedRa);
}
#endif
GA2_END_DISC_NS
