// Art-free test of the wave t95 guarded RTTI initializers C06666 (Common_SiTypeInfoTypeInfo_C06666) and C06668
// (Common_ClassTypeInfoTypeInfo_C06668), src/lib/w_t95_rtti.cpp, compiled once per disc (adapted from the t81 test of the same shape,
// C06663, whose object is the base here). Expected values come from each disc's instruction listing (dossier): the operands (object, name, base),
// the entry offsets of the two dispatch checkpoints (+0x1c for the base initializer C06663, +0x34 for the si constructor; the
// returns +0x24 and +0x3c) and the frame stores. The base object (C06663's) is made initialized beforehand, so the first callee
// returns at once and only the dispatch checkpoint of the JAL is charged.
#include "ga2gen.h"

#include "test_support.h"

#include <array>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kEntrySp = 0x00180000u;
        constexpr uint32_t kReturnPc = 0x00123450u;

        struct Operands
        {
            uint32_t object, name, base, vtable;
        };
        // listing: lui v0 / addiu s0 (the object), lui a1 / addiu a1 (the name), lui a2 / addiu a2 (the base = C06663's object); the
        // vtable word is the one the si constructor stores at +4 (C05573)
#if GA2_DISC_IS(ZETTAI)
        constexpr Operands kSi{0x00839880u, 0x004e5058u, 0x00839870u, 0x002d66b0u}, kClass{0x00839890u, 0x004e5070u, 0x00839870u, 0x002d66b0u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr Operands kSi{0x00557440u, 0x00502c28u, 0x00557430u, 0x002f2ec8u}, kClass{0x00557450u, 0x00502c40u, 0x00557430u, 0x002f2ec8u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr Operands kSi{0x0083b510u, 0x004e6cf8u, 0x0083b500u, 0x002d81f8u}, kClass{0x0083b520u, 0x004e6d10u, 0x0083b500u, 0x002d81f8u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Operands kSi{0x00565ce0u, 0x00511498u, 0x00565cd0u, 0x00301108u}, kClass{0x00565cf0u, 0x005114b0u, 0x00565cd0u, 0x00301108u};
#else
        constexpr Operands kSi{0x005588c0u, 0x005040b8u, 0x005588b0u, 0x002f3f88u}, kClass{0x005588d0u, 0x005040d0u, 0x005588b0u, 0x002f3f88u};
#endif

        struct Checkpoint
        {
            uint32_t pc, branchPc;
            std::array<uint64_t, 32> low;
            std::array<uint64_t, 2> frame;
        };
        std::vector<Checkpoint> g_cp;

        uint64_t scalar(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        uint64_t upperOf(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(c.r[r], 8))); }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        bool checkpoint(PS2Runtime &, R5900Context *ctx)
        {
            Checkpoint c{};
            c.pc = ctx->pc;
            c.branchPc = ctx->branch_pc;
            for (unsigned i = 0; i < 32; ++i)
                c.low[i] = scalar(*ctx, i);
            const uint32_t sp = static_cast<uint32_t>(c.low[29]);
            c.frame[0] = ::ga2::load<uint64_t>(sp);
            c.frame[1] = ::ga2::load<uint64_t>(sp + 8u);
            g_cp.push_back(c);
            return true;
        }

        void seed(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned i = 0; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(static_cast<int64_t>(0xabc0000000000000ull | (uint64_t(i) << 32) | i),
                                          static_cast<int64_t>(0x1234000000000000ull | (uint64_t(i) << 32) | (i + 1u)));
            ::ga2::abi::setScalarReg(ctx.r[2], 0x1122334455667788ull);
            ::ga2::abi::setScalarReg(ctx.r[29], kEntrySp);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturnPc);
            ctx.pc = 0x00100000u;
        }

        void runOne(uint32_t guard, const Operands &k, uint32_t entry, ::ga2::gptr<void> (*fn)())
        {
            ::ga2test::installArena();
            std::memset(::ga2test::mem(k.object), 0x6d, 16);
            std::memset(::ga2test::mem(k.base), 0x5e, 16);
            ::ga2::store<uint32_t>(k.object, guard);
            ::ga2::store<uint32_t>(k.base, 0x80000000u); // the type_info base object is initialized: its initializer returns at once
            R5900Context ctx{};
            seed(ctx);
            std::array<uint64_t, 32> before{};
            std::array<uint64_t, 32> upper{};
            for (unsigned i = 0; i < 32; ++i)
            {
                before[i] = scalar(ctx, i);
                upper[i] = upperOf(ctx, i);
            }
            const uint32_t initial[4] = {::ga2::load<uint32_t>(k.object), ::ga2::load<uint32_t>(k.object + 4u),
                                         ::ga2::load<uint32_t>(k.object + 8u), ::ga2::load<uint32_t>(k.object + 12u)};
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &checkpoint;
            PS2Runtime runtime;
            runtime.eeScheduler().postEvent({EeEventType::ExternalWake, 0u, 0u});
            const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
            g_cp.clear();
            const auto passthrough = fn; // callin takes the function as a template argument: the two cases below select it
            if (passthrough == &Common_SiTypeInfoTypeInfo_C06666)
                ::ga2::abi::callin<&Common_SiTypeInfoTypeInfo_C06666, 0u>(::ga2::g_arena, &ctx, &runtime);
            else
                ::ga2::abi::callin<&Common_ClassTypeInfoTypeInfo_C06668, 0u>(::ga2::g_arena, &ctx, &runtime);
            const uint64_t cyclesAfter = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::g_checkpointService = oldService;

            const bool fresh = guard == 0u;
            // fresh: the JAL to the type_info initializer and the JAL to the si constructor, 8 cycles each
            GA2T_CHECK(g_cp.size() == (fresh ? 2u : 0u));
            GA2T_CHECK(cyclesAfter - cyclesBefore == (fresh ? 16u : 0u));
            GA2T_CHECK(scalar(ctx, 2) == sx(k.object));
            GA2T_CHECK(ctx.pc == kReturnPc);
            GA2T_CHECK(ctx.branch_pc == entry + 0x48u);
            GA2T_CHECK(scalar(ctx, 29) == kEntrySp);
            GA2T_CHECK(scalar(ctx, 31) == kReturnPc);
            GA2T_CHECK(scalar(ctx, 16) == before[16]);
            for (unsigned i = 0; i < 32; ++i)
            {
                GA2T_CHECK(upperOf(ctx, i) == upper[i]);
                if (i == 2 || i == 3 || i == 4 || i == 5 || i == 6 || i == 7)
                    continue;
                GA2T_CHECK(scalar(ctx, i) == before[i]);
            }
            GA2T_CHECK(scalar(ctx, 7) == before[7]);
            if (fresh)
            {
                GA2T_CHECK(scalar(ctx, 4) == sx(k.object));
                GA2T_CHECK(scalar(ctx, 5) == sx(k.name));
                GA2T_CHECK(scalar(ctx, 6) == sx(k.base));
                GA2T_CHECK(::ga2::load<uint32_t>(k.object) == k.name);
                GA2T_CHECK(::ga2::load<uint32_t>(k.object + 4u) == k.vtable);
                GA2T_CHECK(::ga2::load<uint32_t>(k.object + 8u) == k.base);
                GA2T_CHECK(::ga2::load<uint32_t>(k.object + 12u) == initial[3]);
                GA2T_CHECK(::ga2::load<uint32_t>(k.base) == 0x80000000u);
                if (g_cp.size() == 2u)
                {
                    // the first JAL (entry + 0x1c, nop delay slot) to the base initializer C06663 returns to entry + 0x24; s0 holds the object, the
                    // frame holds the caller's s0 and ra
                    GA2T_CHECK(g_cp[0].pc == kAddr_Common_UserTypeInfoTypeInfo_C06663);
                    GA2T_CHECK(g_cp[0].branchPc == entry + 0x14u); // the JAL at +0x1c has a nop delay slot: the last branch left is the BNEZ at +0x14
                    GA2T_CHECK(g_cp[0].low[31] == sx(entry + 0x24u));
                    GA2T_CHECK(g_cp[0].low[16] == sx(k.object));
                    GA2T_CHECK(g_cp[0].low[29] == kEntrySp - 0x10u);
                    GA2T_CHECK(g_cp[0].low[3] == 0u);
                    GA2T_CHECK(g_cp[0].frame[0] == before[16]);
                    GA2T_CHECK(g_cp[0].frame[1] == before[31]);
                    // the second JAL (entry + 0x34) to the si constructor returns to entry + 0x3c with a0 = the object (delay slot),
                    // a1 = name, a2 = base; v0 holds what the first callee returned (the base object)
                    GA2T_CHECK(g_cp[1].pc == kAddr_Abi_SiTypeInfoInitialize);
                    GA2T_CHECK(g_cp[1].branchPc == entry + 0x34u);
                    GA2T_CHECK(g_cp[1].low[31] == sx(entry + 0x3cu));
                    GA2T_CHECK(g_cp[1].low[2] == sx(k.base));
                    GA2T_CHECK(g_cp[1].low[4] == sx(k.object));
                    GA2T_CHECK(g_cp[1].low[5] == sx(k.name));
                    GA2T_CHECK(g_cp[1].low[6] == sx(k.base));
                    GA2T_CHECK(g_cp[1].low[16] == sx(k.object));
                    GA2T_CHECK(g_cp[1].low[29] == kEntrySp - 0x10u);
                    GA2T_CHECK(g_cp[1].frame[0] == before[16]);
                    GA2T_CHECK(g_cp[1].frame[1] == before[31]);
                }
            }
            else
            {
                GA2T_CHECK(scalar(ctx, 3) == sx(guard));
                GA2T_CHECK(scalar(ctx, 4) == before[4]);
                GA2T_CHECK(scalar(ctx, 5) == before[5]);
                GA2T_CHECK(scalar(ctx, 6) == before[6]);
                for (unsigned i = 0; i < 4; ++i)
                    GA2T_CHECK(::ga2::load<uint32_t>(k.object + i * 4u) == (i == 0 ? guard : initial[i]));
            }
            // the two caller stack saves remain at entry sp - 16 and entry sp - 8 after the epilogue
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 0x10u) == before[16]);
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 8u) == before[31]);
        }
    }

    int runW95DerivedTypeInfo()
    {
        const int before = ::ga2test::counters().failures;
        for (const uint32_t guard : {0u, 0x80000000u, 1u})
        {
            runOne(guard, kSi, kAddr_Common_SiTypeInfoTypeInfo_C06666, &Common_SiTypeInfoTypeInfo_C06666);
            runOne(guard, kClass, kAddr_Common_ClassTypeInfoTypeInfo_C06668, &Common_ClassTypeInfoTypeInfo_C06668);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW95DerivedTypeInfo);
}
GA2_END_DISC_NS
