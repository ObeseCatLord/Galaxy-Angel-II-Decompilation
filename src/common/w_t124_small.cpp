// t124, common (small): C00960.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t124.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    // lw: the word of a 64 bit register (sign extended)
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // One level of C00778. `savedS0`, `savedS1` and `savedRa` are what the level above (or the caller) holds in s0, s1 and ra:
    // the original stores them at +0, +8 and +0x10 of its 0x20 byte frame before it uses the registers.
    void visitNode(uint64_t node, uint64_t a1, uint64_t savedS0, uint64_t savedS1, uint64_t savedRa)
    {
        ::ga2::GuestFrame frame(0x20u);
        ::ga2::store<uint64_t>(frame.addr(), savedS0);
        ::ga2::store<uint64_t>(frame.addr() + 8u, savedS1);
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, savedRa);
        if (node == 0u)
            return;
        const uint32_t s0 = static_cast<uint32_t>(node);
        uint64_t s1 = a1;
        const gptr<void> self(s0);
        const uint32_t stamp = kData_Word_C00778_Stamp_t124;
        // the child list (word +0x84) first, with the caller's second argument (jal in 0x1c bytes; ra = +0x24)
        visitNode(widen(field<uint32_t>(self, 0x84)), a1, node, s1, kAddr_Common_UpdateNodeTree_C00778 + 0x24u);
        const uint64_t a0 = widen(field<uint32_t>(self, 0x8c));
        const int32_t difference = static_cast<int32_t>(static_cast<uint32_t>(a0) - static_cast<uint32_t>(s1));
        if (difference >= 0)
        {
            s1 = a0;
            field<uint32_t>(self, 0x8c) = field<uint32_t>(gptr<void>(stamp), 0);
        }
        else
        {
            // vf4..vf7 = the matrix at the parent (word +0x80) + 0x40; each of the four rows at s0 is multiplied by it
            // (ACC = vf4 * x; ACC += vf5 * y; ACC += vf6 * z; vf9 = ACC + vf7 * w) and stored to the same row at s0 + 0x40
            const uint32_t matrix = field<uint32_t>(self, 0x80) + 0x40u;
            const Vec vf4 = lqc2(matrix);
            const Vec vf5 = lqc2(matrix + 0x10u);
            const Vec vf6 = lqc2(matrix + 0x20u);
            const Vec vf7 = lqc2(matrix + 0x30u);
            Vec acc = vu0::acc();
            Vec vf8 = vu0::reg(8);
            Vec vf9 = vu0::reg(9);
            for (uint32_t row = 0; row < 4u; ++row)
            {
                vf8 = lqc2(s0 + 0x10u * row);
                acc = vu0::mula<vu0::XYZW>(acc, vf4, bc<vu0::x>(vf8));
                acc = vu0::madda<vu0::XYZW>(acc, vf5, bc<vu0::y>(vf8));
                acc = vu0::madda<vu0::XYZW>(acc, vf6, bc<vu0::z>(vf8));
                vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
                sqc2(s0 + 0x40u + 0x10u * row, vf9);
            }
            vu0::set(4, vf4);
            vu0::set(5, vf5);
            vu0::set(6, vf6);
            vu0::set(7, vf7);
            vu0::set(8, vf8);
            vu0::set(9, vf9);
            vu0::setAcc(acc);
            const uint32_t value = field<uint32_t>(gptr<void>(stamp), 0);
            const uint32_t callback = field<uint32_t>(self, 0x90);
            field<uint32_t>(self, 0x8c) = value;
            if (callback != 0u)
            {
                if (field<uint32_t>(self, 0x98) == 0u)
                {
                    const uint32_t argument = field<uint32_t>(self, 0x94);
                    field<uint32_t>(self, 0x98) = 1u;
                    ::ga2::call<void(uint64_t, uint64_t)>(callback, node, widen(argument));
                    field<uint32_t>(self, 0x98) = 0u;
                }
            }
        }
        // the next node (word +0x88) with the second argument s1 (jal at +0xfc; ra = +0x104)
        visitNode(widen(field<uint32_t>(self, 0x88)), s1, node, s1, kAddr_Common_UpdateNodeTree_C00778 + 0x104u);
    }
}


// orig zettai 0x001380b0, mugen-1 0x00138c28, mugen-2 0x001388d8, eigou-1 0x00138d88, eigou-2 0x00139928; cluster C00960
// descriptive name (gap range screambank_to_qcol, owner common): stores 1 into a global word and runs the record-table reset
// (C00950); returns 1. The original keeps ra at +0 of a 0x10-byte frame around the call.
int32_t Common_SetFlagAndResetRecordTables_C00960()
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    ::ga2::field<uint32_t>(::ga2::gptr<void>(kData_Word_C00960_Flag_t124), 0u) = 1u;
    Common_ResetRecordTables_C00950();
    return 1;
}

// orig zettai 0x0012cbf0, mugen-1 0x0012d468, mugen-2 0x0012d2b0, eigou-1 0x0012d5c8, eigou-2 0x0012d468; cluster C00778
// descriptive name (gap range, owner common): recursive update of a node tree. node (a0, a whole register) = 0 does nothing.
// Otherwise: first the same routine on the child (word +0x84) with the same a1; then the stamp word at +0x8c is compared
// with a1 (32 bit subtraction): when it is not below a1 the stamp is replaced by the global word and a1 becomes the old stamp;
// when it is below, the four 16 byte rows at the node are multiplied by the 4x4 matrix at (parent word +0x80) + 0x40 into the
// rows at node + 0x40 (VU0 macro mode), the stamp is replaced by the global word and, when the callback word +0x90 is set
// and the busy word +0x98 is zero, +0x98 is set to 1, the callback is called (jalr, a0 = node, a1 = word +0x94) and +0x98 is
// cleared. Last the same routine runs on the next node (word +0x88) with a1 (the old stamp on the first path). The frame of
// each level (0x20 bytes: the caller's s0, s1, ra) is written as the original does; the callee sees it.
void Common_UpdateNodeTree_C00778(uint64_t node, uint64_t a1)
{
    visitNode(node, a1, gpr(16), gpr(17), gpr(31));
}

GA2_END_DISC_NS
