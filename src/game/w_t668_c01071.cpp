#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2gen.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
// orig mugen-1 0x140ba8, eigou-1 0x1407b8, eigou-2 0x1419d8; cluster C01071
// Initialize the scene header before handing the supplied index to the part
// loader.
void C01071(::ga2::gptr<void> self, ::ga2::gptr<void> manager, uint32_t id,
            ::ga2::gptr<::ga2::types::CIdxRead> reader, uint32_t flags) {
  constexpr uint32_t tables[] = {0x0u, 0x2f0a88u, 0x0u, 0x2feb88u, 0x2f1b48u};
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
    put(0x114u, 0u);
    put(0, 0);
    put(8, 0);
    put(0xc, 0);
    put(0x14, 0);
    put(0x1c, 0);
  }
  C01033(self, reader);
}
GA2_END_DISC_NS
#endif
