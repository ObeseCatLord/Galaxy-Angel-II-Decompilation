// t244: Axl DMA tag writers for the flipped packet buffer.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFixedAddress = 0x007f8ed0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFixedAddress = 0x00516a10u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFixedAddress = 0x007fab50u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFixedAddress = 0x00525290u;
#else
    constexpr uint32_t kFixedAddress = 0x00517e90u;
#endif

    // All five entries save s0..s4 and ra before flipping the buffer. The count is tested as a full register.
    int32_t submitTag(gptr<const void> src, uint64_t count, uint32_t upper, uint32_t tag)
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kRa);
        const uint32_t bytes = static_cast<uint32_t>(count) << 4;
        const uint32_t buffer = Axl_FlipPacketBuffer().addr;
        const uint64_t low = (static_cast<uint64_t>(upper) << 32) | (static_cast<uint32_t>(count) | tag);
        ::ga2::store128(buffer, _mm_set_epi64x(0, static_cast<int64_t>(low)));
        if (count != 0u)
            (void)Libc_memcpy(gptr<void>(buffer + 0x10u), src, bytes);
        Axl_SetPacketBase(buffer + bytes + 0x10u);
        return static_cast<int32_t>(static_cast<uint32_t>(count) + 1u);
    }
}

// orig zettai 0x00225140, mugen-1 0x0023eb98, mugen-2 0x00226bf0, eigou-1 0x0024b898, eigou-2 0x0023fc08; cluster C04610
// Writes an id 1 tag and copies count quadwords behind it.
int32_t Axl_SubmitTag1_C04610(gptr<const void> src, uint64_t count)
{
    return submitTag(src, count, 0u, 0x10000000u);
}

// orig zettai 0x002251e8, mugen-1 0x0023ec40, mugen-2 0x00226c98, eigou-1 0x0024b940, eigou-2 0x0023fcb0; cluster C04611
// Writes an id 2 tag with the third argument in its upper word.
int32_t Axl_SubmitTag2_C04611(gptr<const void> src, uint64_t count, uint32_t upper)
{
    return submitTag(src, count, upper, 0x20000000u);
}

// orig zettai 0x002253b0, mugen-1 0x0023ee08, mugen-2 0x00226e60, eigou-1 0x0024bb08, eigou-2 0x0023fe78; cluster C04615
// Writes an id 5 tag with the third argument in its upper word.
int32_t Axl_SubmitTag5_C04615(gptr<const void> src, uint64_t count, uint32_t upper)
{
    return submitTag(src, count, upper, 0x50000000u);
}

// orig zettai 0x00225460, mugen-1 0x0023eeb8, mugen-2 0x00226f10, eigou-1 0x0024bbb8, eigou-2 0x0023ff28; cluster C04616
// Writes an id 6 tag and copies count quadwords behind it.
int32_t Axl_SubmitTag6_C04616(gptr<const void> src, uint64_t count)
{
    return submitTag(src, count, 0u, 0x60000000u);
}

// orig zettai 0x00225508, mugen-1 0x0023ef60, mugen-2 0x00226fb8, eigou-1 0x0024bc60, eigou-2 0x0023ffd0; cluster C04617
// Writes an id 7 tag and copies count quadwords behind it.
int32_t Axl_SubmitTag7_C04617(gptr<const void> src, uint64_t count)
{
    return submitTag(src, count, 0u, 0x70000000u);
}

// orig zettai 0x00226d10, mugen-1 0x00240768, mugen-2 0x002287c0, eigou-1 0x0024d468, eigou-2 0x002417d8; cluster C04640
// Writes the fixed tag and advances the buffer by one quadword.
void Axl_SubmitFixedTag_C04640()
{
    uint32_t buffer;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kRa);
        buffer = Axl_FlipPacketBuffer().addr;
        const uint64_t low = (static_cast<uint64_t>(kFixedAddress) << 32) | 0x30000003u;
        ::ga2::store128(buffer, _mm_set_epi64x(0x5000000311000000ll, static_cast<int64_t>(low)));
    }
    Axl_SetPacketBase(buffer + 0x10u);
}
GA2_END_DISC_NS
