// t39: constructors of a 16-byte table object (vtable word, bucket count, element count, zeroed bucket array) whose
// bucket count is the first entry of a prime table above the requested size (a stock hash-table prime list). Two
// instances of one source function: C04466 carries the source-file string asn/st.c (Mugen 1, Eigou 1 and 2) and also
// passes the file and line to the heap wrappers (which ignore them); C07237 (Zettai, Mugen 2) does not.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t39.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    // The listing's search loop: the limit starts at 8 and is shifted left by one (SLL, 32 bits, sign-extended) after
    // every test, so the last (29th) test compares against a negative limit. The request is compared as a whole
    // signed 64-bit register (SLT). The table word is a doubleword whose low 32 bits are taken (DSLL32/DSRA32).
    int32_t pickPrime(int64_t request, uint32_t table)
    {
        int64_t limit = 8;
        for (uint32_t index = 0; index < 0x1du; ++index)
        {
            const bool below = request < limit;
            limit = static_cast<int32_t>(static_cast<uint32_t>(limit) << 1);
            if (below)
                return static_cast<int32_t>(field<uint64_t>(gptr<void>(table + index * 8u), 0));
        }
        return -1;
    }
}

// orig zettai 0x0021b518, mugen-2 0x0021cfc8; cluster C07237
// Allocates the 16-byte table object (C04484), stores the vtable word, the chosen bucket count, a zero element count and
// the zeroed bucket array of count * 4 bytes (C04485). Zettai and Mugen 2 only.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
gptr<void> Common_NewPrimeTable_C07237(int64_t request)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Common_NewPrimeTable_C07237)
    {
        const int32_t buckets = pickPrime(request, kData_Obj_C07237_primes);
        const gptr<void> table = C04484(0x10u);
        field<uint32_t>(table, 0) = kData_Obj_C07237_vtable;
        field<int32_t>(table, 4) = buckets;
        field<uint32_t>(table, 8) = 0u;
        field<uint32_t>(table, 0xc) = Common_AllocZeroed_C04485(buckets, 4).addr;
        return table;
    }
    T37Entry g(kAddr_Common_NewPrimeTable_C07237, 0x20);
    const int32_t buckets = pickPrime(request, kData_Obj_C07237_primes);
    g.w(A0, 0x10u);
    uint64_t ep = g.begin(0x64u, kAddr_C04484, 0x6cu);
    const gptr<void> table = C04484(0x10u);
    if (!g.resume(ep))
        return table;
    field<uint32_t>(table, 0) = kData_Obj_C07237_vtable;
    field<int32_t>(table, 4) = buckets;
    g.w(A0, static_cast<uint32_t>(buckets));
    g.w(A1, 4u);
    field<uint32_t>(table, 8) = 0u; // JAL delay slot
    ep = g.begin(0x80u, kAddr_Common_AllocZeroed_C04485, 0x88u);
    const gptr<void> block = Common_AllocZeroed_C04485(buckets, 4);
    if (!g.resume(ep))
        return table;
    field<uint32_t>(table, 0xc) = block.addr;
    g.w(V0, table.addr);
    g.leave(0xa0u);
    return table;
}
#endif

// orig mugen-1 0x00234f78, eigou-1 0x00241c78, eigou-2 0x00235fe8; cluster C04466
// The same constructor as C07237 (source file asn/st.c); the original also loads the file string and the line numbers
// 0xa3 / 0xa7 into the argument registers of its two calls. Absent from Zettai and Mugen 2.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
gptr<void> Common_NewPrimeTable_C04466(int64_t request)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Common_NewPrimeTable_C04466)
    {
        const int32_t buckets = pickPrime(request, kData_Obj_C04466_primes);
        const gptr<void> table = C04484(0x10u);
        field<uint32_t>(table, 0) = kData_Obj_C04466_vtable;
        field<int32_t>(table, 4) = buckets;
        field<uint32_t>(table, 8) = 0u;
        field<uint32_t>(table, 0xc) = Common_AllocZeroed_C04485(buckets, 4).addr;
        return table;
    }
    T37Entry g(kAddr_Common_NewPrimeTable_C04466, 0x30);
    const int32_t buckets = pickPrime(request, kData_Obj_C04466_primes);
    g.w(A0, 0x10u);
    g.w(A1, kData_Str_C04466_file);
    g.w(A2, 0xa3u);
    uint64_t ep = g.begin(0x74u, kAddr_C04484, 0x7cu);
    const gptr<void> table = C04484(0x10u);
    if (!g.resume(ep))
        return table;
    field<uint32_t>(table, 0) = kData_Obj_C04466_vtable;
    field<int32_t>(table, 4) = buckets;
    g.w(A0, static_cast<uint32_t>(buckets));
    g.w(A2, kData_Str_C04466_file);
    g.w(A1, 4u);
    g.w(A3, 0xa7u);
    field<uint32_t>(table, 8) = 0u; // JAL delay slot
    ep = g.begin(0x98u, kAddr_Common_AllocZeroed_C04485, 0xa0u);
    const gptr<void> block = Common_AllocZeroed_C04485(buckets, 4);
    if (!g.resume(ep))
        return table;
    field<uint32_t>(table, 0xc) = block.addr;
    g.w(V0, table.addr);
    g.leave(0xbcu);
    return table;
}
#endif
GA2_END_DISC_NS
