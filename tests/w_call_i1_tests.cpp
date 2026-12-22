#include "ga2gen.h"

#include "ga2/field.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
uint32_t Common_HeapFindBlockA_C00028(::ga2::gptr<void>, uint32_t, uint32_t);
void Common_SetGlobalMatrixSource_C00894();
void Common_ConstructSoundSourceShotBase_C00878(::ga2::gptr<void>, uint32_t, int32_t, float);
void Common_ReleaseStoredIndex_C00229(::ga2::gptr<uint32_t>);
uint32_t Common_TreeLookupDiffers_C00137(::ga2::gptr<void>, uint32_t);

namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kStack = 0x001f0000u, kRet = 0x00100200u;
        uint64_t low(unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r])); }
        uint32_t perDisc(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
        {
#if GA2_DISC_IS(ZETTAI)
            return z;
#elif GA2_DISC_IS(MUGEN_1)
            return m1;
#elif GA2_DISC_IS(MUGEN_2)
            return m2;
#elif GA2_DISC_IS(EIGOU_1)
            return e1;
#else
            return e2;
#endif
        }
        void setup(R5900Context &ctx, uint32_t entry, uint32_t self)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ctx.r[4] = _mm_cvtsi64_si128(self);
            ctx.r[5] = _mm_cvtsi64_si128(0x1234567800000001ull);
            ctx.r[6] = _mm_cvtsi64_si128(0x8765432100000000ull);
            ctx.r[16] = _mm_cvtsi64_si128(0x1122334455667788ull);
            ctx.r[29] = _mm_cvtsi64_si128(kStack);
            ctx.r[31] = _mm_cvtsi64_si128(kRet);
            ctx.f[12] = -2.25f;
        }
    }

    int runCallI1()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        constexpr uint32_t base = 0x00900000u, aux = 0x00b00000u;

        for (unsigned i = 0; i < 8; ++i)
        {
            setup(ctx, kAddr_Common_HeapFindBlockA_C00028, base);
            ::ga2::at<uint32_t>(base + 0x28u) = 0u;
            const uint32_t found = Common_HeapFindBlockA_C00028(::ga2::gptr<void>(base), 0x20u + i * 4u, 8u);
            GA2T_CHECK(found == 0u && low(2) == 0u && low(29) == kStack && low(31) == kRet);
            GA2T_CHECK(ctx.pc == kRet && ctx.branch_pc == kAddr_Common_HeapFindBlockA_C00028 + 0x18u);

            setup(ctx, kAddr_Common_ReleaseStoredIndex_C00229, base);
            const uint32_t index = i < 4u ? i : 0xffffffffu;
            ::ga2::at<uint32_t>(base) = index;
            Common_ReleaseStoredIndex_C00229(::ga2::gptr<uint32_t>(base));
            GA2T_CHECK(::ga2::at<uint32_t>(base) == (i < 4u ? 0xffffffffu : index));
            GA2T_CHECK(low(29) == kStack && low(31) == kRet && ctx.pc == kRet);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_ReleaseStoredIndex_C00229 + 0x34u);

            setup(ctx, kAddr_Common_TreeLookupDiffers_C00137, base);
            ::ga2::at<uint32_t>(base + 4u) = aux;
            ::ga2::at<uint32_t>(aux + 4u) = 0u;
            const uint32_t differs = Common_TreeLookupDiffers_C00137(::ga2::gptr<void>(base), i * 0x10401u);
            GA2T_CHECK(differs == 0u && low(2) == 0u && low(29) == kStack && low(31) == kRet);
            GA2T_CHECK(ctx.pc == kRet && ctx.branch_pc == kAddr_Common_TreeLookupDiffers_C00137 + 0x30u);

            setup(ctx, kAddr_Common_ConstructSoundSourceShotBase_C00878, base);
            const float scalar = float(i) * 0.5f - 1.f;
            ctx.r[5] = _mm_cvtsi64_si128(i * 11u);
            ctx.r[6] = _mm_cvtsi64_si128(i & 1u ? 0x100000000ull : 0u);
            ctx.f[12] = scalar;
            Common_ConstructSoundSourceShotBase_C00878(::ga2::gptr<void>(base), i * 11u,
                                                          i & 1u ? 1 : 0, scalar);
            GA2T_CHECK(::ga2::at<uint32_t>(base) == perDisc(0x2d4158u, 0x2f0758u, 0x2d5c58u, 0x2fe858u, 0x2f1818u));
            GA2T_CHECK(::ga2::at<uint32_t>(base + 0x10u) == i * 11u);
            GA2T_CHECK(::ga2::at<uint32_t>(base + 0x14u) == (i & 1u ? 1u : 0u));
            GA2T_CHECK(::ga2::at<float>(base + 0x18u) == scalar && ::ga2::at<uint32_t>(base + 0x1cu) == 0x3f800000u);
            GA2T_CHECK(::ga2::at<uint32_t>(base + 0x20u) == 0u && low(29) == kStack && low(31) == kRet);
            GA2T_CHECK(ctx.pc == kRet && ctx.branch_pc == kAddr_Common_ConstructSoundSourceShotBase_C00878 + 0x28u);

            setup(ctx, kAddr_Common_SetGlobalMatrixSource_C00894, 0u);
            const uint32_t global = perDisc(0x002badf0u, 0x002d72f0u, 0x002bc8f0u, 0x002e5370u, 0x002d8370u);
            ::ga2::at<uint32_t>(global) = base + 0x200u;
            ::ga2::at<uint32_t>(base + 0x204u) = base + 0x300u;
            ::ga2::store<uint64_t>(kStack - 0x30u, 0x0123456789abcdefull);
            Common_SetGlobalMatrixSource_C00894();
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x30u) == 0x0123456789abcdefull);
            GA2T_CHECK(::ga2::at<uint32_t>(base + 0x320u) == perDisc(0x002bada0u, 0x002d72a0u, 0x002bc8a0u, 0x002e5320u, 0x002d8320u));
            GA2T_CHECK(::ga2::at<uint32_t>(base + 0x324u) == perDisc(0x002bade0u, 0x002d72e0u, 0x002bc8e0u, 0x002e5360u, 0x002d8360u));
            GA2T_CHECK(low(2) == perDisc(0x002c0000u, 0x002d0000u, 0x002c0000u, 0x002e0000u, 0x002e0000u));
            GA2T_CHECK(low(3) == base + 0x200u);
            GA2T_CHECK(low(29) == kStack && low(31) == kRet && ctx.pc == kRet);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_SetGlobalMatrixSource_C00894 + 0x2cu);
        }

        // Re-enter C00229 after its C00219 call at the dispatcher-registered
        // continuation, with the wrapper's saved frame and live slot intact.
        ctx = R5900Context{};
        ctx.pc = kAddr_Common_ReleaseStoredIndex_C00229 + 0x24u;
        ctx.r[16] = _mm_cvtsi64_si128(base);
        ctx.r[29] = _mm_cvtsi64_si128(kStack - 0x10u);
        ::ga2::at<uint64_t>(kStack - 0x10u) = 0x1122334455667788ull;
        ::ga2::at<uint64_t>(kStack - 8u) = kRet;
        ::ga2::at<uint32_t>(base) = 4u;
        Common_ReleaseStoredIndex_C00229(::ga2::gptr<uint32_t>(base));
        GA2T_CHECK(::ga2::at<uint32_t>(base) == 0xffffffffu && low(16) == 0x1122334455667788ull);
        GA2T_CHECK(low(29) == kStack && low(31) == kRet && ctx.pc == kRet);
        GA2T_CHECK(ctx.branch_pc == kAddr_Common_ReleaseStoredIndex_C00229 + 0x34u);

        // Called by name from C++ with a context: the typed arguments count, not the registers, and the caller's guest
        // state stays as it was. The registers point at a decoy object.
        {
            constexpr uint32_t decoy = 0x00a00000u, pc = 0x00123450u, node = 0x00901000u;
            const auto unchanged = [&](const R5900Context &was) {
                bool same = ctx.pc == was.pc && ctx.branch_pc == was.branch_pc && ctx.f[12] == was.f[12] && ctx.f[0] == was.f[0];
                for (unsigned r = 0; r < 32; ++r)
                    same = same && _mm_movemask_epi8(_mm_cmpeq_epi32(ctx.r[r], was.r[r])) == 0xffff;
                return same;
            };
            setup(ctx, pc, decoy);
            ctx.f[0] = 7.5f;
            ::ga2::at<uint32_t>(decoy) = 5u;
            ::ga2::at<uint32_t>(base) = 3u;
            R5900Context was = ctx;
            Common_ReleaseStoredIndex_C00229(::ga2::gptr<uint32_t>(base));
            GA2T_CHECK(::ga2::at<uint32_t>(base) == 0xffffffffu && ::ga2::at<uint32_t>(decoy) == 5u);
            GA2T_CHECK(unchanged(was));

            was = ctx;
            Common_ConstructSoundSourceShotBase_C00878(::ga2::gptr<void>(base), 0x4d2u, 1, 3.25f);
            GA2T_CHECK(::ga2::at<uint32_t>(base) == perDisc(0x2d4158u, 0x2f0758u, 0x2d5c58u, 0x2fe858u, 0x2f1818u));
            GA2T_CHECK(::ga2::at<uint32_t>(base + 0x10u) == 0x4d2u && ::ga2::at<uint32_t>(base + 0x14u) == 1u);
            GA2T_CHECK(::ga2::at<float>(base + 0x18u) == 3.25f && ::ga2::at<uint32_t>(decoy) == 5u);
            GA2T_CHECK(unchanged(was));

            // One free block of 0x40 bytes in the real heap, none in the decoy; the registers hold size 1 and align 0.
            ::ga2::at<uint32_t>(base + 0x20u) = 0u;
            ::ga2::at<uint32_t>(base + 0x28u) = node;
            ::ga2::at<uint32_t>(node + 4u) = 0u;
            ::ga2::at<uint32_t>(node + 8u) = 0u;
            ::ga2::at<uint32_t>(node + 0xcu) = 0x40u;
            ::ga2::at<uint32_t>(decoy + 0x28u) = 0u;
            was = ctx;
            GA2T_CHECK(Common_HeapFindBlockA_C00028(::ga2::gptr<void>(base), 0x30u, 8u) == 1u && unchanged(was));
            GA2T_CHECK(Common_HeapFindBlockA_C00028(::ga2::gptr<void>(base), 0x50u, 8u) == 0u && unchanged(was));
            GA2T_CHECK(Common_HeapFindBlockA_C00028(::ga2::gptr<void>(decoy), 0x30u, 8u) == 0u && unchanged(was));
        }

        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallI1);
}
GA2_END_DISC_NS
