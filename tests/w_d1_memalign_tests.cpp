// Libc_Memalign (C05635) called from C++ with typed arguments (context registers holding garbage) against the guest-entry
// run on the same newlib heap state: same result, same memory (the heap with its freed prefix and suffix, the lock words, the
// dead stack), and the C++ call leaves the caller's guest state as it was. Independent expectation: the returned payload is a
// multiple of the alignment (an alignment up to 0x10 is a plain allocation: top + 8).
#include "w_d1_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace d1;

    int runD1MemalignTests()
    {
        const int before = ::ga2test::counters().failures;
        Rig rig;
        strtodenv::seedDivisionTables(); // the guest bodies of Libgcc_umoddi3 read the normalisation tables
        rig.snapshot();
        constexpr uint32_t top = 0x00800400u;
        constexpr uint32_t jr = kAddr_Libc_Memalign + 0x5cu;

        struct Case
        {
            uint32_t alignment, size;
        };
        const Case cases[] = {{4u, 0x20u},     {8u, 0x20u},      {0x10u, 0x20u},  {0x20u, 0x30u},
                              {0x40u, 0x24u},  {0x100u, 0x80u},  {0x1000u, 0x100u}, {0x20u, 1u},
                              {0x400u, 0u},    {0x100u, 0x1000u}};
        for (const Case &c : cases)
        {
            const auto setup = [&] { seedNewlibHeap(top, 0x4000u); };
            const auto args = [&] {
                rig.f.set(4u, c.alignment);
                rig.f.set(5u, c.size);
            };
            const auto call = [&] { return static_cast<uint64_t>(Libc_Memalign(c.alignment, c.size).addr); };
            const Run n = rig.drive(false, kAddr_Libc_Memalign, jr, true, setup, args, call);
            const Run g = rig.drive(true, kAddr_Libc_Memalign, jr, true, setup, args, call);
            GA2T_CHECK(n.result == g.result);
            GA2T_CHECK(n.arena == g.arena);
            const uint32_t payload = static_cast<uint32_t>(n.result);
            GA2T_CHECK(payload >= top + 8u && payload < top + 0x4000u);
            if (c.alignment <= 0x10u)
                GA2T_CHECK(payload == top + 8u);
            else
                GA2T_CHECK(payload % c.alignment == 0u);
            GA2T_CHECK(t40::rd(kData_HeapLockDepth) == 0u && t40::rd(kData_HeapLockOwner) == 0xffffffffu);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runD1MemalignTests);
}
GA2_END_DISC_NS
