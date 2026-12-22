// Wave t174, axl: two packet helpers, a ten-word record submitted as a sixteen-word packet (C04555) and the opening of the Sce
// packet for one static object (C04556). Descriptive names.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t174.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00222e50, mugen-1 0x0023c8a8, mugen-2 0x00224900, eigou-1 0x002495a8, eigou-2 0x0023d918; cluster C04555
// Nothing for a null source (the whole register is tested; result 0). Else ten words of src are spread over a 4 x 4 block on the
// stack (rows {0, 1, 0, 0}, {2, 4, 1.0f, 0}, {3, 5, 1.0f, 0}, {6, 7, 8, 9}, by word index of src), which is copied to +0x10 of the
// packet block (Sce_Copy64Bytes); the block is then submitted (Axl_SubmitPacketCopy; result its count). Frame 0x50.
int32_t Axl_SubmitTransformPacket_C04555(uint64_t src)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    if (src == 0u)
        return 0;
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t block = frame.addr();
    const uint32_t from = static_cast<uint32_t>(src);
    uint32_t w[10];
    for (uint32_t i = 0u; i < 10u; ++i)
        w[i] = load<uint32_t>(from + i * 4u);
    const uint32_t one = 0x3f800000u;
    const uint32_t out[16] = {w[0], w[1], 0u,   0u, w[2], w[4], one,  0u,
                              w[3], w[5], one,  0u, w[6], w[7], w[8], w[9]};
    for (uint32_t i = 0u; i < 16u; ++i)
        store<uint32_t>(block + i * 4u, out[i]);
    Sce_Copy64Bytes(gptr<void>(kData_Obj_PktBlock_t174 + 0x10u), gptr<void>(block));
    return Axl_SubmitPacketCopy(gptr<void>(kData_Obj_PktBlock_t174));
}

// orig zettai 0x00222f00, mugen-1 0x0023c958, mugen-2 0x002249b0, eigou-1 0x00249658, eigou-2 0x0023d9c8; cluster C04556
// Only when the current object (Axl_GetObjectPtr) is the static one and the open flag is not 1: sets the flag, flips the packet
// buffer and starts the Sce packet on it (init, reset, open a tag with no bits), clears the count word, saves the packet's write
// position and moves it 0x14 bytes on. The packet pointer is read again before every use.
void Axl_BeginObjectPacket_C04556()
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x10u);
    if (Axl_GetObjectPtr().addr != kData_Obj_BeamObj_t174)
        return;
    if (load<uint32_t>(kData_Word_BeamOpen_t174) == 1u)
        return;
    store<uint32_t>(kData_Word_BeamOpen_t174, 1u);
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    Sce_Packet_Init(gptr<void>(load<uint32_t>(kData_Ptr_BeamPacket_t174)), buffer);
    (void)Sce_Packet_Reset(gptr<void>(load<uint32_t>(kData_Ptr_BeamPacket_t174)));
    (void)Sce_Packet_OpenTag(gptr<void>(load<uint32_t>(kData_Ptr_BeamPacket_t174)), 0u);
    store<uint32_t>(kData_Word_BeamCount_t174, 0u);
    const uint32_t packet = load<uint32_t>(kData_Ptr_BeamPacket_t174);
    const uint32_t position = load<uint32_t>(packet);
    store<uint32_t>(kData_Word_BeamStart_t174, position);
    store<uint32_t>(packet, position + 0x14u);
}

GA2_END_DISC_NS
