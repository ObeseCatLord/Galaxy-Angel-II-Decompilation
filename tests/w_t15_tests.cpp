// Art-free tests of the wave t15 natives (compiled once per disc): small accessors, wrappers of finished functions, the Cg
// show / start pairs and per-frame steps, the slot-table functions and the stream seek. Per-disc offsets below are read from
// the instruction listings of each disc (the dossiers), not from the sources under test; expected values are computed here
// independently (Cg object effects follow the documented behaviour of Cg_SetVisible / Cg_Start / Cg_SetTime of tests/n1_tests.cpp).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "test_support.h"

#include <cmath>
#include <initializer_list>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kGame = 0x00850000u;
        constexpr uint32_t kMgr = 0x00860000u;
        constexpr uint32_t kObjs = 0x00880000u; // Cg objects / slot objects, 0x100 apart
        constexpr uint32_t kTab = 0x00890000u;
        constexpr uint32_t kBuf = 0x008A0000u;
        constexpr uint32_t kRecMgr = 0x008B0000u;
        constexpr uint32_t kRecs = 0x008C0000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint8_t R8(uint32_t a) { return *mem(a); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fbits(float f) { uint32_t v; std::memcpy(&v, &f, 4); return v; }

        constexpr uint32_t kSlotCallerReturnPc = 0x00100200u;

        struct SlotCheckpoint
        {
            uint32_t pc;
            uint32_t branchPc;
            uint32_t sp;
            uint64_t spUpper;
            uint64_t ra;
            uint64_t a0;
            uint64_t a1;
            uint64_t v0;
            uint64_t v1;
            uint64_t a2;
            uint64_t s0;
            uint64_t s1;
            uint64_t s3;
            uint64_t cycles;
        };

        std::vector<SlotCheckpoint> g_slotCheckpoints;
        std::vector<SlotCheckpoint> g_slotLoopCheckpoints;
        bool g_mutateRecordIndexAtCheckpoint = false;
        uint32_t g_recordIndexAfterMutation = 0u;

        uint64_t slotReg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        uint32_t slotCallerReturnValid(const R5900Context &ctx, uint32_t jrPc)
        {
            return ctx.pc == kSlotCallerReturnPc && ctx.branch_pc == jrPc &&
                           slotReg(ctx, 29) == 0x00F00000u &&
                           static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[29], 8))) ==
                               0xfeedfacecafebeefull &&
                           slotReg(ctx, 31) == kSlotCallerReturnPc
                       ? 1u
                       : 0u;
        }

        bool recordSlotCallerCheckpoint(PS2Runtime &runtime, R5900Context *ctx)
        {
            const SlotCheckpoint checkpoint{ctx->pc,
                                            ctx->branch_pc,
                                            static_cast<uint32_t>(slotReg(*ctx, 29)),
                                            static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx->r[29], 8))),
                                            slotReg(*ctx, 31),
                                            slotReg(*ctx, 4),
                                            slotReg(*ctx, 5),
                                            slotReg(*ctx, 2),
                                            slotReg(*ctx, 3),
                                            slotReg(*ctx, 6),
                                            slotReg(*ctx, 16),
                                            slotReg(*ctx, 17),
                                            slotReg(*ctx, 19),
                                            runtime.eeScheduler().eeCycleCount()};
            const uint32_t resetBase = kAddr_Game_ResetSlotObjectByKey;
            const uint32_t setBase = kAddr_Game_SetSlotObjectState;
            if (ctx->branch_pc == resetBase + 0x34u || ctx->branch_pc == resetBase + 0x4Cu ||
                ctx->branch_pc == setBase + 0xB4u
#if !GA2_DISC_IS(EIGOU_1)
                || ctx->branch_pc == setBase + 0x88u
#endif
            )
                g_slotLoopCheckpoints.push_back(checkpoint);
            else
                g_slotCheckpoints.push_back(checkpoint);
            if (g_mutateRecordIndexAtCheckpoint &&
                (ctx->branch_pc == setBase + 0x6Cu || ctx->branch_pc == setBase + 0xA4u))
            {
                ::ga2::abi::setScalarReg(ctx->r[5], g_recordIndexAfterMutation);
                g_mutateRecordIndexAtCheckpoint = false;
            }
            return true;
        }

        bool slotLoopsValid(uint32_t begin, uint32_t count, uint32_t branchPc, uint32_t resumePc,
                            uint32_t outerSp, uint32_t frameSize, bool strictCycles = true)
        {
            if (g_slotLoopCheckpoints.size() != static_cast<uint64_t>(begin) + count)
#if GA2_DISC_IS(EIGOU_1)
            {
                std::fprintf(stderr, "t15 E1 loop count: begin=%u expected-total=%u actual=%zu\n",
                             begin, begin + count, g_slotLoopCheckpoints.size());
                return false;
            }
#else
                return false;
#endif
            for (uint32_t i = 0; i < count; ++i)
            {
                const SlotCheckpoint &loop = g_slotLoopCheckpoints[begin + i];
                const bool badBasic = loop.pc != resumePc || loop.branchPc != branchPc ||
                                      loop.sp != outerSp - frameSize || loop.spUpper != 0xfeedfacecafebeefull;
                const uint64_t cycleDelta = i == 0u ? 0u : loop.cycles - g_slotLoopCheckpoints[begin + i - 1u].cycles;
#if GA2_DISC_IS(EIGOU_1)
                if (badBasic || (strictCycles && i != 0u && cycleDelta != 32u))
                {
                    std::fprintf(stderr,
                                 "t15 E1 loop[%u]: pc=%08x/%08x branch=%08x/%08x sp=%08x/%08x spHi=%016llx "
                                 "s0=%016llx s1=%016llx s3=%016llx cycles=%llu delta=%llu%s\n",
                                 i, loop.pc, resumePc, loop.branchPc, branchPc, loop.sp, outerSp - frameSize,
                                 static_cast<unsigned long long>(loop.spUpper),
                                 static_cast<unsigned long long>(loop.s0), static_cast<unsigned long long>(loop.s1),
                                 static_cast<unsigned long long>(loop.s3), static_cast<unsigned long long>(loop.cycles),
                                 static_cast<unsigned long long>(cycleDelta), strictCycles ? " strict" : "");
                    return false;
                }
#else
                if (badBasic)
                    return false;
                if (strictCycles && i != 0u &&
                    cycleDelta != 32u)
                    return false;
#endif
            }
            return true;
        }

        bool slotLoopWalkStateValid(uint32_t begin, uint32_t count, uint32_t slotCount)
        {
            if (g_slotLoopCheckpoints.size() < static_cast<uint64_t>(begin) + count)
                return false;
            for (uint32_t i = 0; i < count; ++i)
            {
                const SlotCheckpoint &loop = g_slotLoopCheckpoints[begin + i];
                const uint32_t next = i + 1u;
                const uint64_t nextTable = static_cast<uint64_t>(kSelf + 0x50u + next * 8u);
                const uint64_t nextObject = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(R32(kSelf + 0x50u + next * 8u))));
                if (loop.s0 != nextObject)
                    return false;
#if GA2_DISC_IS(EIGOU_1)
                if (loop.s1 != static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(nextTable))) ||
                    loop.s3 != slotCount - 1u - next)
                    return false;
#else
                if (loop.a0 != static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(nextTable))) ||
                    loop.v1 != next)
                    return false;
#endif
            }
            return true;
        }

        bool resetLoopStateValid(uint32_t begin, uint32_t count, bool nullFirst = false)
        {
            if (g_slotLoopCheckpoints.size() < static_cast<uint64_t>(begin) + count)
                return false;
            for (uint32_t i = 0; i < count; ++i)
            {
                const SlotCheckpoint &loop = g_slotLoopCheckpoints[begin + i];
                const uint32_t next = i + 1u;
                const uint64_t nextTable = static_cast<uint64_t>(kSelf + 0x50u + next * 8u);
                const uint64_t object = nullFirst && i == 0u
                                            ? 0u
                                            : static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kObjs + i * 0x100u)));
                if (loop.a0 != nextTable || loop.a2 != next || loop.v1 != object)
                    return false;
            }
            return true;
        }

        bool recordTargetEdgeValid(uint32_t begin, int64_t index, uint32_t outerSp, uint32_t frameSize,
                                   uint64_t cyclesBefore, uint32_t loopCharges)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t targetPc = 0x00127578u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t targetPc = 0x00127768u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t targetPc = 0x001275F8u;
#else
            constexpr uint32_t targetPc = 0x001278B0u;
#endif
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t callPc = kAddr_Game_SetSlotObjectState + 0xA4u;
#else
            constexpr uint32_t callPc = kAddr_Game_SetSlotObjectState + 0x6Cu;
#endif
            if (g_slotCheckpoints.size() != static_cast<uint64_t>(begin) + 1u)
                return false;
            const SlotCheckpoint &call = g_slotCheckpoints[begin];
            return call.pc == targetPc && call.branchPc == callPc &&
                   call.sp == outerSp - frameSize && call.spUpper == 0xfeedfacecafebeefull &&
                   call.ra == callPc + 8u && call.a1 == static_cast<uint64_t>(index) &&
                   call.a0 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(R32(kData_RecordMgr_2b68ec)))) &&
                   call.cycles - cyclesBefore == static_cast<uint64_t>(loopCharges) * 32u + 8u;
        }

        uint32_t slotEdgesValid(uint32_t begin, uint32_t edges, uint32_t callerPc, uint32_t outerSp, uint32_t target,
                                bool exactEnd = true)
        {
            const uint64_t end = begin + static_cast<uint64_t>(edges) * 2u;
            if (g_slotCheckpoints.size() < end || (exactEnd && g_slotCheckpoints.size() != end))
#if GA2_DISC_IS(EIGOU_1)
            {
                std::fprintf(stderr, "t15 E1 edge count: begin=%u expected-total=%llu actual=%zu\n", begin,
                             static_cast<unsigned long long>(end),
                             g_slotCheckpoints.size());
                return 0u;
            }
#else
                return 0u;
#endif
            for (uint32_t i = 0; i < edges; ++i)
            {
                const SlotCheckpoint &call = g_slotCheckpoints[begin + i * 2u];
                const SlotCheckpoint &getter = g_slotCheckpoints[begin + i * 2u + 1u];
#if GA2_DISC_IS(EIGOU_1)
                const bool callBad = call.pc != kAddr_Game_SetBit0ClearWordA0 || call.branchPc != callerPc ||
                                     call.sp != outerSp || call.spUpper != 0xfeedfacecafebeefull ||
                                     call.ra != callerPc + 8u || call.a0 != target || call.a1 != 0u;
                const bool getterBad = getter.pc != kAddr_Game_GetBit0OfWord0 ||
                                       getter.branchPc != kAddr_Game_SetBit0ClearWordA0 + 0x14u ||
                                       getter.sp != outerSp - 0x20u || getter.spUpper != 0xfeedfacecafebeefull ||
                                       getter.ra != kAddr_Game_SetBit0ClearWordA0 + 0x1cu || getter.a0 != target ||
                                       getter.a1 != 0u || getter.s0 != target || getter.s1 != 0u ||
                                       getter.cycles - call.cycles != 8u;
                if (callBad || getterBad)
                {
                    std::fprintf(stderr,
                                 "t15 E1 edge[%u] call: pc=%08x/%08x branch=%08x/%08x sp=%08x/%08x "
                                 "spHi=%016llx ra=%016llx/%08x a0=%016llx/%08x a1=%016llx cycles=%llu\n",
                                 i, call.pc, kAddr_Game_SetBit0ClearWordA0, call.branchPc, callerPc, call.sp, outerSp,
                                 static_cast<unsigned long long>(call.spUpper), static_cast<unsigned long long>(call.ra),
                                 callerPc + 8u, static_cast<unsigned long long>(call.a0), target,
                                 static_cast<unsigned long long>(call.a1), static_cast<unsigned long long>(call.cycles));
                    std::fprintf(stderr,
                                 "t15 E1 edge[%u] getter: pc=%08x/%08x branch=%08x/%08x sp=%08x/%08x "
                                 "spHi=%016llx ra=%016llx/%08x a0=%016llx/%08x a1=%016llx s0=%016llx s1=%016llx "
                                 "cycles=%llu delta=%llu\n",
                                 i, getter.pc, kAddr_Game_GetBit0OfWord0, getter.branchPc,
                                 kAddr_Game_SetBit0ClearWordA0 + 0x14u, getter.sp, outerSp - 0x20u,
                                 static_cast<unsigned long long>(getter.spUpper), static_cast<unsigned long long>(getter.ra),
                                 kAddr_Game_SetBit0ClearWordA0 + 0x1cu, static_cast<unsigned long long>(getter.a0), target,
                                 static_cast<unsigned long long>(getter.a1), static_cast<unsigned long long>(getter.s0),
                                 static_cast<unsigned long long>(getter.s1), static_cast<unsigned long long>(getter.cycles),
                                 static_cast<unsigned long long>(getter.cycles - call.cycles));
                    return 0u;
                }
#else
                if (call.pc != kAddr_Game_SetBit0ClearWordA0 || call.branchPc != callerPc || call.sp != outerSp ||
                    call.spUpper != 0xfeedfacecafebeefull ||
                    call.ra != callerPc + 8u || call.a0 != target || call.a1 != 0u ||
                    getter.pc != kAddr_Game_GetBit0OfWord0 ||
                    getter.branchPc != kAddr_Game_SetBit0ClearWordA0 + 0x14u ||
                    getter.sp != outerSp - 0x20u || getter.spUpper != 0xfeedfacecafebeefull ||
                    getter.ra != kAddr_Game_SetBit0ClearWordA0 + 0x1cu ||
                    getter.a0 != target || getter.a1 != 0u || getter.s0 != target || getter.s1 != 0u ||
                    getter.cycles - call.cycles != 8u)
                    return 0u;
#endif
            }
            return 1u;
        }

        void runResetSlot(PS2Runtime &runtime, R5900Context &ctx, gptr<void> self, int64_t key)
        {
            ctx = R5900Context{};
            ctx.pc = kAddr_Game_ResetSlotObjectByKey;
            ctx.r[4] = _mm_cvtsi64_si128(self.addr);
            ctx.r[5] = _mm_cvtsi64_si128(key);
            ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(0xfeedfacecafebeefull), 0x00f00000u);
            ctx.r[31] = _mm_cvtsi64_si128(kSlotCallerReturnPc);
            runtime.postEeEvent(EeEvent{EeEventType::ExternalWake, 0u, 0u});
            ::ga2::abi::callin<&Game_ResetSlotObjectByKey, 0u>(::ga2::g_arena, &ctx, &runtime);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(slotCallerReturnValid(ctx, kAddr_Game_ResetSlotObjectByKey + 0x70u));
#else
            GA2T_CHECK(slotCallerReturnValid(ctx, kAddr_Game_ResetSlotObjectByKey + 0x74u));
#endif
        }

        void runSetSlotState(PS2Runtime &runtime, R5900Context &ctx, gptr<void> self, int64_t key,
                             int64_t index, uint32_t value)
        {
            ctx = R5900Context{};
            ctx.pc = kAddr_Game_SetSlotObjectState;
            ctx.r[4] = _mm_cvtsi64_si128(self.addr);
            ctx.r[5] = _mm_cvtsi64_si128(key);
            ctx.r[6] = _mm_cvtsi64_si128(index);
            ctx.r[7] = _mm_cvtsi64_si128(value);
            ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(0xfeedfacecafebeefull), 0x00f00000u);
            ctx.r[31] = _mm_cvtsi64_si128(kSlotCallerReturnPc);
            runtime.postEeEvent(EeEvent{EeEventType::ExternalWake, 0u, 0u});
            ::ga2::abi::callin<&Game_SetSlotObjectState, 0u>(::ga2::g_arena, &ctx, &runtime);
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(slotCallerReturnValid(ctx, kAddr_Game_SetSlotObjectState + 0xE0u));
#else
            GA2T_CHECK(slotCallerReturnValid(ctx, kAddr_Game_SetSlotObjectState + 0x98u));
#endif
        }

        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        // every byte of [a, a + n) equals the snapshot except the listed [lo, hi) ranges
        bool sameExcept(const std::vector<uint8_t> &s, uint32_t a, uint32_t lo1, uint32_t hi1, uint32_t lo2 = 0, uint32_t hi2 = 0)
        {
            for (uint32_t i = 0; i < s.size(); ++i)
            {
                const uint32_t ad = a + i;
                if ((ad >= lo1 && ad < hi1) || (ad >= lo2 && ad < hi2))
                    continue;
                if (*mem(ad) != s[i])
                    return false;
            }
            return true;
        }

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        // ---- per-disc numbers (instruction listings of the dossiers)
        // the word whose bit 0 Game_GetBit0OfWord60 reads: C03579 / C03580 listings (lw/sw 0x60 on zettai and mugen-2, 0x5C elsewhere)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kStateOff = 0x60;
#else
        constexpr uint32_t kStateOff = 0x5C;
#endif
        // the word Game_TestWord700Bit2 tests (listing of C01716's tail callee: 0x700 / 0xBA4 / 0xD90) and the Cg manager word of the game object
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kW700 = 0x700;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kW700 = 0xD90;
#else
        constexpr uint32_t kW700 = 0xBA4;
#endif
        // the C02765 / C02774 / C07301 / C02861 game object fields: state word 0x450 (0x4F0 eigou-1), manager 0x460 (0x500 eigou-1)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModeOff = 0x4F0, kMgrOff = 0x500;
#else
        constexpr uint32_t kModeOff = 0x450, kMgrOff = 0x460;
#endif

        // A kind 0 Cg object at kObjs + i * 0x100.
        uint32_t cg(uint32_t i, uint32_t flags)
        {
            const uint32_t a = kObjs + i * 0x100u;
            W32(a + 8, 0u);
            W32(a + 0x10, flags);
            W32(a + 0x38, 0x12345678u);
            W32(a + 0x70, 0xAAAAAAAAu);
            WF(a + 0x74, 1.0f);
            return a;
        }

        // A list at `list` whose one entry table[idx] is `obj` (the list object of Game_SetCgListVisible: +4 begin, +8 end, +0x10 index, +0x1c flags).
        void makeList(uint32_t list, uint32_t idx, uint32_t obj)
        {
            W32(list + 4, kTab);
            W32(list + 8, kTab + 4);
            W32(list + 0x10, idx);
            W32(list + 0x1C, 0u);
            W32(kTab + idx * 4, obj);
        }

        // ------------------------------------------------------------------------------------------------ small functions
        void testSmall()
        {
            installArena();
            const gptr<void> o(kSelf);

            // C01251: 1 when the word 8 bytes after the game pointer is not zero
            for (uint32_t v : {0u, 1u, 0x80000000u, 0xFFFFFFFFu, 0x100u})
            {
                W32(kData_GamePtr_2cca6c + 8, v);
                GA2T_CHECK(Game_IsWord2CCA74SetFlag() == (v != 0 ? 1u : 0u));
            }
            W32(kData_GamePtr_2cca6c + 8, 0u);
            W32(kData_GamePtr_2cca6c + 4, 5u);
            W32(kData_GamePtr_2cca6c + 12, 5u);
            GA2T_CHECK(Game_IsWord2CCA74SetFlag() == 0u);

            // C01541: the two words (listings: zettai/mugen-2 0x1FC, 0x200; mugen-1/eigou-2 0x200, 0x204; eigou-1 0x260, 0x264)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kPairOff = 0x200;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kPairOff = 0x260;
#else
            constexpr uint32_t kPairOff = 0x1FC;
#endif
            for (uint32_t off = 0; off < 0x400; off += 4)
                W32(kSelf + off, 0x30000000u + off);
            {
                const auto before = snap(kSelf, 0x400);
                Game_SetWordPair1FC(o, 0xA1A2A3A4u, 0xB1B2B3B4u);
                GA2T_CHECK(R32(kSelf + kPairOff) == 0xA1A2A3A4u && R32(kSelf + kPairOff + 4) == 0xB1B2B3B4u);
                GA2T_CHECK(sameExcept(before, kSelf, kSelf + kPairOff, kSelf + kPairOff + 8));
            }

            // C02185 (mugen-1, eigou-1, eigou-2): the word +0x17C (+0x180 eigou-1) unless the word +0x174 is not zero
            if constexpr (kOnDisc_Game_GetWord17CUnlessWord174)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kOut = 0x180;
#else
                constexpr uint32_t kOut = 0x17C;
#endif
                for (uint32_t off = 0; off < 0x400; off += 4)
                    W32(kSelf + off, 0x30000000u + off);
                W32(kSelf + 0x174, 0u);
                GA2T_CHECK(Game_GetWord17CUnlessWord174(o) == 0x30000000u + kOut);
                W32(kSelf + kOut, 0x80000001u);
                GA2T_CHECK(Game_GetWord17CUnlessWord174(o) == 0x80000001u);
                for (uint32_t v : {1u, 0x80000000u, 0xFFFFFFFFu})
                {
                    W32(kSelf + 0x174, v);
                    GA2T_CHECK(Game_GetWord17CUnlessWord174(o) == 0u);
                }
            }

            // C03271: empty
            for (uint32_t off = 0; off < 0x400; off += 4)
                W32(kSelf + off, 0x40000000u + off);
            {
                const auto before = snap(kSelf, 0x400);
                Game_EmptyFn3271();
                GA2T_CHECK(sameExcept(before, kSelf, 0, 0));
            }

            // C03695: the word +0x324
            for (uint32_t off = 0; off < 0x400; off += 4)
                W32(kSelf + off, 0x30000000u + off);
            {
                const auto before = snap(kSelf, 0x400);
                Game_SetWord324(o, 0xDEADBEEFu);
                GA2T_CHECK(R32(kSelf + 0x324) == 0xDEADBEEFu && sameExcept(before, kSelf, kSelf + 0x324, kSelf + 0x328));
            }

            // C03696: a quadword copy; both addresses are aligned down to 16 bytes
            for (uint32_t i = 0; i < 0x100; ++i)
                *mem(kBuf + i) = static_cast<uint8_t>(i * 7 + 3);
            {
                const auto before = snap(kBuf, 0x100);
                Game_CopyQuadword(gptr<void>(kBuf + 0x80), gptr<void>(kBuf + 0x20));
                bool ok = true;
                for (uint32_t i = 0; i < 16; ++i)
                    ok = ok && *mem(kBuf + 0x80 + i) == before[0x20 + i];
                GA2T_CHECK(ok && sameExcept(before, kBuf, kBuf + 0x80, kBuf + 0x90));
                // unaligned: dst + 0xB lands in the quadword at +0x40, src + 0x1F in the quadword at +0x10
                const auto before2 = snap(kBuf, 0x100);
                Game_CopyQuadword(gptr<void>(kBuf + 0x4B), gptr<void>(kBuf + 0x1F));
                ok = true;
                for (uint32_t i = 0; i < 16; ++i)
                    ok = ok && *mem(kBuf + 0x40 + i) == before2[0x10 + i];
                GA2T_CHECK(ok && sameExcept(before2, kBuf, kBuf + 0x40, kBuf + 0x50));
            }

            // C06398 / C06399 / C06400: the pointer word at +4 plus 0xDC / 0xF8 / 0xFC (32-bit wrap)
            for (uint32_t base : {0u, 0x00123450u, 0xFFFFFFF0u})
            {
                W32(kSelf + 4, base);
                GA2T_CHECK(CLODModel_GetAddrDC(o).addr == base + 0xDCu);
                GA2T_CHECK(CLODModel_GetAddrF8(o).addr == base + 0xF8u);
                GA2T_CHECK(CLODModel_GetAddrFC(o).addr == base + 0xFCu);
            }

            // C07301 (mugen-1, eigou-2): classification of a 64-bit code
            if constexpr (kOnDisc_Game_ClassifyCode)
            {
                W32(kData_GamePtr_2cca6c, kGame);
                const uint64_t codes[] = {0, 1, 2, 3, 0x31, 0x32, 0x33, 0x34, 0x3B, 0x3C, 0x3D, 0x45, 0x46, 0x47, 0x80, 0x100000000ull,
                                          0x100000001ull, 0x100000046ull, 0x1000000000000000ull, 0x80000000ull, 0xFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull,
                                          0x100000032ull, 0x10000003Cull};
                for (uint32_t w : {0u, 1u, 0x80000000u})
                {
                    W32(kGame + 0x55C, w);
                    for (uint64_t c : codes)
                    {
                        uint32_t expect;
                        if (c == 0x46)
                            expect = 2;
                        else if (w != 0)
                            expect = c >= 2 ? 1 : 0;
                        else if (c == 0 || c == 1 || c == 0x32 || c == 0x33 || c == 0x3C)
                            expect = 0;
                        else
                            expect = 1;
                        GA2T_CHECK(Game_ClassifyCode(c) == expect);
                    }
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ wrappers
        void testWrappers()
        {
            installArena();
            const gptr<void> o(kSelf);

            // C01698: tail call of Game_HitTestGridCell with the object at +0x510 (+0x520 mugen-1/eigou-2, +0x5C0 eigou-1); the
            // point passes through. A 16 x 24 cell grid with one triangle (0,0) (100,0) (0,100) in cell (2, 7) of the point (10, 50).
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kObjOff = 0x520, kColOff = 0x1C;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kObjOff = 0x5C0, kColOff = 0x1C;
#else
            constexpr uint32_t kObjOff = 0x510, kColOff = 0x14;
#endif
            {
                const uint32_t grid = kGame, cols = kTab, cells = kRecs, head = kRecMgr, node = kRecMgr + 0x40, pay = kRecMgr + 0x100;
                W32(kSelf + kObjOff, grid);
                W32(grid + 4, 16u);
                W32(grid + 8, 24u);
                W32(grid + kColOff, cols);
                for (uint32_t x = 0; x < 16; ++x)
                    W32(cols + x * 4, cells + x * 0x200);
                W32(cells + 2 * 0x200 + 7 * 8 + 4, head); // cell (2, 7): circular list head -> node -> head
                W32(head, node);
                W32(node, head);
                W32(node + 8, pay);
                WF(pay + 0x00, 0.0f);   WF(pay + 0x08, 0.0f);
                WF(pay + 0x10, 100.0f); WF(pay + 0x18, 0.0f);
                WF(pay + 0x20, 0.0f);   WF(pay + 0x28, 100.0f);
                W32(pay + 0x0C, 0x1234u);
                GA2T_CHECK(Game_HitTestGridCellOfWord510(o, 10.0f, 50.0f) == 0x1234u);
                GA2T_CHECK(Game_HitTestGridCellOfWord510(o, 50.0f, 10.0f) == 0u); // swapped point: cell (7, 2) is empty
                GA2T_CHECK(Game_HitTestGridCellOfWord510(o, 12.5f, 49.0f) == 0x1234u);
                W32(kSelf + kObjOff, kGame + 0x1000); // another (zeroed) grid: width 0, nothing found
                GA2T_CHECK(Game_HitTestGridCellOfWord510(o, 10.0f, 50.0f) == 0u);
            }

            // C01894: Game_SetupTextEntries(*(self + 0x164), src, 0x12, 0x80000000, 0, 0); compared against two identical objects, one
            // set up by the wrapper and one by the callee with the listing's arguments
            {
                installArena();
                const uint32_t objA = kGame, objB = kGame + 0x4000, src = kBuf;
                const char text[] = "AB\nC DE";
                std::memcpy(mem(src), text, sizeof text);
                for (uint32_t a : {objA, objB})
                {
                    for (uint32_t off = 0; off < 0x2000; off += 4)
                        W32(a + off, 0x5A5A5A5Au);
                    WF(a + 0x1C18, 100.0f); // not below the float at +0x1c14 after the parse: no reset
                }
                W32(kSelf + 0x164, objA);
                Game_SetupTextEntriesOfWord164(o, gptr<const uint8_t>(src));
                Game_SetupTextEntries(gptr<void>(objB), gptr<const uint8_t>(src), 0x12u, 0x80000000u, 0u, 0u);
                GA2T_CHECK(std::memcmp(mem(objA), mem(objB), 0x2000) == 0);
                GA2T_CHECK(R32(objA + 0x1C00) == 0u && R32(objA + 0x1C04) == 0u && R32(objA + 0x1C0C) == 0u && R32(objA + 0x1C14) == 0u);
                GA2T_CHECK(R32(objA + 0x1C08) == R32(objB + 0x1C08) && static_cast<int32_t>(R32(objA + 0x1C08)) > 0);
                // the object is selected by +0x164: a different pointer leaves objA alone
                W32(kSelf + 0x164, objB);
                for (uint32_t off = 0; off < 0x2000; off += 4)
                    W32(objA + off, 0x5A5A5A5Au);
                const auto before = snap(objA, 0x2000);
                Game_SetupTextEntriesOfWord164(o, gptr<const uint8_t>(src));
                GA2T_CHECK(sameExcept(before, objA, 0, 0));
            }
        }

        // ------------------------------------------------------------------------------------------------ Cg pairs
        // C03579 / C03580: self + 0x48 = manager, +0x4C = object, the state word (kStateOff) holds bit 0.
        void testCgPairs()
        {
            const gptr<void> o(kSelf);
            auto setup = [&](uint32_t state, uint32_t objFlags) {
                installArena();
                W32(kSelf + 0x48, kMgr);
                W32(kSelf + kStateOff, state);
                W32(kSelf + 0x4C, cg(0, objFlags));
            };
            const uint32_t obj = kObjs;

            // ---- C03579 flag != 0: Cg_SetVisible(1), Cg_SetTime(Cg_GetDuration) on a kind 4 object (duration 120 / 60 s, bounded by 240 / 60 s)
            for (int64_t flag : std::initializer_list<int64_t>{1ll, -1ll, 0x100000000ll, INT64_MIN, 2ll})
            {
                setup(0x12345678u, 0u);
                W32(obj + 8, 4u);
                W32(obj + 0x28, kTab);
                W32(kTab + 0x14, 0u);
                W32(kTab + 0xC, 120u | (240u << 16)); // halfwords: +0xc = 120, +0xe = 240
                Game_ShowCgOrStartForward(o, flag);
                GA2T_CHECK(R32(obj + 0x10) == 0x20000800u);
                GA2T_CHECK(std::fabs(RF(obj + 0x30) - 2.0f) < 1e-5f);
                GA2T_CHECK(R32(kSelf + kStateOff) == 0x12345678u); // the state word is not touched
            }
            // ---- C03579 flag == 0, bit 0 clear: Cg_Start(0.0, mode 1) on a kind 0 object, bit 0 of the state word set
            for (uint32_t state : {0u, 0x80000000u, 0x12345670u})
            {
                setup(state, 0u);
                Game_ShowCgOrStartForward(o, 0);
                GA2T_CHECK(R32(obj + 0x10) == 0x20000001u && R32(obj + 0x38) == 0x00345678u && R32(obj + 0x70) == 0u && RF(obj + 0x74) == 0.0f);
                GA2T_CHECK(R32(kSelf + kStateOff) == (state | 1u));
            }
            // ---- C03579 flag == 0, bit 0 set: nothing happens
            for (uint32_t state : {1u, 0x80000001u, 0xFFFFFFFFu})
            {
                setup(state, 0u);
                Game_ShowCgOrStartForward(o, 0);
                GA2T_CHECK(R32(obj + 0x10) == 0u && R32(obj + 0x38) == 0x12345678u && R32(obj + 0x70) == 0xAAAAAAAAu && RF(obj + 0x74) == 1.0f);
                GA2T_CHECK(R32(kSelf + kStateOff) == state);
            }

            // ---- C03580 flag != 0: Cg_SetVisible(0) (bit 29 cleared); the state word is not touched
            for (int64_t flag : std::initializer_list<int64_t>{1ll, -1ll, 0x100000000ll, INT64_MIN})
            {
                setup(0xFFFFFFFFu, 0x20000003u);
                Game_HideCgOrStartBackward(o, flag);
                GA2T_CHECK(R32(obj + 0x10) == 0x00000003u && R32(obj + 0x38) == 0x12345678u);
                GA2T_CHECK(R32(kSelf + kStateOff) == 0xFFFFFFFFu);
            }
            // ---- C03580 flag == 0, bit 0 set: Cg_Start(0.0, mode 2), bit 0 cleared
            for (uint32_t state : {1u, 0x80000001u, 0xFFFFFFFFu})
            {
                setup(state, 0x20000000u);
                Game_HideCgOrStartBackward(o, 0);
                GA2T_CHECK(R32(obj + 0x10) == 0x20000002u && R32(obj + 0x38) == 0xFF345678u && R32(obj + 0x70) == 0u && RF(obj + 0x74) == 0.0f);
                GA2T_CHECK(R32(kSelf + kStateOff) == (state & 0xFFFFFFFEu));
            }
            // ---- C03580 flag == 0, bit 0 clear: nothing happens
            for (uint32_t state : {0u, 0x80000000u, 0xFFFFFFFEu})
            {
                setup(state, 0x20000000u);
                Game_HideCgOrStartBackward(o, 0);
                GA2T_CHECK(R32(obj + 0x10) == 0x20000000u && R32(obj + 0x38) == 0x12345678u && RF(obj + 0x74) == 1.0f);
                GA2T_CHECK(R32(kSelf + kStateOff) == state);
            }
        }

        // ------------------------------------------------------------------------------------------------ C02774
        void testStartOnModeChange()
        {
            if constexpr (!kOnDisc_Game_StartCgOnModeChange)
                return;
            const gptr<void> o(kSelf);
            // list at self + 0x60: +4 table, +0x10 index, +0x24 the last mode; the object table[index]; manager = game + kMgrOff
            struct Case { uint32_t w700, last, startMode; bool starts; };
            const Case cases[] = {
                {4u, 0u, 1u, true},   // mode 1, last 0: start mode 1
                {0u, 1u, 2u, true},   // mode 0, last 1: start mode 2
                {1u, 1u, 0u, false},  // unchanged
                {0u, 0u, 0u, false},
                {4u, 5u, 1u, true},   // last is another value
                {0u, 5u, 2u, true},   // mode 0, last 5: mode 2
                {0x80000004u, 0u, 1u, true}, // any bit set in the mask counts as 1
                {1u, 0u, 0u, false},  // the mask is 4: bit 0 alone is mode 0 = last
            };
            for (const Case &c : cases)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + kW700, c.w700);
                W32(kGame + kMgrOff, kMgr);
                const uint32_t obj = cg(3, c.startMode == 2 ? 0x20000000u : 0u);
                W32(kSelf + 0x60 + 4, kTab);
                W32(kSelf + 0x60 + 0x10, 2u);
                W32(kSelf + 0x60 + 0x24, c.last);
                W32(kTab + 2 * 4, obj);
                W32(kTab + 1 * 4, cg(4, 0u));
                Game_StartCgOnModeChange(o);
                const uint32_t mode = (c.w700 & 4u) != 0 ? 1u : 0u;
                GA2T_CHECK(R32(kSelf + 0x60 + 0x24) == mode);
                if (c.starts && c.startMode == 1)
                    GA2T_CHECK(R32(obj + 0x10) == 0x20000001u && R32(obj + 0x38) == 0x00345678u && RF(obj + 0x74) == 0.0f);
                else if (c.starts)
                    GA2T_CHECK(R32(obj + 0x10) == 0x20000002u && R32(obj + 0x38) == 0xFF345678u && RF(obj + 0x74) == 0.0f);
                else
                    GA2T_CHECK(R32(obj + 0x10) == (c.startMode == 2 ? 0x20000000u : 0u) && R32(obj + 0x38) == 0x12345678u && RF(obj + 0x74) == 1.0f);
                GA2T_CHECK(R32(kObjs + 4 * 0x100 + 0x10) == 0u); // the other table entry is untouched
            }
        }

        // ------------------------------------------------------------------------------------------------ C02765 / C07135
        float fromBits(uint32_t b) { float v; std::memcpy(&v, &b, 4); return v; }
        float expectedWrap(float g, float dt)
        {
            const float twoPi = fromBits(0x40C90FDAu), pi = fromBits(0x40490FDAu);
            const float sum = g + (dt + dt);
            const float q = sum / twoPi;
            float f2 = (q - std::truncf(q)) * twoPi;
            if (pi < f2)
                f2 = f2 - twoPi;
            else if (f2 <= -pi)
                f2 = f2 + twoPi;
            return f2;
        }

        void checkList(uint32_t list, uint32_t obj, uint32_t mode, uint32_t listFlag0, uint32_t objFlags0)
        {
            // modes 0..3 show, 4 hides, 5 and above do nothing (the list flag word +0x1c bit 0 and the object's bit 29)
            if (mode < 4u)
                GA2T_CHECK(R32(list + 0x1C) == (listFlag0 | 1u) && R32(obj + 0x10) == (objFlags0 | 0x20000000u));
            else if (mode == 4u)
                GA2T_CHECK(R32(list + 0x1C) == (listFlag0 & ~1u) && R32(obj + 0x10) == (objFlags0 & ~0x20000000u));
            else
                GA2T_CHECK(R32(list + 0x1C) == listFlag0 && R32(obj + 0x10) == objFlags0);
        }

        void testStepAngle()
        {
            if constexpr (!kOnDisc_Game_StepGlobalAngleAndCgList)
                return;
            beginCtx();
            const gptr<void> o(kSelf);
            const float cases[][2] = {{0.0f, 0.5f}, {3.0f, 0.5f}, {-3.0f, -0.5f}, {100.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f},
                                      {fromBits(0x40490FDAu), 0.0f}, {fromBits(0xC0490FDAu), 0.0f}, {2.0f, 0.25f}, {16777216.0f, 1.0f}, {-100.0f, 3.5f}};
            for (const auto &c : cases)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + kW700, 4u);
                W32(kGame + kModeOff, 7u);
                WF(kData_Float_2e9af0, c[0]);
                Game_StepGlobalAngleAndCgList(o, c[1]);
                const float expect = expectedWrap(c[0], c[1]);
                GA2T_CHECK(RF(kData_Float_2e9af0) == expect);
            }
            // the sum is global + (dt + dt): 2^24 + (1 + 1) = 16777218 (a plain (g + dt) + dt would stay at 2^24)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + kW700, 4u);
                WF(kData_Float_2e9af0, 16777216.0f);
                Game_StepGlobalAngleAndCgList(o, 1.0f);
                GA2T_CHECK(RF(kData_Float_2e9af0) == expectedWrap(16777216.0f, 1.0f));
                GA2T_CHECK(RF(kData_Float_2e9af0) != expectedWrap(16777216.0f, 0.0f));
            }
            // the mask bit clear: the float is not touched; the mode switch still runs
            for (uint32_t w : {0u, 1u, 3u, 0xFFFFFFFBu})
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + kW700, w);
                W32(kGame + kModeOff, 4u);
                WF(kData_Float_2e9af0, 1.25f);
                const uint32_t obj = cg(1, 0x20000000u);
                makeList(kSelf + 0x60, 0, obj);
                W32(kSelf + 0x60 + 0x1C, 1u);
                Game_StepGlobalAngleAndCgList(o, 0.5f);
                GA2T_CHECK(RF(kData_Float_2e9af0) == 1.25f);
                GA2T_CHECK(R32(kSelf + 0x60 + 0x1C) == 0u && R32(obj + 0x10) == 0u);
            }
            // the mode: 0..3 show, 4 hide, 5.. nothing (unsigned compare)
            for (uint32_t mode : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 100u, 0x80000000u, 0xFFFFFFFFu})
            {
                for (uint32_t startFlag : {0u, 1u})
                {
                    installArena();
                    W32(kData_GamePtr_2cca6c, kGame);
                    W32(kGame + kW700, 0u);
                    W32(kGame + kModeOff, mode);
                    WF(kData_Float_2e9af0, 1.25f);
                    const uint32_t objFlags0 = startFlag ? 0x20000000u : 0u;
                    const uint32_t obj = cg(1, objFlags0);
                    makeList(kSelf + 0x60, 0, obj);
                    W32(kSelf + 0x60 + 0x1C, startFlag);
                    Game_StepGlobalAngleAndCgList(o, 0.5f);
                    checkList(kSelf + 0x60, obj, mode, startFlag, objFlags0);
                    GA2T_CHECK(RF(kData_Float_2e9af0) == 1.25f);
                }
            }
        }

        void testStepFade()
        {
            if constexpr (!kOnDisc_Game_StepFadeFloatAndCgList)
                return;
            const gptr<void> o(kSelf);
            struct Case { float p; uint32_t dir; float dt; float expP; uint32_t expDir; };
            const float step = 0.1f * 300.0f;
            const Case cases[] = {
                {100.0f, 0u, 0.1f, 100.0f - step, 0u},         // direction 0: down
                {100.0f, 1u, 0.1f, 100.0f + step, 1u},         // direction non-zero: up
                {100.0f, 0x80000000u, 0.1f, 100.0f + step, 0x80000000u},
                {250.0f, 1u, 0.1f, 255.0f, 0u},                // above 255: clamped, direction 0
                {10.0f, 0u, 0.1f, 0.0f, 1u},                   // below 0: clamped, direction 1
                {0.0f, 0u, 0.0f, 0.0f, 0u},                    // exactly 0: nothing
                {255.0f, 1u, 0.0f, 255.0f, 1u},                // exactly 255: nothing
                {255.0f, 0u, 0.0f, 255.0f, 0u},
                {30.0f, 0u, 0.1f, 30.0f - step, 0u},          // down to about 0: exactly step 30.000002 -> -2e-6 < 0
            };
            for (const Case &c : cases)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + kW700, 4u);
                W32(kGame + 0x448, 9u);
                WF(kData_Float_2cd5f8, c.p);
                W32(kData_Word_2cd5fc, c.dir);
                Game_StepFadeFloatAndCgList(o, c.dt);
                float expP = c.expP;
                uint32_t expDir = c.expDir;
                if (expP < 0.0f)
                {
                    expP = 0.0f;
                    expDir = 1u;
                }
                GA2T_CHECK(std::fabs(RF(kData_Float_2cd5f8) - expP) < 1e-4f);
                GA2T_CHECK(R32(kData_Word_2cd5fc) == expDir);
            }
            // the mask bit clear: float and direction untouched
            for (uint32_t w : {0u, 1u, 3u, 0xFFFFFFFBu})
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + kW700, w);
                W32(kGame + 0x448, 9u);
                WF(kData_Float_2cd5f8, 300.0f);
                W32(kData_Word_2cd5fc, 1u);
                Game_StepFadeFloatAndCgList(o, 0.1f);
                GA2T_CHECK(RF(kData_Float_2cd5f8) == 300.0f && R32(kData_Word_2cd5fc) == 1u);
            }
            // the mode (Game_GetWord448): 0..3 show, 4 hide, 5.. nothing
            for (uint32_t mode : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 100u, 0x80000000u, 0xFFFFFFFFu})
            {
                for (uint32_t startFlag : {0u, 1u})
                {
                    installArena();
                    W32(kData_GamePtr_2cca6c, kGame);
                    W32(kGame + kW700, 0u);
                    W32(kGame + 0x448, mode);
                    const uint32_t objFlags0 = startFlag ? 0x20000000u : 0u;
                    const uint32_t obj = cg(1, objFlags0);
                    makeList(kSelf + 0x60, 0, obj);
                    W32(kSelf + 0x60 + 0x1C, startFlag);
                    Game_StepFadeFloatAndCgList(o, 0.5f);
                    checkList(kSelf + 0x60, obj, mode, startFlag, objFlags0);
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ C02861
        void testSeekStream()
        {
            const gptr<void> o(kSelf);
            // self -> inner (kObjs) whose word +8 addresses the byte block; byte block + 2 = the signed byte 0; the table words of the
            // stream follow the block (idx 0 = word +4 of the block at inner+8: Common_GetTableWord reads the word at (*(*self + 8)) + 4);
            // the seek sets inner +8 to inner +4 + off and clears inner +0x10.
            auto setup = [&](int8_t byte0, uint32_t count) {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                const uint32_t inner = kObjs, block = kBuf;
                W32(kSelf, inner);
                W32(inner + 4, 0x00900000u);
                W32(inner + 8, block);
                W32(inner + 0x10, 0x77u);
                *mem(block + 2) = static_cast<uint8_t>(byte0);
                W32(block + 4, 0x30u); // table word 0
                // the entry count of the game object
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                // entries at game + 0x174 + 4 i with +0x364 set and the word +0x168 in 10..49 (the game object is also the holder)
                for (uint32_t i = 0; i < count; ++i)
                {
                    const uint32_t e = kRecs + i * 0x400;
                    W32(kGame + 0x174 + 4 * i, e);
                    W32(e + 0x364, 1u);
                    W32(e + 0x168, 10u + i);
                }
                // two more that do not count: no +0x364, and a value outside the range
                W32(kGame + 0x174 + 4 * count, kRecs + 0x100000);
                W32(kRecs + 0x100000 + 0x168, 10u);
                W32(kGame + 0x174 + 4 * (count + 1), kRecs + 0x101000);
                W32(kRecs + 0x101000 + 0x364, 1u);
                W32(kRecs + 0x101000 + 0x168, 60u);
#else
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kBase = 0xC + 0x760, kCheck = 0x3EC, kPos = 0x208;
#else
                constexpr uint32_t kBase = 0x8 + 0x6A0, kCheck = 0x3BC, kPos = 0x204;
#endif
                for (uint32_t i = 0; i < count; ++i)
                {
                    const uint32_t e = kRecs + i * 0x400;
                    W32(kGame + 0x178 + 4 * i, e);
                    W32(e + kCheck, 1u);
                    W32(e + kPos, 5u);
                    W32(e + 0x174, 3u + i);
                    W32(kGame + kBase + 4 * (3u + i), 1u);
                }
                // one that does not count: its flag word is zero
                const uint32_t e = kRecs + 0x100000;
                W32(kGame + 0x178 + 4 * count, e);
                W32(e + kCheck, 1u);
                W32(e + kPos, 5u);
                W32(e + 0x174, 40u);
#endif
            };
            for (uint32_t count : {0u, 1u, 3u})
            {
                for (int byte0 : {-128, -1, 0, 1, 2, 3, 4, 100, 127})
                {
                    setup(static_cast<int8_t>(byte0), count);
                    const int32_t ret = Game_SeekStreamUnlessByteBelowCount(o);
                    GA2T_CHECK(ret == 0);
                    const bool seeks = !(byte0 < static_cast<int32_t>(count));
                    if (seeks)
                        GA2T_CHECK(R32(kObjs + 8) == 0x00900000u + 0x30u && R32(kObjs + 0x10) == 0u);
                    else
                        GA2T_CHECK(R32(kObjs + 8) == kBuf && R32(kObjs + 0x10) == 0x77u);
                    GA2T_CHECK(R32(kSelf) == kObjs);
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ slots
        // slot objects at kObjs + i * 0x100 with the key word at +8; the slot table is self + 0x50 + 8 i (word 0 = object)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlotN = 6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kSlotN = 4;
#else
        constexpr uint32_t kSlotN = 3;
#endif
        // the clear word of Game_SetBit0ClearWordA0 (+0xA0 zettai/mugen-2, +0xAC elsewhere) of the slot's target object
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kClrOff = 0xA0;
#else
        constexpr uint32_t kClrOff = 0xAC;
#endif
        constexpr uint32_t kTarget = 0x008D0000u; // target objects at kTarget + i * 0x100

        void slotsSetup(const uint32_t *keys, uint32_t n)
        {
            installArena();
            W32(kData_RecordMgr_2b68ec, kRecMgr);
            W32(kRecMgr + 0, 10u);        // count (not on zettai)
            W32(kRecMgr + 4, kRecs);      // base
            W32(kRecMgr + 8, 0xFFu);      // limit: never below the record byte
            W32(kRecMgr + 0xC, 0x20u);    // record size
            for (uint32_t i = 0; i < n; ++i)
            {
                const uint32_t obj = kObjs + i * 0x100u;
                W32(kSelf + 0x50 + 8 * i, keys[i] == 0xFFFFFFF0u ? 0u : obj); // key 0xFFFFFFF0: an empty slot
                W32(obj + 8, keys[i]);
                W32(obj + 0x10, kTarget + i * 0x100u);
                W32(obj + 0x5C, 0x55550000u + i);
                W32(obj + 0x60, 0x66660000u + i);
                W32(obj + 0x64, 0x77770000u + i);
                W32(obj + 0x68, 0x88880000u + i);
                W32(obj + 0x6C, 0x99990000u + i);
                W32(obj + 0x70, 0u);
                W32(kTarget + i * 0x100u, 1u);                    // bit 0 of word 0 set
                W32(kTarget + i * 0x100u + kClrOff, 0xCCCC0000u + i);
            }
        }

        // Game_SetBit0ClearWordA0(target, 0) happened for slot i (the target's bit 0 cleared and its clear word zeroed)
        bool targetCleared(uint32_t i) { return R32(kTarget + i * 0x100u) == 0u && R32(kTarget + i * 0x100u + kClrOff) == 0u; }
        bool targetUntouched(uint32_t i) { return R32(kTarget + i * 0x100u) == 1u && R32(kTarget + i * 0x100u + kClrOff) == 0xCCCC0000u + i; }

        void testResetSlot()
        {
            const gptr<void> o(kSelf);
            PS2Runtime runtime;
            R5900Context &ctx = installContext();
            g_slotCheckpoints.clear();
            g_slotLoopCheckpoints.clear();
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &recordSlotCallerCheckpoint;
            struct RestoreService
            {
                ::ga2::abi::CheckpointService previous;
                ~RestoreService() { ::ga2::abi::g_checkpointService = previous; }
            } restore{oldService};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kResetCallPc = kAddr_Game_ResetSlotObjectByKey + 0x64u;
#else
            constexpr uint32_t kResetCallPc = kAddr_Game_ResetSlotObjectByKey + 0x68u;
#endif
            const uint32_t keys[8] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80};
            // a key matching slot 1: its words are reset, the others stay
            for (uint32_t m = 0; m < kSlotN; ++m)
            {
                slotsSetup(keys, 8);
                const uint32_t checkpointBegin = static_cast<uint32_t>(g_slotCheckpoints.size());
                const uint32_t loopBegin = static_cast<uint32_t>(g_slotLoopCheckpoints.size());
                runResetSlot(runtime, ctx, o, keys[m]);
                GA2T_CHECK(slotEdgesValid(checkpointBegin, 1u, kResetCallPc, 0x00EFFFF0u,
                                          kTarget + m * 0x100u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t kMismatchPc = kAddr_Game_ResetSlotObjectByKey + 0x4Cu;
                constexpr uint32_t kMismatchResume = kAddr_Game_ResetSlotObjectByKey + 0x1Cu;
#else
                constexpr uint32_t kMismatchPc = kAddr_Game_ResetSlotObjectByKey + 0x4Cu;
                constexpr uint32_t kMismatchResume = kAddr_Game_ResetSlotObjectByKey + 0x1Cu;
#endif
                GA2T_CHECK(slotLoopsValid(loopBegin, m, kMismatchPc, kMismatchResume, 0x00F00000u, 0x10u));
                GA2T_CHECK(resetLoopStateValid(loopBegin, m));
                for (uint32_t i = 0; i < 8; ++i)
                {
                    const uint32_t obj = kObjs + i * 0x100u;
                    if (i == m)
                    {
#if GA2_DISC_IS(EIGOU_1)
                        GA2T_CHECK(R32(obj + 0x60) == 0xFFFFFFFFu && R32(obj + 0x64) == 0u && R32(obj + 0x68) == 0u);
                        GA2T_CHECK(R32(obj + 0x5C) == 0x55550000u + i && R32(obj + 0x6C) == 0x99990000u + i);
#else
                        GA2T_CHECK(R32(obj + 0x5C) == 0xFFFFFFFFu && R32(obj + 0x60) == 0u && R32(obj + 0x64) == 0u);
                        GA2T_CHECK(R32(obj + 0x68) == 0x88880000u + i);
#endif
                        GA2T_CHECK(targetCleared(i));
                    }
                    else
                    {
                        GA2T_CHECK(R32(obj + 0x5C) == 0x55550000u + i && R32(obj + 0x60) == 0x66660000u + i && R32(obj + 0x64) == 0x77770000u + i);
                        GA2T_CHECK(R32(obj + 0x68) == 0x88880000u + i && targetUntouched(i));
                    }
                }
            }
            // a key matching only a slot beyond the walked range: nothing changes
            {
                slotsSetup(keys, 8);
                const uint32_t loopBegin = static_cast<uint32_t>(g_slotLoopCheckpoints.size());
                runResetSlot(runtime, ctx, o, keys[kSlotN]);
                GA2T_CHECK(slotLoopsValid(loopBegin, kSlotN,
                                          kAddr_Game_ResetSlotObjectByKey + 0x4Cu,
                                          kAddr_Game_ResetSlotObjectByKey + 0x1Cu,
                                          0x00F00000u, 0x10u));
                GA2T_CHECK(resetLoopStateValid(loopBegin, kSlotN));
                for (uint32_t i = 0; i < 8; ++i)
                    GA2T_CHECK(R32(kObjs + i * 0x100u + 0x5C) == 0x55550000u + i && targetUntouched(i));
            }
            // an unknown key; the key compare is 64 bit against the sign-extended word
            {
                slotsSetup(keys, 8);
                runResetSlot(runtime, ctx, o, 0x100000000ll + 0x10);
                runResetSlot(runtime, ctx, o, -1);
                runResetSlot(runtime, ctx, o, 0x99);
                for (uint32_t i = 0; i < 8; ++i)
                    GA2T_CHECK(R32(kObjs + i * 0x100u + 0x5C) == 0x55550000u + i && targetUntouched(i));
                const uint32_t k2[8] = {0x80000000u, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80};
                slotsSetup(k2, 8);
                runResetSlot(runtime, ctx, o, 0x80000000ll); // +2^31 does not equal the sign-extended -2^31
                GA2T_CHECK(targetUntouched(0));
                runResetSlot(runtime, ctx, o, -0x80000000ll);
                GA2T_CHECK(targetCleared(0));
            }
            // empty slots are skipped; the first of two equal keys is the one reset (all but eigou-1 stop; eigou-1's reset stops too)
            {
                const uint32_t k3[8] = {0xFFFFFFF0u, 0x20, 0x20, 0x40, 0x50, 0x60, 0x70, 0x80};
                slotsSetup(k3, 8);
                const uint32_t loopBegin = static_cast<uint32_t>(g_slotLoopCheckpoints.size());
                runResetSlot(runtime, ctx, o, 0x20);
                GA2T_CHECK(slotLoopsValid(loopBegin, 1u, kAddr_Game_ResetSlotObjectByKey + 0x34u,
                                          kAddr_Game_ResetSlotObjectByKey + 0x18u, 0x00F00000u, 0x10u));
                GA2T_CHECK(resetLoopStateValid(loopBegin, 1u, true));
                GA2T_CHECK(targetUntouched(0) && targetCleared(1) && targetUntouched(2));
            }
            // a null target object: zettai and mugen-2 still call Game_SetBit0ClearWordA0 (on address 0), the others skip the call
            {
                slotsSetup(keys, 8);
                W32(kObjs + 0x10, 0u);
                W32(0u, 1u);
                W32(kClrOff, 0xABCDu);
                runResetSlot(runtime, ctx, o, keys[0]);
                GA2T_CHECK(R32(kObjs + 0x5C) == 0xFFFFFFFFu || R32(kObjs + 0x60) == 0xFFFFFFFFu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                GA2T_CHECK(R32(0u) == 0u && R32(kClrOff) == 0u);
#else
                GA2T_CHECK(R32(0u) == 1u && R32(kClrOff) == 0xABCDu);
#endif
            }
        }

        void testSetSlotState()
        {
            const gptr<void> o(kSelf);
            PS2Runtime runtime;
            R5900Context &ctx = installContext();
            g_slotCheckpoints.clear();
            g_slotLoopCheckpoints.clear();
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &recordSlotCallerCheckpoint;
            struct RestoreService
            {
                ::ga2::abi::CheckpointService previous;
                ~RestoreService() { ::ga2::abi::g_checkpointService = previous; }
            } restore{oldService};
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kStateCallPc = kAddr_Game_SetSlotObjectState + 0x88u;
            constexpr uint32_t kStateCallerSp = 0x00EFFFB0u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kStateCallPc = kAddr_Game_SetSlotObjectState + 0x4Cu;
            constexpr uint32_t kStateCallerSp = 0x00EFFFF0u;
#else
            constexpr uint32_t kStateCallPc = kAddr_Game_SetSlotObjectState + 0x50u;
            constexpr uint32_t kStateCallerSp = 0x00EFFFF0u;
#endif
            const uint32_t keys[8] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80};
            // record target for index k: record = base + 0x20 k, the byte at +0x10 is below the limit 0xFF: record + 0x10
            auto target = [](uint32_t k) { return kRecs + 0x20u * k + 0x10u; };
            // (slot object words: eigou-1: index +0x60, value +0x64, 0 at +0x6c, target at +0x68; others: value +0x60, index +0x5c, 0 at +0x68, target at +0x64)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kIdxOff = 0x60, kValOff = 0x64, kTgtOff = 0x68, kZeroOff = 0x6C;
#else
            constexpr uint32_t kIdxOff = 0x5C, kValOff = 0x60, kTgtOff = 0x64, kZeroOff = 0x68;
#endif
            for (int64_t index : std::initializer_list<int64_t>{0ll, 3ll, 7ll, 0x100000002ll, 0x00000000FFFFFFFFll})
            {
                for (uint32_t m : {0u, 1u, kSlotN - 1})
                {
                    slotsSetup(keys, 8);
                    const uint32_t loopBegin = static_cast<uint32_t>(g_slotLoopCheckpoints.size());
                    const uint32_t callBegin = static_cast<uint32_t>(g_slotCheckpoints.size());
                    const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
                    runSetSlotState(runtime, ctx, o, keys[m], index, 0xCAFE0001u);
#if GA2_DISC_IS(EIGOU_1)
                    constexpr uint32_t kExpectedLoops = kSlotN - 1u;
                    constexpr uint32_t kLoopBranch = kAddr_Game_SetSlotObjectState + 0xB4u;
                    constexpr uint32_t kLoopResume = kAddr_Game_SetSlotObjectState + 0x48u;
                    constexpr uint32_t kLoopStrictCycles = 0u;
#else
                    const uint32_t kExpectedLoops = m;
                    constexpr uint32_t kLoopBranch = kAddr_Game_SetSlotObjectState + 0x88u;
                    constexpr uint32_t kLoopResume = kAddr_Game_SetSlotObjectState + 0x20u;
                    constexpr uint32_t kLoopStrictCycles = 1u;
#endif
                    GA2T_CHECK(slotLoopsValid(loopBegin, kExpectedLoops, kLoopBranch, kLoopResume,
                                              0x00F00000u, kStateCallerSp == 0x00EFFFB0u ? 0x50u : 0x10u,
                                              kLoopStrictCycles != 0u));
                    GA2T_CHECK(slotLoopWalkStateValid(loopBegin, kExpectedLoops, kSlotN));
                    GA2T_CHECK(recordTargetEdgeValid(callBegin, index,
                                                      0x00F00000u, kStateCallerSp == 0x00EFFFB0u ? 0x50u : 0x10u,
                                                      cyclesBefore, m));
                    const uint32_t obj = kObjs + m * 0x100u;
                    const uint32_t lowIdx = static_cast<uint32_t>(index);
                    // The caller's DADDU forwards full a2/a1. Non-Zettai C00679 compares that
                    // signed 64-bit lane to count before MULT consumes the low word; Zettai has no clamp.
                    int64_t effectiveIndex = index;
#if !GA2_DISC_IS(ZETTAI)
                    if (effectiveIndex >= 10)
                        effectiveIndex = 0;
#endif
                    const uint32_t effectiveLowIdx = static_cast<uint32_t>(effectiveIndex);
                    // For -1 the full signed compare succeeds, so its low word still drives MULT.
                    const uint32_t expTgt = kRecs + 0x20u * effectiveLowIdx + 0x10u;
                    GA2T_CHECK(R32(obj + kIdxOff) == lowIdx && R32(obj + kValOff) == 0xCAFE0001u && R32(obj + kTgtOff) == expTgt);
                    GA2T_CHECK(R32(obj + kZeroOff) == 0u);
                    GA2T_CHECK(targetUntouched(m));
                    for (uint32_t i = 0; i < 8; ++i)
                    {
                        if (i == m)
                            continue;
                        const uint32_t ob = kObjs + i * 0x100u;
                        GA2T_CHECK(R32(ob + 0x5C) == 0x55550000u + i && R32(ob + 0x60) == 0x66660000u + i && R32(ob + 0x64) == 0x77770000u + i &&
                                   R32(ob + 0x68) == 0x88880000u + i && R32(ob + 0x6C) == 0x99990000u + i);
                    }
                }
            }
            // The C00679 JAL checkpoint is a live guest entry: a scheduler edit to a1 changes the lookup.
            {
                slotsSetup(keys, 8);
                const uint32_t callBegin = static_cast<uint32_t>(g_slotCheckpoints.size());
                const uint32_t loopBegin = static_cast<uint32_t>(g_slotLoopCheckpoints.size());
                const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
                g_recordIndexAfterMutation = 2u;
                g_mutateRecordIndexAtCheckpoint = true;
                runSetSlotState(runtime, ctx, o, keys[0], 0, 0xCAFE0002u);
                GA2T_CHECK(!g_mutateRecordIndexAtCheckpoint);
                GA2T_CHECK(recordTargetEdgeValid(callBegin, 0, 0x00F00000u,
                                                  kStateCallerSp == 0x00EFFFB0u ? 0x50u : 0x10u,
                                                  cyclesBefore, 0u));
                GA2T_CHECK(R32(kObjs + kTgtOff) == kRecs + 0x50u);
#if GA2_DISC_IS(EIGOU_1)
                GA2T_CHECK(slotLoopsValid(loopBegin, kSlotN - 1u,
                                          kAddr_Game_SetSlotObjectState + 0xB4u,
                                          kAddr_Game_SetSlotObjectState + 0x48u,
                                          0x00F00000u, 0x50u, false));
                for (uint32_t i = 0; i < kSlotN - 1u; ++i)
                    GA2T_CHECK(g_slotLoopCheckpoints[loopBegin + i].a1 == 2u);
#endif
            }
            (void)target;
            // negative index (sign bit of all 64 bits): the reset
            for (int64_t index : std::initializer_list<int64_t>{-1ll, -0x100000000ll, INT64_MIN, -0x7FFFFFFFll})
            {
                slotsSetup(keys, 8);
                const uint32_t checkpointBegin = static_cast<uint32_t>(g_slotCheckpoints.size());
                const uint32_t loopBegin = static_cast<uint32_t>(g_slotLoopCheckpoints.size());
                runSetSlotState(runtime, ctx, o, keys[1], index, 0xCAFE0001u);
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kNegLoops = kSlotN - 1u;
                constexpr uint32_t kLoopBranch = kAddr_Game_SetSlotObjectState + 0xB4u;
                constexpr uint32_t kLoopResume = kAddr_Game_SetSlotObjectState + 0x48u;
#else
                constexpr uint32_t kNegLoops = 1u;
                constexpr uint32_t kLoopBranch = kAddr_Game_SetSlotObjectState + 0x88u;
                constexpr uint32_t kLoopResume = kAddr_Game_SetSlotObjectState + 0x20u;
#endif
                GA2T_CHECK(slotLoopsValid(loopBegin, kNegLoops, kLoopBranch, kLoopResume,
                                          0x00F00000u, kStateCallerSp == 0x00EFFFB0u ? 0x50u : 0x10u,
                                          !GA2_DISC_IS(EIGOU_1)));
#if GA2_DISC_IS(EIGOU_1)
                GA2T_CHECK(slotLoopWalkStateValid(loopBegin, kNegLoops, kSlotN));
#endif
                GA2T_CHECK(slotEdgesValid(checkpointBegin, 1u, kStateCallPc, kStateCallerSp,
                                          kTarget + 0x100u));
                const uint32_t obj = kObjs + 0x100u;
#if GA2_DISC_IS(EIGOU_1)
                GA2T_CHECK(R32(obj + 0x60) == 0xFFFFFFFFu && R32(obj + 0x64) == 0u && R32(obj + 0x68) == 0u && R32(obj + 0x6C) == 0x99990001u);
#else
                GA2T_CHECK(R32(obj + 0x5C) == 0xFFFFFFFFu && R32(obj + 0x60) == 0u && R32(obj + 0x64) == 0u && R32(obj + 0x68) == 0x88880001u);
#endif
                GA2T_CHECK(targetCleared(1) && targetUntouched(0) && targetUntouched(2));
            }
            // a key that matches nothing / beyond the range / 64-bit compare
            {
                slotsSetup(keys, 8);
                const uint32_t loopBegin = static_cast<uint32_t>(g_slotLoopCheckpoints.size());
                runSetSlotState(runtime, ctx, o, 0x100000000ll + 0x10, 2, 7u);
                runSetSlotState(runtime, ctx, o, keys[kSlotN], 2, 7u);
                runSetSlotState(runtime, ctx, o, -0x10ll, -1, 7u);
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kMissLoops = 3u * (kSlotN - 1u);
                constexpr uint32_t kMissBranch = kAddr_Game_SetSlotObjectState + 0xB4u;
                constexpr uint32_t kMissResume = kAddr_Game_SetSlotObjectState + 0x48u;
#else
                constexpr uint32_t kMissLoops = 3u * (kSlotN - 1u);
                constexpr uint32_t kMissBranch = kAddr_Game_SetSlotObjectState + 0x88u;
                constexpr uint32_t kMissResume = kAddr_Game_SetSlotObjectState + 0x20u;
#endif
                GA2T_CHECK(slotLoopsValid(loopBegin, kMissLoops, kMissBranch, kMissResume,
                                          0x00F00000u, kStateCallerSp == 0x00EFFFB0u ? 0x50u : 0x10u));
                for (uint32_t i = 0; i < 8; ++i)
                    GA2T_CHECK(R32(kObjs + i * 0x100u + 0x5C) == 0x55550000u + i && R32(kObjs + i * 0x100u + 0x60) == 0x66660000u + i && targetUntouched(i));
            }
            // several slots with the same key: the first only (eigou-1 continues through all slots), empty slots skipped
            {
                const uint32_t k3[8] = {0xFFFFFFF0u, 0x20, 0x20, 0x40, 0x50, 0x60, 0x70, 0x80};
                slotsSetup(k3, 8);
                runSetSlotState(runtime, ctx, o, 0x20, 4, 0x1111u);
                GA2T_CHECK(R32(kObjs + 0x100 + kIdxOff) == 4u);
#if GA2_DISC_IS(EIGOU_1)
                GA2T_CHECK(R32(kObjs + 0x200 + kIdxOff) == 4u);
#else
                GA2T_CHECK(R32(kObjs + 0x200 + kIdxOff) == 0x55550002u);
#endif
            }
            // a null target object with a negative index (the call is made on zettai and mugen-2 only)
            {
                slotsSetup(keys, 8);
                W32(kObjs + 0x10, 0u);
                W32(0u, 1u);
                W32(kClrOff, 0xABCDu);
                runSetSlotState(runtime, ctx, o, keys[0], -5, 1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                GA2T_CHECK(R32(0u) == 0u && R32(kClrOff) == 0u);
#else
                GA2T_CHECK(R32(0u) == 1u && R32(kClrOff) == 0xABCDu);
#endif
            }
#if GA2_DISC_IS(EIGOU_1)
            // eigou-1: a slot whose word +0x70 is set is taken whatever its key; the others only by key
            {
                slotsSetup(keys, 8);
                W32(kObjs + 2 * 0x100 + 0x70, 1u);
                runSetSlotState(runtime, ctx, o, keys[4], 5, 0x4321u);
                GA2T_CHECK(R32(kObjs + 2 * 0x100 + 0x60) == 5u && R32(kObjs + 2 * 0x100 + 0x64) == 0x4321u);
                GA2T_CHECK(R32(kObjs + 4 * 0x100 + 0x60) == 5u && R32(kObjs + 4 * 0x100 + 0x64) == 0x4321u);
                GA2T_CHECK(R32(kObjs + 0x60) == 0x66660000u && R32(kObjs + 0x100 + 0x60) == 0x66660001u && R32(kObjs + 3 * 0x100 + 0x60) == 0x66660003u);
                // negative index: the slot with +0x70 set is reset too, the call is made only with a target
                slotsSetup(keys, 8);
                W32(kObjs + 0x70, 0x80000000u);
                W32(kObjs + 0x10, 0u);
                runSetSlotState(runtime, ctx, o, keys[3], -1, 0x4321u);
                GA2T_CHECK(R32(kObjs + 0x60) == 0xFFFFFFFFu && R32(kObjs + 0x64) == 0u && R32(kObjs + 0x68) == 0u);
                GA2T_CHECK(R32(kObjs + 3 * 0x100 + 0x60) == 0xFFFFFFFFu && targetCleared(3) && targetUntouched(1));
            }
            // Each eligible Eigou-1 slot takes its own C03313 JAL checkpoint on the negative-index path.
            {
                slotsSetup(keys, 8);
                W32(kObjs + 0x100 + 0x70, 1u);
                W32(kObjs + 4 * 0x100 + 0x70, 1u);
                const uint32_t checkpointBegin = static_cast<uint32_t>(g_slotCheckpoints.size());
                runSetSlotState(runtime, ctx, o, keys[3], -1, 0x4321u);
                const uint32_t targets[] = {kTarget + 0x100u, kTarget + 0x300u, kTarget + 0x400u};
                GA2T_CHECK(g_slotCheckpoints.size() == checkpointBegin + 6u);
                for (uint32_t i = 0; i < 3u; ++i)
                    GA2T_CHECK(slotEdgesValid(checkpointBegin + i * 2u, 1u, kStateCallPc, kStateCallerSp, targets[i], false));
                GA2T_CHECK(R32(kObjs + 0x100 + 0x60) == 0xFFFFFFFFu && targetCleared(1));
                GA2T_CHECK(R32(kObjs + 3 * 0x100 + 0x60) == 0xFFFFFFFFu && targetCleared(3));
                GA2T_CHECK(R32(kObjs + 4 * 0x100 + 0x60) == 0xFFFFFFFFu && targetCleared(4));
            }
#endif
        }

        void testSummarise()
        {
            if constexpr (!kOnDisc_Game_SummariseSlots)
                return;
            const gptr<void> o(kSelf);
            const uint32_t patterns[] = {0u, 0x02u, 0x10u, 0x04u, 0x20u, 0x36u, 0xFFFFFFFFu, 0x80000000u, 0x08u, 0x01u};
            for (uint32_t p : patterns)
            {
                for (uint32_t w70 : {0u, 5u})
                {
                    installArena();
                    for (uint32_t i = 0; i < 8; ++i)
                    {
                        const uint32_t obj = kObjs + i * 0x100u;
                        const uint32_t target = kTarget + i * 0x100u;
                        const uint32_t cgo = kTab + i * 0x100u;
                        if (i == 1)
                        {
                            W32(kSelf + 0x50 + 8 * i, 0u); // an empty slot
                            continue;
                        }
                        W32(kSelf + 0x50 + 8 * i, obj);
                        W32(obj + 4, kMgr);
                        W32(obj + 8, 0xABC00000u + i * 0x11111u);
                        W32(obj + 0xC, 0xC0DE0000u + i);
                        W32(obj + 0x10, (i == 2) ? 0u : target); // slot 2: no target object
                        W32(obj + 0x18, cgo);
                        W32(obj + 0x70, (i == 3) ? w70 : 0u);
                        W32(cgo + 0xC, (i == 0) ? 0x4B5u : (i == 3 ? 0x10u : 0x4B0u + 0x70u + i));
                        W32(target, (i == 3) ? p : 0u);
                    }
                    for (uint32_t i = 0; i < 16; ++i)
                        *mem(kBuf + i) = 0xEE;
                    for (uint32_t i = 0; i < 80; ++i)
                        *mem(kBuf + 16 + i) = 0xEE;
                    Game_SummariseSlots(o, gptr<void>(kBuf));
                    // slot 0: no flags (its target word is zero), id 0x4B5 -> 5
                    GA2T_CHECK(R32(kBuf + 0) == 0xC0DE0000u && R16(kBuf + 4) == 0x0000u && R8(kBuf + 6) == 5 && R8(kBuf + 7) == 0);
                    // slot 1: empty
                    GA2T_CHECK(R32(kBuf + 8) == 0u && R16(kBuf + 12) == 0xFFFFu && R8(kBuf + 14) == 0 && R8(kBuf + 15) == 0);
                    // slot 2: no target pointer: no bits (bit 8 / 0x10 only from the word +0x70 which is 0)
                    GA2T_CHECK(R32(kBuf + 16) == 0xC0DE0002u && R8(kBuf + 16 + 6) == 0x72 && R8(kBuf + 16 + 7) == 0);
                    // slot 3: the id 0x10 -> low byte of 0x10 - 0x4B0 = 0x60; flags from the pattern
                    uint32_t flags = 0;
                    if (p & 2u) flags |= 1u;
                    if (p & 0x10u) flags |= 2u;
                    if (p & 4u) flags |= 4u;
#if GA2_DISC_IS(EIGOU_1)
                    if (p & 0x20u) flags |= 8u;
                    if (w70 != 0) flags |= 0x10u;
#endif
                    GA2T_CHECK(R32(kBuf + 24) == 0xC0DE0003u && R8(kBuf + 24 + 6) == 0x60 && R8(kBuf + 24 + 7) == flags);
                    GA2T_CHECK(R16(kBuf + 24 + 4) == static_cast<uint16_t>(0xABC00000u + 3 * 0x11111u));
                    GA2T_CHECK(R16(kBuf + 4) == static_cast<uint16_t>(0xABC00000u));
                    // slots beyond the walked count are not written
                    bool untouched = true;
                    for (uint32_t i = kSlotN * 8; i < 96; ++i)
                        untouched = untouched && *mem(kBuf + i) == 0xEE;
                    GA2T_CHECK(untouched);
                    // the remaining slots (4, 5 on eigou-1): flags zero here (zero target words)
                    for (uint32_t s = 4; s < kSlotN; ++s)
                        GA2T_CHECK(R32(kBuf + s * 8) == 0xC0DE0000u + s && R8(kBuf + s * 8 + 7) == 0);
                }
            }
        }

    }

    int runWt15Small()
    {
        installArena();
        const int before = counters().failures;
        testSmall();
        testWrappers();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt15Small);

    int runWt15Cg()
    {
        installArena();
        const int before = counters().failures;
        testCgPairs();
        testStartOnModeChange();
        testStepAngle();
        testStepFade();
        testSeekStream();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt15Cg);

    int runWt15Slots()
    {
        installArena();
        const int before = counters().failures;
        testResetSlot();
        testSetSlotState();
        testSummarise();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt15Slots);
} // namespace tests
GA2_END_DISC_NS
