// t224: two more tail calls that copy a fixed record into the open packet (the t172 family) and the submit of a 0x30 byte
// record behind one of two 16 byte packet heads. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // Doublewords are read (ldl / ldr) and then written (sdl / sdr).
    template <uint32_t Size> void move224(uint32_t to, uint32_t from)
    {
        uint8_t block[Size];
        std::memcpy(block, &::ga2::at<uint8_t>(from), Size);
        std::memcpy(&::ga2::at<uint8_t>(to), block, Size);
    }
}

// orig zettai 0x00232348, mugen-1 0x0024bda8, mugen-2 0x00233df8, eigou-1 0x00258aa8, eigou-2 0x0024ce18; cluster C04776
// Copies the four quadwords of the record at zettai 0x2cf3b0 into the packet. Result: the copy's address. (The cluster
// also holds setters of the record that nothing jumps to.)
gptr<void> Axl_CopyRecordToPacket_C04776()
{
    return Axl_CopyToPacket(gptr<void>(kData_Pkt_Record4_t224), 4);
}

// orig zettai 0x002324f8, mugen-1 0x0024bf58, mugen-2 0x00233fa8, eigou-1 0x00258c58, eigou-2 0x0024cfc8; cluster C04777
// Copies the five quadwords of the record at zettai 0x2cf3f0 into the packet. Result: the copy's address.
gptr<void> Axl_CopyRecordToPacket_C04777()
{
    return Axl_CopyToPacket(gptr<void>(kData_Pkt_Record5_t224), 5);
}

// orig zettai 0x002404a0, mugen-1 0x0025a110, mugen-2 0x00241f50, eigou-1 0x00266e10, eigou-2 0x0025b180; cluster C04964
// Type 9 or 10 (whole register) with a record: takes the next packet buffer (C04577), writes the type's 16 byte head and
// the record's 0x30 bytes, and makes the quadword behind them the new packet base. Always returns 1. Frame 0x10.
int32_t Axl_SubmitRecordPacket_C04964(int64_t type, uint64_t source)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    uint32_t head = 0u;
    if (type == 9)
        head = kData_Pkt_Head9_t224;
    else if (type == 10)
        head = kData_Pkt_Head10_t224;
    else
        return 1;
    if (source == 0u)
        return 1;
    const uint32_t packet = Axl_FlipPacketBuffer().addr;
    move224<16u>(packet, head);
    const uint32_t body = packet + 0x10u;
    const uint32_t record = static_cast<uint32_t>(source);
    move224<32u>(body, record);
    move224<16u>(body + 0x20u, record + 0x20u);
    Axl_SetPacketBase(body + 0x30u);
    return 1;
}
GA2_END_DISC_NS
