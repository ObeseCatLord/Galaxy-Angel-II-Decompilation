#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x13e930, mugen-1 0x140868, mugen-2 0x13f4e0, eigou-1 0x140478,
// eigou-2 0x141698; cluster C01059 Initialize the scene header before handing
// the supplied index to the part loader.
void C01059(::ga2::gptr<void> self, ::ga2::gptr<void> manager, uint32_t id,
            ::ga2::gptr<::ga2::types::CIdxRead> reader, uint32_t flags) {
  constexpr uint32_t tables[] = {0x2d4488u, 0x2f0ad8u, 0x2d5f88u, 0x2febd8u,
                                 0x2f1b98u};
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

    put(0, 0);
    put(8, 0);
    put(0xc, 0);
    put(0x14, 0);
    put(0x1c, 0);
  }
  C01031(self, reader);
}
GA2_END_DISC_NS
