// t78: five more constructors of the 16-byte prime table object of C07237 (w_t39_hash.cpp), found in the same gap range
// (asn file i/o, Zettai and Mugen 2 only). All five allocate the object with C04484(0x10), store the vtable-like word at +0, the
// chosen bucket count at +4, a zero element count at +8 and the zeroed bucket array of count * 4 bytes (C04485) at +0xc.
// They differ in where the word at +0 comes from (an argument, or the constant of C07237 / a second constant) and in whether the
// request is an argument. The three without a request start the search with the limit 8 and test it with BLEZL (taken when
// the limit is not positive), so the first iteration always takes table entry 0; their later iterations cannot be reached.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t39.h"
#include "ga2/data_addr_wave_t78.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    // C07235 / C07239: SLT of the whole 64-bit request against the limit (8, shifted left by one as an SLL after each test,
    // so the 29th test compares against a negative limit); the table word is a doubleword whose low 32 bits are taken.
    int32_t pickPrime(int64_t request)
    {
        int64_t limit = 8;
        for (uint32_t index = 0; index < 0x1du; ++index)
        {
            const bool below = request < limit;
            limit = static_cast<int32_t>(static_cast<uint32_t>(limit) << 1);
            if (below)
                return static_cast<int32_t>(field<uint64_t>(gptr<void>(kData_Obj_C07237_primes + index * 8u), 0));
        }
        return -1;
    }

    // C07234 / C07236 / C07238: BLEZL on the limit, which is 8 at the first test.
    int32_t pickFirstPrime()
    {
        int64_t limit = 8;
        for (uint32_t index = 0; index < 0x1du; ++index)
        {
            if (limit > 0)
                return static_cast<int32_t>(field<uint64_t>(gptr<void>(kData_Obj_C07237_primes + index * 8u), 0));
            // UNVERIFIED: unreachable, the limit starts positive
            limit = static_cast<int32_t>(static_cast<uint32_t>(limit) << 1);
        }
        return -1;
    }

    // The allocations and stores shared by the five listings. `jal1` / `jal2` are the offsets of the two JALs, `jr` that of the
    // JR; the frame is 0x20 bytes. The delay slot of the second JAL stores the zero element count.
    gptr<void> construct(uint32_t entry, uint32_t jal1, uint32_t jal2, uint32_t jr, uint32_t vtable, int32_t buckets)
    {
        T37Entry g(entry, 0x20);
        g.w(A0, 0x10u);
        uint64_t ep = g.begin(jal1, kAddr_C04484, jal1 + 8u);
        const gptr<void> table = C04484(0x10u);
        if (!g.resume(ep))
            return table;
        field<uint32_t>(table, 0) = vtable;
        field<int32_t>(table, 4) = buckets;
        g.w(A0, static_cast<uint32_t>(buckets));
        g.w(A1, 4u);
        field<uint32_t>(table, 8) = 0u; // JAL delay slot
        ep = g.begin(jal2, kAddr_Common_AllocZeroed_C04485, jal2 + 8u);
        const gptr<void> block = Common_AllocZeroed_C04485(buckets, 4);
        if (!g.resume(ep))
            return table;
        field<uint32_t>(table, 0xc) = block.addr;
        g.w(V0, table.addr);
        g.leave(jr);
        return table;
    }
}

// orig zettai 0x0021b328, mugen-2 0x0021cdd8; cluster C07234
// descriptive name: the table object of C07237 with the word at +0 taken from the argument (stored with SW) and the first
// table entry as the bucket count (no request).
gptr<void> Common_NewPrimeTableVtable_C07234(uint32_t vtable)
{
    const int32_t buckets = pickFirstPrime();
    return construct(kAddr_Common_NewPrimeTableVtable_C07234, 0x5cu, 0x78u, 0x98u, vtable, buckets);
}

// orig zettai 0x0021b3c8, mugen-2 0x0021ce78; cluster C07235
// descriptive name: as C07234 with the request (a whole signed 64-bit register, SLT) selecting the prime like C07237 does.
gptr<void> Common_NewPrimeTableVtable_C07235(uint32_t vtable, int64_t request)
{
    const int32_t buckets = pickPrime(request);
    return construct(kAddr_Common_NewPrimeTableVtable_C07235, 0x64u, 0x80u, 0xa0u, vtable, buckets);
}

// orig zettai 0x0021b470, mugen-2 0x0021cf20; cluster C07236
// descriptive name: the table object with the vtable-like word of C07237 and the first table entry as the bucket count.
gptr<void> Common_NewPrimeTableFirst_C07236()
{
    const int32_t buckets = pickFirstPrime();
    return construct(kAddr_Common_NewPrimeTableFirst_C07236, 0x64u, 0x80u, 0xa0u, kData_Obj_C07237_vtable, buckets);
}

// orig zettai 0x0021b5c0, mugen-2 0x0021d070; cluster C07238
// descriptive name: as C07236 with the second vtable-like word (8 bytes above the first).
gptr<void> Common_NewPrimeTableFirst_C07238()
{
    const int32_t buckets = pickFirstPrime();
    return construct(kAddr_Common_NewPrimeTableFirst_C07238, 0x64u, 0x80u, 0xa0u, kData_Obj_C07238_vtable, buckets);
}

// orig zettai 0x0021b668, mugen-2 0x0021d118; cluster C07239
// descriptive name: C07237 with the second vtable-like word (8 bytes above the first): the request (a whole signed 64-bit
// register) selects the prime.
gptr<void> Common_NewPrimeTable_C07239(int64_t request)
{
    const int32_t buckets = pickPrime(request);
    return construct(kAddr_Common_NewPrimeTable_C07239, 0x64u, 0x80u, 0xa0u, kData_Obj_C07238_vtable, buckets);
}
#endif
GA2_END_DISC_NS
