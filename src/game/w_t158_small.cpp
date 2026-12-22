// Wave t158: small routines that became ready with the native libkernel leaves: a powf tail call, an interrupt handler
// release, the PatchIsNeeded probe, a SIF DMA send that waits for completion and the fill of a range of 0x38 byte records.
// Names are descriptive unless a comment cites the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t sx158(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    // ADDIU on a register: the 32 bit sum, sign-extended.
    uint64_t addiu158(uint64_t value, uint32_t add) { return sx158(static_cast<uint32_t>(value) + add); }
}

// orig zettai 0x0025d878, mugen-1 0x002776f0, mugen-2 0x0025f328, eigou-1 0x00284470, eigou-2 0x00278760; cluster C05486
// descriptive name: tail jump to __ieee754_powf (C05491) with the arguments untouched; ra goes through the 0x10 byte frame.
float Libc_PowfTail_C05486(float x, float y)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
    }
    return Libc_ieee754_powf(x, y);
}

// orig zettai 0x002235d8, mugen-1 0x0023d030, mugen-2 0x00225088, eigou-1 0x00249d30, eigou-2 0x0023e0a0; cluster C04564
// descriptive name: clears the register self +0x00 points at (a timer mode register) and removes the interrupt handler
// self +0x18 (when not negative) from cause 9 if that register is 0x10000010, else from cause 10; the id becomes -1.
// v0 is the kernel's result, or the negative id when there is nothing to remove.
int32_t Common_ReleaseIntcHandler_C04564(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t mode = ::ga2::load<uint32_t>(self.addr);
    ::ga2::store<uint32_t>(mode, 0u);
    const int32_t id = ::ga2::load<int32_t>(self.addr + 0x18u);
    if (id < 0)
        return id;
    const int32_t result = RemoveIntcHandler(mode != 0x10000010u ? 10u : 9u, static_cast<uint64_t>(static_cast<int64_t>(id)));
    ::ga2::store<uint32_t>(self.addr + 0x18u, 0xffffffffu);
    return result;
}

// orig zettai 0x002790a0, mugen-1 0x00294ca0, mugen-2 0x0027ab60, eigou-1 0x002a1a20, eigou-2 0x00295d20; cluster C05974
// SDK symbol database match: PatchIsNeeded. Writes the OSD configuration with version 1, reads it back, restores the old one;
// returns 1 when the version field read back is 0 (the kernel dropped it).
int32_t PatchIsNeeded()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t old = frame.addr();
    const uint32_t probe = old + 4u;
    GetOsdConfigParam(sx158(old));
    ::ga2::store<uint32_t>(probe, (::ga2::load<uint32_t>(old) & 0xffff1fffu) | 0x2000u);
    SetOsdConfigParam(sx158(probe));
    GetOsdConfigParam(sx158(probe));
    SetOsdConfigParam(sx158(old));
    return ((::ga2::load<uint32_t>(probe) >> 13) & 7u) == 0u ? 1 : 0;
}

// orig zettai 0x00245bd8, mugen-1 0x0025f7d8, mugen-2 0x00247688, eigou-1 0x0026c518, eigou-2 0x00260848; cluster C05072
// descriptive name: sends size bytes at src to dest over SIF DMA and waits until the transfer is no longer pending. Returns
// size, or 0 for a size that is not positive (nothing is sent).
int64_t Common_SifDmaSendAndWait_C05072(uint32_t dest, uint32_t src, int64_t size)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kRa);
    if (size <= 0)
        return 0;
    const uint32_t dmat = frame.addr();
    ::ga2::store<uint32_t>(dmat + 0x0u, src);
    ::ga2::store<uint32_t>(dmat + 0x4u, dest);
    ::ga2::store<uint32_t>(dmat + 0x8u, static_cast<uint32_t>(size));
    ::ga2::store<uint32_t>(dmat + 0xcu, 0u);
    FlushCache(0u);
    const uint64_t id = static_cast<uint64_t>(static_cast<int64_t>(sceSifSetDma(sx158(dmat), 1u)));
    // UNVERIFIED: the repeat arm; the port's sceSifDmaStat completes at once, so the tests take the loop's exit only.
    while (sceSifDmaStat(id) >= 0)
        ::ga2::abi::spin();
    return size;
}

// orig zettai 0x00293540, mugen-1 0x002af9f0, mugen-2 0x00295050, eigou-1 0x002bda38, eigou-2 0x002b0a70; cluster C06551
// descriptive name: std::fill of a range of 0x38 byte records {two words, three vectors of 0x24 byte records at +0x08,
// +0x18 and +0x28} with the record at value.
void Game_FillRecords38_C06551(uint64_t first, uint64_t last, uint64_t value)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, w114::kRa);
    for (uint64_t at = first; at != last; at = addiu158(at, 0x38u))
    {
        const uint32_t out = static_cast<uint32_t>(at), in = static_cast<uint32_t>(value);
        ::ga2::store<uint32_t>(out, ::ga2::load<uint32_t>(in));
        ::ga2::store<uint32_t>(out + 4u, ::ga2::load<uint32_t>(in + 4u));
        (void)Common_AssignRecordVector36_C06546(addiu158(at, 0x08u), addiu158(value, 0x08u));
        (void)Common_AssignRecordVector36_C06546(addiu158(at, 0x18u), addiu158(value, 0x18u));
        (void)Common_AssignRecordVector36_C06546(addiu158(at, 0x28u), addiu158(value, 0x28u));
    }
}

GA2_END_DISC_NS
