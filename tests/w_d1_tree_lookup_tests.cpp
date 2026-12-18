// Common_TreeLookupDiffers_C00137 called from C++ with typed arguments (context registers holding garbage) against the
// guest-entry run on the same tree: same result, same memory (the wrapper's stack key slot included) and the C++ call leaves
// the caller's guest state as it was. Independent expectation: the result is whether the key is in the tree (the search
// returns the sentinel at self+4 when it is not, and the function reports whether it differs from the sentinel).
#include "w_d1_support.h"

#include <algorithm>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace d1;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kSentinel = 0x00a00000u, kNodes = 0x00a01000u;

        // sorted keys -> a balanced search tree below the sentinel's root slot (+4); node: left +8, right +0xc, key +0x10
        uint32_t build(const std::vector<uint32_t> &keys, size_t lo, size_t hi, uint32_t &next)
        {
            if (lo >= hi)
                return 0u;
            const size_t mid = lo + (hi - lo) / 2u;
            const uint32_t node = next;
            next += 0x20u;
            t40::wr(node + 0x10u, keys[mid]);
            t40::wr(node + 8u, build(keys, lo, mid, next));
            t40::wr(node + 0xcu, build(keys, mid + 1u, hi, next));
            return node;
        }
    }

    int runD1TreeLookupTests()
    {
        const int before = ::ga2test::counters().failures;
        Rig rig;
        rig.snapshot();
        constexpr uint32_t kJr = kAddr_Common_TreeLookupDiffers_C00137 + 0x30u;
        // the search orders keys as unsigned 32-bit values (sltu on the sign-extended words)
        const std::vector<std::vector<uint32_t>> trees = {
            {}, {10u}, {5u, 10u, 20u}, {1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u}, {7u, 0x7fffffffu, 0x80000000u, 0xfffffff0u}};
        for (const auto &keys : trees)
        {
            std::vector<uint32_t> sorted = keys;
            std::sort(sorted.begin(), sorted.end());
            std::vector<uint32_t> probes = {0u, 1u, 4u, 5u, 7u, 10u, 11u, 20u, 21u, 0x7fffffffu, 0x80000000u, 0xfffffff0u,
                                            0xffffffffu, 0x12345678u};
            for (uint32_t key : probes)
            {
                const auto setup = [&] {
                    t40::wr(kSelf + 4u, kSentinel);
                    t40::wr(kSentinel + 4u, 0u);
                    uint32_t next = kNodes;
                    t40::wr(kSentinel + 4u, build(sorted, 0u, sorted.size(), next));
                };
                const auto args = [&] {
                    rig.f.set(4u, kSelf);
                    rig.f.set(5u, key);
                };
                const auto call = [&] {
                    return static_cast<uint64_t>(Common_TreeLookupDiffers_C00137(gptr<void>(kSelf), key));
                };
                const Run n = rig.drive(false, kAddr_Common_TreeLookupDiffers_C00137, kJr, false, setup, args, call);
                const Run g = rig.drive(true, kAddr_Common_TreeLookupDiffers_C00137, kJr, false, setup, args, call);
                GA2T_CHECK(n.result == g.result);
                GA2T_CHECK(n.arena == g.arena);
                const bool present = std::binary_search(sorted.begin(), sorted.end(), key);
                GA2T_CHECK(static_cast<uint32_t>(n.result) == (present ? 1u : 0u));
            }
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runD1TreeLookupTests);
}
GA2_END_DISC_NS
