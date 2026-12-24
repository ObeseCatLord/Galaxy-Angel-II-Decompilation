// C05536: synthetic CIE/FDE descriptions and previous frame records.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t60.h"
#include "w_d1_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2test::counters;
    namespace stack248
    {
        using ::ga2::gptr;
        constexpr uint32_t cie = 0x00a32000u, fde = 0x00a32100u, object = 0x00a33000u,
                           table = 0x00a33100u, out = 0x00a34000u, prev = 0x00a35000u,
                           base = 0x00a38000u, saved = 0x00a39000u, heap = 0x00a40000u;
        using ::ga2test::mem;
        void word(uint32_t p, uint32_t v) { std::memcpy(mem(p), &v, 4); }
        uint32_t word(uint32_t p) { uint32_t v; std::memcpy(&v, mem(p), 4); return v; }
        void wide(uint32_t p, uint64_t v) { std::memcpy(mem(p), &v, 8); }

        void description(uint32_t indirect)
        {
            std::memset(mem(cie), 0, 0x200u);
            // Empty augmentation, code alignment 1, data alignment -4, return column 31.
            const uint8_t c[]{1u, 0u, 1u, 0x7cu, 31u, 0x0cu, 29u, 16u, 0x9fu, 1u};
            std::memcpy(mem(cie + 8u), c, sizeof c);
            word(cie, 16u);
            word(fde, indirect ? 19u : 12u);
            word(fde + 4u, fde + 4u - cie);
            word(fde + 8u, 0x1000u);
            word(fde + 12u, 0x100u);
            if (indirect)
            {
                // def_cfa_expression: breg29 + 0, plus_uconst 16, deref.
                const uint8_t expr[]{0x0fu, 5u, 0x8du, 0u, 0x23u, 16u, 6u};
                std::memcpy(mem(fde + 16u), expr, sizeof expr);
            }
        }

        void cases()
        {
            d1::Rig rig;
            for (uint32_t mode = 0u; mode < 6u; ++mode)
            {
                rig.f.enter(kAddr_next_stack_level);
                rig.f.ctx->in_delay_slot = false;
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                d1::seedNewlibHeap(heap, 0x4000u);
                rig.armLock();
                const int sema = rig.f.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                word(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
                word(kData_Ptr_FrameObjects_t215, object);
                const uint32_t obj[]{0x1000u, 0x1100u, 0x00999000u, table, 1u, 0u};
                std::memcpy(mem(object), obj, sizeof obj);
                word(table, fde);
                std::memcpy(mem(kData_Str_CieAugEmpty), "", 1u);
                std::memcpy(mem(kData_Str_CieAugEh), "eh", 3u);
                description(mode >= 4u);
                std::memset(mem(prev), 0, 0x480u);
                std::memset(mem(out), 0x5a, 0x500u);
                word(prev, base);
                // Rule 0 uses the previous base. Rule 1 reads a saved register;
                // rule 2 follows another register's rule before reading it.
                if (mode == 2u || mode == 4u)
                {
                    *mem(prev + 0x3fcu + 29u) = 1u;
                    word(prev + 0x108u, 0x20u);
                }
                if (mode == 3u || mode == 5u)
                {
                    *mem(prev + 0x3fcu + 29u) = 2u;
                    wide(prev + 0x108u, 16u);
                    *mem(prev + 0x3fcu + 16u) = 1u;
                    word(prev + 0xa0u, 0x20u);
                }
                wide(base + 0x20u, saved);
                // The expression has breg29 + 0, then deref; plus_uconst 16 is
                // added after the dereference, not used as its address.
                word(base, 0x00a3a000u);
                word(saved, 0x00a3b000u);
                rig.f.set(4u, mode == 0u ? 0x2000u : 0x1000u);
                rig.f.set(5u, prev);
                rig.f.set(6u, out);
                ::ga2::abi::callin<&next_stack_level, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                const uint32_t result = static_cast<uint32_t>(rig.f.reg(2u));
                GA2T_CHECK(result == (mode == 0u ? 0u : out));
                if (mode == 0u)
                    GA2T_CHECK(word(out) == 0x5a5a5a5au);
                else
                {
                    const uint32_t start = mode == 2u || mode == 3u || mode == 4u || mode == 5u ? saved : base;
                    const uint32_t cfa = mode >= 4u ? (start == saved ? 0x00a3b000u : 0x00a3a000u) : start;
                    GA2T_CHECK(word(out) == cfa + 16u);
                    GA2T_CHECK(word(out + 8u) == 16u);
                }
            }
        }
    }

    int runW248Stack()
    {
        const int before = counters().failures;
        const ::ga2::Env savedEnv = ::ga2::g_env;
        stack248::cases();
        ::ga2::g_env = savedEnv;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW248Stack);
}
GA2_END_DISC_NS
