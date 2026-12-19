// Wave t132, lib: newlib __sprint (C05683) and fwrite (C05632).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0026a7c8, mugen-1 0x002863d0, mugen-2 0x0026c278, eigou-1 0x00293150, eigou-2 0x00287440; cluster C05683
// SDK symbol database match: __sprint (newlib vfprintf's flush of the uio): `fp` (a0, passed on untouched) is the stream and `uio`
// (a1, kept in s0) the scatter record whose +8 is the byte count left. A zero count clears +4 (the iovec count) and returns 0;
// otherwise Libc___sfvwrite_C05699(fp, uio) runs, then +4 and +8 are cleared and its result is returned. Frame 0x10: s0 +0, ra +8.
int32_t Libc___sprint_C05683(uint64_t fp, ::ga2::gptr<void> uio)
{
    using ::ga2::field;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    int32_t result = 0;
    if (field<uint32_t>(uio, 0x08u) == 0u)
    {
        field<uint32_t>(uio, 0x04u) = 0u;
    }
    else
    {
        result = Libc___sfvwrite_C05699(fp, uio);
        field<uint32_t>(uio, 0x04u) = 0u;
        field<uint32_t>(uio, 0x08u) = 0u;
    }
    return result;
}

// orig zettai 0x002663f8, mugen-1 0x00282000, mugen-2 0x00267ea8, eigou-1 0x0028ed80, eigou-2 0x00283070; cluster C05632
// SDK symbol database match: fwrite(buf, size, count, fp). The byte count n is the low 32 bits of count * size (mult). A uio is built in
// the frame (+0 iovec pointer = sp + 0x10, +4 iovec count 1, +8 bytes left = n; the iovec {buf, n} at +0x10 / +0x14) and
// Libc___sfvwrite_C05699(fp, uio) is called. When it returns 0 the result is `count` (the whole register a2, untouched); otherwise
// it is (n - bytes left in the uio) / size, an unsigned 32-bit division by the low word of size (the result sign-extended). The
// original's `break 0, 7` (size register 0) is unreachable: size 0 gives n = 0 and __sfvwrite returns 0 for an empty uio. `size`
// and `count` are whole registers (beql / daddu). Frame 0x40: s0 +0x20, s1 +0x28, s2 +0x30, ra +0x38.
uint64_t Libc_fwrite_C05632(::ga2::gptr<void> buf, uint64_t size, uint64_t count, uint64_t fp)
{
    using ::ga2::field;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x20, w114::kS0);
    const uint32_t n = static_cast<uint32_t>(count) * static_cast<uint32_t>(size);
    const ::ga2::gptr<void> uio(frame.addr());
    field<uint32_t>(uio, 0x10u) = buf.addr;
    w114::save(frame, 0x38, w114::kRa);
    field<uint32_t>(uio, 0x00u) = frame.addr() + 0x10u;
    field<uint32_t>(uio, 0x04u) = 1u;
    field<uint32_t>(uio, 0x14u) = n;
    field<uint32_t>(uio, 0x08u) = n;
    const int32_t status = Libc___sfvwrite_C05699(fp, uio);
    if (status == 0)
        return count;
    const uint32_t left = field<uint32_t>(uio, 0x08u);
    // UNVERIFIED: size's low word 0 cannot reach here (the original traps with break 7 there; n would be 0 and the status 0)
    const uint32_t quotient = static_cast<uint32_t>(size) == 0u ? 0u : (n - left) / static_cast<uint32_t>(size);
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(quotient)));
}

GA2_END_DISC_NS
