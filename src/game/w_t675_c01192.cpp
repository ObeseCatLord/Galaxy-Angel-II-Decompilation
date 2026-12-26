#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x146cc0, mugen-1 0x149af8, mugen-2 0x147588, eigou-1 0x14b070, eigou-2 0x14a6c0; cluster C01192
// Initialize the scene save/load file cache and tail-dispatch its scene initializer.
void C01192(gptr<void> self, uint32_t first, uint32_t second, gptr<::ga2::types::CIdxRead> reader)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame,0u,16u);
        w114::save(frame,8u,17u);
        w114::save(frame,0x10u,w114::kRa);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t vtable=0x2d46a8u,cacheOffset=0x110u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t vtable=0x2f0cf8u,cacheOffset=0x110u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t vtable=0x2d61a8u,cacheOffset=0x110u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t vtable=0x2fedf8u,cacheOffset=0x124u;
#else
        constexpr uint32_t vtable=0x2f1db8u,cacheOffset=0x110u;
#endif
        store<uint32_t>(self.addr,first);
        store<uint32_t>(self.addr+4u,second);
        store<uint32_t>(self.addr+8u,0u);
        store<uint32_t>(self.addr+0x0cu,0u);
        store<uint32_t>(self.addr+0x10u,vtable);
        Common_InitFileCache_C00733(gptr<void>(self.addr+cacheOffset),0x200000u,0u);
    }
    Game_InitOmakeSceneSaveLoad_C01121(self,reader);
}
GA2_END_DISC_NS
