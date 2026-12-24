#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x146d20, mugen-1 0x149b58, mugen-2 0x1475e8, eigou-1 0x14b0d0, eigou-2 0x14a720; cluster C01193
// Release gallery holdings and the base scene blocks, optionally freeing the object.
uint64_t COmakeGalleryPage_vfn_1(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame f(0x20u);
        w114::save(f,0u,w114::kS0);
        w114::save(f,8u,w114::kS1);
        w114::save(f,0x10u,w114::kRa);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t derived=0x2d46a8u, base=0x2d4780u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t derived=0x2f0cf8u, base=0x2f0dd0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t derived=0x2d61a8u, base=0x2d6280u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t derived=0x2fedf8u, base=0x2fef60u;
#else
        constexpr uint32_t derived=0x2f1db8u, base=0x2f1e90u;
#endif
        store<uint32_t>(self.addr+0x10u,derived);
#if GA2_DISC_IS(EIGOU_1)
        Game_ReleaseOmakeSceneBlocks_C01122(self);
#else
        Game_ReleaseOmakeHoldings_C06738(self);
#endif
#if GA2_DISC_IS(EIGOU_1)
        C00734(gptr<void>(self.addr+0x124u),2u);
#else
        C00734(gptr<void>(self.addr+0x110u),2u);
#endif
        store<uint32_t>(self.addr+0x10u,base);
        if (!(flags & 1u)) return base;
    }
    return C00060(self);
}
GA2_END_DISC_NS
