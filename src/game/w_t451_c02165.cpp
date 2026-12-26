#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kVectorOffset = 0x3d8u;
constexpr uint32_t kSystemSlot = 0x002f7070u;
constexpr uint32_t kConfigOffset = 0xea4u;
#else
constexpr uint32_t kVectorOffset = 0x3a8u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kSystemSlot = 0x002e8fbcu;
#else
constexpr uint32_t kSystemSlot = 0x002ea06cu;
#endif
constexpr uint32_t kConfigOffset = 0xcb8u;
#endif

uint32_t vectorRecordCount(uint32_t first, uint32_t end)
{
    const int32_t byteQuads = static_cast<int32_t>(end - first) >> 3;
    const uint32_t product = static_cast<uint32_t>(byteQuads) * 0xaaaaaaabu;
    return product;
}
}

// orig mugen-1 0x18c5c0, eigou-1 0x191c70, eigou-2 0x18d0e0; cluster C02165
// Dispatch the indexed 0x18-byte effect record to its configured native emitter.
// UNVERIFIED: kinds 2 through 7 still lack individual resource fixtures.
void C02165(gptr<void> self, int32_t index, gptr<void> source)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);

    const uint32_t vector = self.addr + kVectorOffset;
    const uint32_t end = load<uint32_t>(vector + 8u);
    uint32_t record = load<uint32_t>(vector + 4u);
    if (vectorRecordCount(record, end) == 0u)
        return;

    if (record == end)
        return;

    int32_t ordinal = 0;
    const int64_t wanted = static_cast<int64_t>(index);
    while (static_cast<int64_t>(ordinal) != wanted)
    {
        record += 0x18u;
        ordinal = static_cast<int32_t>(static_cast<uint32_t>(ordinal) + 1u);
        if (record == end)
            return;
    }

    if (load<uint32_t>(record + 4u) == 0u)
        return;

    const uint32_t system = load<uint32_t>(kSystemSlot);
    const uint32_t type = load<uint32_t>(record + 8u);
    const uint32_t config = load<uint32_t>(system + kConfigOffset) + type * 0x80u;
    const uint32_t kind = load<uint32_t>(config + 4u) - 1u;

    switch (kind)
    {
    case 0u:
        Game_CreateRandomPointVector_C02153(self, gptr<void>(record), gptr<void>(config));
        return;
    case 1u:
        Game_CreateMatrixAndSprite_C02154(self, gptr<void>(record), gptr<void>(config));
        return;
    case 2u:
        Game_EmitTransformedShot_C02155(self, gptr<void>(record), gptr<void>(config), source);
        return;
    case 3u:
        Game_EmitDirectedShot_C02156(self, gptr<void>(record), gptr<void>(config), source);
        return;
    case 4u:
        Game_EmitDirectedObject_C02157(self, gptr<void>(record), gptr<void>(config), source);
        return;
    case 5u:
        Game_CreateRandomPointModel_C02158(self, gptr<void>(record), gptr<void>(config));
        return;
    case 6u:
        Game_CreateOwnedAndSprite_C02159(self, gptr<void>(record), gptr<void>(config));
        return;
    default:
        return;
    }
}
#endif
GA2_END_DISC_NS
