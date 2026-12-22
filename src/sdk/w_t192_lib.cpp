// t192: library leaves: an SPU2 block transfer request, sceMcMkdir and newlib's _kill_r.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx192(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00245618, mugen-1 0x0025f218, mugen-2 0x002470c8, eigou-1 0x0026bf58, eigou-2 0x00260288; cluster C05063
// Sends IOP command 0x80E0 (sceSdRemote) for channel self +4 with mode 0x13: address +0x48, size +0x4c rounded toward
// zero to 1 KiB, end address +0x48 + size at +0x54; the caller's t3 is passed through as the last argument. Marks the
// object started (word 0 = 2) and returns the remote call's result.
int32_t Sound_StartBlockTransfer_C05063(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t o = self.addr;
    int32_t size = at<int32_t>(o + 0x4cu);
    const uint32_t address = at<uint32_t>(o + 0x48u);
    const uint32_t offset = at<uint32_t>(o + 0x54u);
    const uint32_t channel = at<uint16_t>(o + 4u);
    if (size < 0)
        size = static_cast<int32_t>(static_cast<uint32_t>(size) + 0x3ffu);
    const uint32_t rounded = static_cast<uint32_t>(size >> 10) << 10;
    const uint32_t end = address + offset;
    const int32_t result = sceSdRemote(1u, 0x80E0u, channel, 0x13u, sx192(address), sx192(rounded), sx192(end), w114::reg(11));
    at<uint32_t>(o) = 2u;
    return result;
}

// orig zettai 0x00259168, mugen-1 0x00272d68, mugen-2 0x0025ac18, eigou-1 0x0027fae8, eigou-2 0x00273dd8; cluster C05346
// sceMcMkdir: the named request with mode 0x40; when it was started the memory card's pending command is set to 0xb.
int32_t sceMcMkdir(uint32_t port, uint32_t slot, uint64_t name)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const int32_t result = Sce_StartNamedRpc_C05345(port, slot, name, 0x40u);
    if (result == 0)
        store<uint32_t>(kData_Word_NamedState_t186, 0xbu);
    return result;
}

// orig zettai 0x002685a0, mugen-1 0x002841a8, mugen-2 0x0026a050, eigou-1 0x00290f28, eigou-2 0x00285218; cluster C05659
// newlib _kill_r: clears errno, calls kill, and copies errno into the reentrancy structure when the call failed.
int32_t Libc_kill_r_C05659(gptr<int32_t> reent, int64_t pid, uint64_t signal)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(kData_Word_KillErrno_t192, 0u);
    const int32_t result = Libc_Kill_C05805(pid, signal);
    if (result == -1)
    {
        const uint32_t error = load<uint32_t>(kData_Word_KillErrno_t192);
        if (error != 0u)
            store<uint32_t>(reent.addr, error);
    }
    return result;
}
GA2_END_DISC_NS
