// Wave t158, axl: detaching a frame from its parent's child list.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t158_assert.h"
#include "ga2/data_addr_wave_t158.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0023a1a0, mugen-1 0x00253c20, mugen-2 0x0023bc50, eigou-1 0x00260920, eigou-2 0x00254c90; cluster C04868
// AxlFrameDetach (name from the assertion's function string). Frame: +0xc, +0x10 parent, +0x14 root/sibling word, +0x18 next
// sibling; the parent's +0x20 is its first child and its +0x1c takes the +0x14 word when the first child leaves.
void AxlFrameDetach(uint64_t frame)
{
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame guest(0x10u);
    w114::save(guest, 0x00, w114::kS0);
    w114::save(guest, 0x08, w114::kRa);
    if (frame == 0u)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLine = 0x707u;
#else
        constexpr uint32_t kLine = 0x70Au;
#endif
        w158::assertionFailed(kData_Str_AssertFmt_C04868_t158, kData_Str_AssertFile_C04868_t158, kLine,
                              kData_Str_AssertFunc_C04868_t158, kData_Str_AssertExpr_C04868_t158, kAddr_AxlFrameDetach + 0x3cu);
    }
    const uint32_t self = static_cast<uint32_t>(frame);
    const auto same = [frame](uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))) == frame; };
    const uint32_t parent = load<uint32_t>(self + 0x10u);
    if (parent == 0u)
        return;
    const uint32_t first = load<uint32_t>(parent + 0x20u);
    if (same(first))
    {
        const uint32_t next = load<uint32_t>(self + 0x18u);
        const uint32_t other = load<uint32_t>(self + 0x14u);
        store<uint32_t>(parent + 0x20u, next);
        store<uint32_t>(load<uint32_t>(self + 0x10u) + 0x1cu, other);
    }
    else
    {
        uint32_t previous = first;
        uint32_t next = load<uint32_t>(previous + 0x18u);
        while (!same(next))
        {
            previous = next;
            if (previous == 0u)
                break;
            next = load<uint32_t>(previous + 0x18u);
        }
        if (previous == 0u)
            return;
        const uint32_t after = load<uint32_t>(self + 0x18u);
        const uint32_t other = load<uint32_t>(self + 0x14u);
        store<uint32_t>(previous + 0x18u, after);
        store<uint32_t>(previous + 0x14u, other);
    }
    store<uint32_t>(self + 0x10u, 0u);
    store<uint32_t>(self + 0x14u, 0xffffffffu);
    store<uint32_t>(self + 0x0cu, 0xffffffffu);
    store<uint32_t>(self + 0x18u, 0u);
}

GA2_END_DISC_NS
