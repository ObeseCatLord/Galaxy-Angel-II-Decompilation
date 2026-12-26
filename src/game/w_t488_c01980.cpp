#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGate488 = 0x720u, kFlag488 = 0xd74u, kClear488 = 0xda0u;
constexpr uint32_t kCount488 = 0x21cu, kCounter488 = 0xd8cu;
constexpr uint32_t kUpper488 = 0xd58u, kLower488 = 0xd54u, kHandle488 = 0xd94u, kState488 = 0x354u;
#else
constexpr uint32_t kGate488 = 0x648u, kFlag488 = 0xc74u, kClear488 = 0xca0u;
constexpr uint32_t kCount488 = 0x210u, kCounter488 = 0xc8cu;
constexpr uint32_t kUpper488 = 0xc58u, kLower488 = 0xc54u, kHandle488 = 0xc94u, kState488 = 0x334u;
#endif
uint64_t signedWord488(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
}

// orig mugen-1 0x1810f0, eigou-1 0x184fd0, eigou-2 0x181c10; cluster C01980
// Maintain crest PC state, update its sound slot, then run the base unit update.
void CUnitCrestPC_vfn_2_C01980(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
    struct RestoreF20
    {
        uint32_t address;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = load<float>(address); }
    } restore{frame.addr() + 0x10u};
    ::ga2::g_env.ctx->f[20] = dt;

    if (load<int32_t>(self.addr + kGate488) < 7)
    {
        if (load<uint32_t>(self.addr + kFlag488) != 0u)
        {
            store<uint32_t>(self.addr + kClear488, 0u);
            store<uint32_t>(self.addr + kFlag488, 0u);
        }
    }
    else if (load<uint32_t>(self.addr + kFlag488) != 0u)
    {
        const uint32_t state = load<uint32_t>(self.addr + kState488);
        store<uint32_t>(self.addr + kFlag488, (state == 2u || state == 5u) ? 1u : 0u);
    }

    if (load<int32_t>(self.addr + kCount488) <= 0)
    {
        store<uint32_t>(self.addr + kCounter488, 0u);
        store<float>(self.addr + kLower488, load<float>(self.addr + kUpper488));
    }

    const float upper = load<float>(self.addr + kUpper488);
    const float lower = load<float>(self.addr + kLower488);
    if (upper < lower)
    {
        // The taken bc1tl path tests the handle directly: zero acquires, any
        // nonzero value (including a negative signed word) continues.
        if (load<uint32_t>(self.addr + kHandle488) == 0u)
        {
            const uint32_t handle = Game_AcquireSoundEntry_C01874(0x65u, signedWord488(self.addr + 0x190u));
            store<uint32_t>(self.addr + kHandle488, handle);
        }
    }
    else if (load<int32_t>(self.addr + kCounter488) <= 0)
    {
        const uint32_t handle = load<uint32_t>(self.addr + kHandle488);
        if (handle != 0u)
        {
            (void)Common_ReleaseBankSlot_C01875(signedWord488(handle));
            store<uint32_t>(self.addr + kHandle488, 0u);
            Game_UpdateVoiceReference_C01873(gptr<void>(0x6au), signedWord488(self.addr + 0x190u));
        }
    }
    else if (load<uint32_t>(self.addr + kHandle488) == 0u)
    {
        const uint32_t handle = Game_AcquireSoundEntry_C01874(0x65u, signedWord488(self.addr + 0x190u));
        store<uint32_t>(self.addr + kHandle488, handle);
    }

    CUnitCrest_vfn_2(self, dt);
}
GA2_END_DISC_NS
#endif
