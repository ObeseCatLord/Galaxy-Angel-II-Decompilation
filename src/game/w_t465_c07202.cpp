#include "ga2gen.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1d7d60, mugen-2 0x1d9808; cluster C07202
// Replace the selected background model effect and initialize its animation fields.
void C07202(gptr<void> self, int64_t index, uint64_t flags)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 31u);

    const uint32_t p = self.addr;
    const int64_t oldFlags = static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(p + 0x0cu)));
    if (static_cast<uint64_t>(oldFlags) != flags)
    {
        const uint32_t pending = load<uint32_t>(p + 0x14u);
        if (pending != 0u)
            Game_DestroyPanel_C03311(gptr<void>(pending), 3u);

        const uint32_t oldEffect = load<uint32_t>(p + 0x10u);
        store<uint32_t>(p + 0x0cu, static_cast<uint32_t>(flags));
        store<uint32_t>(p + 0x14u, oldEffect);
        const auto effect = Game_CreateModelEffect_C07194(
            static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(p + 0x08u))), flags);
        store<uint32_t>(p + 0x10u, effect.addr);

        const uint32_t previous = load<uint32_t>(p + 0x14u);
        store<uint32_t>(p + 0x38u, 0u);
        if (previous != 0u)
            Game_SetBit0ClearWordA0(gptr<void>(previous), 0);
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t durationTable = 0x002cd9d8u;
#else
    constexpr uint32_t durationTable = 0x002cf4f8u;
#endif
    const uint32_t duration = load<uint32_t>(durationTable + (static_cast<uint32_t>(index) << 2));
    store<float>(p + 0x34u, 1.0f);
    store<uint32_t>(p + 0x40u, 6u);
    store<uint32_t>(p + 0x3cu, 2u);
    store<uint32_t>(p + 0x2cu, duration);
    store<float>(p + 0x30u, 480.0f);
    store<uint32_t>(p, load<uint32_t>(p) | 2u);
    store<float>(p + 0x50u, load<float>(p + 0x1cu));
    store<float>(p + 0x54u, load<float>(p + 0x20u));
    store<float>(p + 0x44u, 0.5f);
    store<float>(p + 0x48u, ::ga2::floatFromBits(0x3e999999u));
    store<float>(p + 0x4cu, ::ga2::floatFromBits(0x3f199999u));
    store<uint32_t>(p + 0x58u, 0u);
}

GA2_END_DISC_NS
#endif
