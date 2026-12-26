#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x1471c8, mugen-1 0x14a000, mugen-2 0x147a70, eigou-1 0x14a998, eigou-2 0x14abc8; cluster C01178
// Initialize the Omake BGM player fields and tail-dispatch its disc's scene initializer.
void C01178(gptr<void> self, uint32_t first, uint32_t second, gptr<::ga2::types::CIdxRead> reader)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t vtable=0x2d4660u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t vtable=0x2f0cb0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t vtable=0x2d6160u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t vtable=0x2fee40u;
#else
        constexpr uint32_t vtable=0x2f1d70u;
#endif
        store<uint32_t>(self.addr, first);
        store<uint32_t>(self.addr+4u, second);
        store<uint32_t>(self.addr+8u, 0u);
        store<uint32_t>(self.addr+0x0cu, 0u);
        store<uint32_t>(self.addr+0x10u, vtable);
    }
#if GA2_DISC_IS(EIGOU_1)
    C01111(self, reader);
#else
    C06739(self, reader);
#endif
}
#endif

GA2_END_DISC_NS
