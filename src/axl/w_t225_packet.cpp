// t225: a packet submit by mode, and two record copies into the open packet.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t225.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0023f160, mugen-1 0x00258d80, mugen-2 0x00240c10, eigou-1 0x00265a80, eigou-2 0x00259df0; cluster C04943
// mode 5: copies the 0x60 bytes of src into the mode packet at +0x10, applies the inverse of the fixed matrix to the
// vectors at +0x10, +0x30 and +0x50 and submits the packet. mode 9: appends the packet's head (+0x80, 16 bytes) and the
// 0x30 bytes of src to the other packet buffer. Any other mode does nothing. The result is always 1. The mode is
// compared as a whole register. Frame 0x50: the inverse matrix.
int32_t Axl_SubmitModePacket_C04943(uint64_t mode, gptr<void> src)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kRa);
    const uint32_t packet = kData_Buf_ModePacket_t225;
    if (mode == 5u)
    {
        for (uint32_t block = 0; block < 0x60u; block += 0x20u)
        {
            uint64_t words[4];
            for (uint32_t i = 0; i < 4u; ++i)
                words[i] = load<uint64_t>(src.addr + block + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                store<uint64_t>(packet + 0x10u + block + 8u * i, words[i]);
        }
        const uint32_t matrix = frame.addr();
        sceVu0InversMatrix(gptr<float>(matrix), gptr<float>(kData_Mtx_Inverse_t225));
        for (uint32_t offset = 0x10u; offset <= 0x50u; offset += 0x20u)
            sceVu0ApplyMatrix(gptr<float>(packet + offset), gptr<float>(matrix), gptr<float>(packet + offset));
        (void)Axl_SubmitPacketCopy(gptr<void>(packet));
    }
    else if (mode == 9u)
    {
        uint32_t out = Axl_FlipPacketBuffer().addr;
        const uint64_t head0 = load<uint64_t>(packet + 0x80u);
        const uint64_t head1 = load<uint64_t>(packet + 0x88u);
        store<uint64_t>(out, head0);
        store<uint64_t>(out + 8u, head1);
        out += 0x10u;
        uint64_t words[4];
        for (uint32_t i = 0; i < 4u; ++i)
            words[i] = load<uint64_t>(src.addr + 8u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            store<uint64_t>(out + 8u * i, words[i]);
        const uint64_t tail0 = load<uint64_t>(src.addr + 0x20u);
        const uint64_t tail1 = load<uint64_t>(src.addr + 0x28u);
        store<uint64_t>(out + 0x20u, tail0);
        store<uint64_t>(out + 0x28u, tail1);
        Axl_SetPacketBase(out + 0x30u);
    }
    return 1;
}

// orig zettai 0x00232058, mugen-1 0x0024bab8, mugen-2 0x00233b08, eigou-1 0x002587b8, eigou-2 0x0024cb28; cluster C04774
// Copies the four quadwords of the record at zettai 0x2cf510 into the packet. Result: the copy's address. The
// unreferenced routines that follow in the cluster's range have no caller or pointer and are not translated.
gptr<void> Axl_CopyRecordToPacket_C04774()
{
    return Axl_CopyToPacket(gptr<void>(kData_Pkt_2cf510_t225), 4);
}

// orig zettai 0x002321c8, mugen-1 0x0024bc28, mugen-2 0x00233c78, eigou-1 0x00258928, eigou-2 0x0024cc98; cluster C04775
// Copies the five quadwords of the record at zettai 0x2cf550 into the packet. Result: the copy's address. The
// unreferenced routines that follow in the cluster's range are not translated.
gptr<void> Axl_CopyRecordToPacket_C04775()
{
    return Axl_CopyToPacket(gptr<void>(kData_Pkt_2cf550_t225), 5);
}
GA2_END_DISC_NS
