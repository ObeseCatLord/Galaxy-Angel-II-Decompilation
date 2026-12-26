#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
constexpr uint32_t kGameSlot603[5] = {0u, 0x002e8fbcu, 0u, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset603[5] = {0u, 0x460u, 0u, 0x500u, 0x460u};
constexpr uint32_t kPairCallback603[5] = {0u, 0x001bff70u, 0u, 0x001c71a8u, 0x001c0b08u};
constexpr uint32_t kAfterOpen603[5] = {0u, 0x001bdb08u, 0u, 0x001c3630u, 0x001be6a0u};
constexpr uint32_t kAfterFind603[5] = {0u, 0x001bdb24u, 0u, 0x001c364cu, 0x001be6bcu};
constexpr uint32_t kAfterPair603[5] = {0u, 0x001bdb40u, 0u, 0x001c3664u, 0x001be6d8u};

inline void setRa603(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value);
}
}

// orig mugen-1 0x1bdab0, eigou-1 0x1c35d8, eigou-2 0x1be648; cluster C02781
// Open the selected model resource, retain it in the indexed slot, and pair matching parts with the parent list.
void C02781(gptr<void> self, gptr<const char> path, uint32_t index)
{
    constexpr unsigned d = GA2_DISC;
    const uint64_t callerRa = w114::reg(w114::kRa);
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kRa);

        const uint32_t slot = self.addr + (index << 2u) + 0x10u;
        const uint32_t root = load<uint32_t>(kGameSlot603[d]);
        const uint32_t manager = load<uint32_t>(root + kManagerOffset603[d]);
        setRa603(kAfterOpen603[d]);
        const uint32_t object = C00546(gptr<void>(manager), path, 0u, 0x17deu).addr;
        ::ga2::store<uint32_t>(slot, object);

        for (int32_t partIndex = 0; partIndex < 16; ++partIndex)
        {
            const uint32_t currentRoot = load<uint32_t>(kGameSlot603[d]);
            const uint32_t currentManager = load<uint32_t>(currentRoot + kManagerOffset603[d]);
            setRa603(kAfterFind603[d]);
            const auto part = Cg_FindPart(gptr<void>(currentManager), gptr<void>(object), partIndex);
            if (part.addr != 0u)
            {
                const uint32_t pairRoot = load<uint32_t>(kGameSlot603[d]);
                const uint32_t pairManager = load<uint32_t>(pairRoot + kManagerOffset603[d]);
                setRa603(kAfterPair603[d]);
                Cg_SetPair(gptr<void>(pairManager), part, kPairCallback603[d], self.addr);
            }
        }
    }
    setRa603(callerRa);
}
GA2_END_DISC_NS
#endif
