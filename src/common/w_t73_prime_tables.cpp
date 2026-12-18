// t73, common: five more instances of the 16-byte table object constructor of w_t39_hash.cpp (source file asn/st.c, same table
// of prime bucket counts and file string as C04466; Mugen 1, Eigou 1 and Eigou 2 only). They differ in where the vtable-like
// word and the requested size come from: C04464 takes both as arguments, C04463 takes the vtable word and requests size 0,
// C04468 takes the size and stores a fixed word, C04465 and C04467 store a fixed word and request size 0. The bucket count is
// the first entry of the prime table above the request (the search of C04466: a limit of 8 shifted left every test, the
// request compared as a whole signed register, 29 tests, -1 when none succeeds).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t39.h"
#include "ga2/data_addr_wave_t73.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    int32_t pickPrime(int64_t request)
    {
        int64_t limit = 8;
        for (uint32_t index = 0; index < 0x1du; ++index)
        {
            const bool below = request < limit;
            limit = static_cast<int32_t>(static_cast<uint32_t>(limit) << 1);
            if (below)
                return static_cast<int32_t>(field<uint64_t>(gptr<void>(kData_Obj_C04466_primes + index * 8u), 0));
        }
        return -1;
    }

    // The body shared by the five routines. entry/frame: the original's entry and 0x30 byte frame; the two JAL sites (offsets
    // of the JALs, their return addresses are 8 further) and the offset of the JR.
    gptr<void> build(uint32_t entry, uint32_t firstJal, uint32_t secondJal, uint32_t jr, uint32_t vtable, int64_t request)
    {
        T37Entry g(entry, 0x30);
        const int32_t buckets = pickPrime(request);
        g.w(A0, 0x10u);
        g.w(A1, kData_Str_C04466_file);
        g.w(A2, 0xa3u);
        uint64_t ep = g.begin(firstJal, kAddr_C04484, firstJal + 8u);
        const gptr<void> table = C04484(0x10u);
        if (!g.resume(ep))
            return table;
        field<uint32_t>(table, 0) = vtable;
        field<int32_t>(table, 4) = buckets;
        g.w(A0, static_cast<uint32_t>(buckets));
        g.w(A2, kData_Str_C04466_file);
        g.w(A1, 4u);
        g.w(A3, 0xa7u);
        field<uint32_t>(table, 8) = 0u; // JAL delay slot
        ep = g.begin(secondJal, kAddr_Common_AllocZeroed_C04485, secondJal + 8u);
        const gptr<void> block = Common_AllocZeroed_C04485(buckets, 4);
        if (!g.resume(ep))
            return table;
        field<uint32_t>(table, 0xc) = block.addr;
        g.w(V0, table.addr);
        g.leave(jr);
        return table;
    }
}

// orig mugen-1 0x234d20, eigou-1 0x241a20, eigou-2 0x235d90; cluster C04463
// descriptive name (same constructor as C04466, source file asn/st.c): the vtable-like word is the argument (low word of a0), the
// requested size is 0 (the first prime of the table).
gptr<void> Common_NewPrimeTable_C04463(uint32_t vtable)
{
    return build(kAddr_Common_NewPrimeTable_C04463, 0x78u, 0x9cu, 0xc0u, vtable, 0);
}

// orig mugen-1 0x234de8, eigou-1 0x241ae8, eigou-2 0x235e58; cluster C04464
// descriptive name (same constructor as C04466): the vtable-like word is the low word of a0, the request is a1 as a whole
// signed register.
gptr<void> Common_NewPrimeTable_C04464(uint32_t vtable, int64_t request)
{
    return build(kAddr_Common_NewPrimeTable_C04464, 0x74u, 0x98u, 0xbcu, vtable, request);
}

// orig mugen-1 0x234eb0, eigou-1 0x241bb0, eigou-2 0x2360b0; cluster C04465
// descriptive name (same constructor as C04466): stores the fixed word kData_Vtbl_C04465 and requests size 0.
gptr<void> Common_NewPrimeTable_C04465()
{
    return build(kAddr_Common_NewPrimeTable_C04465, 0x78u, 0x9cu, 0xc0u, kData_Vtbl_C04465, 0);
}

// orig mugen-1 0x235040, eigou-1 0x241d40, eigou-2 0x235f20; cluster C04467
// descriptive name (same constructor as C04466): stores the fixed word kData_Vtbl_C04467 and requests size 0.
gptr<void> Common_NewPrimeTable_C04467()
{
    return build(kAddr_Common_NewPrimeTable_C04467, 0x78u, 0x9cu, 0xc0u, kData_Vtbl_C04467, 0);
}

// orig mugen-1 0x235108, eigou-1 0x241e08, eigou-2 0x236178; cluster C04468
// descriptive name (same constructor as C04466): stores the fixed word kData_Vtbl_C04468; the request is a0 as a whole signed
// register.
gptr<void> Common_NewPrimeTable_C04468(int64_t request)
{
    return build(kAddr_Common_NewPrimeTable_C04468, 0x74u, 0x98u, 0xbcu, kData_Vtbl_C04468, request);
}
#endif
GA2_END_DISC_NS
