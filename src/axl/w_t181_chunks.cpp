// t181: the vertex writer of an Axl strip stream (C04762). Descriptive names.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t181.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    constexpr uint32_t kVertex181 = 0x70u;

    // one quadword through lq/sq (the low four address bits are ignored)
    inline void copyQuad181(uint32_t to, uint32_t from)
    {
        const uint64_t low = at<uint64_t>(from & ~0xfu), high = at<uint64_t>((from & ~0xfu) + 8u);
        at<uint64_t>(to & ~0xfu) = low;
        at<uint64_t>((to & ~0xfu) + 8u) = high;
    }

    // a 0x70 byte vertex as the original copies it: three turns of four doublewords (all four read, then written), then
    // two doublewords
    inline void copyVertex181(uint32_t to, uint32_t from)
    {
        for (uint32_t turn = 0; turn < 3u; ++turn, to += 0x20u, from += 0x20u)
        {
            const uint64_t a = at<uint64_t>(from), b = at<uint64_t>(from + 8u);
            const uint64_t c = at<uint64_t>(from + 0x10u), d = at<uint64_t>(from + 0x18u);
            at<uint64_t>(to) = a;
            at<uint64_t>(to + 8u) = b;
            at<uint64_t>(to + 0x10u) = c;
            at<uint64_t>(to + 0x18u) = d;
        }
        const uint64_t a = at<uint64_t>(from), b = at<uint64_t>(from + 8u);
        at<uint64_t>(to) = a;
        at<uint64_t>(to + 8u) = b;
    }
}

// orig zettai 0x002310a0, mugen-1 0x0024ab00, mugen-2 0x00232b50, eigou-1 0x00257800, eigou-2 0x0024bb70; cluster C04762
// Appends one vertex of position (x, y, z, w) to the current chunk (20 byte records at state +4, index +0x14: +4 tag,
// +8 vertex array, +0xc count). The first vertex of a chunk sets its tag from state +0x28/+0x90; the other six quadwords
// come from state +0x30..+0x8f. While the stream total (+0x10) stays below the limit (+8) the new total is returned.
// Otherwise the carried vertices are saved (flag 0x10 of +0x24: the last two; else flag 0x20: the first and the last),
// the chunk is flushed (C04735), its record becomes record 0 over the buffer at state +0, and the flags choose what is
// written back: 0x13 and 0x23 both saved vertices (total +2), 0x12 the second one (total +1). Result: the total, or
// 0x23 for any other flag value. Frame 0x100: the two saved vertices at +0 and +0x70.
int32_t Axl_AddChunkVertex_C04762(float x, float y, float z, float w)
{
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t saved = frame.addr();
    const uint32_t state = kData_Obj_Chunks_C04762;
    const uint32_t index = at<uint32_t>(state + 0x14u);
    const uint32_t chunk = at<uint32_t>(state + 0x4u) + index * 0x14u;
    const uint32_t count = at<uint32_t>(chunk + 0xcu);
    const uint32_t vertex = at<uint32_t>(chunk + 0x8u) + count * kVertex181;
    if (count == 0u)
    {
        const uint32_t low = at<uint32_t>(state + 0x28u);
        const uint32_t high = at<uint32_t>(state + 0x90u);
        at<uint32_t>(chunk + 0x4u) = (high & 0xfffffff8u) | (low & 7u);
    }
    copyQuad181(vertex + 0x20u, state + 0x30u);
    copyQuad181(vertex + 0x10u, state + 0x40u);
    copyQuad181(vertex + 0x30u, state + 0x50u);
    copyQuad181(vertex + 0x40u, state + 0x60u);
    copyQuad181(vertex + 0x50u, state + 0x70u);
    copyQuad181(vertex + 0x60u, state + 0x80u);
    const uint32_t newCount = at<uint32_t>(chunk + 0xcu) + 1u;
    at<float>(vertex + 0xcu) = w;
    at<float>(vertex) = x;
    at<uint32_t>(chunk + 0xcu) = newCount;
    at<float>(vertex + 0x4u) = y;
    const uint32_t total = at<uint32_t>(state + 0x10u) + 1u;
    const uint32_t limit = at<uint32_t>(state + 0x8u);
    at<float>(vertex + 0x8u) = z;
    at<uint32_t>(state + 0x10u) = total;
    if (total < limit)
        return static_cast<int32_t>(total);

    const uint32_t carry = at<uint32_t>(state + 0x24u);
    const auto end = [&] {
        const uint32_t n = at<uint32_t>(chunk + 0xcu);
        return at<uint32_t>(chunk + 0x8u) + n * kVertex181;
    };
    if ((carry & 0x10u) != 0u)
    {
        copyVertex181(saved, end() - 2u * kVertex181);
        copyVertex181(saved + kVertex181, end() - kVertex181);
    }
    else if ((carry & 0x20u) != 0u)
    {
        copyVertex181(saved, at<uint32_t>(chunk + 0x8u));
        copyVertex181(saved + kVertex181, end() - kVertex181);
    }

    at<uint32_t>(state + 0x14u) = at<uint32_t>(state + 0x14u) + 1u;
    const gptr<void> renderer = Axl_GetObjectPtr();
    (void)Axl_FlushObjectPacket_C04735(gptr<void>(state),
                                       static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(renderer.addr))));
    at<uint32_t>(state + 0x14u) = 0u;
    at<uint32_t>(state + 0x10u) = 0u;

    const uint32_t first = at<uint32_t>(state + 0x4u);
    const uint64_t head = at<uint64_t>(chunk), body = at<uint64_t>(chunk + 0x8u); // ldl/ldr: any alignment
    const uint32_t tail = at<uint32_t>(chunk + 0x10u);
    at<uint64_t>(first) = head;
    at<uint64_t>(first + 0x8u) = body;
    at<uint32_t>(first + 0x10u) = tail;
    at<uint32_t>(first + 0xcu) = 0u;
    const uint32_t base = at<uint32_t>(state);
    const uint32_t flags = at<uint32_t>(state + 0x24u);
    at<uint32_t>(first + 0x8u) = base;

    uint32_t added = 0u;
    if (flags == 0x13u || flags == 0x23u)
    {
        at<uint32_t>(first + 0xcu) = 2u;
        copyVertex181(base, saved);
        copyVertex181(at<uint32_t>(first + 0x8u) + kVertex181, saved + kVertex181);
        added = 2u;
    }
    else if (flags == 0x12u)
    {
        at<uint32_t>(first + 0xcu) = 1u;
        copyVertex181(base, saved + kVertex181);
        added = 1u;
    }
    else
        return 0x23;
    const uint32_t result = at<uint32_t>(state + 0x10u) + added;
    at<uint32_t>(state + 0x10u) = result;
    return static_cast<int32_t>(result);
}
GA2_END_DISC_NS
