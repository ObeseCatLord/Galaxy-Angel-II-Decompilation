// t37: allocation helpers built on the named heap allocator C00022.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x0021c328, mugen-1 0x00235d18, mugen-2 0x0021ddd8, eigou-1 0x00242a18, eigou-2 0x00236d88; cluster C04485
// Allocates a0 * a1 bytes (16-byte aligned, the 32-bit product sign-extended) from the default heap through C00022 with
// the allocation name/file strings and line 0x22, counts the allocation in a static word, clears the block with memset
// and returns it. MULT leaves HI/LO = the full signed product.
gptr<void> Common_AllocZeroed_C04485(int32_t a0, int32_t a1)
{
    T37Entry g(kAddr_Common_AllocZeroed_C04485, 0x20);
    const int64_t product = static_cast<int64_t>(a0) * static_cast<int64_t>(a1);
    const uint32_t size = static_cast<uint32_t>(product);
    if (g)
    {
        g.ctx()->lo = sext(size);
        g.ctx()->hi = sext(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32));
        g.w(A0, kData_Obj_DefaultHeap);
        g.w(A1, size);
        g.w(A2, 0x10u);
        g.w(A3, kData_Str_C04485_name);
        g.w(T0, kData_Str_C04485_file);
        g.w(T1, 0x22u);
    }
    uint64_t ep = g.begin(0x34u, kAddr_C00022, 0x3cu);
    const gptr<void> block = C00022(gptr<void>(kData_Obj_DefaultHeap), sext(size), 0x10u,
                                    gptr<const char>(kData_Str_C04485_name), gptr<const char>(kData_Str_C04485_file),
                                    0x22u);
    if (!g.resume(ep))
        return block;
    g.w(V1, kData_Word_C04485_counter);
    g.w(A2, size);
    g.w(A0, block.addr);
    g.w(A1, 0u);
    // The counter store is the memset JAL's delay slot: it happens before the callee.
    field<uint32_t>(gptr<void>(kData_Word_C04485_counter), 0) = field<uint32_t>(gptr<void>(kData_Word_C04485_counter), 0) + 1u;
    ep = g.begin(0x5cu, kAddr_Libc_memset, 0x64u);
    Libc_memset(block, 0, size);
    if (!g.resume(ep))
        return block;
    g.w(V0, block.addr);
    g.leave(0x74u);
    return block;
}

// orig zettai 0x00103b78, mugen-1 0x00103bd8, mugen-2 0x00103c00, eigou-1 0x00103bd8, eigou-2 0x00103bd8; cluster C00064
// Allocates size bytes (16-byte aligned, no name/file/line) from the default heap through C00023 when the whole 64-bit
// a1 register equals 1 and through C00022 otherwise; returns the block.
gptr<void> Common_HeapAlloc16_C00064(uint64_t size, uint64_t mode)
{
    T37Entry g(kAddr_Common_HeapAlloc16_C00064, 0x10);
    const bool second = mode == 1u;
    g.w(V0, 1u);
    g.reg(V1, size);
    g.w(A0, kData_Obj_DefaultHeap);
    g.reg(A1, size);
    g.w(A2, 0x10u);
    g.w(A3, 0u);
    g.w(T0, 0u);
    g.w(T1, 0u);
    gptr<void> block;
    if (second)
    {
        const uint64_t ep = g.begin(0x2cu, kAddr_C00023, 0x34u);
        block = C00023(gptr<void>(kData_Obj_DefaultHeap), size, 0x10u, gptr<const char>(0), gptr<const char>(0), 0u);
        if (!g.resume(ep))
            return block;
    }
    else
    {
        const uint64_t ep = g.begin(0x58u, kAddr_C00022, 0x60u);
        block = C00022(gptr<void>(kData_Obj_DefaultHeap), size, 0x10u, gptr<const char>(0), gptr<const char>(0), 0u);
        if (!g.resume(ep))
            return block;
    }
    g.leave(0x64u);
    return block;
}
GA2_END_DISC_NS
