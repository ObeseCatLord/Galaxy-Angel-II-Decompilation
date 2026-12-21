// t149: art-free tests of the static delegate thunks C06266, C06268, C06519, C06520, C06557 and the virtual call C01227
// (src/game/w_t149_delegates.cpp), the script string skip C02857 and the slot word copies C02922 / C02923
// (src/game/w_t149_game.cpp), the lowest-set-bit search C05713 and the KeepBase constructor C00865 (src/common/w_t149_common.cpp) and
// iReleaseTimerAlarm C06028 (src/sdk/w_t149_sce.cpp). The indirect callees are stubs in the test function table. Expected values are
// worked out from the instruction listings (per-disc addresses from their lui / addiu pairs), not from the sources under test.
// g_env.ctx is restored on every path (CtxScope / CtxGuard).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t149.h"
#include "w_t127_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        constexpr uint32_t L(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
        constexpr uint64_t kResult = 0x8877665544332211ull;

        // restores the context and arena pointers of the caller (a leftover context makes later suites' natives spin)
        struct CtxGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { return get32(a); }
        void W32(uint32_t a, uint32_t v) { put32(a, v); }
        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // ---------------------------------------------------------------- the static delegates
        struct DelegateCase
        {
            int16_t adjust, index, tableOffset, entryAdjust;
        };
        constexpr uint32_t kObject = 0x00930100u, kTable = 0x00940000u;

        template <auto Fn>
        void delegateCase(bool guest, uint32_t entry, uint32_t record, uint32_t fallback, const DelegateCase &c)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            Bind fixed(env.scope.runtime, fallback, &stubHandler<2>);
            GA2T_CHECK(fixed.registered);
            put16(record, static_cast<uint16_t>(c.adjust));
            put16(record + 2u, static_cast<uint16_t>(c.index));
            put16(record + 4u, static_cast<uint16_t>(c.tableOffset));
            // index >= 0: the table word at object + tableOffset, its entry index - 1 (function upper word, halfword adjustment low)
            put32(kObject + static_cast<uint32_t>(static_cast<int32_t>(c.tableOffset)), kTable);
            if (c.index >= 0)
            {
                const uint32_t e = kTable + 8u * static_cast<uint32_t>(c.index) - 8u;
                put16(e, static_cast<uint16_t>(c.entryAdjust));
                put32(e + 4u, stubAddress(0));
            }
            stubs().results[0] = {kResult};
            stubs().results[2] = {kResult ^ 0xffull};
            const uint64_t a0 = 0x1111222233334444ull, a1 = 0x5555666677778888ull, a2 = 0x99990000aaaabbbbull, a3 = 0xccccddddeeeeffffull;
            const uint64_t got = invoke<Fn>(env, guest, entry, a0, a1, a2, a3, gptr<void>(kObject));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (seen.size() == 1u)
            {
                const int32_t offset = c.index < 0 ? c.adjust : c.adjust + c.entryAdjust;
                GA2T_CHECK(seen[0].stub == (c.index < 0 ? 2u : 0u));
                GA2T_CHECK(seen[0].a0 == sx(kObject + static_cast<uint32_t>(offset)));
                GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x10u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == kReturn);
            }
            GA2T_CHECK(got == (c.index < 0 ? kResult ^ 0xffull : kResult));
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

        template <auto Fn>
        int delegateCases(const char *name, uint32_t entry, uint32_t record, uint32_t fallback)
        {
            const int before = counters().failures;
            const int checks0 = counters().checks;
            const DelegateCase cases[] = {{0x30, -1, 0x10, 0}, {-0x20, -1, -0x40, 0}, {0x20, 1, 0x10, 0x40}, {-0x10, 3, -0x40, -0x30},
                                          {0, 2, 0x10, 0}, {0x7ff0, 1, -0x40, -0x7000}, {-0x8000, -0x8000, 0x20, 0}, {0x10, 0x7ff, 0x30, -0x10}};
            for (bool guest : {true, false})
                for (const DelegateCase &c : cases)
                    delegateCase<Fn>(guest, entry, record, fallback, c);
            return report(name, before, checks0);
        }

        // (record address, fixed function address) per disc from the listings' lui / addiu pairs
        struct Addrs
        {
            uint32_t record, fallback;
        };
        constexpr Addrs pick(Addrs zettai, Addrs mugen1, Addrs mugen2, Addrs eigou1, Addrs eigou2)
        {
#if GA2_DISC_IS(ZETTAI)
            (void)mugen1; (void)mugen2; (void)eigou1; (void)eigou2;
            return zettai;
#elif GA2_DISC_IS(MUGEN_1)
            (void)zettai; (void)mugen2; (void)eigou1; (void)eigou2;
            return mugen1;
#elif GA2_DISC_IS(MUGEN_2)
            (void)zettai; (void)mugen1; (void)eigou1; (void)eigou2;
            return mugen2;
#elif GA2_DISC_IS(EIGOU_1)
            (void)zettai; (void)mugen1; (void)mugen2; (void)eigou2;
            return eigou1;
#else
            (void)zettai; (void)mugen1; (void)mugen2; (void)eigou1;
            return eigou2;
#endif
        }
    }

    int runW149DelegateC06266()
    {
        constexpr Addrs a = pick({L(0x2e, -0x2658), L(0x14, 0x7140)}, {L(0x30, -0x5ba8), L(0x15, -0x6088)},
                                 {L(0x2e, -0xaa8), L(0x14, 0x79e8)}, {L(0x31, -0x7830), L(0x15, -0x4be0)},
                                 {L(0x30, -0x48b0), L(0x15, -0x54c0)});
        GA2T_CHECK(kData_Rec_C06266_t149 == a.record);
        return delegateCases<&Game_CallStaticDelegate_C06266>(__func__, kAddr_Game_CallStaticDelegate_C06266, a.record, a.fallback);
    }
    GA2T_REGISTER(runW149DelegateC06266);

    int runW149DelegateC06268()
    {
        constexpr Addrs a = pick({L(0x2e, -0x2648), L(0x14, 0x4cb8)}, {L(0x30, -0x5b98), L(0x14, 0x79a8)},
                                 {L(0x2e, -0xa98), L(0x14, 0x55d8)}, {L(0x31, -0x7820), L(0x15, -0x77b0)},
                                 {L(0x30, -0x48a0), L(0x15, -0x7b18)});
        GA2T_CHECK(kData_Rec_C06268_t149 == a.record);
        return delegateCases<&Game_CallStaticDelegate_C06268>(__func__, kAddr_Game_CallStaticDelegate_C06268, a.record, a.fallback);
    }
    GA2T_REGISTER(runW149DelegateC06268);

    int runW149DelegateC06557()
    {
        constexpr Addrs a = pick({L(0x2e, 0x4cd0), L(0x1d, 0x3b70)}, {L(0x30, 0x23a0), L(0x1f, -0x4260)},
                                 {L(0x2e, 0x6970), L(0x1d, 0x5610)}, {L(0x31, 0xb18), L(0x1f, 0x5d90)},
                                 {L(0x30, 0x37d0), L(0x1f, -0x3680)});
        GA2T_CHECK(kData_Rec_C06557_t149 == a.record);
        return delegateCases<&Game_CallStaticDelegate_C06557>(__func__, kAddr_Game_CallStaticDelegate_C06557, a.record, a.fallback);
    }
    GA2T_REGISTER(runW149DelegateC06557);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW149DelegateC06519()
    {
        constexpr Addrs a = pick({0, 0}, {L(0x30, 0x19a8), L(0x1e, 0x1e28)}, {0, 0}, {L(0x31, 0x18), L(0x1f, -0x4298)},
                                 {L(0x30, 0x2dd8), L(0x1e, 0x2a08)});
        GA2T_CHECK(kData_Rec_C06519_t149 == a.record);
        return delegateCases<&Game_CallStaticDelegate_C06519>(__func__, kAddr_Game_CallStaticDelegate_C06519, a.record, a.fallback);
    }
    GA2T_REGISTER(runW149DelegateC06519);

    int runW149DelegateC06520()
    {
        constexpr Addrs a = pick({0, 0}, {L(0x30, 0x19b0), L(0x1e, 0x1e78)}, {0, 0}, {L(0x31, 0x20), L(0x1f, -0x4248)},
                                 {L(0x30, 0x2de0), L(0x1e, 0x2a58)});
        GA2T_CHECK(kData_Rec_C06520_t149 == a.record);
        return delegateCases<&Game_CallStaticDelegate_C06520>(__func__, kAddr_Game_CallStaticDelegate_C06520, a.record, a.fallback);
    }
    GA2T_REGISTER(runW149DelegateC06520);
#endif

#if GA2_DISC_IS(EIGOU_1)
    // ---------------------------------------------------------------------------------------------------------- C01227
    namespace
    {
        constexpr uint32_t kSelf = 0x00920000u, kChild = 0x00921000u, kVt = 0x00922000u;

        void childCase(bool guest, int32_t selected, uint32_t childIndex, int16_t adjust)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            put32(kSelf + 0x14u, static_cast<uint32_t>(selected));
            if (selected >= 0)
            {
                put32(kSelf + 8u + 4u * static_cast<uint32_t>(selected), childIndex);
                const uint32_t child = kSelf + 0x30u + 4u * childIndex;
                put32(child, kChild + 0x40u * childIndex);
                put32(kChild + 0x40u * childIndex + 0x10u, kVt + 0x40u * childIndex);
                put16(kVt + 0x40u * childIndex + 0x18u, static_cast<uint16_t>(adjust));
                put32(kVt + 0x40u * childIndex + 0x1cu, stubAddress(1));
            }
            stubs().results[1] = {kResult};
            const uint64_t got = invoke<&Game_CallSelectedChildVirtual_C01227>(env, guest, kAddr_Game_CallSelectedChildVirtual_C01227,
                                                                                gptr<void>(kSelf));
            const auto &seen = stubs().seen;
            if (selected < 0)
            {
                GA2T_CHECK(seen.empty());
                GA2T_CHECK(got == 0u);
            }
            else
            {
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    // child object = the word at self + 0x30 + 4 * childIndex (here the object address stored there)
                    const uint32_t child = kChild + 0x40u * childIndex;
                    GA2T_CHECK(seen[0].stub == 1u);
                    GA2T_CHECK(seen[0].a0 == sx(child + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x10u - kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == kReturn);
                }
                GA2T_CHECK(got == kResult);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            }
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW149ChildVirtualC01227()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (bool guest : {true, false})
        {
            for (int32_t selected : {0, 1, 5, 9})
                for (uint32_t childIndex : {0u, 3u, 7u})
                    for (int16_t adjust : {int16_t{0}, int16_t{0x10}, int16_t{-0x20}, int16_t{0x7ff0}, int16_t{-0x8000}})
                        childCase(guest, selected, childIndex, adjust);
            for (int32_t selected : {-1, -5, static_cast<int32_t>(0x80000000u)})
                childCase(guest, selected, 0u, 0);
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW149ChildVirtualC01227);
#endif

    // ---------------------------------------------------------------------------------------------------------- C02857
    int runW149SkipScriptStringC02857()
    {
        CtxGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kTbl = 0x00802000u, kText = 0x00803000u;
        for (uint32_t length : {0u, 1u, 7u, 300u})
            for (uint32_t offset : {0u, 4u, 0x20u})
            {
                installArena();
                beginCtx();
                W32(kSelf, kInner);
                W32(kInner + 4u, kText);         // Common_GetWord4OfWord0: the base of the string area
                W32(kInner + 8u, kTbl);          // Common_GetTableWord(self, 0): the word at table + 4
                W32(kTbl + 4u, offset);
                for (uint32_t i = 0; i < length; ++i)
                    *mem(kText + offset + i) = static_cast<uint8_t>(0x41 + i % 26u);
                *mem(kText + offset + length) = 0u;
                *mem(kText + offset + length + 1u) = 0x55u; // not part of the string
                std::vector<uint8_t> before0(mem(0), mem(0) + 0x00810000u);
                GA2T_CHECK(Game_SkipScriptString_C02857(gptr<void>(kSelf)) == 0u);
                // nothing is written (the original's start / end pointers go to its dead frame only)
                GA2T_CHECK(std::memcmp(before0.data(), mem(0), before0.size()) == 0);
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW149SkipScriptStringC02857);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ---------------------------------------------------------------------------------------------------- C02922 / C02923
    namespace
    {
        constexpr uint32_t kSlf = 0x00800000u, kInr = 0x00801000u, kBlk = 0x00802000u, kHold = 0x00900000u;
        constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kSlotC = 0x00912000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdxWord = 0x5FC; // listing: lw $v0, 0x5FC($v1)
        constexpr uint32_t kFrom0 = 0x200, kTo0 = 0x208, kFrom1 = 0x218, kTo1 = 0x21C;
#else
        constexpr uint32_t kIdxWord = 0x554;
        constexpr uint32_t kFrom0 = 0x200, kTo0 = 0x204, kFrom1 = 0x20C, kTo1 = 0x210;
#endif
#if GA2_DISC_IS(MUGEN_1)
        static_assert(kData_GameHolder_t149 == L(0x2f, -0x7044));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_GameHolder_t149 == L(0x2f, 0x7070));
#else
        static_assert(kData_GameHolder_t149 == L(0x2f, -0x5f94));
#endif
        constexpr uint32_t kTableBase = 0x178; // the slot table of the holder (Game_GetTableWord178 / 174 on eigou-1: +0x178)

        void seed(int8_t b0, int32_t holderIdx)
        {
            installArena();
            beginCtx();
            W32(kSlf, kInr);
            W32(kInr + 8u, kBlk);
            *mem(kBlk + 2u) = static_cast<uint8_t>(b0);
            W32(kData_GameHolder_t149, kHold);
            W32(kHold + kIdxWord, static_cast<uint32_t>(holderIdx));
            W32(kHold + kTableBase + 4u * 2u, kSlotA);
            W32(kHold + kTableBase + 4u * 3u, kSlotB);
            W32(kHold + kTableBase + 4u * 4u, kSlotC);
            uint32_t v = 0x1000u;
            for (uint32_t s : {kSlotA, kSlotB, kSlotC})
                for (uint32_t off = 0x1f0u; off < 0x240u; off += 4u)
                    W32(s + off, v++ * 0x01010101u);
        }

        template <class Fn>
        void copyCases(Fn run, uint32_t from, uint32_t to)
        {
            // which slot gets the copy: the table word of byte 0 (2 = A, 3 = B, 4 = C), the holder word when the byte is negative,
            // none when the word is zero or the holder word is not positive
            struct C { int8_t b0; int32_t holder; uint32_t slot; };
            const C cases[] = {{2, 4, kSlotA},  {3, 4, kSlotB},  {4, 4, kSlotC},  {0, 4, 0u},        {1, 4, 0u},
                               {-1, 4, kSlotC}, {-1, 3, kSlotB},  {-1, 2, kSlotA}, {-128, 3, kSlotB},  {-1, 0, 0u},
                               {-1, -3, 0u},    {-1, 1, 0u},      {-1, static_cast<int32_t>(0x80000000u), 0u}, {-1, 7, 0u},
                               {127, 4, 0u}};
            for (const C &c : cases)
            {
                seed(c.b0, c.holder);
                std::vector<uint8_t> base(mem(0), mem(0) + 0x00920000u);
                GA2T_CHECK(run() == 0u);
                if (c.slot != 0u)
                    std::memcpy(base.data() + c.slot + to, base.data() + c.slot + from, 4); // the one expected change
                GA2T_CHECK(std::memcmp(base.data(), mem(0), base.size()) == 0);
                if (c.slot != 0u)
                    GA2T_CHECK(R32(c.slot + to) == R32(c.slot + from));
            }
        }
    }

    int runW149CopySlotWordC02922()
    {
        CtxGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        copyCases([&]() { return Game_CopySlotWord200_C02922(gptr<void>(kSlf)); }, kFrom0, kTo0);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW149CopySlotWordC02922);

    int runW149CopySlotWordC02923()
    {
        CtxGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        copyCases([&]() { return Game_CopySlotWord20C_C02923(gptr<void>(kSlf)); }, kFrom1, kTo1);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW149CopySlotWordC02923);
#endif

    // ---------------------------------------------------------------------------------------------------------- C05713
    int runW149LowestSetBitC05713()
    {
        CtxGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        installArena();
        beginCtx();
        constexpr uint32_t kOut = 0x00800000u;
        std::vector<uint32_t> values = {0u, 1u, 2u, 3u, 0x80000000u, 0xffffffffu, 0xfffe0000u, 0x00010000u, 0x00ff0000u, 0x0000ff00u,
                                        0x0000f000u, 0x12345678u, 0xdeadbee0u, 0x00000100u, 0x00000010u, 0x00000004u, 0x00000008u};
        for (unsigned bit = 0; bit < 32u; ++bit)
        {
            values.push_back(1u << bit);
            values.push_back((0xa5a5a5a5u << bit) | (1u << bit));
            values.push_back(0xffffffffu << bit);
        }
        for (uint32_t v : values)
        {
            // the bit index by a plain scan; the stored word is the value shifted down to that bit
            int expectCount = 0x20;
            for (int b = 0; b < 32; ++b)
                if ((v >> b) & 1u)
                {
                    expectCount = b;
                    break;
                }
            W32(kOut, 0xC0FFEE11u);
            const int32_t got = Common_FindLowestSetBitAndShift_C05713(gptr<uint32_t>(kOut), v);
            GA2T_CHECK(got == expectCount);
            GA2T_CHECK(R32(kOut) == (v == 0u ? 0xC0FFEE11u : v >> expectCount));
            GA2T_CHECK(R32(kOut + 4u) == 0u);
        }
        // as a guest entry: the value register carries garbage in its upper half (srl / andi use the low word only)
        for (uint32_t v : {0u, 0x00400000u, 0xf0u})
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            env.prepare();
            W32(kOut, 0xC0FFEE11u);
            set(env.ctx, 4u, kOut);
            set(env.ctx, 5u, 0xdeadbeef00000000ull | v);
            env.ctx.pc = kAddr_Common_FindLowestSetBitAndShift_C05713;
            ::ga2::abi::callin<&Common_FindLowestSetBitAndShift_C05713, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
            int expectCount = 0x20;
            for (int b = 0; b < 32; ++b)
                if ((v >> b) & 1u)
                {
                    expectCount = b;
                    break;
                }
            GA2T_CHECK(get(env.ctx, 2u) == sx(static_cast<uint32_t>(expectCount)));
            GA2T_CHECK(R32(kOut) == (v == 0u ? 0xC0FFEE11u : v >> expectCount));
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW149LowestSetBitC05713);

    // ---------------------------------------------------------------------------------------------------------- C00865
    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kKeepBaseVtable = L(0x2d, 0x4230);
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kKeepBaseVtable = L(0x2f, 0x830);
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kKeepBaseVtable = L(0x2d, 0x5d30);
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kKeepBaseVtable = L(0x30, -0x16d0);
#else
        constexpr uint32_t kKeepBaseVtable = L(0x2f, 0x18f0);
#endif
        static_assert(kData_Vtbl_CSpaceSoundSourceControlKeepBase_t149 == kKeepBaseVtable);
        constexpr uint32_t kRegion = 0x00880000u, kRegionSize = 0x200u, kSource = 0x00890000u;

        void keepBaseCase(bool guest, uint32_t selfAt, uint32_t a1, uint64_t a2, uint64_t a3, uint32_t t0, float c)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            for (uint32_t i = 0; i < kRegionSize; ++i)
                *mem(kRegion + i) = static_cast<uint8_t>(0x80u + i);
            for (uint32_t i = 0; i < 0x40u; ++i)
                *mem(kSource + i) = static_cast<uint8_t>(0x10u + 3u * i);
            uint8_t sourceBefore[0x40];
            std::memcpy(sourceBefore, mem(kSource), 0x40u);
            std::vector<uint8_t> expected(mem(kRegion), mem(kRegion) + kRegionSize);
            auto word = [&](uint32_t off, uint32_t v) { std::memcpy(expected.data() + (selfAt - kRegion) + off, &v, 4); };
            // CSpaceSoundSourceControlImp(self, a, b, c): a at +0x10, b != 0 as 0/1 at +0x14, the float at +0x18, 1.0f at +0x1c,
            // 0 at +0x20 (b is the whole register a3 of the original, passed on as a2); then t0 at +0x50, the low word of a2 at
            // +0x24 and the vtable at +0; for a2 == 0 the quadword at (+0x10 word) & ~15 goes to (self + 0x30) & ~15 and the three
            // floats +0x40, +0x48, +0x44 are cleared
            word(0x10, a1);
            word(0x14, a3 != 0u ? 1u : 0u);
            word(0x18, floatBitsOf(c));
            word(0x1c, 0x3f800000u);
            word(0x20, 0u);
            word(0x50, t0);
            word(0x24, static_cast<uint32_t>(a2));
            word(0, kKeepBaseVtable);
            if (a2 == 0u)
            {
                const uint32_t src = a1 & ~0xfu, dst = (selfAt + 0x30u) & ~0xfu;
                uint8_t quad[16];
                std::memcpy(quad, mem(src), 16);
                std::memcpy(expected.data() + (dst - kRegion), quad, 16);
                word(0x48, 0u);
                word(0x40, 0u);
                word(0x44, 0u);
            }
            invoke<&Common_ConstructSoundSourceControlKeepBase_C00865>(env, guest, kAddr_Common_ConstructSoundSourceControlKeepBase_C00865,
                                                                       gptr<void>(selfAt), a1, a2, a3, t0, c);
            GA2T_CHECK(std::memcmp(expected.data(), mem(kRegion), kRegionSize) == 0);
            GA2T_CHECK(std::memcmp(sourceBefore, mem(kSource), 0x40u) == 0);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW149KeepBaseC00865()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        const uint64_t a2s[] = {0u, 1u, 0x80000000u, 0x100000000ull, 0xffffffff00000000ull, 0xdeadbeefull};
        const uint64_t a3s[] = {0u, 1u, 0x100000000ull, 0xffffffffull, 0x80000000ull};
        for (bool guest : {true, false})
            for (uint32_t selfAt : {kRegion + 0x40u, kRegion + 0x48u, kRegion + 0x5cu})
                for (uint64_t a2 : a2s)
                    for (uint64_t a3 : a3s)
                        keepBaseCase(guest, selfAt, kSource + 5u, a2, a3, 0x0badf00du, 1.5f);
        keepBaseCase(true, kRegion + 0x40u, kSource + 0x1fu, 0u, 0u, 0xffffffffu, -0.0f);
        keepBaseCase(false, kRegion + 0x40u, kSource + 0x10u, 0u, 7u, 0u, 3.0e8f);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW149KeepBaseC00865);

    // ---------------------------------------------------------------------------------------------------------- C06028
    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Word_C06028_Head_t149 == L(0x83, 0x6500));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Word_C06028_Head_t149 == L(0x55, 0x4040));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Word_C06028_Head_t149 == L(0x84, -0x7e80));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Word_C06028_Head_t149 == L(0x56, 0x28c0));
#else
        static_assert(kData_Word_C06028_Head_t149 == L(0x55, 0x54c0));
#endif
        constexpr uint32_t kBad = 0x80008002u, kCurrent = 0x80000010u;

        struct AlarmCase
        {
            uint64_t id;          // the argument
            uint32_t alarmWord4;  // the counter id stored in the alarm entry
            uint32_t stampWord;   // word +8 of the counter entry
            uint32_t flags;       // word +0xC of the counter entry (bit 1 clear: no unlink)
            uint32_t current;     // the compare word of iFreeTimerCounter
            uint32_t expect;
            bool released;
        };
    }

    int runW149ReleaseTimerAlarmC06028()
    {
        CtxGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t alarmId = 0x0a000055u;              // entry (id >> 8) << 4 = 0x00a00000, low byte 0x55 (as the counter id's)
        constexpr uint32_t entry = 0x00a00000u;
        constexpr uint32_t counterId = 0x0e000000u + 0x155u;   // counter entry (id >> 10) << 6 = 0x00e00000 + 0x40 * 0, stamp 0x155
        constexpr uint32_t counter = 0x00e00000u;
        constexpr uint32_t oldHead = 0x00b00000u, oldFree = 0x00c00000u;
        const AlarmCase cases[] = {
            // id,                                   alarm word 4,        stamp,         flags, current,    expect, released
            {alarmId, counterId, counterId & 0x3ff, 0u, 0x77u, 0u, true},
            {alarmId, counterId, counterId & 0x3ff, 0xfffffffdu, 0x77u, 0u, true},
            {0x1ull << 32 | alarmId, counterId, counterId & 0x3ff, 0u, 0x77u, 0u, true},      // the upper word is ignored (srl)
            {0x7ffull << 32 | alarmId, counterId, counterId & 0x3ff, 0u, 0x77u, 0u, true},
            {alarmId, counterId, (counterId & 0x3ff) ^ 1u, 0u, 0x77u, kBad, false},           // iFreeTimerCounter: another stamp
            {alarmId, counterId, 0x400u | (counterId & 0x3ff), 0u, 0x77u, kBad, false},
            {alarmId, counterId, counterId & 0x3ff, 0u, counterId, kCurrent, false},          // iFreeTimerCounter: the current counter
            {alarmId, 0x8e000155u, 0x155u, 0u, 0x77u, kBad, false},                           // a negative counter id (sign extended)
            {alarmId, counterId ^ 0x08u, counterId & 0x3ff, 0u, 0x77u, kBad, false},          // counter id differs from the id: low byte
            {alarmId, counterId ^ 0x100u, counterId & 0x3ff, 0u, 0x77u, kBad, false},         // low byte equal (bit 8 differs): counter stamp bad
            {0xffffffffffffffffull, counterId, counterId & 0x3ff, 0u, 0x77u, kBad, false},    // negative ids
            {0x8000000000000000ull | alarmId, counterId, counterId & 0x3ff, 0u, 0x77u, kBad, false},
            {0xffffffff00000000ull | alarmId, counterId, counterId & 0x3ff, 0u, 0x77u, kBad, false},
            {alarmId ^ 0x01u, counterId, counterId & 0x3ff, 0u, 0x77u, kBad, false},          // low byte of the id differs from the entry's
            {alarmId ^ 0x80u, counterId, counterId & 0x3ff, 0u, 0x77u, kBad, false},
            {alarmId ^ 0x100u, counterId, counterId & 0x3ff, 0u, 0x77u, kBad, false},         // another entry (word +4 is 0 there): byte differs
        };
        for (const AlarmCase &c : cases)
        {
            installArena();
            beginCtx();
            W32(entry + 0u, 0xA0A0A0A0u);
            W32(entry + 4u, c.alarmWord4);
            W32(entry + 8u, 0xA1A1A1A1u);
            W32(entry + 0xCu, 0xA2A2A2A2u);
            W32(counter + 0u, 0xB0B0B0B0u);
            W32(counter + 4u, 0xB1B1B1B1u);
            W32(counter + 8u, c.stampWord);
            W32(counter + 0xCu, c.flags);
            W32(kData_Word_C06028_Head_t149, oldHead);
            W32(kData_Word_2d3580_t106, 9u);
            W32(kData_Word_2d3584_t106, oldFree);
            W32(kData_Word_2d3588_t106, 0x1234u);
            W32(kData_Word_2d358c_t106, c.current);
            std::vector<uint8_t> expected(mem(0), mem(0) + 0x01000000u);
            auto patch = [&](uint32_t at, uint32_t v) { std::memcpy(expected.data() + at, &v, 4); };
            // the model of the listing: the iFreeTimerCounter calls only for a non-negative id whose low byte equals the entry's
            const int64_t id = static_cast<int64_t>(c.id);
            const uint32_t entryAt = (static_cast<uint32_t>(id) >> 8) << 4; // the entry the id names (word +4 read from memory)
            const uint32_t word4 = R32(entryAt + 4u);
            const int32_t counterArg = static_cast<int32_t>(word4);
            bool reached = id >= 0 && ((static_cast<uint32_t>(id) ^ word4) & 0xffu) == 0u;
            uint32_t want = kBad;
            if (reached)
            {
                // iFreeTimerCounter(counterArg): its own checks (negative, stamp, current word), then the release
                const uint32_t cEntry = (static_cast<uint32_t>(counterArg) >> 10) << 6;
                if (counterArg < 0 || (static_cast<uint32_t>(counterArg) & 0x3ffu) != R32(cEntry + 8u))
                    want = kBad;
                else if (static_cast<int64_t>(static_cast<int32_t>(c.current)) == static_cast<int64_t>(counterArg))
                    want = kCurrent;
                else
                {
                    want = 0u;
                    patch(cEntry + 8u, 0u);
                    patch(cEntry + 0xCu, 0u);
                    patch(cEntry, oldFree);
                    patch(kData_Word_2d3584_t106, cEntry);
                    patch(kData_Word_2d3580_t106, 8u);
                    // then the alarm entry goes to the head of its list
                    patch(kData_Word_C06028_Head_t149, entryAt);
                    patch(entryAt, oldHead);
                    patch(entryAt + 4u, 0u);
                }
            }
            GA2T_CHECK(want == c.expect);
            GA2T_CHECK((want == 0u) == c.released);
            const int32_t got = iReleaseTimerAlarm(id);
            GA2T_CHECK(static_cast<uint32_t>(got) == want);
            GA2T_CHECK(std::memcmp(expected.data(), mem(0), expected.size()) == 0);
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW149ReleaseTimerAlarmC06028);
} // namespace tests
GA2_END_DISC_NS
