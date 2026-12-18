// Art-free tests of the wave t104 event mode natives (compiled once per disc): the handlers C03791 (eigou-1 only), C03828 and C03839
// and the Cg position setter C03498 (src/game/w_t104_events.cpp). Expected values are computed from the instruction listings (dossiers)
// by patching the words the listing writes into an image; callees (native, tested elsewhere) run for real on the same memory.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "w_t104_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t104env;

    namespace
    {
        uint32_t handleKind4(uint32_t kind, uint32_t slot)
        {
            switch (kind)
            {
            case 0: return handleOf(slot);
            case 1: return 0u;
            case 2: return handleOf(slot) ^ 0x00010000u;
            default: return (0x20u << 16) | kSlotCount;
            }
        }
        uint32_t objectOf4(uint32_t kind, uint32_t slot) { return kind == 0 ? node(slot) : 0u; }
        constexpr uint32_t kArgs = kSelf + 0x100u;
    } // namespace

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C03791
    int runW104EventModeMarkSlotByKey()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3791u);
        static const uint32_t args[] = {0u, 5u, 0x7FFFu, 0xFFFFu, 0x12345u, 0x7FFFFFFFu, 0xFFFFFFFFu, 0x80000000u, 0xFFFF8000u, 0xFFFFFFFEu};
        const int64_t selectors[] = {1, 0, 2, 0x100000001ll, -1, 4};
        for (unsigned round = 0; round < 40; ++round)
        {
            const uint32_t kind = round % 4;
            const uint32_t slot = rng.below(kSlotCount);
            const uint32_t word = args[round % 10];
            e.reset();
            buildTable();
            presetHandleTable();
            presetEventMode();
            w32(kEv + 0x18u, handleKind4(kind, slot)); // CEventMode entry 1 is the word at +0x14 + 4
            w32(kEv + 0x14u, handleOf((slot + 1u) % kSlotCount));
            const uint32_t object = objectOf4(kind, slot);
            // key as the listing builds it: a non-negative word masked to 16 bits, a negative one sign extended
            const int32_t signedWord = static_cast<int32_t>(word);
            const int64_t key = signedWord >= 0 ? static_cast<int64_t>(word & 0xFFFFu) : static_cast<int64_t>(signedWord);
            // six slot objects (words +0x50 + 8 i); the hit is at a random index, decoys carry the unmasked word and key + 1
            const uint32_t hit = rng.below(7); // 6: no hit
            for (uint32_t i = 0; i < 6; ++i)
            {
                const uint32_t slotObject = node(24 + i);
                std::memset(mem(slotObject), 0x44, 0x100);
                w32(slotObject + 0x70u, 0xAAAA0000u + i);
                uint32_t wordKey = i == hit ? static_cast<uint32_t>(key) : (i % 2 ? word : static_cast<uint32_t>(key) + 1u);
                if (i != hit && wordKey == static_cast<uint32_t>(key))
                    wordKey ^= 0x00800000u;
                w32(slotObject + 8u, wordKey);
                w32(object + 0x50u + 8u * i, rng.below(5) == 0 && i != hit ? 0u : slotObject);
            }
            w32(kArgs, word);
            const auto start = image();
            for (const int64_t selector : selectors)
            {
                restore(start);
                auto expected = start;
                if (selector == 1)
                {
                    for (uint32_t i = 0; i < 6; ++i)
                    {
                        const uint32_t slotObject = word32(start, object + 0x50u + 8u * i);
                        if (slotObject == 0u)
                            continue;
                        if (static_cast<int64_t>(static_cast<int32_t>(word32(start, slotObject + 8u))) != key)
                            continue;
                        patch32(expected, slotObject + 0x70u, 1u);
                        break;
                    }
                }
                const int32_t result = Game_EventModeMarkSlotByKey_C03791(1, 2, 3, 4, selector, gptr<uint32_t>(kArgs));
                GA2T_CHECK(result == (selector == 1 ? 0 : 4));
                GA2T_CHECK(image() == expected);
            }
        }
        // nothing created yet: selector 1 creates the table and the CEventMode (entry 1 of it is 0, so the object is 0 and the
        // slots are read from the low page); other selectors create nothing
        for (const int64_t selector : {1ll, 3ll})
        {
            e.reset();
            w32(kArgs, 0x1234u);
            const auto start = image();
            if (selector == 1)
            {
                modelHandleTable();
                modelEventMode();
            }
            const auto expected = image();
            restore(start);
            const int32_t result = Game_EventModeMarkSlotByKey_C03791(0, 0, 0, 0, selector, gptr<uint32_t>(kArgs));
            GA2T_CHECK(result == (selector == 1 ? 0 : 4));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104EventModeMarkSlotByKey);
#endif

    // ------------------------------------------------------------------------------------------------ C03828
    int runW104EventModeSetFloatPair()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3828u);
        static const int32_t ints[][2] = {{0, 0}, {1, -1}, {123456789, -987654321}, {0x7FFFFFFF, static_cast<int32_t>(0x80000000u)},
                                          {16777217, -16777217}, {-5, 77}};
        const int64_t selectors[] = {2, 0, 1, 3, 0x100000002ll, -2};
        for (unsigned round = 0; round < 24; ++round)
        {
            const uint32_t kind = round % 4;
            const uint32_t slot = rng.below(kSlotCount);
            e.reset();
            buildTable();
            presetHandleTable();
            presetEventMode();
            w32(kEv + 0x14u, handleKind4(kind, slot)); // CEventMode entry 0
            w32(kEv + 0x18u, handleOf((slot + 1u) % kSlotCount));
            const uint32_t object = objectOf4(kind, slot);
            std::memset(mem(object + 0x60u), 0x44, 0x20);
            const int32_t a = round < 12 ? ints[round % 6][0] : static_cast<int32_t>(rng.next());
            const int32_t b = round < 12 ? ints[round % 6][1] : static_cast<int32_t>(rng.next());
            w32(kArgs, static_cast<uint32_t>(a));
            w32(kArgs + 4u, static_cast<uint32_t>(b));
            const auto start = image();
            for (const int64_t selector : selectors)
            {
                restore(start);
                auto expected = start;
                if (selector == 2)
                {
                    const float first = static_cast<float>(a), second = static_cast<float>(b);
                    uint32_t fb, sb;
                    std::memcpy(&fb, &first, 4);
                    std::memcpy(&sb, &second, 4);
                    patch32(expected, object + 0x68u, fb);
                    patch32(expected, object + 0x6Cu, sb);
                }
                const int32_t result = Game_EventModeSetFloatPairFromInts_C03828(9, 8, 7, selector, gptr<int32_t>(kArgs));
                GA2T_CHECK(result == (selector == 2 ? 0 : 4));
                GA2T_CHECK(image() == expected);
            }
        }
        for (const int64_t selector : {2ll, 5ll})
        {
            e.reset();
            w32(kArgs, 7u);
            w32(kArgs + 4u, 9u);
            const auto start = image();
            if (selector == 2)
            {
                modelHandleTable();
                modelEventMode();
            }
            auto expected = image();
            if (selector == 2)
            {
                patch32(expected, 0x68u, 0x40E00000u); // 7.0f at the null object's +0x68, 9.0f at +0x6c
                patch32(expected, 0x6Cu, 0x41100000u);
            }
            restore(start);
            const int32_t result = Game_EventModeSetFloatPairFromInts_C03828(0, 0, 0, selector, gptr<int32_t>(kArgs));
            GA2T_CHECK(result == (selector == 2 ? 0 : 4));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104EventModeSetFloatPair);

    // ------------------------------------------------------------------------------------------------ C03839
    int runW104ReleaseMembersOfHandle()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3839u);
        const int64_t flags[] = {0, 1, 0x100000000ll, -1, 0x80000000ll};
        for (unsigned round = 0; round < 24; ++round)
        {
            const uint32_t kind = round % 4;
            const uint32_t slot = rng.below(kSlotCount);
            e.reset();
            buildTable();
            presetHandleTable();
            const uint32_t object = objectOf4(kind, slot);
            w32(kSelf + 0x2Cu, handleKind4(kind, slot));
            // the members C04221 would tear down are absent (+0x54 and the two pool words +0x74 / +0x74 + 0x14 / +0x1c are 0)
            w32(object + 0x48u, 0xA0A0A0A0u);
            w32(object + 0x60u, 0xB0B0B0B0u);
            w32(object + 0x58u, 0xC0C0C0C0u);
            w32(object + 0x64u, 0xD0D0D0D0u);
            const auto start = image();
            for (const int64_t flag : flags)
            {
                restore(start);
                auto expected = start;
                if (flag == 0)
                {
                    patch32(expected, object + 0x48u, 0u);
                    patch32(expected, object + 0x60u, 0u);
                }
                const int32_t result = Game_ReleaseMembersOfHandle2C_C03839(gptr<void>(kSelf), 0x55u, 0x66u, flag);
                GA2T_CHECK(result == (flag == 0 ? 0 : 4));
                GA2T_CHECK(image() == expected);
            }
        }
        for (const int64_t flag : {0ll, 3ll})
        {
            e.reset();
            w32(kSelf + 0x2Cu, 0x00200001u);
            w32(0x48u, 0x1111u);
            w32(0x60u, 0x2222u);
            const auto start = image();
            if (flag == 0)
                modelHandleTable();
            auto expected = image();
            if (flag == 0)
            {
                patch32(expected, 0x48u, 0u);
                patch32(expected, 0x60u, 0u);
            }
            restore(start);
            const int32_t result = Game_ReleaseMembersOfHandle2C_C03839(gptr<void>(kSelf), 0, 0, flag);
            GA2T_CHECK(result == (flag == 0 ? 0 : 4));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104ReleaseMembersOfHandle);

    // ------------------------------------------------------------------------------------------------ C03498
    int runW104SetCgPositionFromSlotKey()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3498u);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlotsOfObject = 6u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kSlotsOfObject = 4u;
#else
        constexpr uint32_t kSlotsOfObject = 3u;
#endif
        constexpr uint32_t kOwnerObject = node(27), kCg = node(28), kCgManagerObject = 0x00809000u;
        auto fbits = [](float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; };
        auto niceFloat = [&]() { return static_cast<float>(static_cast<int32_t>(rng.below(200001)) - 100000) / 16.0f; };
        for (unsigned round = 0; round < 80; ++round)
        {
            const uint32_t kind = round % 4;
            const uint32_t slot = rng.below(kSlotCount);
            e.reset();
            buildTable();
            presetHandleTable();
            presetEventMode();
            w32(kEv + 0x18u, handleKind4(kind, slot)); // CEventMode entry 1
            const uint32_t object = objectOf4(kind, slot);
            // self: +0 -> an object whose word +0x48 is the Cg manager; key word +8; offsets +0xc / +0x10; Cg object +0x24
            const int32_t keys[] = {0, 3, 7, 0x1234, -1, static_cast<int32_t>(0x80000000u), 0x7FFFFFFF};
            const int32_t key = keys[rng.below(7)];
            w32(kSelf, kOwnerObject);
            w32(kOwnerObject + 0x48u, kCgManagerObject);
            w32(kSelf + 8u, static_cast<uint32_t>(key));
            const float ox = niceFloat(), oy = niceFloat();
            w32(kSelf + 0xCu, fbits(ox));
            w32(kSelf + 0x10u, fbits(oy));
            w32(kSelf + 0x24u, kCg);
            w32(kCg + 8u, round % 5 == 4 ? 2u : 4u); // kind 4 accepts the pair, others refuse
            w32(kCg + 0x10u, rng.next() & 0x7FFFFFFFu);
            w32(kCg + 0x38u, 0x11111111u);
            w32(kCg + 0x3Cu, 0x22222222u);
            // the slot objects the object lists (words +0x50 + 8 i): the hit is at a random index; the key words repeat the key
            float pa[6], pb[6];
            const uint32_t hit = rng.below(kSlotsOfObject + 2u); // beyond the last slot of the disc or none: no hit
            for (uint32_t i = 0; i < 6; ++i)
            {
                const uint32_t slotObject = node(29 + i);
                std::memset(mem(slotObject), 0x44, 0x100);
                pa[i] = niceFloat();
                pb[i] = niceFloat();
                w32(slotObject + 0x1Cu, fbits(pa[i]));
                w32(slotObject + 0x20u, fbits(pb[i]));
                w32(slotObject + 8u, i == hit ? static_cast<uint32_t>(key) : static_cast<uint32_t>(key) + 1u + i);
                w32(object + 0x50u + 8u * i, slotObject);
            }
            const auto start = image();
            // the model: the listing's arithmetic on the values of the setup
            auto expected = start;
            uint32_t want;
            if (key < 0)
            {
                patch32(expected, kCg + 0x38u, fbits(ox - 320.0f));
                patch32(expected, kCg + 0x3Cu, fbits(oy - 240.0f));
                want = 1;
            }
            else if (hit < kSlotsOfObject)
            {
                patch32(expected, kCg + 0x38u, fbits((pa[hit] + ox) - 320.0f));
                patch32(expected, kCg + 0x3Cu, fbits((pb[hit] + oy) - 240.0f));
                want = 1;
            }
            else
                want = 0;
            if (want == 1 && word32(start, kCg + 8u) == 4u)
                patch32(expected, kCg + 0x10u, word32(start, kCg + 0x10u) | 0x800u);
            else if (want == 1)
            {
                expected = start; // the pair is refused for a kind other than 4: nothing is stored
            }
            const uint32_t result = Game_SetCgPositionFromSlotKey_C03498(gptr<void>(kSelf));
            GA2T_CHECK(result == want);
            GA2T_CHECK(image() == expected);
        }
        // nothing created yet: a negative key creates nothing; otherwise the table and the CEventMode appear and the null object has no slots
        for (const int32_t key : {-4, 0, 9})
        {
            e.reset();
            w32(kSelf, kOwnerObject);
            w32(kOwnerObject + 0x48u, kCgManagerObject);
            w32(kSelf + 8u, static_cast<uint32_t>(key));
            w32(kSelf + 0xCu, 0x41200000u); // 10.0f
            w32(kSelf + 0x10u, 0x41A00000u); // 20.0f
            w32(kSelf + 0x24u, kCg);
            w32(kCg + 8u, 4u);
            const auto start = image();
            auto expected = start;
            uint32_t want = 0;
            if (key < 0)
            {
                patch32(expected, kCg + 0x38u, fbits(10.0f - 320.0f));
                patch32(expected, kCg + 0x3Cu, fbits(20.0f - 240.0f));
                patch32(expected, kCg + 0x10u, 0x800u);
                want = 1;
            }
            else
            {
                modelHandleTable();
                modelEventMode();
                expected = image();
            }
            restore(start);
            const uint32_t result = Game_SetCgPositionFromSlotKey_C03498(gptr<void>(kSelf));
            GA2T_CHECK(result == want);
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104SetCgPositionFromSlotKey);
} // namespace tests
GA2_END_DISC_NS
