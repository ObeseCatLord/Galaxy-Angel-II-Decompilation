// SDK-area functions of wave t93: libcdvd sceCdPOffCallback C05202, the memory card interrupt readers Sce_mceIntrReadFixAlign_C05349 C05349 and
// Sce_mceStorePwd_C05356 C05356 (SDK symbol database matches; they copy through the uncached mirror 0x20000000 and signal the memory card
// semaphore), and the bus clock conversions C06020 (ticks to seconds and microseconds) and C06022 (rate of a tick count). The
// unmatched ones have descriptive names. Per-disc data addresses come from the t93 data header (checked against each listing).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t93.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    uint32_t currentGp() { return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::gpr128(28))); }

    constexpr uint32_t kUncached = 0x20000000u;

    // One of the two byte copy loops of Sce_mceIntrReadFixAlign_C05349: count bytes (re-read from *countAddress after every byte, as the
    // listing does) from source to dest and to its uncached mirror.
    void copyThroughMirror(uint32_t countAddress, uint32_t source, uint32_t dest)
    {
        int32_t index = 0;
        uint32_t plain = dest;
        uint32_t mirror = dest | kUncached;
        do
        {
            const uint8_t byte = at<uint8_t>(source + static_cast<uint32_t>(index));
            index = index + 1;
            at<uint8_t>(plain) = byte;
            at<uint8_t>(mirror) = byte;
            plain = plain + 1u;
            mirror = mirror + 1u;
        } while (index < at<int32_t>(countAddress));
    }
}

// orig zettai 0x0024bd08, mugen-1 0x00265908, mugen-2 0x0024d7b8, eigou-1 0x00272680, eigou-2 0x00266978; cluster C05202
// sceCdPOffCallback (SDK symbol database match): with the setup state word kData_Word_2cfdc8_t93 negative PowerOffCB runs first;
// then, with interrupts disabled (DIntr's result is kept, EIntr runs only when it was enabled), the callback record is replaced:
// the old function (kData_Word_825a48_t93) is read, the argument (+8), the function and the caller's gp (+4) are stored (in that
// order) and the old function is returned (LW: sign-extended).
int32_t sceCdPOffCallback(uint32_t func, uint32_t data)
{
    if (at<int32_t>(kData_Word_2cfdc8_t93) < 0)
        (void)PowerOffCB();
    const int32_t enabled = DIntr();
    const uint32_t previous = at<uint32_t>(kData_Word_825a48_t93);
    at<uint32_t>(kData_Word_825a50_t93) = data;
    at<uint32_t>(kData_Word_825a48_t93) = func;
    at<uint32_t>(kData_Word_825a4c_t93) = currentGp();
    if (enabled != 0)
        (void)EIntr();
    return static_cast<int32_t>(previous);
}

// orig zettai 0x00259340, mugen-1 0x00272f40, mugen-2 0x0025adf0, eigou-1 0x0027fcc0, eigou-2 0x00273fb0; cluster C05349
// Sce_mceIntrReadFixAlign_C05349 (SDK symbol database match): the request block at buf | 0x20000000 holds two byte counts (+0 and +4), two
// destination addresses (+8 and +12) and two data areas (+0x10 and +0x50). Each nonzero positive count copies that many bytes of
// its area to its destination and to the destination's uncached mirror (the destination | 0x20000000), one byte at a time with
// the count re-read from the block after every byte. The memory card semaphore (word kData_Word_2d1bd8_t93) is signaled by a
// tail jump to iSignalSema and its result is returned. (The second section is entered after the first one whenever its count is
// not zero; the listing's early exit for a zero second count is the same as the positive-count test.)
int32_t Sce_mceIntrReadFixAlign_C05349(uint32_t buf)
{
    const uint32_t block = buf | kUncached;
    if (at<int32_t>(block) != 0)
    {
        const uint32_t dest = at<uint32_t>(block + 8u);
        if (at<int32_t>(block) > 0)
            copyThroughMirror(block, block + 0x10u, dest);
    }
    if (at<int32_t>(block + 4u) != 0)
    {
        const uint32_t dest = at<uint32_t>(block + 12u);
        if (at<int32_t>(block + 4u) > 0)
            copyThroughMirror(block + 4u, block + 0x50u, dest);
    }
    return iSignalSema(widen(at<uint32_t>(kData_Word_2d1bd8_t93)));
}

// orig zettai 0x00259ae0, mugen-1 0x002736e0, mugen-2 0x0025b590, eigou-1 0x00280460, eigou-2 0x00274750; cluster C05356
// Sce_mceStorePwd_C05356 (SDK symbol database match): with a nonzero destination (the whole register) copies the string at the uncached
// mirror of kData_Buf_827640_t93 to it, at most 0x3ff characters (strlen is called again when it is shorter than 0x400), adds the
// terminator after the copied bytes, and signals the memory card semaphore (word kData_Word_2d1bd8_t93) by a tail jump to
// iSignalSema, whose result is returned.
int32_t Sce_mceStorePwd_C05356(uint64_t dest)
{
    if (dest != 0u)
    {
        const gptr<const char> source(kData_Buf_827640_t93 | kUncached);
        uint32_t count = 0x3ffu;
        if (Libc_strlen(source) < 0x400u)
            count = Libc_strlen(source);
        (void)Libc_memcpy(gptr<void>(static_cast<uint32_t>(dest)), gptr<const void>(source.addr), count);
        at<uint8_t>(static_cast<uint32_t>(dest) + count) = 0u;
    }
    return iSignalSema(widen(at<uint32_t>(kData_Word_2d1bd8_t93)));
}

// orig zettai 0x0027a760, mugen-1 0x00296360, mugen-2 0x0027c220, eigou-1 0x002a30e0, eigou-2 0x002973e0; cluster C06020
// Splits a tick count of the 147456000 Hz bus clock (0x8ca0000): the quotient ticks / 0x8ca0000 (Libgcc_udivdi3) goes to the word
// at secOut when that is not 0; with usecOut not 0 the remainder (ticks - quotient * 0x8ca0000: the quotient's low word times the
// divisor as an unsigned 64 bit product) times 1000000 divided by 0x8ca0000 goes to the word at usecOut. All three arguments are
// whole registers; the stored words are the low halves of the quotients. Descriptive name.
void Sce_SplitBusClockTicks_C06020(uint64_t ticks, uint64_t secOut, uint64_t usecOut)
{
    constexpr uint64_t kBusClock = 0x08CA0000u;
    const uint32_t seconds = static_cast<uint32_t>(Libgcc_udivdi3(ticks, kBusClock));
    if (secOut != 0u)
        at<uint32_t>(static_cast<uint32_t>(secOut)) = seconds;
    if (usecOut == 0u)
        return;
    const uint64_t remainder = ticks - static_cast<uint64_t>(seconds) * kBusClock;
    at<uint32_t>(static_cast<uint32_t>(usecOut)) = static_cast<uint32_t>(Libgcc_udivdi3(remainder * 1000000u, kBusClock));
}

// orig zettai 0x0027a878, mugen-1 0x00296478, mugen-2 0x0027c338, eigou-1 0x002a31f8, eigou-2 0x002974f8; cluster C06022
// 147456000.0f (0x4d0ca000, the bus clock) divided by the tick count converted with Libgcc_floatdisf; a count with bit 63 set
// is converted as (x & 1) | (x >> 1) and doubled. The division is the FPU's (ga2::fdivS: a zero count gives the largest float).
// Descriptive name.
float Sce_BusClockOverTicks_C06022(uint64_t ticks)
{
    float count;
    if (static_cast<int64_t>(ticks) < 0)
    {
        const float half = Libgcc_floatdisf((ticks & 1u) | (ticks >> 1));
        count = half + half;
    }
    else
    {
        count = Libgcc_floatdisf(ticks);
    }
    const uint32_t clockBits = 0x4D0CA000u;
    float clock;
    std::memcpy(&clock, &clockBits, sizeof(clock));
    return ::ga2::fdivS(clock, count);
}
GA2_END_DISC_NS
