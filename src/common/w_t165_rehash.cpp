// Wave t165, common: the grow-and-rehash of the 16 byte hash table object made by Common_NewPrimeTable_C07237 / C04466
// (+4 bucket count, +0xc bucket array; nodes: key +0, next +0xc). The new bucket count is the first prime of the table's
// list above the old count + 1 (-1 when the list is exhausted). Two instances of one source function; the asn/st.c one
// also loads the file string and line numbers for its two heap calls, which ignore them.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t39.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The same search as the constructors': the limit starts at 8 and doubles (32 bit, sign-extended) after every test.
    int32_t nextPrimeCount(int32_t request, uint32_t primes)
    {
        int64_t limit = 8;
        for (uint32_t index = 0; index < 0x1du; ++index)
        {
            const bool below = static_cast<int64_t>(request) < limit;
            limit = static_cast<int32_t>(static_cast<uint32_t>(limit) << 1);
            if (below)
                return static_cast<int32_t>(::ga2::load<uint64_t>(primes + index * 8u));
        }
        return -1;
    }

    // Moves every node of the old array to the head of its new bucket (key % count, unsigned), then frees the old array
    // and stores the count and the new array.
    void rehash(gptr<void> table, uint32_t primes, uint32_t breakPc, uint32_t branchPc)
    {
        const int32_t old = field<int32_t>(table, 4);
        const int32_t count = nextPrimeCount(static_cast<int32_t>(static_cast<uint32_t>(old) + 1u), primes);
        const uint32_t buckets = Common_AllocZeroed_C04485(count, 4).addr;
        const uint32_t previous = field<uint32_t>(table, 0xc);
        if (old > 0)
        {
            uint32_t cursor = previous;
            for (int32_t left = old; left != 0; --left, cursor += 4u)
            {
                uint32_t node = ::ga2::load<uint32_t>(cursor);
                while (node != 0u)
                {
                    const uint32_t key = ::ga2::load<uint32_t>(node);
                    if (count == 0)
                        trap::breakAt(breakPc, branchPc);
                    const uint32_t next = ::ga2::load<uint32_t>(node + 0xcu);
                    const uint32_t remainder = count == 0 ? key : key % static_cast<uint32_t>(count);
                    const uint32_t slot = buckets + remainder * 4u;
                    const uint32_t head = ::ga2::load<uint32_t>(slot);
                    ::ga2::store<uint32_t>(node + 0xcu, head);
                    ::ga2::store<uint32_t>(slot, node);
                    node = next;
                }
            }
        }
        (void)Asn_FreeBlock_C04487(gptr<void>(previous));
        field<int32_t>(table, 4) = count;
        field<uint32_t>(table, 0xc) = buckets;
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x21bd20, mugen-2 0x21d7d0; cluster C07244
// descriptive name: grows and rehashes the prime-sized table. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void Common_RehashPrimeTable_C07244(gptr<void> table)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x20, w114::kRa);
    rehash(table, kData_Obj_C07237_primes, kAddr_Common_RehashPrimeTable_C07244 + 0x8cu,
           kAddr_Common_RehashPrimeTable_C07244 + 0x88u);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x2348a0, eigou-1 0x2415a0, eigou-2 0x235910; cluster C04460
// descriptive name: the asn/st.c instance of C07244. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, ra +0x28.
void Common_RehashPrimeTable_C04460(gptr<void> table)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kRa);
    rehash(table, kData_Obj_C04466_primes, kAddr_Common_RehashPrimeTable_C04460 + 0xa4u,
           kAddr_Common_RehashPrimeTable_C04460 + 0xa0u);
}
#endif
GA2_END_DISC_NS
