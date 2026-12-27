#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
struct C01686Layout
{
    uint32_t state;
    uint32_t previous;
    uint32_t timer;
    uint32_t guardSlot;
};
constexpr C01686Layout kLayout[5] = {
    {0x16cu, 0x168u, 0x170u, 0x002b68f4u}, {0x170u, 0x16cu, 0x174u, 0x002d2df4u}, {0x16cu, 0x168u, 0x170u, 0x002b83f4u},
    {0x170u, 0x16cu, 0x174u, 0x002e0e74u}, {0x170u, 0x16cu, 0x174u, 0x002d3e74u},
};
// Resolved from each disc ELF's read-only table. Targets, by state 0..6:
// Z 1650f0,165164,1650fc,165110,165164,165128,165158
// M1 16f380,16f3f4,16f38c,16f3a0,16f3f4,16f3b8,16f3e8
// M2 166b90,166c04,166b9c,166bb0,166c04,166bc8,166bf8
// E1 173038,1730ac,173044,173058,1730ac,173070,1730a0
// E2 16fea0,16ff14,16feac,16fec0,16ff14,16fed8,16ff08
} // namespace

// orig zettai 0x1650b0, mugen-1 0x16f340, mugen-2 0x166b50,
// eigou-1 0x172ff8, eigou-2 0x16fe60; cluster C01686
// CSLGManager::vfn_2: dispatch the current update state, then advance its timer.
void CSLGManager_vfn_2(gptr<void> self, float dt)
{
    const auto &d = kLayout[GA2_DISC];
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const float savedF20 = ::ga2::g_env.ctx->f[20];
    store<uint32_t>(frame.addr() + 0x10u, ::ga2::bitsOfFloat(savedF20));
    ::ga2::g_env.ctx->f[20] = dt;

    const uint32_t state = load<uint32_t>(self.addr + d.state);
    store<uint32_t>(self.addr + d.previous, state);
    if (state < 7u)
    {
        switch (state)
        {
        case 0u:
            // The loader call has only self in its native signature; f12 is not an argument.
            C01644(self);
            C01646(self, dt);
            break;
        case 2u:
            C01646(self, dt);
            break;
        case 3u:
            C01687(self, dt);
            break;
        case 5u:
            C01646(self, dt);
            if (Common_HasWord4(gptr<void>(load<uint32_t>(d.guardSlot))) == 0u)
                store<uint32_t>(self.addr + d.state, 6u);
            break;
        case 6u:
            ReturnImmediately_C01688();
            break;
        default:
            // States 1 and 4 dispatch directly to the common epilogue.
            break;
        }
    }

    store<float>(self.addr + d.timer, load<float>(self.addr + d.timer) + dt);
    ::ga2::g_env.ctx->f[20] = std::bit_cast<float>(load<uint32_t>(frame.addr() + 0x10u));
}
GA2_END_DISC_NS
