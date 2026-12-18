// r4 recheck: the jump-table cases of the AXL map plugin selectors C04936 / C04956 / C04980. The table words and the seven case
// blocks (entry + 0x30 .. + 0x60, each `jr ra` with the result in its delay slot) were read from every disc's executable: 35 words
// indexed by selector - 1, identical on all five discs. Selector 1 -> +0x30 (0), 2 -> +0x38 (1), 3 -> +0x48 (3), 0x12 and 0x22 ->
// +0x40 (2), 0x13 -> +0x50 (4), 0x23 -> +0x58 (5); every other table word and every out-of-range selector reaches +0x60 (-1).
// The expected values below come from that table, not from the native.
#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kOut = 0x00100000u;
        uint32_t get32(uint32_t p) { uint32_t v; std::memcpy(&v, mem(p), 4); return v; }
        void set(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
        uint64_t get(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct Expect { uint32_t target; int32_t result; };
        // The case block and result the table gives for a selector in 1..0x23 (the words of the original's table).
        Expect tableCase(uint32_t selector)
        {
            switch (selector)
            {
            case 1: return {0x30u, 0};
            case 2: return {0x38u, 1};
            case 3: return {0x48u, 3};
            case 0x12: case 0x22: return {0x40u, 2};
            case 0x13: return {0x50u, 4};
            case 0x23: return {0x58u, 5};
            default: return {0x60u, -1};
            }
        }

        struct FnCase { int32_t (*fn)(int32_t, gptr<uint32_t>); uint32_t entry; };
        constexpr FnCase kFunctions[] = {
            {Axl_MapPluginSelector_C04936, kAddr_Axl_MapPluginSelector_C04936},
            {Axl_MapPluginSelector_C04956, kAddr_Axl_MapPluginSelector_C04956},
            {Axl_MapPluginSelector_C04980, kAddr_Axl_MapPluginSelector_C04980},
        };

        // One call with the context at the entry (as a guest caller leaves it): result, the stored size word and the registers
        // the listing leaves (a0 = selector - 1 as a sign-extended word, v1 = the table word or 0, v0, and the case block's jr ra).
        void checkOne(const FnCase &f, uint32_t selector)
        {
            installArena();
            ::ga2::g_env.runtime = nullptr;
            std::memset(mem(kOut), 0xa5, 8u);
            auto &ctx = installContext();
            ctx.pc = f.entry; ctx.branch_pc = 0xdeadbeefu; ctx.in_delay_slot = true;
            set(ctx, 4, selector); set(ctx, 5, kOut); set(ctx, 31, 0x1fffc0u);
            const uint32_t index = selector - 1u;
            const bool inTable = index < 0x23u;
            const Expect e = inTable ? tableCase(selector) : Expect{0x60u, -1};
            GA2T_CHECK(f.fn(static_cast<int32_t>(selector), gptr<uint32_t>(kOut)) == e.result);
            GA2T_CHECK(get32(kOut) == 0x6db0u);          // the delay-slot store happens on every path
            GA2T_CHECK(get32(kOut + 4u) == 0xa5a5a5a5u);
            GA2T_CHECK(get(ctx, 4) == sx(index));
            GA2T_CHECK(get(ctx, 3) == (inTable ? sx(f.entry + e.target) : 0u));
            GA2T_CHECK(get(ctx, 2) == sx(static_cast<uint32_t>(e.result)));
            GA2T_CHECK(ctx.branch_pc == f.entry + e.target && ctx.pc == 0x1fffc0u && !ctx.in_delay_slot);
        }

        void testSelectorTable()
        {
            for (const auto &f : kFunctions)
            {
                // every table index and well past it: the unlisted table words are the -1 block, as are 0 (index -1), the
                // first selector past the table (0x24) and the extremes
                for (uint32_t selector = 0; selector <= 0x40u; ++selector)
                    checkOne(f, selector);
                for (const uint32_t selector : {0x7fffffffu, 0x80000000u, 0x80000001u, 0xfffffffeu, 0xffffffffu})
                    checkOne(f, selector);
            }
        }
    }

    int runWR4SelectorTests()
    {
        const int before = counters().failures;
        testSelectorTable();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWR4SelectorTests);
}
GA2_END_DISC_NS
