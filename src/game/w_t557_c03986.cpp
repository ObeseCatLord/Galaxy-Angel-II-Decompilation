#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t104.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kSelectorList557[] = {0x002cdb58u, 0x002ea188u, 0x002cf678u, 0x002f8288u, 0x002eb238u};
}

// orig zettai 0x1fa800, mugen-1 0x213db0, mugen-2 0x1fc2a8, eigou-1 0x220728, eigou-2 0x214b10; cluster C03986
// Pack the current render selector, nine optional selector records, and the terminal 0xe record.
int32_t Game_PackAlignedResourceRecords_C03986(gptr<void> out)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);

    const uint32_t firstSelector = static_cast<uint32_t>(Game_MapStateWord4CToCode_C03985());
    const uint32_t firstPayload = Game_AlignedResourceSize_C03983(firstSelector);
    store<uint32_t>(out.addr, firstSelector);
    store<uint32_t>(out.addr + 4u, firstPayload + 0x10u);
    C03981(firstSelector, gptr<void>(out.addr + 0x10u));
    uint32_t cursor = out.addr + firstPayload + 0x10u;
    for (uint32_t i = 0u; i < 9u; ++i)
    {
        const uint32_t selector = load<uint32_t>(kSelectorList557[GA2_DISC] + i * 4u);
        const uint32_t payload = Game_AlignedResourceSize_C03983(selector);
        if (payload != 0u)
        {
            store<uint32_t>(cursor + 4u, payload + 0x10u);
            store<uint32_t>(cursor, selector);
            C03981(selector, gptr<void>(cursor + 0x10u));
            cursor += payload + 0x10u;
        }
    }
    store<uint32_t>(cursor, 0x0eu);
    store<uint32_t>(cursor + 4u, 0x10u);
    cursor += 0x10u;
    return static_cast<int32_t>(cursor - out.addr);
}
GA2_END_DISC_NS
