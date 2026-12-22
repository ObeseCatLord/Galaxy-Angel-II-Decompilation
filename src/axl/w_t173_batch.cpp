// t173: closes the open sprite batch in the current packet.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00222760, mugen-1 0x0023c1b8, mugen-2 0x00224210, eigou-1 0x00248eb8, eigou-2 0x0023d228; cluster C04551
// Only when the current Axl object is this module's object and a batch is open (the flag is cleared): appends a VIF word
// (0x14000000) to the batch's packet, goes back to the saved header position and writes there an unpack code, the element
// count with bit 15, the GIF tag words (the low word holds the drawing flags & ~7 | 6, shifted left 15) and a zero,
// restores the write cursor and aligns the packet to a quadword. With a non-zero count the packet buffers are flipped and
// the new base is offset by what the packet holds. Descriptive name. Every word re-reads the packet pointer and cursor.
void Axl_CloseSpriteBatch_C04551()
{
    if (Axl_GetObjectPtr().addr != kData_Obj_SpriteObject_t173)
        return;
    if (at<uint32_t>(kData_Word_BatchOpen_t173) == 0u)
        return;
    at<uint32_t>(kData_Word_BatchOpen_t173) = 0u;
    const auto packet = [] { return gptr<void>(at<uint32_t>(kData_Word_BatchPacket_t173)); };
    const auto put = [&](uint32_t value) {
        const gptr<void> current = packet();
        const uint32_t cursor = field<uint32_t>(current, 0x0);
        at<uint32_t>(cursor) = value;
        field<uint32_t>(current, 0x0) = cursor + 4u;
    };
    const gptr<void> first = packet(); // kept in a0 for the flag query's stores
    {
        const uint32_t cursor = field<uint32_t>(first, 0x0);
        at<uint32_t>(cursor) = 0x14000000u;
        field<uint32_t>(first, 0x0) = cursor + 4u;
    }
    const gptr<void> rewound = packet();
    const uint32_t mark = at<uint32_t>(kData_Word_BatchMark_t173);
    const uint32_t end = field<uint32_t>(rewound, 0x0);
    field<uint32_t>(rewound, 0x0) = mark;
    const uint32_t flags = Axl_GetFlags();
    put(0x6c018000u);
    put(at<uint32_t>(kData_Word_BatchCount_t173) | 0x8000u);
    put((((flags & ~7u) | 6u) << 15) | 0x50004000u);
    put(0x00042421u);
    put(0u);
    const gptr<void> closing = packet();
    field<uint32_t>(closing, 0x0) = end;
    (void)Sce_Packet_AlignQw(closing);
    if (at<uint32_t>(kData_Word_BatchCount_t173) == 0u)
        return;
    const gptr<void> base = Axl_FlipPacketBuffer();
    const gptr<void> flushed = packet();
    const uint32_t start = field<uint32_t>(flushed, 0x4);
    const uint32_t cursor = field<uint32_t>(flushed, 0x0);
    Axl_SetPacketBase(base.addr + (cursor - start));
}
GA2_END_DISC_NS
