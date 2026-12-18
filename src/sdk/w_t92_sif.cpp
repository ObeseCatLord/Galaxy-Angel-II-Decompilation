// SDK-area function of wave t92: sceSifAddRebootNotifyHandler (C06030), SDK symbol database match. The cluster's instruction listing is
// the 88 bytes up to its jr (the dossier's size of 268 bytes also covers the functions that follow it). The data addresses are the t88
// header's (the two words of the table pointer and count, and the 0x200 byte buffer of the entries with the high bit set).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t88.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint32_t currentGp() { return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::gpr128(28))); }
}

// orig zettai 0x0027ada0, mugen-1 0x002969a0, mugen-2 0x0027c860, eigou-1 0x002a3720, eigou-2 0x00297a20; cluster C06030
// SDK symbol sceSifAddRebootNotifyHandler: registers a reboot notification callback. The index is a whole 64-bit register: a
// non-negative one selects the entry of the table at kData_Word_2d3590_t88 whose count is the (sign-extended) word
// kData_Word_2d3594_t88; a negative one is masked with 0x7fffffff and selects among the 0x20 entries of the buffer at
// kData_Buf_836508_t88. The index is compared unsigned against the count (a whole register), and an index outside it returns
// 0x80000069. Otherwise, with interrupts disabled (DIntr; EIntr afterwards when they were enabled) the 16 byte entry takes the handler
// at +0, the argument at +4 and the caller's gp at +8. Returns 0.
int32_t sceSifAddRebootNotifyHandler(int64_t index, uint32_t handler, uint32_t argument)
{
    uint64_t slot = static_cast<uint64_t>(index);
    uint32_t table;
    uint64_t limit;
    if (index >= 0)
    {
        table = at<uint32_t>(kData_Word_2d3590_t88);
        limit = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(at<uint32_t>(kData_Word_2d3594_t88))));
    }
    else
    {
        slot &= 0x7FFFFFFFull;
        table = kData_Buf_836508_t88;
        limit = 0x20u;
    }
    if (!(slot < limit))
        return static_cast<int32_t>(0x80000069u);
    const int32_t enabled = DIntr();
    const uint32_t entry = (static_cast<uint32_t>(slot) << 4) + table;
    field<uint32_t>(gptr<void>(entry), 0) = handler;
    field<uint32_t>(gptr<void>(entry), 4) = argument;
    field<uint32_t>(gptr<void>(entry), 8) = currentGp();
    if (enabled != 0)
        (void)EIntr();
    return 0;
}
GA2_END_DISC_NS
