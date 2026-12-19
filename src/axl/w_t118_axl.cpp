// t118, axl: C04763, the chunked submit through the function pointers of the Axl object.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "ga2/field.h"
#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x002315a0, mugen-1 0x0024b000, mugen-2 0x00233050, eigou-1 0x00257d00, eigou-2 0x0024c070; cluster C04763
// Descriptive name. The Axl object (Axl_GetObjectPtr, read again before every use) holds plain function pointers at +0x34,
// +0x3c and +0x40; when the words at +0x3c or +0x40 are 0 the result is 0 and nothing else happens. Otherwise five state words
// are fetched with Axl_CopySelectedWord_C04624 (selectors 6, 7, 8, 0xb, 9 into the frame at +0, +4, +8, +0xc, +0x10) and a flag
// word is built: 1 (2 when word 0 is 1, 6 when word 1 is 1 as well), |0x800 for word 2 == 1, |0x100 for word 3 == 1, |0x80 for
// word 4 == 1; mode (a0, whole register) 2 or 0x12 adds 0x200, mode 0x23 adds 0x1000. The function at +0x34 is called with the
// flags (a0 only). Then `count` (a1, whole register) is sent in chunks: chunk = min(word kData_Word_7fd7f8_t118 sign-extended,
// count) (unsigned, whole register), count = low word difference (subu), the function at +0x3c called with the chunk and its
// v0 added (32 bit) to the sum; when the count is not zero it grows by 2 (mode 0x13), 1 (mode 0x12) or 2 (mode 0x23) before the
// next round. At the end the function at +0x40 is called with 0 and its v0 added; the result is the sum + 0x30. The frame is 0x70
// (state words at +0..+0x10, s0..s7 at +0x20..+0x58, ra at +0x60); the callees do not read it.
int32_t Axl_SubmitChunks_C04763(uint64_t mode, uint64_t count)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t base = frame.addr();
    t115::spill(frame, 0x20u, 16u);
    t115::spill(frame, 0x28u, 17u);
    t115::spill(frame, 0x30u, 18u);
    t115::spill(frame, 0x38u, 19u);
    t115::spill(frame, 0x40u, 20u);
    t115::spill(frame, 0x48u, 21u);
    t115::spill(frame, 0x50u, 22u);
    t115::spill(frame, 0x58u, 23u);
    t115::spill(frame, 0x60u, 31u);
    uint32_t sum = 0u; // s4
    if (::ga2::field<uint32_t>(Axl_GetObjectPtr(), 0x3cu) == 0u)
        return 0;
    if (::ga2::field<uint32_t>(Axl_GetObjectPtr(), 0x40u) == 0u)
        return 0;
    (void)Axl_CopySelectedWord_C04624(6u, gptr<void>(base + 0x0u));
    (void)Axl_CopySelectedWord_C04624(7u, gptr<void>(base + 0x4u));
    (void)Axl_CopySelectedWord_C04624(8u, gptr<void>(base + 0x8u));
    (void)Axl_CopySelectedWord_C04624(0xbu, gptr<void>(base + 0xcu));
    (void)Axl_CopySelectedWord_C04624(9u, gptr<void>(base + 0x10u));
    const uint64_t word0 = t115::word(::ga2::at<uint32_t>(base + 0x0u));
    uint64_t flags = 2u;
    if (word0 != 1u)
        flags = 1u;
    else if (t115::word(::ga2::at<uint32_t>(base + 0x4u)) == word0)
        flags = 6u;
    if (t115::word(::ga2::at<uint32_t>(base + 0x8u)) == 1u)
        flags |= 0x800u;
    if (t115::word(::ga2::at<uint32_t>(base + 0xcu)) == 1u)
        flags |= 0x100u;
    if (t115::word(::ga2::at<uint32_t>(base + 0x10u)) == 1u)
        flags |= 0x80u;
    if (mode == 2u || mode == 0x12u)
        flags |= 0x200u;
    else if (mode == 0x23u)
        flags |= 0x1000u;
    ::ga2::call<uint64_t(uint64_t)>(::ga2::field<uint32_t>(Axl_GetObjectPtr(), 0x34u), flags);
    uint64_t remaining = count; // s1
    if (remaining != 0u)
    {
        do
        {
            uint64_t chunk = t115::word(::ga2::at<uint32_t>(kData_Word_7fd7f8_t118)); // s0
            if (!(chunk < remaining))
                chunk = remaining;
            const uint32_t function = ::ga2::field<uint32_t>(Axl_GetObjectPtr(), 0x3cu);
            remaining = t115::word(static_cast<uint32_t>(remaining) - static_cast<uint32_t>(chunk)); // subu in the delay slot
            const uint64_t result = ::ga2::call<uint64_t(uint64_t)>(function, chunk);
            sum += static_cast<uint32_t>(result);
            if (remaining == 0u)
                break;
            if (mode == 0x13u)
                remaining = t115::word(static_cast<uint32_t>(remaining) + 2u);
            else if (mode == 0x12u)
                remaining = t115::word(static_cast<uint32_t>(remaining) + 1u);
            else if (mode == 0x23u)
                remaining = t115::word(static_cast<uint32_t>(remaining) + 2u);
        } while (remaining != 0u);
    }
    const uint64_t last = ::ga2::call<uint64_t(uint64_t)>(::ga2::field<uint32_t>(Axl_GetObjectPtr(), 0x40u), 0u);
    sum += static_cast<uint32_t>(last);
    return static_cast<int32_t>(sum + 0x30u);
}
GA2_END_DISC_NS
