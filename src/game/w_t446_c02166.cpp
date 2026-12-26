#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;

#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGameSlot = 0x002f7070u;
constexpr uint32_t kObjectOffset = 0x3d8u;
constexpr uint32_t kConfigOffset = 0xea4u;
constexpr uint32_t kEntry = 0x00191dd0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kGameSlot = 0x002e8fbcu;
constexpr uint32_t kObjectOffset = 0x3a8u;
constexpr uint32_t kConfigOffset = 0xcb8u;
constexpr uint32_t kEntry = 0x0018c720u;
#else
constexpr uint32_t kGameSlot = 0x002ea06cu;
constexpr uint32_t kObjectOffset = 0x3a8u;
constexpr uint32_t kConfigOffset = 0xcb8u;
constexpr uint32_t kEntry = 0x0018d240u;
#endif

int32_t countForLoop22166(uint32_t first, uint32_t end)
{
    const int32_t difference = static_cast<int32_t>(end - first);
    const uint32_t bits = static_cast<uint32_t>(difference);
    const uint32_t shifted = (bits >> 3u) | (difference < 0 ? 0xe0000000u : 0u);
    return static_cast<int32_t>(shifted * 0xaaaaaaabu);
}

void dispatch22166(uint32_t self, uint32_t input, uint32_t config, uint32_t source, uint32_t kind)
{
    switch (kind) {
    case 1u: Game_CreateRandomPointVector_C02153(gptr<void>(self), gptr<void>(input), gptr<void>(config)); break;
    case 2u: Game_CreateMatrixAndSprite_C02154(gptr<void>(self), gptr<void>(input), gptr<void>(config)); break;
    case 3u: Game_EmitTransformedShot_C02155(gptr<void>(self), gptr<void>(input), gptr<void>(config), gptr<void>(source)); break;
    case 4u: Game_EmitDirectedShot_C02156(gptr<void>(self), gptr<void>(input), gptr<void>(config), gptr<void>(source)); break;
    case 5u: Game_EmitDirectedObject_C02157(gptr<void>(self), gptr<void>(input), gptr<void>(config), gptr<void>(source)); break;
    case 6u: Game_CreateRandomPointModel_C02158(gptr<void>(self), gptr<void>(input), gptr<void>(config)); break;
    case 7u: Game_CreateOwnedAndSprite_C02159(gptr<void>(self), gptr<void>(input), gptr<void>(config)); break;
    default: break;
    }
}
}

// orig mugen-1 0x18c720, eigou-1 0x191dd0, eigou-2 0x18d240; cluster C02166
// Visit configured emitter entries and dispatch the matching supported effect kind.
void C02166(gptr<void> self, int32_t kind, gptr<void> source)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u);
    w114::save(frame, 0x28u, 21u);
    w114::save(frame, 0x30u, 31u);

    const uint32_t s = self.addr;
    const uint32_t list = s + kObjectOffset;
    const uint32_t endAtEntry = load<uint32_t>(list + 8u);
    const uint32_t firstAtEntry = load<uint32_t>(list + 4u);
    if (countForLoop22166(firstAtEntry, endAtEntry) == 0)
        return;

    uint32_t cursor = firstAtEntry;
    if (cursor == endAtEntry)
        return;
    while (true) {
        const uint32_t game = load<uint32_t>(kGameSlot);
        const uint32_t configBase = load<uint32_t>(game + kConfigOffset);
        const uint32_t config = configBase + load<uint32_t>(cursor + 8u) * 0x80u;
        const uint32_t hasEntry = load<uint32_t>(cursor + 4u);
        if (hasEntry != 0u) {
            const uint32_t entryKind = load<uint32_t>(config + 4u);
            if (static_cast<int32_t>(entryKind) == kind && entryKind >= 1u && entryKind <= 7u)
                dispatch22166(s, cursor, config, source.addr, entryKind);
        }

        const uint32_t currentEnd = load<uint32_t>(list + 8u);
        cursor += 0x18u;
        if (cursor == currentEnd)
            break;
    }
}
#endif
GA2_END_DISC_NS
