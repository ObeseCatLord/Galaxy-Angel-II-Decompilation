// t57: the reallocation routine of the Asn memory wrapper (asn/asn_mem.c).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t57.h"
#include "ga2/field.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x21c3a8, mugen-1 0x235d98, mugen-2 0x21de58, eigou-1 0x242a98, eigou-2 0x236e08; cluster C04486
// descriptive name (file asn/asn_mem.c by its strings): allocates size bytes (a whole register, the allocator takes its low
// 32 bits) from the default heap, 0x10 aligned, named by the string Str_C04486_name, file Str_C04486_file, line 0x2d. With
// a non-null block (a whole register; its low 32 bits address the block) it then reads the block's size word through C00043 (stored at the local at sp + 0 of the 0x40 byte frame:
// left as it was when that call stores nothing), copies min(size, that word sign-extended; unsigned 64 bit compare) bytes
// (low 32 bits) from the block to the new one with memcpy and releases the block through C00024 (file string, line 0x35).
// Returns the new block.
gptr<void> Asn_ReallocBlock_C04486(uint64_t block, uint64_t size)
{
    ::ga2::GuestFrame frame(0x40u); // the original's frame; the out word of C00043 is the local at sp + 0
    const gptr<void> heap(kData_Heap_Default);
    const gptr<const char> file(kData_Str_C04486_file);
    const gptr<void> result = C00022(heap, size, 0x10u, gptr<const char>(kData_Str_C04486_name), file, 0x2du);
    if (block == 0u) // a whole register: only an all zero block is null
        return result;
    const gptr<void> payload(static_cast<uint32_t>(block));
    Common_GetBlockCallerInfo_C00043(heap.addr, payload, frame.addr(), 0u, 0u);
    const uint64_t old = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(gptr<void>(frame.addr()), 0)));
    const uint64_t count = size < old ? size : old;
    Libc_memcpy(result, gptr<const void>(payload.addr), static_cast<uint32_t>(count));
    C00024(heap, payload, file.addr, 0x35u);
    return result;
}
GA2_END_DISC_NS
