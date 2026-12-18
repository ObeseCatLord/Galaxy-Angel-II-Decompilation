// Wave t90, game: C02336, the consumption of an amount from a counted node (a slot's word +0x8c) with the bookkeeping of the game
// object. Name is descriptive (no symbol); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x0018f700, mugen-1 0x0019cd38, mugen-2 0x001911a0, eigou-1 0x001a21b0, eigou-2 0x0019d8c0; cluster C02336
// descriptive name: takes `amount` (a whole register, compared with the sign-extended word +0x8c) from the counter word +0x8c of
// `node`. The slot owner is the object the game object's table gives for `extra` (the word at +0x174 + 4 * extra; +0x178 on mugen-1,
// eigou-1 and eigou-2). eigou-1 first clamps the amount to [0, (word +0x8c of the object at context + 0x14) - (word +0x204 of the
// object at context + 0x58)] when the pointer at context + 0x58 is not 0. When an owner exists and its flag word is not 0 the smaller of
// the node's counter and the amount is added to the owner's counter kUsed. The counter becomes counter - amount; when that is not
// positive it is set to 0 and, if the node's word +0x24 is not 0, the node's word +0xe8 is added to the owner's counter kDone (also with
// no owner: the store goes to the address kDone then). The two floats of the game object are copied into the node and into the holder
// (word +8), and into every child of the chain at +0x28 (next link +0x2c) whose word +0x94 is 2 or 3. C02347(context, node) runs;
// then, when the node has a word +0x24 (the linked node), its counter is lowered by amount / 2 (rounded toward zero, not below 0)
// and C02347(context, linked) runs. Last the low word of `extra` is stored at context + 0x64.
void Game_ConsumeNodeAmount_C02336(uint64_t context, int64_t amount, uint64_t node, uint64_t extra)
{
    // Per-disc offsets of the game object (the words behind the global pointer kData_GamePtr_2cca6c) and of the slot owner it
    // returns: the flag word, the two counters, and the two floats copied into the node (+0xe4) and its holder (+0xf4).
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x3ECu, kUsed = 0x758u, kDone = 0x75Cu, kFloatA = 0xEC4u, kFloatB = 0xEC0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFlag = 0x3BCu, kUsed = 0x678u, kDone = 0x67Cu, kFloatA = 0xCD8u, kFloatB = 0xCD4u;
#else
    constexpr uint32_t kFlag = 0x364u, kUsed = 0x618u, kDone = 0x61Cu, kFloatA = 0x820u, kFloatB = 0x81Cu;
#endif
    // The two float words of the game object (a bit copy, lwc1 / swc1): kFloatA goes to node + 0xe4, kFloatB to the holder + 0xf4.
    const auto copyFloats = [](uint32_t node) {
        const uint32_t holder = field<uint32_t>(gptr<void>(node), 8);
        const uint32_t game = at<uint32_t>(kData_GamePtr_2cca6c);
        field<uint32_t>(gptr<void>(node), 0xE4) = field<uint32_t>(gptr<void>(game), kFloatA);
        field<uint32_t>(gptr<void>(holder), 0xF4) = field<uint32_t>(gptr<void>(game), kFloatB);
    };
    const gptr<void> ctx(static_cast<uint32_t>(context));
    const uint32_t self = static_cast<uint32_t>(node);
    int64_t take = amount;
#if GA2_DISC_IS(EIGOU_1)
    if (field<int32_t>(ctx, 0x58) != 0)
    {
        const uint32_t base = Game_GetWord8CViaLink14(ctx);
        const int32_t limit = static_cast<int32_t>(base - field<uint32_t>(gptr<void>(field<uint32_t>(ctx, 0x58)), 0x204));
        if (static_cast<int64_t>(limit) < take)
            take = limit;
        if (take < 0)
            take = 0;
    }
#endif
    const uint32_t takeLow = static_cast<uint32_t>(take);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
    const uint32_t owner = Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), static_cast<int32_t>(extra));
#else
    const uint32_t owner = Game_GetTableWord178(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), static_cast<int32_t>(extra));
#endif
    if (owner != 0u && field<int32_t>(gptr<void>(owner), kFlag) != 0)
    {
        const int32_t counter = field<int32_t>(gptr<void>(self), 0x8C);
        const uint32_t part = static_cast<int64_t>(counter) < take ? static_cast<uint32_t>(counter) : takeLow;
        field<uint32_t>(gptr<void>(owner), kUsed) = field<uint32_t>(gptr<void>(owner), kUsed) + part;
    }
    const int32_t left = static_cast<int32_t>(field<uint32_t>(gptr<void>(self), 0x8C) - takeLow);
    field<int32_t>(gptr<void>(self), 0x8C) = left;
    if (!(left > 0))
    {
        field<uint32_t>(gptr<void>(self), 0x8C) = 0u;
        if (field<uint32_t>(gptr<void>(self), 0x24) != 0u)
            field<uint32_t>(gptr<void>(owner), kDone) = field<uint32_t>(gptr<void>(owner), kDone) + field<uint32_t>(gptr<void>(self), 0xE8);
    }
    uint32_t child = field<uint32_t>(gptr<void>(self), 0x28);
    copyFloats(self);
    while (child != 0u)
    {
        const int32_t kind = field<int32_t>(gptr<void>(child), 0x94);
        if (kind == 2 || kind == 3)
            copyFloats(child);
        child = field<uint32_t>(gptr<void>(child), 0x2C);
    }
    Game_ShrinkOtherCounts_C02347(context, node);
    const uint32_t linked = field<uint32_t>(gptr<void>(self), 0x24);
    if (linked != 0u)
    {
        const uint32_t half = static_cast<uint32_t>(static_cast<int32_t>(takeLow + (takeLow >> 31)) >> 1);
        int32_t value = static_cast<int32_t>(field<uint32_t>(gptr<void>(linked), 0x8C) - half);
        if (value < 0)
            value = 0;
        field<int32_t>(gptr<void>(linked), 0x8C) = value;
        Game_ShrinkOtherCounts_C02347(context, widen(linked));
    }
    field<uint32_t>(ctx, 0x64) = static_cast<uint32_t>(extra);
}
GA2_END_DISC_NS
