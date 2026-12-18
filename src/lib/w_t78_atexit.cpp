// t78, lib: C05616 is newlib's atexit (the SDK symbol database matches it by name): it registers a function pointer in the atexit
// block chain of the global reentrancy structure.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/field.h"
#include "../common/w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x002652d8, mugen-1 0x00280ee0, mugen-2 0x00266d88, eigou-1 0x0028dc60, eigou-2 0x00281f50; cluster C05616
// SDK symbol atexit (newlib). The reentrancy structure is the one the word at kData_ReentVar points to: its +0x148 word is the
// current atexit block (null: the static block at +0x14c is installed first); a block holds the next block at +0, the entry count
// at +4 (a signed compare against 0x20) and the function slots from +8. A full block is replaced by a new 0x88 byte block
// from Libc_Malloc (a null result gives -1) that is linked in front, with a zero count. The function (low word of the
// argument) goes to the slot of the count and the count grows; the result is 0.
int32_t Libc_atexit(uint32_t function)
{
    T37Entry g(kAddr_Libc_atexit, 0x20);
    const gptr<void> reent(field<uint32_t>(gptr<void>(kData_ReentVar), 0));
    uint32_t block = field<uint32_t>(reent, 0x148);
    g.w(A0, 0x88u); // the delay slot of the branch on the block (executed on both paths)
    if (block == 0u)
    {
        block = reent.addr + 0x14cu;
        field<uint32_t>(reent, 0x148) = block;
    }
    if (!(field<int32_t>(gptr<void>(block), 4) < 0x20))
    {
        // The JAL has an empty delay slot: a0 is still 0x88. The callee reads its registers from the context; with no entry
        // state (a call from C++) the argument register is set here.
        if (auto *ctx = ::ga2::g_env.ctx; ctx && !g)
            ::ga2::abi::setScalarReg(ctx->r[A0], 0x88u);
        const uint64_t ep = g.begin(0x44u, kAddr_Libc_Malloc, 0x4cu);
        // UNVERIFIED: no test runs the allocator behind Libc_Malloc (it needs the whole newlib heap state)
        block = Libc_Malloc(0x88u).addr;
        if (!g.resume(ep))
            return 0;
        g.w(V0, 0xffffffffu); // the delay slot of the beqz
        if (block == 0u)
        {
            g.leave(0x98u);
            return -1;
        }
        field<uint32_t>(gptr<void>(block), 4) = 0u;
        const gptr<void> current(field<uint32_t>(gptr<void>(kData_ReentVar), 0)); // lw v1, [s0]: read again after the call
        field<uint32_t>(gptr<void>(block), 0) = field<uint32_t>(current, 0x148);
        field<uint32_t>(current, 0x148) = block;
    }
    const uint32_t index = field<uint32_t>(gptr<void>(block), 4);
    field<uint32_t>(gptr<void>(block), 4) = index + 1u;
    field<uint32_t>(gptr<void>(block + 8u + (index << 2)), 0) = function;
    g.w(V0, 0u);
    g.leave(0x98u);
    return 0;
}
GA2_END_DISC_NS
