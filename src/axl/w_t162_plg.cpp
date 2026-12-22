// Wave t162, axl: the packet size functions of the default and multitexture plug-ins.
#include "ga2gen.h"

#include "axl/w_t162_assert.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using w162::sx;

    // addiu/subu on a register that is then tested as a 64 bit value.
    uint64_t sub32(uint64_t value, uint32_t less) { return sx(static_cast<uint32_t>(value) - less); }

    // sll 2, addiu 0xf, srl 4, sll 4.
    uint32_t roundBytes(uint32_t words) { return (((words << 2) + 0xfu) >> 4) << 4; }
}

// orig zettai 0x23eb30, mugen-1 0x258748, mugen-2 0x2405e0, eigou-1 0x265448, eigou-2 0x2597b8; cluster C04931
// _PlgDefGetPacketSize (assertion string): bytes (rounded up to 16) of the packet for `count` vertices in the batch layout of
// the global mode word (1-3 and 6-11, 4, 5, 12-13). Any other mode: assertion, 0.
uint32_t _PlgDefGetPacketSize(uint64_t count)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLine = 0x60cu;
#else
    constexpr uint32_t kLine = 0x623u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    const int32_t mode = at<int32_t>(kData_Word_PlgDefMode_t162);
    const uint32_t selector = static_cast<uint32_t>(mode) - 1u;
    if (selector >= 13u)
    {
        w162::assertion(kData_Str_PlgDefFmt_t162, kData_Str_PlgDefFile_t162, kLine, kData_Str_PlgDefFunc_t162,
                        kData_Str_False_t162, kAddr__PlgDefGetPacketSize + 0x1d8u);
        return 0u;
    }
    uint32_t words = 2u;
    if (mode == 4)
    {
        uint64_t left = sub32(count, static_cast<uint32_t>(count & 1u));
        while (left != 0u)
        {
            const uint32_t n = left < 0x4bu ? static_cast<uint32_t>(left) : 0x4au;
            left = sub32(left, n);
            words += 6u + 12u * (n >> 1);
        }
    }
    else if (mode == 5)
    {
        uint64_t left = count;
        if (count != 0u)
            do
            {
                const uint32_t n = left < 0x40u ? static_cast<uint32_t>(left) : 0x3fu;
                left = sub32(left, n);
                if (left != 0u) // the next batch repeats one vertex
                    left = sx(static_cast<uint32_t>(left) + 1u);
                words += 13u + 8u * n;
            } while (left != 0u);
    }
    else if (mode == 12 || mode == 13)
    {
        uint64_t left = sub32(count, 2u);
        while (left != 0u)
        {
            const uint32_t n = left < 0x3eu ? static_cast<uint32_t>(left) : 0x3du;
            left = sub32(left, n);
            words += 13u + 9u * (n + 2u);
        }
    }
    else
    {
        uint64_t left = count;
        if (count != 0u)
            do
            {
                const uint32_t n = left < 0x40u ? static_cast<uint32_t>(left) : 0x3fu;
                left = sub32(left, n);
                words += 13u + 9u * n;
            } while (left != 0u);
    }
    return roundBytes(words);
}

// orig zettai 0x23feb8, mugen-1 0x259b20, mugen-2 0x241968, eigou-1 0x266820, eigou-2 0x25ab90; cluster C04951
// _PlgMultiTexGetPacketSize (assertion string): bytes (rounded up to 16) of the packet for `count` vertices in batches of 42,
// each later batch with two extra; the per vertex size depends on the global mode word (1 or 2, else assertion).
uint32_t _PlgMultiTexGetPacketSize(uint64_t count)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLine = 0x359u;
#else
    constexpr uint32_t kLine = 0x370u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    const int32_t mode = at<int32_t>(kData_Word_MultiTexMode_t162);
    uint32_t kind = 0u;
    if (mode == 1)
        kind = 2u;
    else if (mode == 2)
        kind = 1u;
    else
        w162::assertion(kData_Str_MtFmt_t162, kData_Str_MtFile_t162, kLine, kData_Str_MtFunc_t162, kData_Str_MtExpr_t162,
                        kAddr__PlgMultiTexGetPacketSize + 0x80u);
    uint32_t words = 2u;
    uint64_t left = count;
    bool first = true;
    if (count != 0u)
        do
        {
            const uint32_t overlap = first ? 0u : 2u;
            const uint32_t n = (left < 0x2bu ? static_cast<uint32_t>(left) : 0x2au) + overlap;
            left = sub32(left, n - overlap);
            words += 13u + (kind == 1u ? 9u : 11u) * n;
            first = false;
        } while (left != 0u);
    return roundBytes(words);
}
GA2_END_DISC_NS
