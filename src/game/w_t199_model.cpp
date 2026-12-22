// t199: two task constructors with a draw record that show a clone of one of the game's models.
#include "ga2gen.h"

#include "game/w_t199_object.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x19aca0, mugen-1 0x1a89c8, mugen-2 0x19c740, eigou-1 0x1adf68, eigou-2 0x1a9550; cluster C02453
// A task of group 0x82: owner at +0x68, a clone of the model that `kind` selects at +0x64, started. zettai and mugen-2
// have models for kinds 1, 3, 4 and 5 and start whatever +0x64 holds (0) for any other; the other discs have kinds
// 1..7 in a jump table and take kind 1's model for the rest. Frame 0x40: s0..s5 +0, ra +0x30 (mugen-1 and eigou:
// 0x30, s0..s4, ra +0x28).
gptr<void> Game_CreateKindModelTask_C02453(uint32_t owner, int64_t kind)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x40u);
    w199::saveRegisters(frame, 6u, 0x30u);
#else
    ::ga2::GuestFrame frame(0x30u);
    w199::saveRegisters(frame, 5u, 0x28u);
#endif
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x19aa10u, 0x1a8738u, 0x19c4b0u, 0x1adcd8u, 0x1a92c0u),
                                            w199::pick(0x19ac30u, 0x1a8958u, 0x19c6d0u, 0x1adef8u, 0x1a94e0u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::sw(data + 8u, owner);
    w199::sw(data + 0xcu, 0u);
    w199::armRecord(record, object, w199::pick(0x19ab30u, 0x1a8858u, 0x19c5d0u, 0x1addf8u, 0x1a93e0u));
    uint32_t entry = 0u;
#if GA2_FAMILY_IS(A)
    if (kind == 1)
        entry = 0x68u;
    else if (kind == 3)
        entry = 0x70u;
    else if (kind == 4)
        entry = 0x74u;
    else if (kind == 5)
        entry = 0x78u;
#else
    constexpr uint32_t kEntries[7] = {0x54u, 0x54u, 0x5cu, 0x60u, 0x64u, 0xf8u, 0xfcu};
    const uint32_t index = static_cast<uint32_t>(kind) - 1u;
    entry = index < 7u ? kEntries[index] : 0x54u;
#endif
    if (entry != 0u)
        w199::sw(data + 4u, w199::cloneModel(entry));
    w199::startModel(data + 4u);
    return gptr<void>(object);
}

// orig zettai 0x19aea8, mugen-1 0x1a8be8, mugen-2 0x19c948, eigou-1 0x1ae188, eigou-2 0x1a9770; cluster C02454
// The same task for one fixed model: first at +0x6c, second at +0x70, the clone at +0x64.
// Frame 0x40: s0..s4 +0, ra +0x28, f20 +0x30.
gptr<void> Game_CreateModelTask_C02454(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x40u);
    w199::saveRegisters(frame, 5u, 0x28u);
    w199::saveFloats(frame, 1u, 0x30u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x19aa10u, 0x1a8738u, 0x19c4b0u, 0x1adcd8u, 0x1a92c0u),
                                            w199::pick(0x19ac30u, 0x1a8958u, 0x19c6d0u, 0x1adef8u, 0x1a94e0u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::sw(data + 0x10u, second);
    w199::armRecord(record, object, w199::pick(0x19ab30u, 0x1a8858u, 0x19c5d0u, 0x1addf8u, 0x1a93e0u));
    w199::sw(data + 0xcu, first);
    w199::sw(data + 4u, w199::cloneModel(w199::pick(0x6cu, 0x58u, 0x6cu, 0x58u, 0x58u)));
    w199::startModel(data + 4u);
    return gptr<void>(object);
}
GA2_END_DISC_NS
