// Libc_Malloc (C05637) called from C++ with typed arguments (context registers holding garbage) against the guest-entry
// run on the same newlib heap state: same result, same memory (the heap, the lock words, the dead stack), and the C++ call
// leaves the caller's guest state as it was. Independent expectations: a request carved from the top chunk returns top + 8,
// an exact small-bin chunk returns chunk + 8.
#include "w_d1_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace d1;

    int runD1MallocTests()
    {
        const int before = ::ga2test::counters().failures;
        Rig rig;
        rig.snapshot();
        constexpr uint32_t top = 0x00800400u, chunk = 0x00810000u;

        struct Case
        {
            uint32_t size;
            bool bin; // an exact small-bin chunk of 0x30 bytes is free
        };
        const Case cases[] = {{0u, false},     {1u, false},     {8u, false},     {0x14u, false}, {0x18u, false},
                              {0x20u, false},  {0x100u, false}, {0x1ffu, false}, {0x200u, false}, {0x1000u, false},
                              {0x24u, true},   {0x25u, true},   {0x2cu, true},   {0x2du, true}};
        for (const Case &c : cases)
        {
            const auto setup = [&] {
                seedNewlibHeap(top, 0x4000u);
                if (c.bin)
                    seedBinChunk(chunk, 0x30u, 6u);
            };
            const auto args = [&] { rig.f.set(4u, c.size); };
            const auto call = [&] { return static_cast<uint64_t>(Libc_Malloc(c.size).addr); };
            const Run n = rig.drive(false, kAddr_Libc_Malloc, kAddr_Libc_Malloc + 0x4cu, true, setup, args, call);
            const Run g = rig.drive(true, kAddr_Libc_Malloc, kAddr_Libc_Malloc + 0x4cu, true, setup, args, call);
            GA2T_CHECK(n.result == g.result);
            GA2T_CHECK(n.arena == g.arena);
            const bool exact = c.bin && c.size >= 0x1du && c.size <= 0x2cu; // (request + 0x13) & ~0xf is 0x30: the chunk granule is 16
            if (exact)
                GA2T_CHECK(static_cast<uint32_t>(n.result) == chunk + 8u);
            else if (!c.bin)
            {
                GA2T_CHECK(static_cast<uint32_t>(n.result) == top + 8u);
                const uint32_t granule = (c.size + 0x13u) & ~0xfu;
                const uint32_t want = granule < 0x10u ? 0x10u : granule;
                GA2T_CHECK(t40::rd(allocatorState() + 8u) == top + want); // the new top chunk
            }
            GA2T_CHECK(n.result != 0u);
            // the lock is released
            GA2T_CHECK(t40::rd(kData_HeapLockDepth) == 0u && t40::rd(kData_HeapLockOwner) == 0xffffffffu);
        }

        // a call that follows a guest-style setup (pc at the entry, a0 loaded) still works as the guest entry
        rig.restore();
        seedNewlibHeap(top, 0x4000u);
        rig.f.enter(kAddr_Libc_Malloc);
        rig.garbage();
        rig.armLock();
        rig.f.set(4u, 0x40u);
        const uint32_t viaGuest = Libc_Malloc(0xdeadbeefu).addr; // typed argument ignored at the entry
        GA2T_CHECK(viaGuest == top + 8u && rig.f.returned(kAddr_Libc_Malloc + 0x4cu));
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runD1MallocTests);
}
GA2_END_DISC_NS
