// Art-free tests of the wave t53 natives, part 2 (compiled once per disc): the index pick (C06829), the reference rotation
// (C01510), the ratio seek (C07309), the idx integer list (C01015) and the two eigou-1 slot functions (C02819, C02823).
// Expected values are worked out from the instruction listings (dossiers) and the documented effects of the callees.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t53.h"
#include "ga2/data_addr.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/abi.h"
#include "ga2/bits.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
    }

    namespace
    {
        constexpr uint32_t kPool = 0x900000u; // allocator pool, as in tests/w_call_m1_tests.cpp

        // The runtime-backed fixture of tests/w_call_m1_tests.cpp: a real memory map and scheduler context, and the default heap of the
        // disc reseeded with one free block at kPool + 0x200 by `seed`. body(ctx, seed) runs inside it.
        template <class F>
        int withAllocator(F body)
        {
            const int before = counters().failures;
            auto *oldRam = ::ga2::g_env.rdram;
            auto *oldCtx = ::ga2::g_env.ctx;
            auto *oldArena = ::ga2::g_arena;
            auto *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime rt;
            GA2T_CHECK(rt.memory().initialize());
            if (rt.memory().getRDRAM())
            {
                auto *ram = rt.memory().getRDRAM();
                R5900Context initial{};
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                auto *ctx = rt.eeScheduler().currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.ctx = ctx;
                    ::ga2::g_env.runtime = &rt;
                    ::ga2::g_arena = ram;
                    auto seed = [&]() {
                        ::ga2::abi::setScalarReg(ctx->r[29], 0x1fc0000u);
                        ::ga2::abi::setScalarReg(ctx->r[31], 0x12345678u);
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool;
                        for (uint32_t o = 0; o < 0x70u; o += 4u) ::ga2::store<uint32_t>(h + o, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC], UINT32_MAX);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 4u, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 8u, 0u);
                        ::ga2::store<uint32_t>(h + 0x20u, base + 0x200u);
                        ::ga2::store<uint32_t>(h + 0x24u, 0x1a0u);
                        ::ga2::store<uint32_t>(h + 0x28u, base + 0x210u);
                        ::ga2::store<uint32_t>(h + 0x2cu, 1u);
                        ::ga2::store<uint32_t>(h + 0x3cu, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x40u, 0x190u);
                        ::ga2::store<uint32_t>(h + 0x44u, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x48u, 1u);
                        ::ga2::store<uint32_t>(h + 0x5cu, 0xffffu);
                        ::ga2::store<uint32_t>(h + 0x60u, 0xffffu);
                        ::ga2::store<uint32_t>(base + 0x200u, 0u);
                        ::ga2::store<uint32_t>(base + 0x204u, 0u);
                        ::ga2::store<uint32_t>(base + 0x208u, 3u);
                        ::ga2::store<uint32_t>(base + 0x20cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x210u, 0u);
                        ::ga2::store<uint32_t>(base + 0x214u, 0u);
                        ::ga2::store<uint32_t>(base + 0x218u, 0u);
                        ::ga2::store<uint32_t>(base + 0x21cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x390u, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x398u, 1u);
                        ::ga2::store<uint32_t>(base + 0x39cu, 0u);
                    };
                    seed();
                    body(ctx, seed);
                }
            }
            ::ga2::g_env.rdram = oldRam;
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.runtime = oldRuntime;
            return counters().failures - before;
        }
    }


    // ------------------------------------------------------------------------------------------------ C06829
#if !GA2_DISC_IS(EIGOU_1)
    int runW53PickByIndex()
    {
        constexpr uint32_t kSelf = 0x00800000u, kVec = 0x00801000u, kTbl = 0x00810000u, kOut = 0x00803000u;
        const int before = counters().failures;
        auto setup = [&](uint32_t records, uint32_t endExtra) {
            installArena();
            beginCtx();
            const int32_t table[6] = {0, 1, 1, 1, 2, 2};
            for (uint32_t i = 0; i < 6; ++i)
                W32(kData_Table6_2e0260 + i * 4u, static_cast<uint32_t>(table[i]));
            // the random state: two draws are enough for any path
            W32(kData_RngState_7fd890, 0u);
            W32(kData_RngState_7fd890 + 8, 14u);
            W32(kData_RngState_7fd890 + 12, 6u);
            W32(kSelf + 8, kVec);
            W32(kSelf + 0xC, kVec + records * 0x18u + endExtra);
            for (uint32_t i = 0; i < records; ++i)
            {
                const uint32_t rec = kVec + i * 0x18u;
                W32(rec, 0xC0DE0000u + i);
                W32(rec + 0xC, kTbl + 0x100u * i);
                W32(rec + 0x10, kTbl + 0x100u * i + 0x20u); // one 0x20 byte record
                W8(kTbl + 0x100u * i + 0xF, 0x02);          // bit 1: picked at once
                W32(kTbl + 0x100u * i + 0x14, 0x100u + i);
            }
            W32(kOut, 0x5A5A5A5Au);
        };
        auto pick = [&](int64_t index) {
            return Game_PickWeightedRecordByIndex_C06829(gptr<void>(kSelf), index, 0u, gptr<uint32_t>(kOut), 0u).addr;
        };
        for (uint32_t idx = 0; idx < 3; ++idx)
        {
            setup(3, 0);
            GA2T_CHECK(pick(idx) == kTbl + 0x100u * idx);
            GA2T_CHECK(R32(kOut) == 0xC0DE0000u + idx);
            GA2T_CHECK(R32(kTbl + 0x100u * idx + 0x14) == 0x101u + idx);
            for (uint32_t o = 0; o < 3; ++o)
                if (o != idx)
                    GA2T_CHECK(R32(kTbl + 0x100u * o + 0x14) == 0x100u + o);
        }
        // out of range: 0 and nothing written (the index is a whole 64-bit register)
        const int64_t bad[] = {3, 4, -1, -3, 0x100000000ll, 0x100000001ll, 0x100000002ll, static_cast<int64_t>(0xFFFFFFFF00000001ull),
                               static_cast<int64_t>(0x8000000000000000ull), 0x7FFFFFFFFFFFFFFFll};
        for (int64_t b : bad)
        {
            setup(3, 0);
            GA2T_CHECK(pick(b) == 0u);
            GA2T_CHECK(R32(kOut) == 0x5A5A5A5Au);
            GA2T_CHECK(R32(kTbl + 0x14) == 0x100u && R32(kTbl + 0x114) == 0x101u && R32(kTbl + 0x214) == 0x102u);
        }
        // an empty vector
        setup(0, 0);
        GA2T_CHECK(pick(0) == 0u);
        // a size that is not a multiple of 0x18: end - begin = 0x40 gives (0x40 >> 3) * 0xAAAAAAAB = 0x555555558 -> 0x55555558 (a huge
        // positive count: index 0 is valid); end - begin = 0x20 gives 4 * 0xAAAAAAAB -> 0xAAAAAAAC (negative: no index)
        setup(2, 0x10u);
        GA2T_CHECK(pick(0) == kTbl);
        GA2T_CHECK(pick(1) == kTbl + 0x100u);
        setup(1, 0x8u);
        GA2T_CHECK(pick(0) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53PickByIndex);
#endif

    // ------------------------------------------------------------------------------------------------ C01510
    // The documented effect of Common_ReplaceReference_C00617: for an object whose word +8 is zero the value goes to +0x28 and the
    // word +0x18 of the value is incremented.
    int runW53RotateRefs()
    {
        constexpr uint32_t kSelf = 0x00800000u, kObj = 0x00840000u, kVal = 0x00860000u;
        const int before = counters().failures;
        const int32_t curs[] = {0, 1, 2, 3, 4, 7, -1, -2, -3, -4, -5, -6, 0x7FFFFFFF, INT32_MIN};
        const uint32_t masks[] = {0u, 1u, 2u, 4u, 8u, 0xFu, 0x6u, 0x10u, 0x80000000u, 0xFFFFFFF0u, 0xFFFFFFFFu, 0xAAAAAAAAu};
        const uint64_t flags[] = {0u, 1u, 2u, 0xFFFFFFFFFFFFFFFFull, 0x100000000ull, 0x8000000000000000ull};
        for (int32_t cur : curs)
            for (uint32_t mask : masks)
                for (uint64_t flag : flags)
                    for (int variant = 0; variant < 3; ++variant)
                    {
                        installArena();
                        beginCtx();
                        W32(kSelf + 0x70, mask);
                        W32(kSelf + 0x74, static_cast<uint32_t>(cur));
                        W32(kSelf + 0x48, 0x1234u);
                        W32(kSelf + 0x64, kVal);
                        W32(kSelf + 0x68, kVal + 0x100u);
                        W32(kVal + 0x18, 10u);
                        W32(kVal + 0x118, 20u);
                        bool present[4];
                        for (uint32_t k = 0; k < 4; ++k)
                        {
                            present[k] = variant == 0 || (variant == 1 && k != 1 && k != 3) || (variant == 2 && k == 2);
                            W32(kSelf + 0x54 + 4 * k, present[k] ? kObj + 0x100u * k : 0u);
                        }
                        // the model: step by +1 (flag set) or -1 (flag zero), C remainder by four, until the bit of the mask is set
                        int64_t idx = cur;
                        for (int tries = 0; tries < 4; ++tries)
                        {
                            const int32_t sum = static_cast<int32_t>(static_cast<uint32_t>(idx) + (flag != 0 ? 1u : 3u));
                            idx = sum % 4; // the original adds 3 instead of subtracting 1 and takes the C remainder of the sum
                            if (((mask >> (static_cast<uint32_t>(idx) & 31u)) & 1u) != 0)
                                break;
                        }
                        GA2T_CHECK(Game_RotateIndexAndReplaceRefs_C01510(gptr<void>(kSelf), flag) == 0);
                        GA2T_CHECK(R32(kSelf + 0x74) == static_cast<uint32_t>(idx));
                        uint32_t c0 = 10u, c1 = 20u;
                        for (uint32_t k = 0; k < 4; ++k)
                        {
                            if (!present[k])
                            {
                                GA2T_CHECK(R32(kObj + 0x100u * k + 0x28) == 0u); // untouched (the old reference of a touched object is 0: no pool release)
                                continue;
                            }
                            const bool isIdx = static_cast<int64_t>(k) == idx;
                            GA2T_CHECK(R32(kObj + 0x100u * k + 0x28) == (isIdx ? kVal + 0x100u : kVal));
                            (isIdx ? c1 : c0) += 1u;
                        }
                        GA2T_CHECK(R32(kVal + 0x18) == c0 && R32(kVal + 0x118) == c1);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53RotateRefs);

    // ------------------------------------------------------------------------------------------------ C07309
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    int runW53SeekByPercent()
    {
        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u,
                           kHolder = 0x00900000u, kEntry = 0x00910000u, kEntry2 = 0x00911000u;
        const int before = counters().failures;
        struct Case
        {
            int8_t b0, b1;
            int32_t v, d; // words +0x21c and +0x218
            bool seek;
        };
        // quotient = (100 * v) / d, a signed 32-bit division truncating toward zero; seek when the quotient is not below b1
        const Case cases[] = {
            {2, 42, 3, 7, true},          {2, 43, 3, 7, false},         {2, -42, -3, 7, true},        {2, -41, -3, 7, false},
            {2, 42, -3, -7, true},        {2, 43, -3, -7, false},       {2, -42, 3, -7, true},        {2, -41, 3, -7, false},
            {2, 0, 0, 5, true},           {2, 1, 0, 5, false},          {2, 4, 0x028F5C29, 1, true},  {2, 5, 0x028F5C29, 1, false},
            {2, -128, 0x20000000, -1, false}, // 100 * v = 0x80000000: the quotient by -1 is the dividend (a host divide would fault)
            {2, 127, 1000, 1, true},      {2, 100, 1000, 1, true},      {2, 127, 1, 0x7FFFFFFF, false}, {2, 0, 1, 0x7FFFFFFF, true},
            {2, 0, 0, 1, true},           {2, -1, 3, 0, true},          {2, 0, 3, 0, false},          {2, 1, -3, 0, true},
            {2, 2, -3, 0, false},
            {-1, 42, 3, 7, true},         {-1, 43, 3, 7, false},
        };
        for (const Case &c : cases)
        {
            installArena();
            beginCtx();
            W32(kSelf, kInner);
            W32(kInner + 4, 0x00700000u);
            W32(kInner + 8, kBlock);
            W8(kBlock + 2, static_cast<uint8_t>(c.b0));
            W8(kBlock + 3, static_cast<uint8_t>(c.b1));
            W32(kInner + 0x10, 0x77u);
            // the table words the seek reads: Common_GetTableWord(self, 0) is the word at block + 4
            W32(kBlock + 4, 0x1230u);
            W32(kData_GameHolder_t53, kHolder);
            W32(kHolder + 0x554, 1u);
            W32(kHolder + 0x178 + 4 * 2, kEntry);
            W32(kHolder + 0x178 + 4 * 1, kEntry);
            W32(kEntry + 0x3BC, 1u);
            W32(kEntry + 0x204, 1u);
            W32(kEntry + 0x21C, static_cast<uint32_t>(c.v));
            W32(kEntry + 0x218, static_cast<uint32_t>(c.d));
            GA2T_CHECK(Game_SeekStreamIfPercentAtLeastByte_C07309(gptr<void>(kSelf)) == 0u);
            if (c.seek)
                GA2T_CHECK(R32(kInner + 0x10) == 0u && R32(kInner + 8) == 0x00700000u + 0x1230u);
            else
                GA2T_CHECK(R32(kInner + 0x10) == 0x77u && R32(kInner + 8) == kBlock);
        }
        // the entry conditions (byte 0 = 2, byte 1 = 0, a ratio of 100 that always passes)
        auto base = [&]() {
            installArena();
            beginCtx();
            W32(kSelf, kInner);
            W32(kInner + 4, 0x00700000u);
            W32(kInner + 8, kBlock);
            W8(kBlock + 2, 2);
            W8(kBlock + 3, 0);
            W32(kInner + 0x10, 0x77u);
            W32(kBlock + 4, 0x1230u);
            W32(kData_GameHolder_t53, kHolder);
            W32(kHolder + 0x554, 1u);
            W32(kHolder + 0x178 + 4 * 2, kEntry);
            W32(kHolder + 0x178 + 4 * 1, kEntry2);
            for (uint32_t e : {kEntry, kEntry2})
            {
                W32(e + 0x3BC, 1u);
                W32(e + 0x204, 1u);
                W32(e + 0x21C, 1u);
                W32(e + 0x218, 1u);
            }
        };
        auto sought = [&]() {
            Game_SeekStreamIfPercentAtLeastByte_C07309(gptr<void>(kSelf));
            return R32(kInner + 0x10) == 0u;
        };
        base();
        GA2T_CHECK(sought());
        base(); W32(kHolder + 0x178 + 4 * 2, 0u);
        GA2T_CHECK(!sought());
        base(); W32(kEntry + 0x3BC, 0u);
        GA2T_CHECK(!sought());
        base(); W32(kEntry + 0x204, 0u);
        GA2T_CHECK(!sought());
        base(); W32(kEntry + 0x204, 0xFFFFFFFFu);
        GA2T_CHECK(!sought());
        // byte 0 negative: the entry is the table word of the holder word +0x554 (entry 2 has the failing words)
        base(); W8(kBlock + 2, 0xFF); W32(kHolder + 0x554, 1u); W32(kEntry2 + 0x204, 0u);
        GA2T_CHECK(!sought());
        base(); W8(kBlock + 2, 0xFF); W32(kHolder + 0x554, 1u);
        GA2T_CHECK(sought());
        base(); W8(kBlock + 2, 0xFF); W32(kHolder + 0x554, 2u); W32(kEntry + 0x204, 0u);
        GA2T_CHECK(!sought());
        base(); W8(kBlock + 2, 0xFF); W32(kHolder + 0x554, 0u);
        GA2T_CHECK(!sought());
        base(); W8(kBlock + 2, 0xFF); W32(kHolder + 0x554, 0xFFFFFFFEu);
        GA2T_CHECK(!sought());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53SeekByPercent);
#endif

    // ------------------------------------------------------------------------------------------------ C01015
    int runW53IdxNonNegativeInts()
    {
        constexpr uint32_t text = 0x00600000u, sections = 0x00610000u, keys = 0x00620000u, data = 0x00630000u, reader = 0x00640000u,
                           outCount = 0x00650000u, reent = 0x00500000u;
        return withAllocator([&](R5900Context *, auto &&seed) {
            // newlib's character class table for strtol (as in tests/w_t34_small_tests.cpp)
            uint8_t *table = mem(kData_CtypeTable - 1);
            table[0] = 0;
            for (int c = 0; c < 256; ++c)
            {
                uint8_t f = 0;
                if (c < 32 || c == 127) f = 0x20;
                if (c >= 9 && c <= 13) f = 0x28;
                if (c == ' ') f = 0x88;
                if ((c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126)) f = 0x10;
                if (c >= '0' && c <= '9') f = 0x04;
                if (c >= 'A' && c <= 'Z') f = (c <= 'F') ? 0x41 : 0x01;
                if (c >= 'a' && c <= 'z') f = (c <= 'f') ? 0x42 : 0x02;
                table[1 + c] = f;
            }
            ::ga2::store<uint32_t>(kData_ReentVar, reent);
            ::ga2::store<uint32_t>(kData_EmptyStringVar, kData_EmptyString);
            ::ga2::store<uint8_t>(kData_EmptyString, 0);

            // one section whose keys 0 .. n-1 carry the ids 0 .. n-1; the reader has the section selected (flags 3)
            auto build = [&](const std::vector<std::string> &values, uint32_t firstKey, uint32_t keyCount) {
                uint32_t at = text;
                for (size_t i = 0; i < values.size(); ++i)
                {
                    std::memcpy(mem(at), values[i].c_str(), values[i].size() + 1);
                    ::ga2::store<uint32_t>(keys + 20 * i + 0, 0);
                    ::ga2::store<int32_t>(keys + 20 * i + 4, static_cast<int32_t>(i));
                    ::ga2::store<uint32_t>(keys + 20 * i + 8, text + 0x1000);
                    ::ga2::store<uint32_t>(keys + 20 * i + 12, at);
                    ::ga2::store<int32_t>(keys + 20 * i + 16, static_cast<int32_t>(values[i].size()));
                    at += static_cast<uint32_t>(values[i].size()) + 1;
                }
                ::ga2::store<uint32_t>(sections + 0, 0);
                ::ga2::store<uint32_t>(sections + 4, text + 0x1000);
                ::ga2::store<uint32_t>(sections + 8, firstKey);
                ::ga2::store<int32_t>(data + 0, 1);
                ::ga2::store<uint32_t>(data + 4, text);
                ::ga2::store<uint32_t>(data + 8, sections);
                ::ga2::store<uint32_t>(data + 12, keys);
                ::ga2::store<uint32_t>(data + 16, 1);
                ::ga2::store<int32_t>(data + 20, static_cast<int32_t>(keyCount));
                ::ga2::store<uint32_t>(reader + 0, 0);
                ::ga2::store<uint32_t>(reader + 4, 3);
                ::ga2::store<uint32_t>(reader + 8, 0);
                ::ga2::store<uint32_t>(reader + 12, data);
            };
            // five keys: 7, -3 (dropped), 12, an empty value (the default 0 is kept), 0x1F; the result is the four kept values in order
            build({"7", "-3", "12", "", "0x1F"}, 0, 5);
            ::ga2::store<int32_t>(outCount, 0x5555);
            const gptr<int32_t> got = Game_ReadIdxNonNegativeInts_C01015(gptr<CIdxRead>(reader), gptr<int32_t>(outCount));
            GA2T_CHECK(got.addr != 0u && static_cast<int32_t>(::ga2::load<uint32_t>(outCount)) == 4);
            if (got.addr != 0u)
            {
                const int32_t expect[4] = {7, 12, 0, 31};
                for (uint32_t i = 0; i < 4; ++i)
                    GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(got.addr + 4 * i)) == expect[i]);
            }
            // a single key
            seed();
            build({"5"}, 0, 1);
            ::ga2::store<int32_t>(outCount, 0x5555);
            const gptr<int32_t> one = Game_ReadIdxNonNegativeInts_C01015(gptr<CIdxRead>(reader), gptr<int32_t>(outCount));
            GA2T_CHECK(one.addr != 0u && static_cast<int32_t>(::ga2::load<uint32_t>(outCount)) == 1);
            if (one.addr != 0u)
                GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(one.addr)) == 5);
            // nothing kept: every value is negative; the buffer is released, the count is stored as 0 and 0 is returned
            seed();
            build({"-1", "-20", "-0x5"}, 0, 3);
            ::ga2::store<int32_t>(outCount, 0x5555);
            GA2T_CHECK(Game_ReadIdxNonNegativeInts_C01015(gptr<CIdxRead>(reader), gptr<int32_t>(outCount)).addr == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(outCount) == 0u);
            // a key count that is not positive is stored as it is (end - first = 3 - 5)
            build({"1"}, 5, 3);
            ::ga2::store<int32_t>(outCount, 0x5555);
            GA2T_CHECK(Game_ReadIdxNonNegativeInts_C01015(gptr<CIdxRead>(reader), gptr<int32_t>(outCount)).addr == 0u);
            GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(outCount)) == -2);
            // no section selected: count 0
            ::ga2::store<uint32_t>(reader + 4, 1);
            ::ga2::store<int32_t>(outCount, 0x5555);
            GA2T_CHECK(Game_ReadIdxNonNegativeInts_C01015(gptr<CIdxRead>(reader), gptr<int32_t>(outCount)).addr == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(outCount) == 0u);
        });
    }
    GA2T_REGISTER(runW53IdxNonNegativeInts);

#if GA2_DISC_IS(EIGOU_1)
    namespace
    {
        constexpr uint32_t kSelfE = 0x00800000u, kInnerE = 0x00801000u, kBlockE = 0x00802000u, kHolderE = 0x00900000u;
        constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kSlotC = 0x00912000u;

        // self -> inner -> block: the bytes 0 and 1 (Common_GetIndexedByte2B) and the table words 0 and 1 at block + 4 / + 8
        void seedStream(int8_t b0, int8_t b1)
        {
            W32(kSelfE, kInnerE);
            W32(kInnerE + 4, 0x00700000u);
            W32(kInnerE + 8, kBlockE);
            W8(kBlockE + 2, static_cast<uint8_t>(b0));
            W8(kBlockE + 3, static_cast<uint8_t>(b1));
            W32(kBlockE + 4, 0x0u);
            W32(kBlockE + 8, 0x2340u);
            W32(kInnerE + 0x10, 0x77u);
            W32(kData_GameHolder_t53, kHolderE);
        }
        void slotEntry(uint32_t addr)
        {
            W32(addr + 0x3EC, 1u);
            W32(addr + 0x208, 1u);
        }
    }

    // ------------------------------------------------------------------------------------------------ C02819
    int runW53RelinkSlot()
    {
        const int before = counters().failures;
        // slot table at holder + 0x178: slot 2 = A, slot 3 = B, slot 4 = C (the holder's current entry: word +0x5fc = 4)
        auto base = [&]() {
            installArena();
            beginCtx();
            seedStream(2, 3);
            W32(kHolderE + 0x5FC, 4u);
            W32(kHolderE + 0x178 + 4 * 2, kSlotA);
            W32(kHolderE + 0x178 + 4 * 3, kSlotB);
            W32(kHolderE + 0x178 + 4 * 4, kSlotC);
            for (uint32_t a : {kSlotA, kSlotB, kSlotC})
            {
                slotEntry(a);
                W32(a + 0x398, 0x77u);
                W32(a + 0x35C, 0x66u);
                W32(a + 0x240, 0x55u);
                W32(a + 0x168, 5u);
            }
        };
        // Game_SetSelectionLink_C02147(A, 2, B, 1, 1) sets +0x240 = 0, +0x35C = 2 (the flag), +0x360 = B (+0x168 differs from the
        // holder's +0x5fc) and, with propagate set and a flag other than 3, +0x368 = A
        auto linked = [&](uint32_t a, uint32_t b) {
            return R32(a + 0x398) == 0u && R32(a + 0x35C) == 2u && R32(a + 0x240) == 0u && R32(a + 0x360) == b && R32(a + 0x368) == a;
        };
        auto untouched = [&](uint32_t a) { return R32(a + 0x398) == 0x77u && R32(a + 0x35C) == 0x66u && R32(a + 0x240) == 0x55u; };
        auto run = [&]() { return Game_RelinkSlotToSelected_C02819(gptr<void>(kSelfE)); };
        base();
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB) && untouched(kSlotB) && untouched(kSlotC));
        // byte 1 zero is a valid slot index, slot 0 here
        base(); seedStream(2, 0); W32(kHolderE + 0x178, kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // byte 1 negative: nothing
        base(); seedStream(2, -1);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        // slot A missing / its words
        base(); W32(kHolderE + 0x178 + 4 * 2, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotB) && untouched(kSlotC));
        base(); W32(kSlotA + 0x3EC, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotA + 0x208, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotA + 0x208, 0xFFFFFFFFu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotA + 0x208, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // the holder's entry (Game_GetEntryWord340: the table word of +0x5fc when its words +0x3ec and +0xd74 are set, its word +0x360)
        // is A: nothing; another one or none: the link is made
        base(); W32(kSlotC + 0xD74, 1u); W32(kSlotC + 0x360, kSlotA);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotC + 0xD74, 0u); W32(kSlotC + 0x360, kSlotA);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        base(); W32(kSlotC + 0xD74, 1u); W32(kSlotC + 0x360, kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // A already links B: nothing
        base(); W32(kSlotA + 0x360, kSlotB);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        // slot B missing: A's word +0x360 is 0 = B, nothing; with a non-zero word the link is made to 0
        base(); W32(kHolderE + 0x178 + 4 * 3, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kHolderE + 0x178 + 4 * 3, 0u); W32(kSlotA + 0x360, 0x1111u);
        GA2T_CHECK(run() == 0u && linked(kSlotA, 0u));
        // byte 0 negative: the slot of the holder word +0x5fc (4: slot C is A here), when that is positive
        base(); seedStream(-1, 3);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x398) == 0u && R32(kSlotC + 0x35C) == 2u && R32(kSlotC + 0x360) == kSlotB && untouched(kSlotA));
        base(); seedStream(-1, 3); W32(kHolderE + 0x5FC, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotC));
        base(); seedStream(-1, 3); W32(kHolderE + 0x5FC, 0xFFFFFFFDu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotC));
        base(); seedStream(-1, 3); W32(kHolderE + 0x5FC, 3u); W32(kHolderE + 0x178 + 4 * 3, kSlotA);
        // slot A = table[3] = kSlotA, B = table[3] = kSlotA: A already links nothing (+0x360 = 0 != B): link A to itself
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x398) == 0u && R32(kSlotA + 0x35C) == 2u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53RelinkSlot);

    // ------------------------------------------------------------------------------------------------ C02823
    int runW53SeekIfPointHits()
    {
        constexpr uint32_t kGrid = 0x00920000u, kColumns = 0x00921000u, kCells = 0x00922000u, kHead = 0x00923000u,
                           kNode = 0x00924000u, kTri = 0x00925000u;
        const int before = counters().failures;
        // The grid of the holder (word +0x5c0): 1 x 1 cells, the columns table at +0x1c; the cell list holds one triangle whose
        // payload word +0xc is the cell value 0x1234. The vertices are 16 bytes apart (x at +0, y at +8).
        auto base = [&](float x0, float y0, float x1, float y1, float x2, float y2, float ax, float ay, uint32_t wanted) {
            installArena();
            beginCtx();
            seedStream(2, 0);
            W32(kHolderE + 0x178 + 4 * 2, kSlotA);
            W32(kHolderE + 0x5C0, kGrid);
            slotEntry(kSlotA);
            WF(kSlotA + 0x190, ax);
            WF(kSlotA + 0x198, ay);
            W32(kBlockE + 4, wanted); // Unknown_C00503(self, 0)
            W32(kGrid + 4, 1u);
            W32(kGrid + 8, 1u);
            W32(kGrid + 0x1C, kColumns);
            W32(kColumns, kCells);
            W32(kCells + 4, kHead);
            W32(kHead, kNode);
            W32(kNode, kHead);
            W32(kNode + 8, kTri);
            W32(kTri + 0xC, 0x1234u);
            WF(kTri + 0x0, x0); WF(kTri + 0x8, y0);
            WF(kTri + 0x10, x1); WF(kTri + 0x18, y1);
            WF(kTri + 0x20, x2); WF(kTri + 0x28, y2);
        };
        auto run = [&]() {
            Game_SeekStreamIfPointHitsCell_C02823(gptr<void>(kSelfE));
            return R32(kInnerE + 0x10) == 0u && R32(kInnerE + 8) == 0x00700000u + 0x2340u;
        };
        auto idle = [&]() { return R32(kInnerE + 0x10) == 0x77u && R32(kInnerE + 8) == kBlockE; };
        const float k = ::ga2::floatFromBits(0x3A83126Eu);
        (void)k;
        // the triangle (0,0) (2,0) (0,7) holds the point (1, 3) but not (3, 1): the x and y words are scaled and not exchanged
        base(0, 0, 2, 0, 0, 7, 1000.0f, 3000.0f, 0x1234u);
        GA2T_CHECK(run());
        base(0, 0, 2, 0, 0, 7, 1000.0f, 3000.0f, 0x1235u);
        GA2T_CHECK(!run() && idle());
        base(0, 0, 2, 0, 0, 7, 3000.0f, 1000.0f, 0x1234u);
        GA2T_CHECK(!run() && idle());
        // a miss gives the cell value 0, which equals a wanted word 0
        base(0, 0, 2, 0, 0, 7, 3000.0f, 1000.0f, 0u);
        GA2T_CHECK(run());
        // the scale is the float 0x3A83126E (just below 0.001): 8000 gives 7.9999992 (cell 0), the float 0.001 would give 8.0 (cell 1,
        // outside the 1 x 1 grid)
        base(0, 0, 20, 0, 0, 20, 8000.0f, 1000.0f, 0x1234u);
        GA2T_CHECK(run());
        // 9000 gives 8.9999991 (cell 1: outside the grid, the cell value 0); a wanted word 0 then matches
        base(0, 0, 20, 0, 0, 20, 9000.0f, 1000.0f, 0x1234u);
        GA2T_CHECK(!run() && idle());
        base(0, 0, 20, 0, 0, 20, 9000.0f, 1000.0f, 0u);
        GA2T_CHECK(run());
        // the slot conditions
        base(0, 0, 20, 0, 0, 20, 1000.0f, 1000.0f, 0x1234u); W32(kHolderE + 0x178 + 4 * 2, 0u);
        GA2T_CHECK(!run() && idle());
        base(0, 0, 20, 0, 0, 20, 1000.0f, 1000.0f, 0x1234u); W32(kSlotA + 0x3EC, 0u);
        GA2T_CHECK(!run() && idle());
        base(0, 0, 20, 0, 0, 20, 1000.0f, 1000.0f, 0x1234u); W32(kSlotA + 0x208, 0u);
        GA2T_CHECK(!run() && idle());
        base(0, 0, 20, 0, 0, 20, 1000.0f, 1000.0f, 0x1234u); W32(kSlotA + 0x208, 0x80000000u);
        GA2T_CHECK(!run() && idle());
        // byte 0 negative: the slot of the holder word +0x5fc
        base(0, 0, 20, 0, 0, 20, 1000.0f, 1000.0f, 0x1234u); seedStream(-1, 0); W32(kBlockE + 4, 0x1234u); W32(kHolderE + 0x5FC, 6u);
        W32(kHolderE + 0x178 + 4 * 6, kSlotB); slotEntry(kSlotB); WF(kSlotB + 0x190, 2000.0f); WF(kSlotB + 0x198, 2000.0f);
        GA2T_CHECK(run());
        base(0, 0, 20, 0, 0, 20, 1000.0f, 1000.0f, 0x1234u); seedStream(-1, 0); W32(kBlockE + 4, 0x1234u); W32(kHolderE + 0x5FC, 0u);
        GA2T_CHECK(!run() && idle());
        base(0, 0, 20, 0, 0, 20, 1000.0f, 1000.0f, 0x1234u); seedStream(-1, 0); W32(kBlockE + 4, 0x1234u); W32(kHolderE + 0x5FC, 0xFFFFFFFFu);
        GA2T_CHECK(!run() && idle());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53SeekIfPointHits);
#endif
} // namespace tests
GA2_END_DISC_NS
