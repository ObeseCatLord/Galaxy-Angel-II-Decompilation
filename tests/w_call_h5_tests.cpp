#include "ga2gen.h"
#include "test_support.h"
#include "w_t115_support.h"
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
        constexpr uint32_t kSelf = 0x00900000u;
        constexpr uint32_t kSp = 0x001fc000u;
        uint64_t get(const R5900Context &c, unsigned n) { return uint64_t(_mm_cvtsi128_si64(c.r[n])); }
        void set(R5900Context &c, unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(c.r[n], v); }
        uint32_t read32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void write32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        R5900Context &entry(uint32_t pc)
        {
            auto &c = installContext(); c = R5900Context{}; c.pc = pc; c.branch_pc = 0x12345678u;
            set(c, 29, kSp); set(c, 31, 0x001fffc0u); return c;
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void clearTwoFromCpp()
        {
            Game_ClearProjectedItemsForState_C02223(gptr<void>(kSelf), gptr<void>(0x00940000u), 2);
        }
#endif

        void testStateGates()
        {
            installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t selector = GA2_DISC_IS(EIGOU_1) ? 0x14u : 0x0au;
            constexpr uint32_t child = GA2_DISC_IS(EIGOU_1) ? 0x790u : 0x6b0u;
            auto &b = entry(kAddr_Game_ClearProjectedItemsForState_C02223);
            write32(kSelf + 0x16cu, selector + 1u);
            GA2T_CHECK((Game_ClearProjectedItemsForState_C02223(gptr<void>(kSelf), gptr<void>(0u), 0), true));
            GA2T_CHECK(uint32_t(get(b, 2)) == 1u && uint32_t(get(b, 4)) == kSelf + child);
            GA2T_CHECK(uint32_t(get(b, 29)) == kSp && b.branch_pc == kAddr_Game_ClearProjectedItemsForState_C02223 + 0x24u);

            auto &bcall = entry(kAddr_Game_ClearProjectedItemsForState_C02223);
            write32(kSelf + 0x16cu, selector);
            write32(0x00940000u, 0xdeadbeefu);
            set(bcall, 5, 0x00940000u); set(bcall, 6, 0u);
            Game_ClearProjectedItemsForState_C02223(gptr<void>(kSelf), gptr<void>(0x00940000u), 0);
            GA2T_CHECK(uint32_t(get(bcall, 4)) == kSelf + child && uint32_t(get(bcall, 5)) == 0x00940000u);
            GA2T_CHECK(uint32_t(get(bcall, 29)) == kSp && bcall.branch_pc == kAddr_Game_ClearProjectedItemsForState_C02223 + 0x24u);
            GA2T_CHECK(read32(0x00940000u) == 0xdeadbeefu);

            // A C++ caller needs a live native call for the clear loop's cycle charge.
            ::t115test::Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            const auto call = [&] {
                env.prepare();
                env.ctx.pc = 0x00100000u;
                ::ga2::abi::callin<&clearTwoFromCpp, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
            };
            write32(kSelf + 0x16cu, selector);
            write32(0x00940000u, 0xdeadbeefu);
            write32(0x00940004u, 0xdeadbeefu); write32(0x00940008u, 0xdeadbeefu);
            call();
            GA2T_CHECK(read32(0x00940000u) == 0u && read32(0x00940004u) == 0u && read32(0x00940008u) == 0xdeadbeefu);
            write32(kSelf + 0x16cu, selector + 1u); write32(0x00940000u, 0xdeadbeefu);
            call();
            GA2T_CHECK(read32(0x00940000u) == 0xdeadbeefu);
#endif
        }

        void testVisibleTails()
        {
            installArena();
            auto &a = entry(kAddr_Game_TestVisibleOfMembers_C03671);
            write32(kSelf + 0x48u, 0x00910000u); write32(kSelf + 0x4cu, 0u);
            GA2T_CHECK(Game_TestVisibleOfMembers_C03671(gptr<void>(kSelf)) == 0u);
            GA2T_CHECK(get(a, 2) == 0u && uint32_t(get(a, 29)) == kSp && uint32_t(get(a, 4)) == 0x00910000u);
            GA2T_CHECK(a.branch_pc == kAddr_Cg_TestVisible && a.pc == 0x001fffc0u);
            auto &apos = entry(kAddr_Game_TestVisibleOfMembers_C03671);
            write32(kSelf + 0x4cu, 0x00911000u); write32(0x00911010u, 0x20000000u);
            GA2T_CHECK(Game_TestVisibleOfMembers_C03671(gptr<void>(kSelf)) == 1u);
            GA2T_CHECK(get(apos, 2) == 1u && uint32_t(get(apos, 3)) == 0x20000000u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            auto &b = entry(kAddr_Game_TestVisibleOfRecord_C01891);
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global = 0x002e8fbcu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global = 0x002f7070u;
#else
            constexpr uint32_t global = 0x002ea06cu;
#endif
            constexpr uint32_t root = 0x00920000u;
            write32(global, root); write32(root + 0x460u, 0x00930000u); write32(root + 0x500u, 0x00930000u);
            write32(kSelf + 0x160u, 0u);
            GA2T_CHECK(Game_TestVisibleOfRecord_C01891(gptr<void>(kSelf)) == 0u);
            GA2T_CHECK(b.branch_pc == kAddr_Cg_TestVisible && uint32_t(get(b, 29)) == kSp);
            auto &bpos = entry(kAddr_Game_TestVisibleOfRecord_C01891);
            write32(kSelf + 0x160u, 0x00931000u); write32(0x00931010u, 0x20000000u);
            GA2T_CHECK(Game_TestVisibleOfRecord_C01891(gptr<void>(kSelf)) == 1u);
            GA2T_CHECK(get(bpos, 2) == 1u && uint32_t(get(bpos, 3)) == 0x20000000u);
#endif
        }

    }
    int runCallH5()
    {
        const int before = counters().failures;
        testStateGates(); testVisibleTails();
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallH5);
}
GA2_END_DISC_NS
