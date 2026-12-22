// t182: appends one element to the open sprite batch (closed by C04551).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00222b88, mugen-1 0x0023c5e0, mugen-2 0x00224638, eigou-1 0x002492e0, eigou-2 0x0023d650; cluster C04553
// Only when the current Axl object is the sprite object. Opens a batch if none is open: flips the packet buffer, restarts
// the batch packet there, opens a tag and keeps 0x14 bytes for the header C04551 writes. Then appends the twelve words of
// one element (three unpack codes numbered by the element count, the seven floats bit for bit and a colour word with
// `alpha` in the top byte) and closes the batch once it holds 32 (unsigned). Descriptive name. Every word re-reads the
// packet pointer and cursor. Frame 0x60: alpha +0, s0..s7 +0x10..+0x48, fp +0x50, ra +0x58.
void Axl_AddBatchSprite_C04553(uint32_t alpha, float f0, float f1, float f2, float f3, float f4, float f5, float f6)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x10u, w114::kS0);
    for (uint32_t i = 0; i < 7u; ++i)
        w114::save(frame, 0x18u + 8u * i, w114::kS1 + i);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, w114::kRa);
    at<uint32_t>(frame.addr()) = alpha;

    const uint32_t object = Axl_GetObjectPtr().addr;
    if (object != kData_Obj_SpriteObject_t173)
        return;
    if (at<uint32_t>(kData_Word_BatchOpen_t173) == 0u && Axl_GetObjectPtr().addr == object &&
        at<uint32_t>(kData_Word_BatchOpen_t173) != 1u)
    {
        at<uint32_t>(kData_Word_BatchOpen_t173) = 1u;
        const uint32_t base = Axl_FlipPacketBuffer().addr;
        Sce_Packet_Init(gptr<void>(at<uint32_t>(kData_Word_BatchPacket_t173)), base);
        (void)Sce_Packet_Reset(gptr<void>(at<uint32_t>(kData_Word_BatchPacket_t173)));
        (void)Sce_Packet_OpenTag(gptr<void>(at<uint32_t>(kData_Word_BatchPacket_t173)), 0u);
        at<uint32_t>(kData_Word_BatchCount_t173) = 0u;
        const uint32_t packet = at<uint32_t>(kData_Word_BatchPacket_t173);
        const uint32_t cursor = at<uint32_t>(packet);
        at<uint32_t>(kData_Word_BatchMark_t173) = cursor;
        at<uint32_t>(packet) = cursor + 0x14u;
    }
    const auto put = [](uint32_t value) {
        const uint32_t packet = at<uint32_t>(kData_Word_BatchPacket_t173);
        const uint32_t cursor = at<uint32_t>(packet);
        at<uint32_t>(cursor) = value;
        at<uint32_t>(packet) = cursor + 4u;
    };
    const auto code = [](uint32_t field, uint32_t bits) {
        return ((at<uint32_t>(kData_Word_BatchCount_t173) << 2) + field) | bits;
    };
    put(code(1u, 0x68018000u));
    put(::ga2::bitsOfFloat(f0));
    const uint32_t colour = (at<uint32_t>(frame.addr()) << 24) | 0x00808080u;
    put(::ga2::bitsOfFloat(f1));
    put(::ga2::bitsOfFloat(f2));
    put(code(2u, 0x64028000u));
    put(::ga2::bitsOfFloat(f3));
    put(::ga2::bitsOfFloat(f4));
    put(::ga2::bitsOfFloat(f5));
    put(::ga2::bitsOfFloat(f6));
    put(code(4u, 0x6e01c000u));
    put(colour);
    const uint32_t count = at<uint32_t>(kData_Word_BatchCount_t173) + 1u;
    at<uint32_t>(kData_Word_BatchCount_t173) = count;
    if (count >= 0x20u)
        Axl_CloseSpriteBatch_C04551();
}
GA2_END_DISC_NS
