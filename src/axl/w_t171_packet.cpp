// t171: packets built in the Axl double-buffered DMA packet. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline __m128i t171Quad(uint64_t high, uint64_t low)
    {
        return _mm_set_epi64x(static_cast<int64_t>(high), static_cast<int64_t>(low));
    }
} // namespace

// orig zettai 0x00224b08, mugen-1 0x0023e560, mugen-2 0x002265b8, eigou-1 0x0024b260, eigou-2 0x0023f5d0; cluster C04599
// Flips the packet buffer; writes `size` bytes of data behind a tag quadword (DMA id 2, address = the end of the block),
// a trailer quadword (rounded size, `word1`, `word2`) behind the data, and moves the buffer base behind the trailer
// (Axl_SetPacketBase inlined, with this function's break).
void Axl_AddDataPacket_C04599(uint32_t word1, gptr<const void> data, uint64_t size, uint32_t word2)
{
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    const uint32_t rounded = ((static_cast<uint32_t>(size) + 0xfu) >> 4) << 4;
    const uint32_t end = buffer + rounded + 0x20u;
    const uint32_t trailer = buffer + rounded + 0x10u;
    at<uint32_t>(trailer + 8u) = word2;
    at<uint32_t>(trailer) = rounded;
    at<uint32_t>(trailer + 4u) = word1;
    if (size != 0u)
        Libc_memcpy(gptr<void>(buffer + 0x10u), data, static_cast<uint32_t>(size));
    ::ga2::store128(buffer, t171Quad(0u, (static_cast<uint64_t>(end) << 32) | 0xa0000000u));
    if (at<uint32_t>(kData_PacketState_t171 + 4u) == 0u)
        trap::assertionFailed({kData_Str_PacketAssertFormat_fp, kData_Str_PacketAssertFile_fp, 0x470u,
                               kData_Str_PacketAssertFunction_fp, kData_Str_PacketAssertExpression_fp},
                              kAddr_Axl_AddDataPacket_C04599 + 0xc8u);
    at<uint32_t>(kData_PacketState_t171 + 4u) = end;
}

// orig zettai 0x0022fa58, mugen-1 0x002494b0, mugen-2 0x00231508, eigou-1 0x002561b0, eigou-2 0x0024a520; cluster C04735
// When the word at object +0x14 is set: flips the packet buffer, lets the renderer (the argument, or the current one)
// build the object's packet there (its function +0x24: object, buffer, renderer flag +0x48), sets the flag, moves the
// buffer base by the returned count of words and clears +0x10 and +0x14. Result: that count, 0 when nothing was done.
uint64_t Axl_FlushObjectPacket_C04735(gptr<void> object, uint64_t renderer)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    uint32_t self = static_cast<uint32_t>(renderer);
    if (renderer == 0u)
        self = at<uint32_t>(kData_Obj_7fb780_t171);
    if (at<uint32_t>(object.addr + 0x14u) == 0u)
        return 0u;
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    const int32_t flag = at<int32_t>(kData_Obj_7fb780_t171 + 0x48u);
    const uint32_t function = at<uint32_t>(self + 0x24u);
    const uint64_t words = ::ga2::call<uint64_t(gptr<void>, uint32_t, int32_t)>(function, object, buffer, flag);
    at<uint32_t>(kData_Obj_7fb780_t171 + 0x48u) = 1u;
    Axl_SetPacketBase(buffer + (static_cast<uint32_t>(words) << 2));
    at<uint32_t>(object.addr + 0x10u) = 0u;
    at<uint32_t>(object.addr + 0x14u) = 0u;
    return words;
}

// orig zettai 0x00237a60, mugen-1 0x002514c0, mugen-2 0x00239510, eigou-1 0x0025e1c0, eigou-2 0x00252530; cluster C04842
// Finishes the deferred record (word +0 of the block): flips the packet buffer, writes a tag quadword (0x60000000), stores
// into the record the current object's word +4 (+8), the distance from record +0x20 to the data in words (+0xc) and the
// count of words the current object's function +0x74 (buffer, block word +4, 0) wrote (+0x10); clears the block.
void Axl_FinishDeferredPacket_C04842()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t record = at<uint32_t>(kData_DeferredPacket_t171);
    if (record == 0u)
        return;
    uint32_t data = Axl_FlipPacketBuffer().addr;
    ::ga2::store128(data, t171Quad(0u, 0x60000000u));
    data += 0x10u;
    Axl_SetPacketBase(data);
    const uint32_t word = at<uint32_t>(Axl_GetObjectPtr().addr + 4u);
    const int32_t distance = static_cast<int32_t>(data - (record + 0x20u)) >> 2;
    at<uint32_t>(record + 8u) = word;
    at<int32_t>(record + 0xcu) = distance;
    const uint32_t object = Axl_GetObjectPtr().addr;
    const uint32_t argument = at<uint32_t>(kData_DeferredPacket_t171 + 4u);
    const uint32_t function = at<uint32_t>(object + 0x74u);
    const int32_t words = ::ga2::call<int32_t(uint32_t, uint32_t, uint32_t)>(function, data, argument, 0u);
    Axl_SetPacketBase(data + (static_cast<uint32_t>(words) << 2));
    at<int32_t>(record + 0x10u) = words;
    at<uint32_t>(kData_DeferredPacket_t171) = 0u;
    at<uint32_t>(kData_DeferredPacket_t171 + 4u) = 0u;
    at<uint32_t>(kData_DeferredPacket_t171 + 8u) = 0u;
}

// orig zettai 0x002401d0, mugen-1 0x00259e38, mugen-2 0x00241c80, eigou-1 0x00266b38, eigou-2 0x0025aea8; cluster C04953
// Writes the GS registers 0x16 (`first`) and 0x17 (`second`) and, at +0x40, either the float `value` (flag set) or 0 with
// 0x8000 into the fixed packet, then submits it. Result 1.
int32_t Axl_SubmitTex2Regs_C04953(uint64_t first, uint64_t second, uint64_t flag, float value)
{
    const uint32_t packet = kData_Tex2Packet_t171;
    ::ga2::store128(packet + 0x20u, t171Quad(0x16u, first));
    uint32_t bits;
    std::memcpy(&bits, &value, 4);
    ::ga2::store128(packet + 0x30u, t171Quad(0x17u, second));
    if (flag != 0u)
    {
        at<uint32_t>(packet + 0x40u) = bits;
        at<uint32_t>(packet + 0x44u) = 0u;
    }
    else
    {
        at<uint32_t>(packet + 0x40u) = 0u;
        at<uint32_t>(packet + 0x44u) = 0x8000u;
    }
    Axl_SubmitPacketCopy(gptr<void>(packet));
    return 1;
}

// orig zettai 0x002292c8, mugen-1 0x00242d20, mugen-2 0x0022ad78, eigou-1 0x0024fa20, eigou-2 0x00243d90; cluster C04660
// Draws one rectangle (Axl_BuildRectSpritePacket) into the packet, between two register lists: before it 0x4c from the
// shadow word +0 and 0x4e from +0x10 with bit 32 cleared; after it the shadow's 0x4c, 0x4e, 0x47, 0x18, 0x40 and 0x45
// values again. Nothing when both flags are 0.
void Axl_DrawRectSprite_C04660(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t r, uint32_t g, uint32_t b, uint32_t a,
                               uint32_t unk_s8, uint32_t flagA, uint32_t flagB)
{
    const uint32_t shadow = Axl_AddrOf_7f8e10().addr;
    if (flagA == 0u && flagB == 0u)
        return;
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    const uint64_t zbuf = at<uint64_t>(shadow + 0x10u);
    const uint32_t frameLow = at<uint32_t>(shadow);
    const uint32_t tag = buffer + 0x10u;
    ::ga2::store128(tag + 0x10u, t171Quad(0x4cu, frameLow));
    ::ga2::store128(tag + 0x20u, t171Quad(0x4eu, zbuf & 0xfffffffeffffffffull));
    ::ga2::store128(tag, t171Quad(0xeu, (1ull << 60) | 0x8002u));
    uint32_t p = tag + 0x30u;
    const int32_t quads = Axl_BuildRectSpritePacket(p, x, y, w, h, r & 0xffu, g & 0xffu, b & 0xffu, a & 0xffu, unk_s8, flagA, flagB);
    p += static_cast<uint32_t>(quads) << 4;
    const uint64_t frameValue = at<uint64_t>(shadow);
    const uint64_t zbufValue = at<uint64_t>(shadow + 0x10u);
    const uint32_t tail = p;
    p += 0x10u;
    ::ga2::store128(p, t171Quad(0x4cu, frameValue));
    p += 0x10u;
    ::ga2::store128(p, t171Quad(0x4eu, zbufValue));
    constexpr uint32_t kRegister[4] = {0x47u, 0x18u, 0x40u, 0x45u};
    constexpr uint32_t kOffset[4] = {0x40u, 0x20u, 0x30u, 0xa0u};
    for (uint32_t i = 0; i < 4u; ++i)
    {
        p += 0x10u;
        const uint64_t value = at<uint64_t>(shadow + kOffset[i]);
        ::ga2::store128(p, t171Quad(kRegister[i], value));
    }
    p += 0x10u;
    const int32_t total = (static_cast<int32_t>(p - buffer) >> 4) - 1;
    const int32_t count = (static_cast<int32_t>(p - tail) >> 4) - 1;
    ::ga2::store128(tail, t171Quad(0xeu, (1ull << 60) | static_cast<uint64_t>(static_cast<int64_t>(count | 0x8000))));
    const uint64_t low = static_cast<uint32_t>(total | 0x10000000);
    const uint64_t high = (static_cast<uint64_t>(static_cast<uint32_t>(total | 0x50000000)) << 32) | 0x11000000u;
    ::ga2::store128(buffer, t171Quad(high, low));
    Axl_SetPacketBase(p); // tail jump
}

GA2_END_DISC_NS
