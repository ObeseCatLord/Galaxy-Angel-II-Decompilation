// t198: the loader RPC call that loads a part of an ELF file.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00278728, mugen-1 0x00294328, mugen-2 0x0027a1e8, eigou-1 0x002a10a8, eigou-2 0x002953a8; cluster C05951
// _sceSifLoadElfPart (SDK symbol database match): binds the loader, builds the request (path at +8, section name at
// +0x104, 0xfc bytes each and a zero after them) in the block that also receives the answer, and calls `function` on the
// loader. 0xffff0000 when the bind fails, -65540 when the tool check C05939 refuses, -65537 when the call fails,
// -65539 when the answer's first word is 0; else out gets the two answer words and 0. Frame 0x70: s0 +0x10, s1 +0x20,
// s2 +0x30, s3 +0x40, s4 +0x50, ra +0x60; the ninth argument of the call at +0.
int32_t _sceSifLoadElfPart(gptr<const char> path, gptr<const char> section, gptr<uint32_t> out, uint32_t function)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x40, w114::kS3);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x60, w114::kRa);
    w114::save(frame, 0x20, w114::kS1);
    if (_lf_bind() < 0)
        return static_cast<int32_t>(0xffff0000u);
    if (Sce_ThreeWordsAllDiffer() != 0)
        return static_cast<int32_t>(0xfffefffcu);
    const uint32_t block = kData_Buf_LfReceive_t190;
    (void)Libc_strncpy(gptr<char>(block + 8u), path, 0xfcu);
    ::ga2::store<uint8_t>(block + 0x103u, 0u);
    (void)Libc_strncpy(gptr<char>(block + 0x104u), section, 0xfcu);
    ::ga2::store<uint8_t>(block + 0x1ffu, 0u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    const uint64_t address = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(block)));
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientLf_t190), function, 0u, address, 0x200, address, 0x10, 0u, 0u) < 0)
        return static_cast<int32_t>(0xfffeffffu);
    const uint32_t first = ::ga2::load<uint32_t>(block);
    if (first == 0u)
        return static_cast<int32_t>(0xfffefffdu);
    ::ga2::store<uint32_t>(out.addr, first);
    ::ga2::store<uint32_t>(out.addr + 4u, ::ga2::load<uint32_t>(block + 4u));
    return 0;
}
GA2_END_DISC_NS
