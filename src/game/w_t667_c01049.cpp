#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x13e590, mugen-1 0x140578, mugen-2 0x13f140, eigou-1 0x140188,
// eigou-2 0x1413a8; cluster C01049 Initialize the scene header before handing
// the supplied index to the part loader.
void C01049(::ga2::gptr<void> self, ::ga2::gptr<void> manager, uint32_t id,
            ::ga2::gptr<::ga2::types::CIdxRead> reader, uint32_t flags) {
  constexpr uint32_t tables[] = {0x2d44d8u, 0x2f0b28u, 0x2d5fd8u, 0x2fec28u,
                                 0x2f1be8u};
  {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const auto put = [&](uint32_t offset, uint32_t word) {
      ::ga2::store<uint32_t>(self.addr + offset, word);
    };
    put(0x20, manager.addr);
    put(4, id);
    put(0x10, flags);
    put(0x18, tables[GA2_DISC]);
    put((GA2_FAMILY_IS(A) ? 0x150u : 0xc4u), 0u);
    put(0, 0);
    put(8, 0);
    put(0xc, 0);
    put(0x14, 0);
    put(0x1c, 0);
  }
  C01026(self, reader);
}
GA2_END_DISC_NS
