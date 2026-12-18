// Art-free tests of the wave t104 natives that reach objects through the RA handle table (compiled once per disc): the list sweeps
// C01670 / C01671, the interface flag setter C03628, the CG stop / start routine C03646 and the interface object command C03813
// (src/game/w_t104_handles.cpp). Expected values are computed from the instruction listings (dossiers): plain field effects are
// patched into an image by hand, the effects of the Cg / slot callees come from running those callees (native, tested elsewhere) in the
// listing's order on the same memory. The per-disc data addresses are checked against the listings' lui / addiu pairs.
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
        constexpr uint32_t L104(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_HandleTable_t104 == L104(0x2B, 0x64C0) && kData_Ptr_InterfaceMgr_t104 == L104(0x2D, 0x481C) &&
                      kData_Ptr_EventMode_t104 == L104(0x2D, 0x4814) && kData_Ptr_StateOwner_t104 == L104(0x2D, -0x2480) &&
                      kData_Ptr_ActivateSlotMgr_t104 == L104(0x2B, 0x68E0));
        constexpr uint32_t kClearOffset = 0x678u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_HandleTable_t104 == L104(0x2D, 0x29C0) && kData_Ptr_InterfaceMgr_t104 == L104(0x2F, 0xE60) &&
                      kData_Ptr_EventMode_t104 == L104(0x2F, 0xE68) && kData_Ptr_StateOwner_t104 == L104(0x2F, -0x5E50) &&
                      kData_Ptr_ActivateSlotMgr_t104 == L104(0x2D, 0x2DE0));
        constexpr uint32_t kClearOffset = 0x67Cu;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_HandleTable_t104 == L104(0x2B, 0x7FC0) && kData_Ptr_InterfaceMgr_t104 == L104(0x2D, 0x631C) &&
                      kData_Ptr_EventMode_t104 == L104(0x2D, 0x6314) && kData_Ptr_StateOwner_t104 == L104(0x2D, -0x960) &&
                      kData_Ptr_ActivateSlotMgr_t104 == L104(0x2C, -0x7C20));
        constexpr uint32_t kClearOffset = 0x678u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_HandleTable_t104 == L104(0x2E, 0xA40) && kData_Ptr_InterfaceMgr_t104 == L104(0x30, -0x1010) &&
                      kData_Ptr_EventMode_t104 == L104(0x30, -0x1008) && kData_Ptr_StateOwner_t104 == L104(0x30, -0x7D50) &&
                      kData_Ptr_ActivateSlotMgr_t104 == L104(0x2E, 0xE60));
        constexpr uint32_t kClearOffset = 0x6A4u;
#else
        static_assert(kData_Ptr_HandleTable_t104 == L104(0x2D, 0x3A40) && kData_Ptr_InterfaceMgr_t104 == L104(0x2F, 0x1F20) &&
                      kData_Ptr_EventMode_t104 == L104(0x2F, 0x1F28) && kData_Ptr_StateOwner_t104 == L104(0x2F, -0x4DA0) &&
                      kData_Ptr_ActivateSlotMgr_t104 == L104(0x2D, 0x3E60));
        constexpr uint32_t kClearOffset = 0x67Cu;
#endif
        constexpr uint64_t kFlags[] = {0ull, 1ull, 0xFFFFFFFFFFFFFFFFull, 0x100000000ull, 0x80000000ull, 0xDEAD00000000ull, 0x7FFFFFFFull, 0xFFFFFFFF00000000ull};
        constexpr uint32_t kHandleKinds = 4;

        // a handle for kind 0 .. 3: valid slot `slot`, the zero handle, a wrong generation, an index past the slot count
        uint32_t handleKind(uint32_t kind, uint32_t slot)
        {
            switch (kind)
            {
            case 0: return handleOf(slot);
            case 1: return 0u;
            case 2: return handleOf(slot) ^ 0x00010000u;
            default: return (0x20u << 16) | kSlotCount;
            }
        }
        // the object a handle resolves to (0 when it does not)
        uint32_t objectOf(uint32_t kind, uint32_t slot) { return kind == 0 ? node(slot) : 0u; }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C01670 / C01671
    int runW104ListSweeps()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x1670u);
        for (unsigned variant = 0; variant < 2; ++variant)
        {
            const uint32_t targets[3] = {variant == 0 ? 0x8Eu : 0x91u, variant == 0 ? 0x90u : 0x93u, variant == 0 ? 0x8Fu : 0x92u};
            for (unsigned round = 0; round < 40; ++round)
            {
                e.reset();
                buildTable();
                presetHandleTable();
                // the lists 0x8d .. 0x94 (the six targets and the two lists next to them); objects are chained by the links at +0x1c
                uint32_t next = 0;
                std::vector<uint32_t> members[0x95 - 0x8D];
                for (uint32_t list = 0x8D; list <= 0x94; ++list)
                {
                    const unsigned length = rng.below(4);
                    for (unsigned i = 0; i < length; ++i)
                    {
                        const uint32_t n = node(next++);
                        std::memset(mem(n), 0x5A, 0x100);
                        w32(n + 0x3C, rng.next());
                        members[list - 0x8D].push_back(n);
                    }
                    const auto &m = members[list - 0x8D];
                    for (size_t i = 0; i < m.size(); ++i)
                        w32(m[i] + 0x1C, i + 1 < m.size() ? m[i + 1] + 0x1Cu : 0u);
                    w32(kHT + 0x30u + 0xCu * list, m.empty() ? 0u : m[0] + 0x1Cu);
                    w32(kHT + 0x34u + 0xCu * list, m.empty() ? 0u : m.back() + 0x1Cu);
                    w32(kHT + 0x38u + 0xCu * list, static_cast<uint32_t>(m.size()));
                }
                const auto start = image();
                for (const uint64_t flag : kFlags)
                {
                    restore(start);
                    auto expected = start;
                    for (const uint32_t list : targets)
                        for (const uint32_t n : members[list - 0x8D])
                        {
                            const uint32_t w = word32(start, n + 0x3C);
                            patch32(expected, n + 0x3C, flag != 0 ? (w | 1u) : (w & ~1u));
                        }
                    const uint64_t result = variant == 0 ? Game_SetBit0OfWord3CInLists8E908F_C01670(0x1234567890ull, static_cast<int64_t>(flag))
                                                         : Game_SetBit0OfWord3CInLists919392_C01671(0x1234567890ull, static_cast<int64_t>(flag));
                    GA2T_CHECK(result == 0u);
                    GA2T_CHECK(image() == expected);
                }
            }
            // the table is created on first use (before the first list; nothing is swept in the fresh table)
            for (const uint64_t flag : {0ull, 5ull})
            {
                e.reset();
                modelHandleTable();
                const auto expected = image();
                e.reset();
                const uint64_t result = variant == 0 ? Game_SetBit0OfWord3CInLists8E908F_C01670(0u, static_cast<int64_t>(flag))
                                                     : Game_SetBit0OfWord3CInLists919392_C01671(0u, static_cast<int64_t>(flag));
                GA2T_CHECK(result == 0u);
                GA2T_CHECK(r32(kData_Ptr_HandleTable_t104) != 0u);
                GA2T_CHECK(image() == expected);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104ListSweeps);

    // ------------------------------------------------------------------------------------------------ C03628
    int runW104InterfaceFlag()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3628u);
        for (unsigned round = 0; round < 24; ++round)
        {
            const uint32_t kind = round % kHandleKinds;
            const uint32_t slot = rng.below(kSlotCount);
            e.reset();
            buildTable();
            presetHandleTable();
            presetInterfaceMgr();
            w32(kMgr + 0x10u, handleKind(kind, slot)); // CIntefaceMgr entry 3 is the word at +0x10
            w32(kMgr + 0x0Cu, handleOf(slot ^ 1u));    // neighbours that must not be used
            w32(kMgr + 0x14u, handleOf(slot ^ 2u));
            const uint32_t object = objectOf(kind, slot);
            w32(kSelf + 0x48u, rng.next());
            w32(kSelf + kClearOffset, rng.next() | 1u);
            w32(object + 0x5Cu, 0xC0DE0000u + round);
            const auto start = image();
            for (const uint64_t flag : kFlags)
            {
                restore(start);
                auto expected = start;
                const uint32_t w48 = word32(start, kSelf + 0x48u);
                patch32(expected, kSelf + 0x48u, flag != 0 ? (w48 | 0x100u) : (w48 & 0xFFFFFEFFu));
                if (flag != 0)
                    patch32(expected, kSelf + kClearOffset, 0u);
                patch32(expected, object + 0x5Cu, static_cast<uint32_t>(flag));
                Game_SetInterfaceFlag100_C03628(gptr<void>(kSelf), static_cast<int64_t>(flag));
                GA2T_CHECK(image() == expected);
            }
        }
        // both singletons are created on first use (table first, then the CIntefaceMgr); entry 3 of the new manager is 0
        for (const uint64_t flag : {0ull, 1ull, 0x100000000ull})
        {
            e.reset();
            w32(kSelf + 0x48u, 0xFFFFFFFFu);
            w32(kSelf + kClearOffset, 0x77u);
            w32(0x5Cu, 0x1111u);
            const auto start = image();
            modelHandleTable();
            modelInterfaceMgr();
            auto expected = image();
            patch32(expected, kSelf + 0x48u, flag != 0 ? 0xFFFFFFFFu : 0xFFFFFEFFu);
            patch32(expected, kSelf + kClearOffset, flag != 0 ? 0u : 0x77u);
            patch32(expected, 0x5Cu, static_cast<uint32_t>(flag));
            restore(start);
            Game_SetInterfaceFlag100_C03628(gptr<void>(kSelf), static_cast<int64_t>(flag));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104InterfaceFlag);

    // ------------------------------------------------------------------------------------------------ C03646
    int runW104StopStartInterfaceCg()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3646u);
        constexpr uint32_t kCgMgr = 0x00809000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlotBase = 0xD0u, kSlotFlags = 0u, kSlotId = 8u, kSlotFloat = 0xCu, kS = 0x18u;
#else
        constexpr uint32_t kSlotBase = 0xA0u, kSlotFlags = 8u, kSlotId = 0x10u, kSlotFloat = 0x14u, kS = 0u;
#endif
        static const uint32_t states[] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0xFFFFFFFDu, 0x80000003u, 0x00000103u};
        for (unsigned round = 0; round < 60; ++round)
        {
            const uint32_t state = states[round % (sizeof(states) / sizeof(states[0]))];
            const uint32_t id = (round % 3 == 0) ? 0u : (0x1000u + (rng.below(5)));
            e.reset();
            buildTable();
            presetHandleTable();
            presetInterfaceMgr();
            w32(kData_Ptr_ActivateSlotMgr_t104, kSlotMgr);
            w32(kMgr + 0x14u, handleOf(4)); // CIntefaceMgr entry 4 is the word at +0x14
            w32(kSelf + 0x4Cu, state);
            w32(kSelf + 0x50u, kCgMgr);
            const uint32_t cgA = node(20), cgB = (round % 7 == 3) ? 0u : node(21);
            w32(kSelf + 0x58u, cgA);
            w32(kSelf + 0x5Cu, cgB);
            w32(kSelf + 0xE0u, 0x11111111u);
            w32(kSelf + 0xE4u, 0x22222222u);
            w32(kSelf + 0xE8u, id);
            for (const uint32_t cg : {cgA, cgB})
                if (cg != 0)
                {
                    std::memset(mem(cg), 0x31, 0x100);
                    w32(cg + 8u, rng.below(2) * 2u); // kind 0 or 2
                    w32(cg + 0x10u, rng.next() | 0x20000000u);
                }
            // the timer object of handle 4: a pending effect on half of the rounds (index +0x1ac small)
            w32(node(4) + 0x1A8u + kS, round % 2);
            w32(node(4) + 0x1ACu + kS, rng.below(3));
            // slot manager: slot n (id & 0xff) holds the id or not, flag bit 0 set or not
            for (uint32_t n = 0; n < 4; ++n)
            {
                w32(kSlotMgr + kSlotBase + 0x48u * n + kSlotId, (round % 4 == 1 && n == (id & 0xFFu)) ? id + 1u : (0x1000u + n));
                w32(kSlotMgr + kSlotBase + 0x48u * n + kSlotFlags, rng.below(4));
                w32(kSlotMgr + kSlotBase + 0x48u * n + kSlotFloat, 0x3F800000u);
            }
            const auto start = image();
            for (const uint64_t flag : {0ull, 1ull, 0x100000000ull, 0xFFFFFFFFFFFFFFFFull})
            {
                // the model: the listing's calls in its order on the same memory
                restore(start);
                const bool inRange = static_cast<uint32_t>(state - 3u) < 4u;
                if (inRange)
                {
                    w32(kSelf + 0xE4u, 0x3E800000u);
                    w32(kSelf + 0xE0u, 0x3E800000u);
                    Cg_SetVisible(gptr<void>(kCgMgr), gptr<void>(cgB), 0);
                    if (flag == 0)
                    {
                        w32(kSelf + 0x4Cu, 1u);
                        Cg_Start(0.0f, gptr<void>(kCgMgr), gptr<void>(cgA), 2);
                        Game_StepEffectTimer(gptr<void>(node(4)), ::ga2::floatFromBits(0x3E800000u));
                    }
                    else
                    {
                        w32(kSelf + 0x4Cu, 0u);
                        Cg_SetVisible(gptr<void>(kCgMgr), gptr<void>(cgA), 0);
                    }
                    if (id != 0)
                    {
                        Common_ActivateSlot(gptr<void>(kSlotMgr), static_cast<int32_t>(id));
                        w32(kSelf + 0xE8u, 0u);
                    }
                }
                const auto expected = image();
                restore(start);
                Game_StopOrStartInterfaceCg_C03646(gptr<void>(kSelf), static_cast<int64_t>(flag));
                GA2T_CHECK(image() == expected);
                // facts of the listing, independent of the model
                if (inRange)
                {
                    GA2T_CHECK(r32(kSelf + 0xE0u) == 0x3E800000u && r32(kSelf + 0xE4u) == 0x3E800000u);
                    GA2T_CHECK(r32(kSelf + 0x4Cu) == (flag == 0 ? 1u : 0u));
                    GA2T_CHECK(r32(kSelf + 0xE8u) == 0u);
                    if (cgB != 0)
                        GA2T_CHECK((r32(cgB + 0x10u) & 0x20000000u) == 0u);
                    if (flag != 0)
                        GA2T_CHECK((r32(cgA + 0x10u) & 0x20000000u) == 0u);
                }
                else
                {
                    GA2T_CHECK(image() == start);
                }
            }
        }
        // flag == 0 in range with nothing created yet: both singletons are created (table, then CIntefaceMgr); flag != 0 creates nothing
        for (const uint64_t flag : {0ull, 1ull})
        {
            e.reset();
            w32(kData_Ptr_ActivateSlotMgr_t104, kSlotMgr);
            w32(kSelf + 0x4Cu, 4u);
            w32(kSelf + 0x50u, kCgMgr);
            w32(kSelf + 0x58u, node(20));
            w32(kSelf + 0x5Cu, node(21));
            for (const uint32_t cg : {node(20), node(21)})
                w32(cg + 0x10u, 0x20000000u);
            const auto start = image();
            Cg_SetVisible(gptr<void>(kCgMgr), gptr<void>(node(21)), 0);
            w32(kSelf + 0xE4u, 0x3E800000u);
            w32(kSelf + 0xE0u, 0x3E800000u);
            if (flag == 0)
            {
                w32(kSelf + 0x4Cu, 1u);
                Cg_Start(0.0f, gptr<void>(kCgMgr), gptr<void>(node(20)), 2);
                modelHandleTable();
                modelInterfaceMgr();
                Game_StepEffectTimer(gptr<void>(0u), ::ga2::floatFromBits(0x3E800000u)); // entry 4 of the fresh manager is 0: object 0
            }
            else
            {
                w32(kSelf + 0x4Cu, 0u);
                Cg_SetVisible(gptr<void>(kCgMgr), gptr<void>(node(20)), 0);
            }
            const auto expected = image();
            restore(start);
            Game_StopOrStartInterfaceCg_C03646(gptr<void>(kSelf), static_cast<int64_t>(flag));
            GA2T_CHECK(image() == expected);
            GA2T_CHECK((r32(kData_Ptr_HandleTable_t104) != 0u) == (flag == 0));
            GA2T_CHECK((r32(kData_Ptr_InterfaceMgr_t104) != 0u) == (flag == 0));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104StopStartInterfaceCg);

    // ------------------------------------------------------------------------------------------------ C03813
    int runW104StartOrQueryInterfaceObject()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3813u);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntryWord = 0x38u, kDecoyWord = 0x34u; // entry 0xd: the word at (0xd + 1) * 4
#else
        constexpr uint32_t kEntryWord = 0x34u, kDecoyWord = 0x38u; // entry 0xc
#endif
        const uint64_t modes[] = {0ull, 1ull, 2ull, 0x100000000ull, 0xFFFFFFFFFFFFFFFFull, 0x80000000ull};
        for (unsigned round = 0; round < 30; ++round)
        {
            const uint32_t kind = round % kHandleKinds;
            const uint32_t slot = rng.below(kSlotCount);
            e.reset();
            buildTable();
            presetHandleTable();
            presetInterfaceMgr();
            w32(kMgr + kEntryWord, handleKind(kind, slot));
            w32(kMgr + kDecoyWord, handleOf((slot + 3u) % kSlotCount));
            const uint32_t object = objectOf(kind, slot);
            const uint32_t cg = node(22);
            std::memset(mem(object), 0x44, 0x100);
            std::memset(mem(cg), 0x31, 0x100);
            w32(object + 0x48u, 0x00809000u);
            w32(object + 0x4Cu, cg);
            w32(object + 0x50u, rng.below(3) == 0 ? 0u : rng.next());
            w32(cg + 8u, 0u);
            w32(cg + 0x10u, rng.next());
            const auto start = image();
            for (const uint64_t mode : modes)
            {
                restore(start);
                int32_t result;
                int32_t expectedResult;
                std::vector<uint8_t> expected;
                if (mode == 0)
                {
                    expectedResult = 1;
                    Game_StartCgAt48_C04075(gptr<void>(object)); // the listing's call
                    expected = image();
                }
                else
                {
                    expectedResult = word32(start, object + 0x50u) != 0u ? 1 : 0;
                    expected = start;
                }
                restore(start);
                result = Game_StartOrQueryInterfaceObject_C03813(0xAAAABBBBCCCCDDDDull, 0x1122334455667788ull, static_cast<int64_t>(mode));
                GA2T_CHECK(result == expectedResult);
                GA2T_CHECK(image() == expected);
                if (mode == 0 && object != 0u)
                    GA2T_CHECK(r32(object + 0x50u) == 1u);
            }
        }
        // nothing created yet: both singletons appear (table, CIntefaceMgr); the object of the zero handle is 0
        for (const uint64_t mode : {0ull, 7ull})
        {
            e.reset();
            const auto start = image();
            modelHandleTable();
            modelInterfaceMgr();
            if (mode == 0)
                Game_StartCgAt48_C04075(gptr<void>(0u));
            const auto expected = image();
            restore(start);
            const int32_t result = Game_StartOrQueryInterfaceObject_C03813(0u, 0u, static_cast<int64_t>(mode));
            GA2T_CHECK(result == (mode == 0 ? 1 : 0));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104StartOrQueryInterfaceObject);

    // ------------------------------------------------------------------------------------------------ C03967
    int runW104FindHandleObjectByWord74()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3967u);
        static const uint32_t words[] = {5u, 6u, 0xFFFFFFFFu, 0x80000000u, 0u, 0x7FFFFFFFu};
        const uint64_t keys[] = {5ull, 6ull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFF80000000ull, 0ull, 0xFFFFFFFFull, 0x100000005ull, 0x80000000ull,
                                 0x7FFFFFFFull};
        for (unsigned round = 0; round < 60; ++round)
        {
            e.reset();
            buildTable();
            presetHandleTable();
            const int32_t counts[] = {0, 1, 2, 3, 5, 8, 16, -1, static_cast<int32_t>(0x80000000u)};
            const int32_t count = counts[round % 9];
            w32(kSelf + 0x68u, static_cast<uint32_t>(count));
            uint32_t object[16];
            for (uint32_t i = 0; i < 16; ++i)
            {
                const uint32_t kind = rng.below(5) == 0 ? 1u + rng.below(3) : 0u;
                const uint32_t slot = rng.below(kSlotCount);
                w32(kSelf + 0x28u + 4u * i, handleKind(kind, slot));
                object[i] = objectOf(kind, slot);
            }
            for (uint32_t k = 0; k < kSlotCount; ++k)
                w32(node(k) + 0x74u, words[rng.below(6)]);
            const auto start = image();
            for (const uint64_t key : keys)
            {
                restore(start);
                uint32_t expected = 0;
                for (int32_t i = 0; i < count && i < 16; ++i)
                {
                    if (object[i] == 0u)
                        continue;
                    if (static_cast<int64_t>(static_cast<int32_t>(word32(start, object[i] + 0x74u))) == static_cast<int64_t>(key))
                    {
                        expected = object[i];
                        break;
                    }
                }
                const gptr<void> result = Game_FindHandleObjectByWord74_C03967(gptr<void>(kSelf), static_cast<int64_t>(key));
                GA2T_CHECK(result.addr == expected);
                GA2T_CHECK(image() == start);
            }
        }
        // no table yet: it is created in the first turn (count above 0) and nothing resolves in it; with a count of 0 nothing happens
        for (const int32_t count : {0, 2, -3})
        {
            e.reset();
            w32(kSelf + 0x68u, static_cast<uint32_t>(count));
            w32(kSelf + 0x28u, 0x00200000u);
            w32(kSelf + 0x2Cu, 0x00210001u);
            const auto start = image();
            if (count > 0)
                modelHandleTable();
            const auto expected = image();
            restore(start);
            const gptr<void> result = Game_FindHandleObjectByWord74_C03967(gptr<void>(kSelf), 0);
            GA2T_CHECK(result.addr == 0u);
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104FindHandleObjectByWord74);

    // ------------------------------------------------------------------------------------------------ C03985
    int runW104MapStateWord4C()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3985u);
        static const uint32_t states[] = {2u, 3u, 4u, 5u, 0u, 1u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x80000000u, 6u, 0x101u, 0xFFFFFFFEu};
        for (const uint32_t state : states)
            for (unsigned round = 0; round < 8; ++round)
            {
                const uint32_t kind = round % kHandleKinds;
                const uint32_t slot = rng.below(kSlotCount);
                e.reset();
                buildTable();
                presetHandleTable();
                presetInterfaceMgr();
                w32(kData_Ptr_StateOwner_t104, kOwner);
                w32(kOwner + 0x4Cu, state);
                w32(kMgr + 4u, handleKind(kind, slot)); // CIntefaceMgr entry 0 is the word at +4
                const uint32_t object = objectOf(kind, slot);
                const bool bit3 = (round & 2u) != 0u;
                w32(object + 0x48u, (rng.next() & ~8u) | (bit3 ? 8u : 0u));
                const auto start = image();
                int32_t expected;
                if (state == 2u)
                    expected = 3;
                else if (static_cast<int32_t>(state) >= 3)
                    expected = state == 4u ? 0xD : 0xE;
                else if (state == 1u)
                    expected = bit3 ? 2 : 1;
                else
                    expected = 0xE;
                const int32_t result = Game_MapStateWord4CToCode_C03985();
                GA2T_CHECK(result == expected);
                GA2T_CHECK(image() == start);
            }
        // no singletons yet: only the value 1 creates them (table, then CIntefaceMgr) and asks the object of the zero handle (0)
        for (const uint32_t state : {1u, 2u, 7u})
            for (const uint32_t bit3 : {0u, 8u})
            {
                e.reset();
                w32(kData_Ptr_StateOwner_t104, kOwner);
                w32(kOwner + 0x4Cu, state);
                w32(0x48u, bit3 | 0x40u);
                const auto start = image();
                if (state == 1u)
                {
                    modelHandleTable();
                    modelInterfaceMgr();
                }
                const auto expected = image();
                restore(start);
                const int32_t result = Game_MapStateWord4CToCode_C03985();
                GA2T_CHECK(result == (state == 1u ? (bit3 != 0u ? 2 : 1) : (state == 2u ? 3 : 0xE)));
                GA2T_CHECK(image() == expected);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW104MapStateWord4C);
} // namespace tests
GA2_END_DISC_NS
