// t279: initialize the system call table address by matching two kernel instruction references.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t243.h"

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx279(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x278ed0, mugen-1 0x294ad0, mugen-2 0x27a990, eigou-1 0x2a1850, eigou-2 0x295b50; cluster C05967
// SDK symbol database match. Install two entries, then intersect the two FindAddress
// streams after subtracting their instruction offsets. The common value is the table address.
void InitSystemCallTableAddress()
{
    ::ga2::GuestFrame frame(0x80u);
    for (uint32_t i = 0u; i < 7u; ++i)
        w114::save(frame, i * 0x10u, w114::kS0 + i);
    w114::save(frame, 0x70u, w114::kRa);

    const uint32_t tableWord = kData_Word_SyscallTable_t243;
    const uint32_t ordinalFirst = load<uint32_t>(tableWord + 8u);
    const uint32_t handlerFirst = load<uint32_t>(tableWord + 0xcu);
    (void)SetSyscall(sx279(ordinalFirst), sx279(handlerFirst));
    const uint32_t handlerSecond = load<uint32_t>(tableWord + 0x14u);
    const uint32_t ordinalSecond = load<uint32_t>(tableWord + 0x10u);
    (void)SetSyscall(sx279(ordinalSecond), sx279(handlerSecond));

    // The targets are the two functions immediately preceding FindAddress in each ELF.
    const uint32_t targetFirst = kAddr_FindAddress - 0x40u;
    const uint32_t targetSecond = kAddr_FindAddress - 0x78u;
    const uint64_t begin = sx279(0x80000000u), end = sx279(0x80080000u);
    uint32_t first = FindAddress(begin, end, sx279(targetFirst));
    uint32_t second = FindAddress(begin, end, sx279(targetSecond));
    uint32_t a = first - 0x20cu, b = second - 0x168u;
    while (a != b)
    {
        if (a < b)
        {
            first = FindAddress(sx279(first + 4u), end, sx279(targetFirst));
            a = first - 0x20cu;
        }
        else
        {
            second = FindAddress(sx279(second + 4u), end, sx279(targetSecond));
            b = second - 0x168u;
        }
    }
    store<uint32_t>(tableWord, a);
}
GA2_END_DISC_NS
