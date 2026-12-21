// Wave t146, lib: _fopen_r (SDK symbol database: _fopen_r) of the stdio layer next to fseek (C05629) and the stream records (C05622).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // The three older callees (Libc_ParseStreamMode_C05698, Libc_ReserveStreamRecord_C05622, Libc_OpenReentrant_C05646) take their arguments
    // from the guest registers of the call being served (their C++ parameters are ignored), so the registers are set the way the listing
    // sets them before each call.
    void setReg(unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value); }
    constexpr unsigned kA0 = 4u, kA1 = 5u, kA2 = 6u, kA3 = 7u;
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x002658e0, mugen-1 0x002814e8, mugen-2 0x00267390, eigou-1 0x0028e268, eigou-2 0x00282558; cluster C05625
// _fopen_r (SDK symbol database): parses the mode string (Libc_ParseStreamMode_C05698(reent, mode, &flags): 0 for an invalid mode), reserves
// a stream record (Libc_ReserveStreamRecord_C05622(reent): 0 when none) and opens the path with the record's reentrant structure (the word
// +0x54), the open flags and the permissions 0o666 (Libc_OpenReentrant_C05646). A negative descriptor releases the record (halfword +0xc
// = 0) and returns 0; otherwise the record gets the descriptor (+0xe), the read / write / seek / close callbacks (C05664 .. C05667, +0x20
// .. +0x2c), the stream flags (+0xc), the cookie +0x1c (the record itself) and, when the stream flags have bit 8 set (append), an
// fseek(record, 0, 2). Returns the record. Frame 0x30: the open flags word at +0, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28.
// UNVERIFIED: the successful open (descriptor >= 0): the open stub (Libc_OpenStub_C05798) always fails, so no test reaches it.
gptr<void> Libc_fopen_r_C05625(gptr<void> reent, gptr<const char> path, gptr<const char> mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kRa);
    const uint32_t sp = frame.addr();
    setReg(kA0, widen(reent.addr));
    setReg(kA1, widen(mode.addr));
    setReg(kA2, widen(sp));
    const int32_t flags = Libc_ParseStreamMode_C05698(reent, mode, gptr<uint32_t>(sp));
    if (flags == 0)
        return gptr<void>(0u);
    setReg(kA0, widen(reent.addr));
    const gptr<void> record = Libc_ReserveStreamRecord_C05622(reent);
    if (record.addr == 0u)
        return gptr<void>(0u);
    const uint32_t openReent = ::ga2::load<uint32_t>(record.addr + 0x54u);
    setReg(kA0, widen(openReent));
    setReg(kA1, widen(path.addr));
    setReg(kA2, widen(::ga2::load<uint32_t>(sp)));
    setReg(kA3, 0x1B6u);
    const int32_t descriptor = Libc_OpenReentrant_C05646(gptr<void>(openReent), path, static_cast<int32_t>(::ga2::load<uint32_t>(sp)), 0x1B6);
    if (descriptor < 0)
    {
        ::ga2::store<uint16_t>(record.addr + 0xCu, 0u);
        return gptr<void>(0u);
    }
    // UNVERIFIED: the successful open
    ::ga2::store<uint16_t>(record.addr + 0xEu, static_cast<uint16_t>(descriptor));
    ::ga2::store<uint32_t>(record.addr + 0x20u, kAddr_Libc_StreamRead_C05664);
    ::ga2::store<uint32_t>(record.addr + 0x24u, kAddr_Libc_StreamWrite_C05665);
    ::ga2::store<uint32_t>(record.addr + 0x28u, kAddr_Libc_StreamSeek_C05666);
    ::ga2::store<uint32_t>(record.addr + 0x2Cu, kAddr_Libc_StreamClose_C05667);
    ::ga2::store<uint16_t>(record.addr + 0xCu, static_cast<uint16_t>(flags));
    ::ga2::store<uint32_t>(record.addr + 0x1Cu, record.addr);
    if ((static_cast<uint32_t>(flags) & 0x100u) != 0u)
        (void)Libc_fseek_C05629(record.addr, 0, 2);
    return record;
}
GA2_END_DISC_NS
