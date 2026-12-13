// Synthetic branch, register, and guest-memory checks for the short leaf group.
#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        uint64_t reg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        uint64_t sx(uint32_t bits)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bits)));
        }

        R5900Context &enter(uint32_t entry)
        {
            R5900Context &ctx = installContext();
            ctx.pc = entry;
            ctx.branch_pc = 0xdeadbeefu;
            ctx.in_delay_slot = true;
            ctx.r[31] = _mm_cvtsi64_si128(0x001fffc0u);
            ctx.hi = 0x123456789abcdef0ull;
            ctx.lo = 0xfedcba9876543210ull;
            return ctx;
        }

        void putWord(uint32_t address, uint32_t value)
        {
            ::ga2::store<uint32_t>(address, value);
        }

        uint32_t word(uint32_t address)
        {
            return ::ga2::load<uint32_t>(address);
        }

        void checkReturn(const R5900Context &ctx, uint32_t entry, uint32_t jr)
        {
            GA2T_CHECK(ctx.branch_pc == entry + jr);
            GA2T_CHECK(ctx.pc == 0x001fffc0u);
            GA2T_CHECK(!ctx.in_delay_slot);
            GA2T_CHECK(ctx.hi == 0x123456789abcdef0ull);
            GA2T_CHECK(ctx.lo == 0xfedcba9876543210ull);
        }

        void checkPriorBranchReturn(const R5900Context &ctx, uint32_t entry, uint32_t branch)
        {
            GA2T_CHECK(ctx.branch_pc == entry + branch);
            GA2T_CHECK(ctx.pc == 0x001fffc0u);
            GA2T_CHECK(!ctx.in_delay_slot);
            GA2T_CHECK(ctx.hi == 0x123456789abcdef0ull);
            GA2T_CHECK(ctx.lo == 0xfedcba9876543210ull);
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kCache = 0x004e90e8u, kMode = 0x007f8d20u;
        constexpr uint32_t kRecords = 0x007f8e40u, kMatrix = 0x007f9640u;
        constexpr uint32_t kFloat = 0x007fbaf0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kCache = 0x00506c68u, kMode = 0x00516860u;
        constexpr uint32_t kRecords = 0x00516980u, kMatrix = 0x00517180u;
        constexpr uint32_t kFloat = 0x00519630u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCache = 0x004ead68u, kMode = 0x007fa9a0u;
        constexpr uint32_t kRecords = 0x007faac0u, kMatrix = 0x007fb2c0u;
        constexpr uint32_t kFloat = 0x007fd770u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCache = 0x005154e8u, kMode = 0x005250e0u;
        constexpr uint32_t kRecords = 0x00525200u, kMatrix = 0x00525a00u;
#else
        constexpr uint32_t kCache = 0x005080e8u, kMode = 0x00517ce0u;
        constexpr uint32_t kRecords = 0x00517e00u, kMatrix = 0x00518600u;
        constexpr uint32_t kFloat = 0x0051aab0u;
#endif
    }

    int runShortB5Tests()
    {
        const int before = ::ga2test::counters().failures;
        installArena();

        putWord(kCache, 0x11111111u);
        putWord(kCache + 4u, 0x22222222u);
        putWord(kCache + 8u, 0x33333333u);
        R5900Context &cacheCtx = enter(kAddr_Unknown_C00207);
        Unknown_C00207();
        GA2T_CHECK(word(kCache) == 0u && word(kCache + 4u) == 0u && word(kCache + 8u) == 0u);
        GA2T_CHECK(reg(cacheCtx, 2u) == sx(kCache));
        checkReturn(cacheCtx, kAddr_Unknown_C00207, 0x10u);

        constexpr uint32_t object = 0x00110000u;
        R5900Context &initCtx = enter(kAddr_Unknown_C00412);
        Unknown_C00412(::ga2::gptr<void>(object));
        GA2T_CHECK(word(object) == 1u && word(object + 4u) == 0u && word(object + 8u) == 0u);
        GA2T_CHECK(word(object + 0x0cu) == 0u && word(object + 0x10u) == 0u);
        GA2T_CHECK(word(object + 0x14u) == 0u && word(object + 0x18u) == 0u);
        GA2T_CHECK(word(object + 0x1cu) ==
#if GA2_DISC_IS(ZETTAI)
                   0x002d3ec0u
#elif GA2_DISC_IS(MUGEN_1)
                   0x002f04c0u
#elif GA2_DISC_IS(MUGEN_2)
                   0x002d59c0u
#elif GA2_DISC_IS(EIGOU_1)
                   0x002fe5c0u
#else
                   0x002f1580u
#endif
        );
        GA2T_CHECK(word(object + 0x20u) == 0u);
        GA2T_CHECK(reg(initCtx, 2u) == sx(word(object + 0x1cu)));
        GA2T_CHECK(reg(initCtx, 3u) == sx(object + 4u));
        checkReturn(initCtx, kAddr_Unknown_C00412, 0x30u);

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t chain = 0x00120000u, entries = 0x00121000u;
        putWord(chain, 0x00122000u);
        putWord(0x00122008u, entries);
        putWord(entries + 4u + 3u * 4u, 0x87654321u);
        R5900Context &idxCtx = enter(kAddr_Unknown_C00503);
        idxCtx.r[4] = _mm_cvtsi64_si128(chain);
        idxCtx.r[5] = _mm_cvtsi64_si128(3);
        GA2T_CHECK(Unknown_C00503(::ga2::gptr<void>(chain), 3) == 0x87654321u);
        GA2T_CHECK(reg(idxCtx, 2u) == sx(0x87654321u));
        GA2T_CHECK(reg(idxCtx, 3u) == sx(entries));
        GA2T_CHECK(reg(idxCtx, 4u) == chain && reg(idxCtx, 5u) == sx(entries + 12u));
        checkReturn(idxCtx, kAddr_Unknown_C00503, 0x10u);
#endif

        constexpr uint32_t state = 0x00130000u;
        R5900Context &flagSetCtx = enter(kAddr_Unknown_C00592);
        flagSetCtx.r[5] = _mm_cvtsi64_si128(state);
        flagSetCtx.r[6] = _mm_cvtsi64_si128(1);
        putWord(state + 8u, 4u);
        putWord(state + 0x10u, 0x80000005u);
        GA2T_CHECK(Unknown_C00592(0u, state, 1u) == 1u);
        GA2T_CHECK(word(state + 0x10u) == 0x80001005u);
        GA2T_CHECK(reg(flagSetCtx, 2u) == 1u);
        checkReturn(flagSetCtx, kAddr_Unknown_C00592, 0x3cu);

        R5900Context &flagClearCtx = enter(kAddr_Unknown_C00592);
        flagClearCtx.r[5] = _mm_cvtsi64_si128(state);
        flagClearCtx.r[6] = _mm_cvtsi64_si128(0);
        putWord(state + 0x10u, 0xffffffffu);
        GA2T_CHECK(Unknown_C00592(0u, state, 0u) == 1u);
        GA2T_CHECK(word(state + 0x10u) == 0xffffefffu);
        GA2T_CHECK(reg(flagClearCtx, 3u) == sx(0xffffefffu));
        checkReturn(flagClearCtx, kAddr_Unknown_C00592, 0x3cu);
        R5900Context &nullFlagCtx = enter(kAddr_Unknown_C00592);
        nullFlagCtx.r[5] = _mm_setzero_si128();
        GA2T_CHECK(Unknown_C00592(0u, 0u, 1u) == 0u);
        checkReturn(nullFlagCtx, kAddr_Unknown_C00592, 0x18u);
        putWord(state + 8u, 3u);
        R5900Context &wrongKindFlagCtx = enter(kAddr_Unknown_C00592);
        wrongKindFlagCtx.r[5] = _mm_cvtsi64_si128(state);
        GA2T_CHECK(Unknown_C00592(0u, state, 1u) == 0u);
        checkReturn(wrongKindFlagCtx, kAddr_Unknown_C00592, 0x18u);

        putWord(state + 8u, 4u);
        putWord(state + 0x10u, 0x1000u);
        R5900Context &hasCtx = enter(kAddr_Unknown_C00593);
        hasCtx.r[5] = _mm_cvtsi64_si128(state);
        GA2T_CHECK(Unknown_C00593(0u, state) == 1u && reg(hasCtx, 2u) == 1u);
        checkReturn(hasCtx, kAddr_Unknown_C00593, 0x24u);
        putWord(state + 8u, 3u);
        R5900Context &notKindCtx = enter(kAddr_Unknown_C00593);
        notKindCtx.r[5] = _mm_cvtsi64_si128(state);
        GA2T_CHECK(Unknown_C00593(0u, state) == 0u && reg(notKindCtx, 2u) == 0u);
        checkReturn(notKindCtx, kAddr_Unknown_C00593, 0x18u);
        R5900Context &nullHasCtx = enter(kAddr_Unknown_C00593);
        nullHasCtx.r[5] = _mm_setzero_si128();
        GA2T_CHECK(Unknown_C00593(0u, 0u) == 0u);
        checkReturn(nullHasCtx, kAddr_Unknown_C00593, 0x18u);

        putWord(state + 8u, 4u);
        putWord(state + 0x10u, 0xffffffffu);
        R5900Context &clearCtx = enter(kAddr_Unknown_C00595);
        clearCtx.r[5] = _mm_cvtsi64_si128(state);
        GA2T_CHECK(Unknown_C00595(0u, state) == 1u);
        GA2T_CHECK(word(state + 0x10u) == 0xfffffeffu);
        GA2T_CHECK(reg(clearCtx, 4u) == static_cast<uint64_t>(static_cast<int64_t>(-0x101)));
        GA2T_CHECK(reg(clearCtx, 3u) == sx(0xfffffeffu));
        checkReturn(clearCtx, kAddr_Unknown_C00595, 0x2cu);
        putWord(state + 8u, 0u);
        R5900Context &skipClearCtx = enter(kAddr_Unknown_C00595);
        skipClearCtx.r[5] = _mm_cvtsi64_si128(state);
        GA2T_CHECK(Unknown_C00595(0u, state) == 0u && word(state + 0x10u) == 0xfffffeffu);
        checkReturn(skipClearCtx, kAddr_Unknown_C00595, 0x18u);
        R5900Context &nullClearCtx = enter(kAddr_Unknown_C00595);
        nullClearCtx.r[5] = _mm_setzero_si128();
        GA2T_CHECK(Unknown_C00595(0u, 0u) == 0u);
        checkReturn(nullClearCtx, kAddr_Unknown_C00595, 0x18u);

        putWord(kMode, 0xfffffffbu);
        R5900Context &modeCtx = enter(kAddr_Unknown_C04607);
        modeCtx.r[4] = _mm_cvtsi64_si128(1);
        GA2T_CHECK(Unknown_C04607(1u) == 0u && word(kMode) == 0xffffffffu);
        GA2T_CHECK(reg(modeCtx, 3u) == sx(0xffffffffu) && reg(modeCtx, 5u) == sx(0xfffffffbu));
        checkReturn(modeCtx, kAddr_Unknown_C04607, 0x18u);
        R5900Context &modeOffCtx = enter(kAddr_Unknown_C04607);
        GA2T_CHECK(Unknown_C04607(0u) == 4u && word(kMode) == 0xfffffffbu);
        checkReturn(modeOffCtx, kAddr_Unknown_C04607, 0x28u);

        const uint32_t src = kRecords + 80u;
        const uint64_t record = 0x1122334455667788ull;
        ::ga2::store<uint64_t>(src, record);
        constexpr uint32_t out = 0x00140000u;
        R5900Context &copyCtx = enter(kAddr_Unknown_C04634);
        copyCtx.r[4] = _mm_cvtsi64_si128(1);
        copyCtx.r[5] = _mm_cvtsi64_si128(out);
        GA2T_CHECK(Unknown_C04634(1u, ::ga2::gptr<void>(out)) == 1u);
        GA2T_CHECK(::ga2::load<uint64_t>(out) == record);
        GA2T_CHECK(reg(copyCtx, 3u) == record && reg(copyCtx, 4u) == sx(src));
        checkPriorBranchReturn(copyCtx, kAddr_Unknown_C04634, 0x14u);
        ::ga2::store<uint64_t>(out, 0xaabbccddeeff0011ull);
        R5900Context &badCopyCtx = enter(kAddr_Unknown_C04634);
        GA2T_CHECK(Unknown_C04634(2u, ::ga2::gptr<void>(out)) == 0u);
        GA2T_CHECK(::ga2::load<uint64_t>(out) == 0xaabbccddeeff0011ull);
        checkPriorBranchReturn(badCopyCtx, kAddr_Unknown_C04634, 0x14u);

        putWord(kMatrix + 0x50u, 0x10u);
        putWord(kMatrix + 0x70u, 0x12345678u);
        putWord(kMatrix + 0x74u, 0x87654321u);
        R5900Context &matrixCtx = enter(kAddr_Unknown_C04654);
        GA2T_CHECK(Unknown_C04654() == 0x87654321u);
        GA2T_CHECK(reg(matrixCtx, 2u) == sx(0x87654321u));
        checkReturn(matrixCtx, kAddr_Unknown_C04654, 0x28u);
        putWord(kMatrix + 0x50u, 0u);
        putWord(kMatrix + 0x88u, 0u);
        R5900Context &matrixAltCtx = enter(kAddr_Unknown_C04654);
        GA2T_CHECK(Unknown_C04654() == 0x12345678u);
        checkReturn(matrixAltCtx, kAddr_Unknown_C04654, 0x28u);

        putWord(kMatrix + 0x50u, 0x10u);
        R5900Context &matrix2Ctx = enter(kAddr_Unknown_C04655);
        GA2T_CHECK(Unknown_C04655() == 0x12345678u);
        checkReturn(matrix2Ctx, kAddr_Unknown_C04655, 0x2cu);
        putWord(kMatrix + 0x50u, 0u);
        putWord(kMatrix + 0x88u, 0u);
        R5900Context &matrix2AltCtx = enter(kAddr_Unknown_C04655);
        GA2T_CHECK(Unknown_C04655() == 0x87654321u);
        putWord(kMatrix + 0x88u, 1u);
        R5900Context &matrix2FirstCtx = enter(kAddr_Unknown_C04655);
        GA2T_CHECK(Unknown_C04655() == 0x12345678u);
        checkReturn(matrix2AltCtx, kAddr_Unknown_C04655, 0x2cu);
        checkReturn(matrix2FirstCtx, kAddr_Unknown_C04655, 0x2cu);

        constexpr uint32_t self = 0x00150000u, child = 0x00151000u;
        putWord(self + 0x0cu, child);
        putWord(self + 0x1cu, child);
        putWord(child + 8u, 0xfedcba98u);
        R5900Context &childCtx = enter(kAddr_Unknown_C04866);
        GA2T_CHECK(Unknown_C04866(::ga2::gptr<void>(self)) == 1u);
        GA2T_CHECK(word(self + 8u) == 0xfedcba98u && reg(childCtx, 3u) == sx(0xfedcba98u));
        checkReturn(childCtx, kAddr_Unknown_C04866, 0x20u);
        putWord(self + 0x0cu, 0u);
        R5900Context &noChildCtx = enter(kAddr_Unknown_C04866);
        GA2T_CHECK(Unknown_C04866(::ga2::gptr<void>(self)) == 0u && word(self + 8u) == 0xfedcba98u);
        checkReturn(noChildCtx, kAddr_Unknown_C04866, 0x28u);
        putWord(self + 0x0cu, child);
        putWord(self + 0x1cu, 0u);
        R5900Context &nullChildCtx = enter(kAddr_Unknown_C04866);
        GA2T_CHECK(Unknown_C04866(::ga2::gptr<void>(self)) == 0u && word(self + 8u) == 0xfedcba98u);
        checkReturn(nullChildCtx, kAddr_Unknown_C04866, 0x28u);

        putWord(self + 4u, 0xfffffffcU);
        putWord(0x0015001cu, 0xabcd5678u);
        R5900Context &halfCtx = enter(kAddr_Unknown_C04901);
        GA2T_CHECK(Unknown_C04901(::ga2::gptr<void>(self)) == 0x5678u);
        GA2T_CHECK(reg(halfCtx, 4u) == sx(0x0014fffcu));
        checkReturn(halfCtx, kAddr_Unknown_C04901, 8u);

#if !GA2_DISC_IS(EIGOU_1)
        const float x = -1.25f, y = 2.5f, z = -3.75f;
        R5900Context &floatCtx = enter(kAddr_Unknown_C07250);
        floatCtx.f[12] = x;
        floatCtx.f[13] = y;
        floatCtx.f[14] = z;
        Unknown_C07250(x, y, z);
        GA2T_CHECK(::ga2::load<float>(kFloat + 0x1d40u) == x);
        GA2T_CHECK(::ga2::load<float>(kFloat + 0x1d44u) == y);
        GA2T_CHECK(::ga2::load<float>(kFloat + 0x1d48u) == z);
        GA2T_CHECK(word(kFloat + 0x1d4cu) == 0u && reg(floatCtx, 2u) == sx(kFloat));
        checkReturn(floatCtx, kAddr_Unknown_C07250, 0x14u);
#endif

        GA2T_CHECK(::ga2test::counters().failures == before);
        return 0;
    }

    GA2T_REGISTER(runShortB5Tests);
}
GA2_END_DISC_NS
