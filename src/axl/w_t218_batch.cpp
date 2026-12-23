// t218: appends one textured sprite to the open sprite batch.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    using ::ga2::at;
    using ::ga2::field;

    constexpr unsigned kS6_218b = 22u, kS7_218b = 23u, kFp_218b = 30u;

    uint32_t bits218b(float value)
    {
        uint32_t word;
        std::memcpy(&word, &value, sizeof(word));
        return word;
    }
}

// orig zettai 0x002228c8, mugen-1 0x0023c320, mugen-2 0x00224378, eigou-1 0x00249020, eigou-2 0x0023d390; cluster C04552
// Descriptive name. Only when the current Axl object is the sprite module's: opens a batch when none is open (flips the
// packet buffers, opens a tag and reserves 0x14 bytes for the header), appends the position (x, y, z), two texture
// corners and the RGBA colour as three VIF unpacks at the batch's element count, and closes the batch at 32 elements.
// Every word re-reads the packet pointer, its cursor and (for the unpack codes) the count.
void Axl_AddBatchSprite_C04552(uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha, float x, float y, float z,
                               float u0, float v0, float u1, float v1)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, kS6_218b);
    w114::save(frame, 0x48u, kS7_218b);
    w114::save(frame, 0x50u, kFp_218b);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x58u, w114::kRa);
    at<uint32_t>(frame.addr() + 0x0u) = red;
    at<uint32_t>(frame.addr() + 0x4u) = green;
    at<uint32_t>(frame.addr() + 0x8u) = blue;
    at<uint32_t>(frame.addr() + 0xcu) = alpha;

    const gptr<void> object = Axl_GetObjectPtr();
    if (object.addr != kData_Obj_SpriteObject_t173)
        return;
    const auto packet = [] { return gptr<void>(at<uint32_t>(kData_Word_BatchPacket_t173)); };
    const auto put = [&](uint32_t value) {
        const gptr<void> current = packet();
        const uint32_t cursor = field<uint32_t>(current, 0x0);
        at<uint32_t>(cursor) = value;
        field<uint32_t>(current, 0x0) = cursor + 4u;
    };

    if (at<uint32_t>(kData_Word_BatchOpen_t173) == 0u && Axl_GetObjectPtr().addr == object.addr &&
        at<uint32_t>(kData_Word_BatchOpen_t173) != 1u)
    {
        at<uint32_t>(kData_Word_BatchOpen_t173) = 1u;
        const gptr<void> base = Axl_FlipPacketBuffer();
        Sce_Packet_Init(packet(), base.addr);
        (void)Sce_Packet_Reset(packet());
        (void)Sce_Packet_OpenTag(packet(), 0u);
        at<uint32_t>(kData_Word_BatchCount_t173) = 0u;
        const gptr<void> opened = packet();
        const uint32_t cursor = field<uint32_t>(opened, 0x0);
        at<uint32_t>(kData_Word_BatchMark_t173) = cursor;
        field<uint32_t>(opened, 0x0) = cursor + 0x14u;
    }

    const auto slot = [](uint32_t offset) { return (at<uint32_t>(kData_Word_BatchCount_t173) << 2) + offset; };

    // position: V3-32
    put(slot(1u) | 0x68018000u);
    put(bits218b(x));
    put(bits218b(y));
    put(bits218b(z));
    // texture corners: two V2-32
    put(slot(2u) | 0x64028000u);
    put(bits218b(u0));
    put(bits218b(v0));
    put(bits218b(u1));
    put(bits218b(v1));
    // colour: unsigned V4-8
    const uint32_t color = (alpha << 24) | (red & 0xffu) | ((green & 0xffu) << 8) | ((blue & 0xffu) << 16);
    put(slot(4u) | 0x6e01c000u);
    put(color);

    const uint32_t count = at<uint32_t>(kData_Word_BatchCount_t173) + 1u;
    at<uint32_t>(kData_Word_BatchCount_t173) = count;
    if (!(count < 0x20u))
        Axl_CloseSpriteBatch_C04551();
}
GA2_END_DISC_NS
