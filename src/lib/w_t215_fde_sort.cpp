// t215: end_fde_sort of libgcc's frame-description-entry registration (SDK symbol database), with the split into an
// already sorted and an unsorted part and the heap sort inlined. Entries are ordered by the signed difference of their
// words at +8.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/native_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The one-word terminator of the split's chain (its address only).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kMarker215 = 0x0082fc94u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kMarker215 = 0x0054d7d4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kMarker215 = 0x00831914u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMarker215 = 0x0055c054u;
#else
    constexpr uint32_t kMarker215 = 0x0054ec54u;
#endif

    uint64_t sx215f(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // lw(a + 8) - lw(b + 8) of two entries, as the signed word the branches test
    int32_t compare215(uint32_t a, uint32_t b)
    {
        const uint32_t left = load<uint32_t>(a + 8u);
        const uint32_t right = load<uint32_t>(b + 8u);
        return static_cast<int32_t>(left - right);
    }

    void swap215(uint32_t a, uint32_t b)
    {
        const uint32_t x = load<uint32_t>(a);
        const uint32_t y = load<uint32_t>(b);
        store<uint32_t>(a, y);
        store<uint32_t>(b, x);
    }

    // Moves entry i of the heap of n pointers down; only called when it has a left child (2i + 1 < n).
    void sift215(uint32_t array, uint32_t i, uint32_t n)
    {
        for (;;)
        {
            const uint32_t self = array + (i << 2u);
            const uint32_t child = (i << 1u);
            const uint32_t leftSlot = array + (i << 3u) + 4u;
            const uint32_t rightSlot = leftSlot + 4u;
            if (child + 2u < n && compare215(load<uint32_t>(rightSlot), load<uint32_t>(leftSlot)) > 0 &&
                compare215(load<uint32_t>(rightSlot), load<uint32_t>(self)) > 0)
            {
                swap215(self, rightSlot);
                i = child + 2u;
            }
            else if (compare215(load<uint32_t>(leftSlot), load<uint32_t>(self)) > 0)
            {
                swap215(self, leftSlot);
                i = child + 1u;
            }
            else
                return;
            if (!((i << 1u) + 1u < n))
                return;
        }
    }

    void heapSort215(uint32_t array, uint32_t n)
    {
        for (uint32_t m = n; m != 0u;)
        {
            --m;
            if ((m << 1u) + 1u < n)
                sift215(array, m, n);
        }
        if (n < 2u)
            return;
        for (uint32_t last = n - 1u;; --last)
        {
            swap215(array, array + (last << 2u));
            if (1u < last)
                sift215(array, 0u, last);
            if (last < 2u)
                return;
        }
    }
}

// orig zettai 0x00261a98, mugen-1 0x0027d6a0, mugen-2 0x00263548, eigou-1 0x0028a420, eigou-2 0x0027e710; cluster C05555
// `accu` holds two vectors (pointer array, count): the entries in file order at +0 and a scratch vector at +8. `count`
// (compared as the whole register) is the number of entries; a mismatch aborts. With a scratch array the entries are
// split into the ascending chain (kept in the first vector) and the rest (moved to the second), the rest is heap
// sorted, merged back and the scratch array freed; without one the whole first vector is heap sorted. Returns what the
// listing leaves in v0: the first vector's array. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, ra +0x28.
uint32_t end_fde_sort(gptr<void> accu, uint64_t count)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t s = accu.addr;
    const uint32_t scratch = s + 8u;
    const uint32_t linear = load<uint32_t>(s);
    uint32_t total = 0u;
    if (linear != 0u)
    {
        total = load<uint32_t>(s + 4u);
        if (sx215f(total) != count)
        {
            Libc_abort_C05615();
            total = load<uint32_t>(s + 4u);
        }
    }
    else
        total = load<uint32_t>(s + 4u);

    if (load<uint32_t>(s + 8u) == 0u)
    {
        heapSort215(linear, total);
        return linear;
    }

    if (total != 0u)
    {
        const uint32_t erratic = load<uint32_t>(scratch);
        uint32_t chain = kMarker215;
        for (uint32_t i = 0u; i < total; ++i)
        {
            const uint32_t entry = linear + (i << 2u);
            if (chain != kMarker215 && compare215(load<uint32_t>(entry), load<uint32_t>(chain)) < 0)
            {
                // unlink the chain's tail while it is above this entry
                for (;;)
                {
                    const uint32_t slot = erratic + (chain - linear);
                    chain = load<uint32_t>(slot);
                    store<uint32_t>(slot, 0u);
                    if (chain == kMarker215)
                        break;
                    if (!(compare215(load<uint32_t>(entry), load<uint32_t>(chain)) < 0))
                        break;
                }
            }
            store<uint32_t>(erratic + (i << 2u), chain);
            chain = entry;
        }
    }

    uint32_t kept = 0u, moved = 0u;
    if (total != 0u)
    {
        uint32_t out = load<uint32_t>(scratch);
        uint32_t mark = out;
        uint32_t in = linear;
        uint32_t keep = linear;
        for (uint32_t i = 0u; i < total; ++i)
        {
            const uint32_t linked = load<uint32_t>(mark);
            mark += 4u;
            if (linked != 0u)
            {
                const uint32_t value = load<uint32_t>(in);
                ++kept;
                store<uint32_t>(keep, value);
                keep += 4u;
            }
            else
            {
                const uint32_t value = load<uint32_t>(in);
                ++moved;
                store<uint32_t>(out, value);
                out += 4u;
            }
            in += 4u;
        }
    }
    store<uint32_t>(s + 4u, kept);
    store<uint32_t>(scratch + 4u, moved);
    if (sx215f(load<uint32_t>(s + 4u) + load<uint32_t>(s + 0xcu)) != count)
        Libc_abort_C05615();

    heapSort215(load<uint32_t>(scratch), moved);
    Libgcc_fde_merge(accu, gptr<void>(scratch));
    {
        // Libc_Free reads its argument from the guest registers.
        const uint32_t array = load<uint32_t>(scratch);
        ::ga2::native_entry::Saved saved;
        saved.arg(4u, array);
        saved.enter(kAddr_Libc_Free);
        Libc_Free(gptr<void>(array));
        saved.restore();
    }
    return load<uint32_t>(s);
}
GA2_END_DISC_NS
