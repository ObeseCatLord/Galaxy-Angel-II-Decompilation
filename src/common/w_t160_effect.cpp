// Wave t160, common: l_FrameRestruct of common/effectmodel.c (C00636). Name: the assertion's function string.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t160_assert.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // The atom record of a top: top + (C04851() rounded toward zero to a multiple of 16) + 0x20.
    uint32_t atom160(uint32_t top)
    {
        const uint32_t size = Axl_GetWord_2cf78c();
        uint32_t rounded = size + 0xFu;
        if (static_cast<int32_t>(rounded) < 0)
            rounded = size + 0x1Eu;
        return top + (static_cast<uint32_t>(static_cast<int32_t>(rounded) >> 4) << 4) + 0x20u;
    }

    // Walks at most count tops (next at +0x18) for the atom whose first word equals the word at node + key, and stores it
    // at node + link.
    void link160(uint32_t node, uint32_t top, uint64_t count, uint32_t key, uint32_t link)
    {
        uint64_t index = 0u;
        while (index < count)
        {
            index = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(index) + 1u)));
            const uint32_t candidate = atom160(top);
            const uint32_t wanted = ::ga2::load<uint32_t>(node + key);
            if (wanted == ::ga2::load<uint32_t>(candidate))
            {
                ::ga2::store<uint32_t>(node + link, candidate);
                return;
            }
            top = ::ga2::load<uint32_t>(top + 0x18u);
        }
    }
}

// orig zettai 0x00123a00, mugen-1 0x00123c98, mugen-2 0x00123a80, eigou-1 0x00123c98, eigou-2 0x00123c98; cluster C00636
// For each of count tops: links the atom's words +0x10, +0x20, +0x18 to the atoms named by its words +0xc, +0x1c, +0x14.
// Returns the first atom that found no +0x10 target (0 if every one did). The assertion's line is 0x6d on zettai and
// mugen-2, 0x6e elsewhere. Frame 0x50: s0..s7 +0..+0x38, ra +0x40.
int32_t l_FrameRestruct(uint64_t top, uint64_t count)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLine = 0x6Du;
#else
    constexpr uint32_t kLine = 0x6Eu;
#endif
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, w114::kRa);
    if (top == 0u)
        w160::assertFailed(kData_Str_AssertFormat_C00636_t160, kData_Str_AssertFile_C00636_t160, kLine,
                           kData_Str_AssertFunction_C00636_t160, kData_Str_AssertExpression_C00636_t160,
                           kAddr_l_FrameRestruct + 0x60u);
    const uint32_t first = static_cast<uint32_t>(top);
    uint32_t current = first;
    uint32_t unlinked = 0u;
    if (count != 0u)
    {
        uint64_t done = 0u;
        do
        {
            const uint32_t node = atom160(current);
            ::ga2::store<uint32_t>(node + 0x10u, 0u);
            link160(node, first, count, 0xCu, 0x10u);
            if (::ga2::load<uint32_t>(node + 0x10u) == 0u && unlinked == 0u)
                unlinked = node;
            ::ga2::store<uint32_t>(node + 0x20u, 0u);
            link160(node, first, count, 0x1Cu, 0x20u);
            ::ga2::store<uint32_t>(node + 0x18u, 0u);
            link160(node, first, count, 0x14u, 0x18u);
            done = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(done) + 1u)));
            current = ::ga2::load<uint32_t>(current + 0x18u);
        } while (done < count);
    }
    return static_cast<int32_t>(unlinked);
}

GA2_END_DISC_NS
