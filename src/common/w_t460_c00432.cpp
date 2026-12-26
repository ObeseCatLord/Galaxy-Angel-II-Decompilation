#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x118010, mugen-1 0x118128, mugen-2 0x118090, eigou-1 0x118128, eigou-2 0x118128; cluster C00432
// Tail forwards the resource at self + 0x14 and the unchanged path to the native loader.
gptr<void> Common_LoadModelResource_C00432(gptr<void> self, uint64_t path)
{
    const auto resource = gptr<void>(self.addr + 0x14u);
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    } // The J delay slot restores sp before the tail target begins.
    return Common_LoadByKey_C06163(resource, path);
}

GA2_END_DISC_NS
