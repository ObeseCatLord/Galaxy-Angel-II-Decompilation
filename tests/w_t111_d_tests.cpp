// t111 art-free tests, group d (compiled once per disc): C00950 (reset of the record tables and global words). The callback
// is a stub of w_t111_stub.h; each case runs as a guest entry through the call-in thunk and as a C++ call. The per-disc
// addresses are rebuilt here from the lui / offset pairs of each listing and compared with the generated header.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        // lui 0x2C / 0x2E (the base object and its neighbours) and lui 0x7F / 0x51 (the later words) with each listing's offsets
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLo = 0x2C0000u, kHi = 0x7F0000u;
        constexpr int32_t oBase = -0x3360, oClearA = -0x3544, oClearB = -0x3550, oSet31 = -0x3578, oSet7 = -0x357C, oMinusA = -0x3564;
        constexpr int32_t oOne = -0x52B8, oNine = -0x52BC, oMinusB = -0x3568, oZero = -0x52B4, oLast = -0x56C0;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLo = 0x2E0000u, kHi = 0x510000u;
        constexpr int32_t oBase = -0x6E60, oClearA = -0x7044, oClearB = -0x7050, oSet31 = -0x7078, oSet7 = -0x707C, oMinusA = -0x7064;
        constexpr int32_t oOne = -0x7774, oNine = -0x7778, oMinusB = -0x7068, oZero = -0x7770, oLast = -0x7B80;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLo = 0x2C0000u, kHi = 0x7F0000u;
        constexpr int32_t oBase = -0x1860, oClearA = -0x1A44, oClearB = -0x1A50, oSet31 = -0x1A78, oSet7 = -0x1A7C, oMinusA = -0x1A64;
        constexpr int32_t oOne = -0x3638, oNine = -0x363C, oMinusB = -0x1A68, oZero = -0x3634, oLast = -0x3A40;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLo = 0x2E0000u, kHi = 0x510000u;
        constexpr int32_t oBase = 0x7220, oClearA = 0x703C, oClearB = 0x7030, oSet31 = 0x7008, oSet7 = 0x7004, oMinusA = 0x701C;
        constexpr int32_t oOne = 0x710C, oNine = 0x7108, oMinusB = 0x7018, oZero = 0x7110, oLast = 0x6D00;
#else
        constexpr uint32_t kLo = 0x2E0000u, kHi = 0x510000u;
        constexpr int32_t oBase = -0x5DB8, oClearA = -0x5FC4, oClearB = -0x5FD0, oSet31 = -0x5FF8, oSet7 = -0x5FFC, oMinusA = -0x5FE4;
        constexpr int32_t oOne = -0x62F4, oNine = -0x62F8, oMinusB = -0x5FE8, oZero = -0x62F0, oLast = -0x6700;
#endif
        constexpr uint32_t kBase = kLo + oBase, kClearA = kLo + oClearA, kClearB = kLo + oClearB, kSet31 = kLo + oSet31, kSet7 = kLo + oSet7;
        constexpr uint32_t kMinusA = kLo + oMinusA, kMinusB = kLo + oMinusB, kOne = kHi + oOne, kNine = kHi + oNine, kZero = kHi + oZero;
        constexpr uint32_t kLast = kHi + oLast;
        constexpr uint32_t kRecords = 0x00c00000u, kEntries = 0x00c10000u;

        void shrinkAtSecondCall(unsigned, size_t index)
        {
            if (index == 1u)
                put32(kBase + 0x1dcu, 3u); // the record count is read again after each step
        }
        void swapRecordsAtFirstCall(unsigned, size_t index)
        {
            if (index == 0u)
                put32(kBase + 0x200u, kRecords + 0x1000u); // the table pointer is read again for each record
        }
    }

    int runW111ResetRecordTables()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_Obj_C00950_Base_t111 == kBase && kData_Word_C00950_ClearA_t111 == kClearA && kData_Word_C00950_ClearB_t111 == kClearB);
        GA2T_CHECK(kData_Word_C00950_Set31_t111 == kSet31 && kData_Word_C00950_Set7_t111 == kSet7);
        GA2T_CHECK(kData_Word_C00950_MinusOneA_t111 == kMinusA && kData_Word_C00950_MinusOneB_t111 == kMinusB);
        GA2T_CHECK(kData_Word_C00950_One_t111 == kOne && kData_Word_C00950_Nine_t111 == kNine && kData_Word_C00950_Zero7e_t111 == kZero);
        GA2T_CHECK(kData_Word_C00950_ClearLast_t111 == kLast);
        Env57 env;
        for (const bool guest : {true, false})
        {
            // scenario: 0 five records, callback; 1 no callback; 2 count 0; 3 negative count; 4 the callback shrinks the count;
            // 5 the callback moves the table pointer; 6 no entries in the second table; 7 negative second count
            for (unsigned scenario = 0; scenario < 8u; ++scenario)
            {
                env.reseed();
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                // every word the function writes starts as junk, and the records / entries too
                for (uint32_t addr : {kClearA, kClearB, kSet31, kSet7, kMinusA, kMinusB, kOne, kNine, kZero, kLast})
                    put32(addr, 0xdeadbeefu);
                std::memset(mem(kRecords), 0xcc, 0x2000);
                std::memset(mem(kEntries), 0xcc, 0x400);
                const uint32_t count = scenario == 2u ? 0u : (scenario == 3u ? 0xfffffffeu : (scenario == 4u ? 6u : 5u));
                put32(kBase + 0x1dcu, count);
                put32(kBase + 0x200u, kRecords);
                put32(kBase + 0x1f8u, scenario == 1u ? 0u : kStubAddr[0]);
                put32(kBase + 0x1fcu, 0x80001234u);
                const uint32_t count2 = scenario == 6u ? 0u : (scenario == 7u ? 0x80000000u : 4u);
                put32(kBase + 0x1f0u, count2);
                put32(kBase + 0x1f4u, kEntries);
                if (scenario == 4u)
                    hook() = &shrinkAtSecondCall;
                if (scenario == 5u)
                    hook() = &swapRecordsAtFirstCall;
                if (guest)
                {
                    ctx.pc = kAddr_Common_ResetRecordTables_C00950;
                    ::ga2::abi::callin<&Common_ResetRecordTables_C00950, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Common_ResetRecordTables_C00950();
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                GA2T_CHECK(get32(kClearA) == 0u && get32(kClearB) == 0u && get32(kLast) == 0u && get32(kZero) == 0u);
                GA2T_CHECK(get32(kSet31) == 0x31u && get32(kSet7) == 7u && get32(kMinusA) == 0xffffffffu && get32(kMinusB) == 0xffffffffu);
                GA2T_CHECK(get32(kOne) == 1u && get32(kNine) == 9u);
                // the records visited: none for a count of 0 or a negative count (blez guards the loop)
                unsigned records = count == 0u || static_cast<int32_t>(count) < 0 ? 0u : count;
                if (scenario == 4u)
                    records = 3u; // 0, 1 (the call that shrinks the count), then the loop ends after index 2
                for (unsigned i = 0; i < 8u; ++i)
                {
                    const uint32_t record = (scenario == 5u && i >= 1u ? kRecords + 0x1000u : kRecords) + 0x30u * i;
                    if (i < records)
                    {
                        GA2T_CHECK(get32(record + 0x24u) == 0xffffffffu && get32(record + 0x28u) == 0u && get32(record + 0x2cu) == 0u);
                        GA2T_CHECK(get32(record + 0x20u) == 0xccccccccu && get32(record + 0x1cu) == 0xccccccccu);
                    }
                    else if (scenario != 5u)
                    {
                        GA2T_CHECK(get32(record + 0x24u) == 0xccccccccu && get32(record + 0x28u) == 0xccccccccu);
                    }
                }
                const auto &r = recs();
                const unsigned calls = scenario == 1u ? 0u : records;
                GA2T_CHECK(r.size() == calls);
                for (unsigned i = 0; i < r.size() && i < calls; ++i)
                {
                    GA2T_CHECK(r[i].a0 == 0u && r[i].a1 == i && r[i].a2 == sx(0x80001234u) && r[i].sp < kStack57 - 0x40u);
                }
                if (calls != 0u)
                {
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(get64(kStack57 - 0x40u + 8u * i) == kJunk + 16u + i);
                    GA2T_CHECK(get64(kStack57 - 0x40u + 0x30u) == kReturn);
                }
                // the second table: +0x20 of each 0x24-byte entry cleared, nothing else
                const unsigned entries = count2 == 0u || static_cast<int32_t>(count2) < 0 ? 0u : count2;
                for (unsigned i = 0; i < 6u; ++i)
                {
                    const uint32_t entry = kEntries + 0x24u * i;
                    GA2T_CHECK(get32(entry + 0x20u) == (i < entries ? 0u : 0xccccccccu));
                    GA2T_CHECK(get32(entry + 0x1cu) == 0xccccccccu);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111ResetRecordTables);
}
GA2_END_DISC_NS
