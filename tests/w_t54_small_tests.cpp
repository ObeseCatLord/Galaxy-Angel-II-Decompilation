// Art-free tests of the t54 small natives: C05485 (expf wrapper; mugen-1, eigou-1, eigou-2) and C04214 (member teardown without
// the clears of C04221). Expected values come from the instruction listings: the pool release of C00195 (the node at the free
// head gets +0 0, +4 the owner tag, +8 the released node, +0xc 2, +0x10 the old used head; free head, used head, count and
// high-water mark follow) and the known expf results of the t46 table (independent model of the listing there).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t54.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_t36_support.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#include "ga2/data_addr_wave_t46.h"
#endif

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
        constexpr uint32_t kNodes = 0x00c02000u; // free pool entries, 0x100 apart
        constexpr uint32_t kReleased = 0x00c03000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t entry(uint32_t i) { return kNodes + 0x100u * i; }

        // The owner tag the release routine passes to the pool (the address 0x20 before C00195 on that disc) and the slot stride.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag = 0x10b888u, kStride = 0x14u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag = 0x10b908u, kStride = 0x14u;
#else
        constexpr uint32_t kTag = 0x10b8f0u, kStride = 0x1Cu;
#endif
        constexpr uint32_t kPool = kData_Obj_NodePool_C00038;

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00f00000));
        }
        void seedPool()
        {
            for (uint32_t i = 0; i < 4; ++i)
                W32(entry(i) + 0x10, i < 3 ? entry(i + 1) : 0u);
            W32(kPool + 8, entry(0));
            W32(kPool + 0xC, 0x5555u);
            W32(kPool + 0x10, 1u);
            W32(kPool + 0x14, 1u);
        }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
    }

    int runWT54SmallTests()
    {
        const int before = counters().failures;

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // C05485: x goes to Libc_ieee754_expf untouched and its result comes back (cases of the t46 expf table).
        {
            begin();
            W32(kData_Tbl_ExpfHalf, 0x3f000000u);
            W32(kData_Tbl_ExpfHalf + 4u, 0xbf000000u);
            W32(kData_Tbl_ExpfLn2Hi, 0x3f317180u);
            W32(kData_Tbl_ExpfLn2Hi + 4u, 0xbf317180u);
            W32(kData_Tbl_ExpfLn2Lo, 0x3717f7d1u);
            W32(kData_Tbl_ExpfLn2Lo + 4u, 0xb717f7d1u);
            W32(kData_Val_ExpfOverflow, 0x7f7fffffu);
            const uint32_t cases[][2] = {
                {0x00000000u, 0x3f800000u}, {0x80000000u, 0x3f800000u}, {0x3eb17218u, 0x3fb504f3u}, {0x3eb17219u, 0x3fb504f4u},
                {0xbeb17218u, 0x3f3504f3u}, {0xbf851592u, 0x3eb504f3u}, {0x3f851592u, 0x403504f3u}, {0xbe06c1d6u, 0x3f606eeeu},
                {0x42b2d4fdu, 0x7f7fffffu}, {0x7f800000u, 0x7f7fffffu}, {0xc2aeac51u, 0x00000000u}, {0xff800000u, 0x00000000u},
            };
            for (const auto &c : cases)
            {
                float x, got;
                std::memcpy(&x, &c[0], 4);
                got = Libc_ExpfWrapper_C05485(x);
                uint32_t bits;
                std::memcpy(&bits, &got, 4);
                GA2T_CHECK(bits == c[1]);
            }
        }
#endif

        // C04214, +0x54 zero: the nested vector is left alone; both slots are handed to C04219 (the node of a filled slot goes to
        // the pool and the slot is cleared, an empty one changes nothing); +0x60 and +0x48 and everything else stay.
        for (unsigned mask = 0; mask < 4; ++mask)
        {
            begin();
            seedPool();
            std::memset(mem(kSelf), 0x11, 0x200);
            W32(kSelf + 0x54, 0u);
            W32(kSelf + 0x60, 0x6060u);
            W32(kSelf + 0x48, 0x4848u);
            W32(kSelf + 0x74, (mask & 1u) ? kReleased : 0u);
            W32(kSelf + 0x74 + kStride, (mask & 2u) ? kReleased + 0x10u : 0u);
            const uint32_t first = (mask & 1u) ? kReleased : kReleased + 0x10u;
            const auto selfBefore = snap(kSelf, 0x200);
            Game_DestroyMembers_C04214(gptr<void>(kSelf));
            auto expected = selfBefore;
            std::memset(&expected[0x74], 0, 4);
            std::memset(&expected[0x74 + kStride], 0, 4);
            GA2T_CHECK(snap(kSelf, 0x200) == expected);
            GA2T_CHECK(R32(kSelf + 0x60) == 0x6060u && R32(kSelf + 0x48) == 0x4848u);
            const unsigned released = ((mask & 1u) ? 1u : 0u) + ((mask & 2u) ? 1u : 0u);
            if (mask == 3)
            {
                GA2T_CHECK(R32(entry(0) + 8) == kReleased && R32(entry(1) + 8) == kReleased + 0x10u);
                GA2T_CHECK(R32(kPool + 0xC) == entry(1) && R32(kPool + 0x10) == 3u && R32(entry(1) + 0x10) == entry(0));
            }
            else if (released == 1)
            {
                GA2T_CHECK(R32(entry(0) + 8) == first && R32(entry(0) + 4) == kTag && R32(kPool + 0x10) == 2u &&
                           R32(kPool + 8) == entry(1) && R32(kPool + 0xC) == entry(0));
            }
            else
            {
                GA2T_CHECK(R32(kPool + 8) == entry(0) && R32(kPool + 0x10) == 1u && R32(kPool + 0xC) == 0x5555u);
            }
        }
        // a pool node pointer with bit 31 set is nonzero as a whole register
        begin();
        seedPool();
        W32(kSelf + 0x54, 0u);
        W32(kSelf + 0x74, 0x80001000u);
        Game_DestroyMembers_C04214(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSelf + 0x74) == 0u && R32(entry(0) + 8) == 0x80001000u);

        // C04214, +0x54 nonzero: the nested vector object is destroyed with flags 3 (the empty vector releases nothing, bit 0
        // releases the object itself through C00060 on the default heap), then the word is cleared.
        {
            begin();
            ::t36test::RuntimeScope scope(installContext());
            GA2T_CHECK(scope.ready);
            installContext().r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00f00000));
            ::t36test::seedHeap(kData_Heap_Default, 0x00a00000u, 0x2000u);
            seedPool();
            const uint32_t obj = C00022(gptr<void>(kData_Heap_Default), 0x40u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
            GA2T_CHECK(obj != 0u);
            std::memset(mem(obj), 0, 0x40);
            std::memset(mem(kSelf), 0, 0x200);
            W32(kSelf + 0x54, obj);
            W32(kSelf + 0x60, 7u);
            W32(kSelf + 0x48, 9u);
            const auto heapBefore = snap(0x00a00000u, 0x2000u);
            const auto heapObjBefore = snap(kData_Heap_Default - 0xa0u, 0x100);
            C00060(gptr<void>(obj));
            const auto heapExpected = snap(0x00a00000u, 0x2000u);
            const auto heapObjExpected = snap(kData_Heap_Default - 0xa0u, 0x100);
            GA2T_CHECK(heapExpected != heapBefore || heapObjExpected != heapObjBefore); // the release is observable
            std::memcpy(mem(0x00a00000u), heapBefore.data(), heapBefore.size());
            std::memcpy(mem(kData_Heap_Default - 0xa0u), heapObjBefore.data(), heapObjBefore.size());
            Game_DestroyMembers_C04214(gptr<void>(kSelf));
            GA2T_CHECK(snap(0x00a00000u, 0x2000u) == heapExpected && snap(kData_Heap_Default - 0xa0u, 0x100) == heapObjExpected);
            GA2T_CHECK(R32(kSelf + 0x54) == 0u && R32(kSelf + 0x60) == 7u && R32(kSelf + 0x48) == 9u); // unlike C04221
        }

        // C05521: the size table, entry by entry as the listing stores it (-1: not stored, the entry keeps its old byte), and the
        // flag word; the bytes around the table and the words around the flag stay.
        {
            static const int8_t expected[0x7a] = {
                8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
                8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,-1,
                4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
                4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
                16,16,16,4,4,4,4,4,4,4,4,4,8,8,8,0,
                0,0,0,0,0,0,0,0,0,0,8,8,8,8,8,8,
                8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
                8,8,8,8,8,8,8,8,8,8};
            begin();
            std::memset(mem(kData_Tbl_RegSize - 0x10u), 0xa5, 0x7au + 0x20u);
            W32(kData_Val_RegSizeReady - 4u, 0x11111111u);
            W32(kData_Val_RegSizeReady, 0x22222222u);
            W32(kData_Val_RegSizeReady + 4u, 0x33333333u);
            Libgcc_InitRegSizeTable();
            bool ok = true;
            for (uint32_t i = 0; i < 0x7au; ++i)
                ok = ok && *mem(kData_Tbl_RegSize + i) == (expected[i] < 0 ? 0xa5u : static_cast<uint32_t>(expected[i]));
            for (uint32_t i = 0; i < 0x10u; ++i)
                ok = ok && *mem(kData_Tbl_RegSize - 0x10u + i) == 0xa5u && *mem(kData_Tbl_RegSize + 0x7au + i) == 0xa5u;
            GA2T_CHECK(ok);
            GA2T_CHECK(R32(kData_Val_RegSizeReady) == 1u && R32(kData_Val_RegSizeReady - 4u) == 0x11111111u &&
                       R32(kData_Val_RegSizeReady + 4u) == 0x33333333u);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT54SmallTests);
}
GA2_END_DISC_NS
