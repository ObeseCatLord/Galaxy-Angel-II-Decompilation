// Art-free tests of the wave t95 common / lib natives, compiled once per disc: the text appender with its view adjustment C00294
// (src/common/w_t95_small.cpp; the model hands the listing's arguments to the real C00290 / C00295 on the restored state),
// CIdxReadObj::vfn_1 C06345 (same file; the model is the listing's call sequence on the restored state, with the default heap seeded
// so that C00060 releases a real block) and _mprec_log10 C05724 (src/lib/w_t95_mprec.cpp; the soft-float multiplication is modelled
// as the 53 x 53 bit integer product cut to 53 bits, the truncation the program's __muldf3 does).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t95.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_t36_support.h"

#include <cstdlib>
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
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        std::vector<uint8_t> snapRange(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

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

        // positive normal doubles: the product of the 53 bit mantissas cut (not rounded) to 53 bits
        uint64_t truncMul(uint64_t a, uint64_t b)
        {
            const int ea = static_cast<int>((a >> 52) & 0x7ff), eb = static_cast<int>((b >> 52) & 0x7ff);
            const uint64_t ma = (a & ((1ull << 52) - 1)) | (1ull << 52), mb = (b & ((1ull << 52) - 1)) | (1ull << 52);
            const unsigned __int128 p = static_cast<unsigned __int128>(ma) * mb;
            int e = ea + eb - 1023;
            uint64_t m;
            if ((p >> 105) != 0)
            {
                m = static_cast<uint64_t>(p >> 53);
                ++e;
            }
            else
                m = static_cast<uint64_t>(p >> 52);
            return (static_cast<uint64_t>(e) << 52) | (m & ((1ull << 52) - 1));
        }
    }

    // ------------------------------------------------------------------------------------------------ C05724
    int runW95Mprec()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Tab_Mprec_Tens == 0x4E0000u + 0x5690u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Tab_Mprec_Tens == 0x500000u + 0x3260u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Tab_Mprec_Tens == 0x4E0000u + 0x7330u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Tab_Mprec_Tens == 0x510000u + 0x1AD0u);
#else
        GA2T_CHECK(kData_Tab_Mprec_Tens == 0x500000u + 0x46F0u);
#endif
        Rng rng(0x5724u);
        installArena();
        installContext();
        // the table (and a margin of decoy doubles around it, for the negative and wrapped indices)
        for (int i = -8; i < 0x18 + 8; ++i)
            W64(kData_Tab_Mprec_Tens + static_cast<uint32_t>(i) * 8u, (static_cast<uint64_t>(rng.next()) << 32) | rng.next());
        const int64_t inTable[] = {0, 1, 5, 0x17, -1, -2, -8, static_cast<int64_t>(0xFFFFFFFF00000005ull),
                                   static_cast<int64_t>(0x8000000000000000ull) + 6, -0x20000000ll};
        for (const int64_t d : inTable)
        {
            const uint32_t address = kData_Tab_Mprec_Tens + (static_cast<uint32_t>(d) << 3);
            GA2T_CHECK(Libc_mprec_log10(d) == R64(address));
        }
        // 10^n by repeated truncating multiplication from 1.0 (the count is the low word minus one per step after the first)
        const int64_t beyond[] = {0x18, 0x19, 0x1A, 0x20, 0x27, 0x100000019ll, 0x100000000ll, 0x7FFFFFFF00000003ll};
        const unsigned loops[] = {0x18, 0x19, 0x1A, 0x20, 0x27, 0x19, 1, 3};
        for (unsigned i = 0; i < 8; ++i)
        {
            uint64_t expected = 0x3FF0000000000000ull;
            for (unsigned k = 0; k < loops[i]; ++k)
                expected = truncMul(expected, 0x4024000000000000ull);
            GA2T_CHECK(Libc_mprec_log10(beyond[i]) == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95Mprec);

    // ------------------------------------------------------------------------------------------------ C00294
    int runW95AppendText()
    {
        const int before = counters().failures;
        CtxGuard guard;
        Rng rng(0x294u);
        constexpr uint32_t kObj = 0x00c60000u, kBuf = 0x00c61000u, kTxt = 0x00c62000u, kEnd = 0x00c63000u;
        unsigned adjusted = 0, skipped = 0, plain = 0;
        const char *const texts[] = {"ab", "cdefghijk", "xy\nz", "q\r", ""};
        for (unsigned round = 0; round < 600; ++round)
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x00ff0000);
            std::memset(mem(kBuf), 0x55, 0x80);
            const bool hasBuffer = rng.below(5) != 0;
            W32(kObj + 0x14, hasBuffer ? kBuf : 0u);
            W32(kObj + 0xC, 8u);                                // row width
            W32(kObj + 0x1C, 3u);                               // rows in the ring
            W32(kObj + 0x20, rng.below(3));                     // first row
            W32(kObj + 0x24, rng.below(4));                     // used rows
            W32(kObj + 0x28, rng.below(12) - 3u);               // scroll counter
            W32(kObj + 0x2C, rng.below(9));                     // cursor column
            static const int32_t widths[] = {0, 1, 2, 3, 5, -1, 0x7FFFFFFF, static_cast<int32_t>(0x80000000u)};
            W32(kObj + 0x10, static_cast<uint32_t>(widths[rng.below(8)]));
            const char *text = texts[rng.below(5)];
            std::memcpy(mem(kTxt), text, std::strlen(text) + 1);
            const auto start = snapRange(kObj, kEnd - kObj);
            Common_AppendTextThenAdjust_C00294(gptr<void>(kObj), gptr<const char>(kTxt));
            const auto native = snapRange(kObj, kEnd - kObj);

            std::memcpy(mem(kObj), start.data(), start.size());
            if (R32(kObj + 0x14) == 0u)
                ++skipped;
            else
            {
                Common_AppendTextToRows_C00290(gptr<void>(kObj), gptr<const char>(kTxt));
                const int32_t a1 = static_cast<int32_t>(R32(kObj + 0x28)), a2 = static_cast<int32_t>(R32(kObj + 0x10));
                const int32_t v1 = static_cast<int32_t>(R32(kObj + 0x24));
                if (static_cast<int32_t>(static_cast<uint32_t>(a1) + static_cast<uint32_t>(a2)) < v1)
                {
                    ++adjusted;
                    ShortD3_C00295(gptr<void>(kObj), static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(v1) - static_cast<uint32_t>(a1) + static_cast<uint32_t>(a2))));
                }
                else
                    ++plain;
            }
            GA2T_CHECK(snapRange(kObj, kEnd - kObj) == native);
            if (!hasBuffer)
                GA2T_CHECK(native == start); // nothing at all happens without the buffer
        }
        GA2T_CHECK(adjusted > 30 && skipped > 30 && plain > 30);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95AppendText);

    // ------------------------------------------------------------------------------------------------ C06345
    int runW95CIdxReadObjVfn1()
    {
        const int before = counters().failures;
        CtxGuard guard;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Vtbl_CIdxReadObj == 0x2D0000u + 0x4E78u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Vtbl_CIdxReadObj == 0x2F0000u + 0x1570u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Vtbl_CIdxReadObj == 0x2D0000u + 0x69C0u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Vtbl_CIdxReadObj == 0x300000u - 0x900u);
#else
        GA2T_CHECK(kData_Vtbl_CIdxReadObj == 0x2F0000u + 0x2630u);
#endif
        installArena();
        R5900Context &ctx = installContext();
        ::t36test::RuntimeScope scope(ctx); // one runtime for all cases (as the t46 test)
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu})
        {
            installArena();
            ctx = R5900Context{};
            ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            ctx.vu0_q = 1.0f;
            ::ga2::g_env.ctx = &ctx;
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00f00000));
            ::t36test::seedHeap(kData_Obj_DefaultHeap, 0x00a00000u, 0x2000u);
            const uint32_t obj = C00022(gptr<void>(kData_Obj_DefaultHeap), 0x40u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
            GA2T_CHECK(obj != 0u);
            std::memset(mem(obj), 0, 0x40);
            W32(obj + 0x10, 0xCAFEBABEu);
            const auto heapStart = snapRange(0x00a00000u, 0x2000u);
            const auto heapObjStart = snapRange(kData_Obj_DefaultHeap - 0xa0u, 0x100);
            const auto objStart = snapRange(obj, 0x40);
            // the model: the listing's call sequence on the same start state
            W32(obj + 0x10, kData_Vtbl_CIdxReadObj);
            CIdxRead_Delete_C00251(gptr<void>(obj), 0u);
            if ((flags & 1u) != 0u)
                (void)C00060(gptr<void>(obj));
            const auto heapExpected = snapRange(0x00a00000u, 0x2000u);
            const auto heapObjExpected = snapRange(kData_Obj_DefaultHeap - 0xa0u, 0x100);
            const auto objExpected = snapRange(obj, 0x40);
            if ((flags & 1u) != 0u)
                GA2T_CHECK(heapExpected != heapStart || heapObjExpected != heapObjStart); // the release is observable
            std::memcpy(mem(0x00a00000u), heapStart.data(), heapStart.size());
            std::memcpy(mem(kData_Obj_DefaultHeap - 0xa0u), heapObjStart.data(), heapObjStart.size());
            std::memcpy(mem(obj), objStart.data(), objStart.size());
            CIdxReadObj_vfn_1(gptr<void>(obj), flags);
            GA2T_CHECK(snapRange(0x00a00000u, 0x2000u) == heapExpected);
            GA2T_CHECK(snapRange(kData_Obj_DefaultHeap - 0xa0u, 0x100) == heapObjExpected);
            GA2T_CHECK(snapRange(obj, 0x40) == objExpected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95CIdxReadObjVfn1);
}
GA2_END_DISC_NS
