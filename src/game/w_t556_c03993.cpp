#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x1faa38, mugen-1 0x213fe8, mugen-2 0x1fc4e0, eigou-1 0x220960, eigou-2 0x214d48; cluster C03993
// Append a selector record when its aligned payload size is nonzero or the caller requests an empty record.
gptr<void> Game_AppendAlignedResourceRecord_C03993(uint32_t selector, gptr<void> out, uint64_t includeEmpty)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t payloadSize = Game_AlignedResourceSize_C03983(selector);
    if (payloadSize == 0u && includeEmpty == 0u)
        return out;
    const uint32_t recordSize = payloadSize + 0x10u;
    store<uint32_t>(out.addr + 4u, recordSize);
    store<uint32_t>(out.addr, selector);
    C03981(selector, gptr<void>(out.addr + 0x10u));
    return gptr<void>(out.addr + recordSize);
}
GA2_END_DISC_NS
