#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t self = 0x00090000u;
        constexpr uint32_t parent = 0x000a0000u;
        constexpr uint32_t pair = 0x000b0000u;
        constexpr uint32_t nested = 0x000c0000u;
        constexpr uint32_t stack = 0x01fc0000u;
        constexpr uint64_t ra = 0xabcdef0000100100ull;

        uint64_t get(const R5900Context &c, unsigned r)
        { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        void set(R5900Context &c, unsigned r, uint64_t v)
        { ::ga2::abi::setScalarReg(c.r[r], static_cast<int64_t>(v)); }
        uint64_t sx(uint32_t value)
        { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
        struct RuntimeNullScope
        {
            PS2Runtime *const prior=::ga2::g_env.runtime;
            RuntimeNullScope() { ::ga2::g_env.runtime=nullptr; }
            ~RuntimeNullScope() { ::ga2::g_env.runtime=prior; }
        };
        void initContext(R5900Context &c, uint32_t entry)
        {
            c = R5900Context{};
            for (unsigned r=1; r<32; ++r)
                c.r[r]=_mm_set_epi64x(0x1234000000000000ull|r,0x5678000000000000ull|r);
            set(c, 4u, self);
            set(c, 29u, stack);
            set(c, 31u, ra);
            c.pc=entry;
            c.branch_pc=0xdeadbeefu;
            c.in_delay_slot=true;
        }
        void checkReturn(const R5900Context &c, uint32_t branch)
        {
            GA2T_CHECK(c.pc == static_cast<uint32_t>(ra));
            GA2T_CHECK(c.branch_pc == branch);
            GA2T_CHECK(!c.in_delay_slot);
            GA2T_CHECK(get(c, 29u) == stack);
            GA2T_CHECK(get(c, 31u) == ra);
            GA2T_CHECK(::ga2::load<uint64_t>(stack-0x10u) == ra);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t modeOffset = GA2_DISC_IS(EIGOU_1) ? 0x4f0u : 0x450u;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t globalRoot = 0x002d2b40u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t globalRoot = 0x002e0bc0u;
#else
        constexpr uint32_t globalRoot = 0x002d3bc0u;
#endif

        void seedModeChain(int32_t word)
        {
            ::ga2::store<uint32_t>(globalRoot, parent);
            ::ga2::store<uint32_t>(parent+0xcu, pair);
            ::ga2::store<uint32_t>(pair+0xcu, nested);
            ::ga2::store<int32_t>(nested+0x184u, word);
        }
        void runModeCase(uint32_t mode, int32_t word, uint32_t expected, bool getter)
        {
            ::ga2test::installArena();
            ::ga2::store<uint32_t>(self+modeOffset,mode);
            seedModeChain(word);
            auto &c=::ga2test::installContext();
            initContext(c,kAddr_Game_ModeAllows_C01725);
            set(c,5u,0x1122334455667788ull);
            set(c,6u,0x8877665544332211ull);
            GA2T_CHECK(Game_ModeAllows_C01725(::ga2::gptr<void>{self})==expected);
            GA2T_CHECK(get(c,2u)==sx(expected));
            GA2T_CHECK(get(c,6u)==0x8877665544332211ull);
            if (getter)
            {
                GA2T_CHECK(get(c,3u)==sx(parent));
                GA2T_CHECK(get(c,5u)==sx(pair));
                GA2T_CHECK(get(c,4u)==sx(nested));
            }
            else
            {
                GA2T_CHECK(get(c,3u)==sx(mode));
                GA2T_CHECK(get(c,4u)==sx(self));
                GA2T_CHECK(get(c,5u)==0x1122334455667788ull);
            }
            checkReturn(c,kAddr_Game_ModeAllows_C01725+0x44u);
        }
        void testModePredicate()
        {
            RuntimeNullScope noRuntime; // installContext unit paths have no scheduler
            runModeCase(0u,19,1u,false);
            runModeCase(1u,0,0u,false);
            runModeCase(2u,-1,0u,false);
            runModeCase(0xffffffffu,7,0u,false);
            runModeCase(3u,0,1u,true);
            runModeCase(3u,-7,0u,true);
            runModeCase(3u,7,0u,true);
        }
#endif

#if GA2_DISC_IS(EIGOU_1)
        void testNestedPositive()
        {
            RuntimeNullScope noRuntime;
            for (const int32_t word : {-11,0,1,17,INT32_MIN,INT32_MAX})
            {
                ::ga2test::installArena();
                ::ga2::store<uint32_t>(self+0x6a8u,nested);
                ::ga2::store<int32_t>(nested+0x1c0cu,word);
                auto &c=::ga2test::installContext();
                initContext(c,kAddr_Game_HasPositiveNestedWord_C03633);
                set(c,3u,0x123456789abcdef0ull);
                set(c,5u,0x0fedcba987654321ull);
                const uint32_t expected=word>0?1u:0u;
                GA2T_CHECK(Game_HasPositiveNestedWord_C03633(::ga2::gptr<void>{self})==expected);
                GA2T_CHECK(get(c,2u)==sx(expected));
                GA2T_CHECK(get(c,4u)==sx(nested));
                GA2T_CHECK(get(c,3u)==0x123456789abcdef0ull);
                GA2T_CHECK(get(c,5u)==0x0fedcba987654321ull);
                checkReturn(c,kAddr_Game_IsPositive1C0C_C03279+4u);
            }
        }
#endif
    }

    int runScalarWrapperL4Tests()
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testModePredicate();
#endif
#if GA2_DISC_IS(EIGOU_1)
        testNestedPositive();
#endif
        return ::ga2test::counters().failures;
    }
    GA2T_REGISTER(runScalarWrapperL4Tests);
}
GA2_END_DISC_NS
