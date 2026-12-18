// t74, common: a word sum over a strided table, the vector length of a difference, a random unit double, a link chain
// clear, the common/fcache.c release of every node, three heap-backed buffer routines (common/cidxread.cpp, common/cstrread.cpp,
// common/voicemgr.cpp), two deleting destructors (CAmt slot 1 and a linked pair) and a pair of entry angle acquisitions.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t74.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw / lui+addiu: the word of a 64 bit register (sign extended)
    uint64_t word(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x106780, mugen-1 0x1067e0, mugen-2 0x106808, eigou-1 0x1067e0, eigou-2 0x1067e0; cluster C00118
// descriptive name: the entry routine of the gap range (the range's second routine, which the entry reaches with a jump, is
// the loop with a start index in a1 and an end index in a2; this entry runs it for 0 .. 0x100 and is translated whole here).
// Sums the 0x100 words at base + 0x38 + 12 * i (a 32 bit wrapping sum) and returns it.
int32_t Common_SumWordsStride12_C00118(gptr<void> base)
{
    uint32_t sum = 0u;
    uint32_t p = base.addr + 0x38u;
    for (int32_t remaining = 0x100; remaining != 0; --remaining)
    {
        sum += field<uint32_t>(gptr<void>(p), 0);
        p += 0xCu;
    }
    return static_cast<int32_t>(sum);
}

// orig zettai 0x12be40, mugen-1 0x12c6b8, mugen-2 0x12c500, eigou-1 0x12c818, eigou-2 0x12c6b8; cluster C00761
// descriptive name: the length of the 4 lane difference a - b (VU0 vsub.xyzw, stored to a 0x30 byte frame, copied twice through
// the frame, the four squares summed in the order x, y, z, w, then sqrt.s). vf4 and vf5 are left as the original leaves them.
float Common_DistanceVec4_C00761(gptr<const void> a, gptr<const void> b)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    vu::Vec vf4 = vu::lqc2(a.addr);
    const vu::Vec vf5 = vu::lqc2(b.addr);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(sp + 0x20u, vf4);
    const uint64_t low = ::ga2::load<uint64_t>(sp + 0x20u);
    const uint64_t high = ::ga2::load<uint64_t>(sp + 0x28u);
    ::ga2::store<uint64_t>(sp + 0x10u, low);
    ::ga2::store<uint64_t>(sp + 0x18u, high);
    ::ga2::store<uint64_t>(sp, ::ga2::load<uint64_t>(sp + 0x10u)); // lq t9,0x10(sp) / sq t9,0(sp)
    ::ga2::store<uint64_t>(sp + 8u, ::ga2::load<uint64_t>(sp + 0x18u));
    float f0 = ::ga2::load<float>(sp + 0x00u);
    float f3 = ::ga2::load<float>(sp + 0x04u);
    f0 = f0 * f0;
    float f2 = ::ga2::load<float>(sp + 0x08u);
    f3 = f3 * f3;
    float f1 = ::ga2::load<float>(sp + 0x0cu);
    f2 = f2 * f2;
    f1 = f1 * f1;
    f0 = f0 + f3;
    f0 = f0 + f2;
    f0 = f0 + f1;
    vu::set(4, vf4);
    vu::set(5, vf5);
    return vu::sqrt(f0); // sqrt.s f0, f0
}

// orig zettai 0x116358, mugen-1 0x116420, mugen-2 0x1163d8, eigou-1 0x116420, eigou-2 0x116420; cluster C00391
// descriptive name: clears the words +0x1c, +0x14 and the chain link +0x34 of self. When the link was set, its target's word
// +0x38 is cleared and, when flag (a whole register) is not 0, the target is cleared the same way with flag 1 (recursion).
void Common_ClearChainLink34_C00391(gptr<void> self, uint64_t flag)
{
    field<uint32_t>(self, 0x1c) = 0u;
    const uint32_t next = field<uint32_t>(self, 0x34);
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x34) = 0u;
    if (next != 0u)
    {
        field<uint32_t>(gptr<void>(next), 0x38) = 0u;
        if (flag != 0u)
            Common_ClearChainLink34_C00391(gptr<void>(next), 1u);
    }
}

// orig zettai 0x107818, mugen-1 0x107878, mugen-2 0x1078a0, eigou-1 0x107878, eigou-2 0x107878; cluster C00146
// descriptive name: a random double in [0, 1): the next random word (C00144) as a signed int to double (__floatsidf), plus 2^32
// (0x41f0000000000000, __adddf3) when the word is negative as a 64 bit register, times 2^-32 (0x3df0000000000000, __muldf3).
// Returns the double as the raw 64 bit value.
uint64_t Common_RandomUnitDouble_C00146()
{
    const uint64_t s0 = word(Common_RandomNextWord());
    uint64_t d = Libgcc_floatsidf(s0);
    if (!(static_cast<int64_t>(s0) >= 0))
        d = Libgcc_adddf3(d, 0x41f0000000000000ull);
    return Libgcc_muldf3(d, 0x3df0000000000000ull);
}

// orig zettai 0x10d108, mugen-1 0x10d170, mugen-2 0x10d188, eigou-1 0x10d170, eigou-2 0x10d170; cluster C00208
// descriptive name (source file common/fcache.c, kData_File_C00208): releases every node of the list the block
// kData_Base_C00208 holds. When the heap word +0 is not 0 and the first node +4 is not 0 each node (next link at +0x88, read
// before the release) is released to the heap through C00024 (line 0xa1, the heap word is read again for every node); then
// the words +8, +0 and +4 are cleared.
void Common_FcacheReleaseAll_C00208()
{
    const uint32_t base = kData_Base_C00208;
    if (at<uint32_t>(base) != 0u)
    {
        uint32_t node = at<uint32_t>(base + 4u);
        if (node != 0u)
        {
            do
            {
                const uint32_t next = field<uint32_t>(gptr<void>(node), 0x88);
                (void)C00024(gptr<void>(at<uint32_t>(base)), gptr<void>(node), kData_File_C00208, 0xA1u);
                node = next;
            } while (node != 0u);
        }
    }
    at<uint32_t>(base + 8u) = 0u;
    at<uint32_t>(base) = 0u;
    at<uint32_t>(base + 4u) = 0u;
}

// orig zettai 0x10fa00, mugen-1 0x10fa68, mugen-2 0x10fa80, eigou-1 0x10fa68, eigou-2 0x10fa68; cluster C00247
// descriptive name (anchor common/cidxread.cpp, kData_File_C00247): allocates size bytes (alignment 0x40, the name a3) from the
// default heap and stores the block at +4 of self: through C00023 (line 0xff) when flag (a whole register) is not 0, through
// C00022 (line 0x101) when it is 0. Returns 1 when the stored word is not 0, else 0.
uint32_t CIdxRead_AllocBlock4_C00247(gptr<void> self, uint64_t size, uint64_t flag, gptr<const char> name)
{
    if (flag != 0u)
        field<uint32_t>(self, 4) = C00023(gptr<void>(kData_Heap_C00247), size, 0x40u, name, gptr<const char>(kData_File_C00247), 0xFFu).addr;
    else
        field<uint32_t>(self, 4) = C00022(gptr<void>(kData_Heap_C00247), size, 0x40u, name, gptr<const char>(kData_File_C00247), 0x101u).addr;
    return field<uint32_t>(self, 4) != 0u ? 1u : 0u;
}

// orig zettai 0x1109b8, mugen-1 0x110a20, mugen-2 0x110a38, eigou-1 0x110a20, eigou-2 0x110a20; cluster C00273
// descriptive name (anchor common/cstrread.cpp, kData_File_C00273): releases the blocks at +4 (line 0x54) and +0 (line 0x55) of
// self to the default heap through C00024, then clears +4, +8 and +0.
void Common_StrReadRelease_C00273(gptr<void> self)
{
    (void)C00024(gptr<void>(kData_Heap_C00273), gptr<void>(field<uint32_t>(self, 4)), kData_File_C00273, 0x54u);
    (void)C00024(gptr<void>(kData_Heap_C00273), gptr<void>(field<uint32_t>(self, 0)), kData_File_C00273, 0x55u);
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0) = 0u;
}

// orig zettai 0x11b300, mugen-1 0x11b518, mugen-2 0x11b380, eigou-1 0x11b518, eigou-2 0x11b518; cluster C00517
// CAmt virtual slot 1 (Ghidra's vfn_1 of the vtable in db/classes.tsv; file common/amt.cpp): deleting destructor. Stores the
// CAmt vtable at +4, releases the block at +0 through C00060 when it is not 0, then returns C00060(self) when bit 0 of flags is
// set and 0 otherwise.
uint64_t CAmt_vfn_1(gptr<void> self, uint64_t flags)
{
    field<uint32_t>(self, 4) = kData_Vtbl_CAmt_C00517;
    const uint32_t block = field<uint32_t>(self, 0);
    if (block != 0u)
        (void)C00060(gptr<void>(block));
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x126d60, mugen-1 0x126f30, mugen-2 0x126de0, eigou-1 0x126ff0, eigou-2 0x126f30; cluster C00659
// descriptive name (anchor common/voicemgr.cpp, kData_File_C00659): allocates size rounded up to a multiple of 0x40 (32 bit
// arithmetic) from the default heap through C00022 (alignment 0x40, name kData_Name_C00659, line 0xbc, 0xc9 on eigou-1),
// stores the block at +4 of self and passes self + 8, the block and the size to Common_SetFields94.
void Common_VoiceMgrAllocBuffer_C00659(gptr<void> self, uint32_t size)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t line = 0xC9u;
#else
    constexpr uint32_t line = 0xBCu;
#endif
    const uint32_t rounded = ((size + 0x3Fu) >> 6) << 6;
    const gptr<void> block = C00022(gptr<void>(kData_Heap_C00659), word(rounded), 0x40u, gptr<const char>(kData_Name_C00659),
                                    gptr<const char>(kData_File_C00659), line);
    field<uint32_t>(self, 4) = block.addr;
    Common_SetFields94(gptr<void>(self.addr + 8u), block.addr, size);
}

// orig zettai 0x12c8b8, mugen-1 0x12d130, mugen-2 0x12cf78, eigou-1 0x12d290, eigou-2 0x12d130; cluster C00773
// descriptive name: deleting destructor of an object with a second linked object at +0x88. Runs C00775 (next 0) on self and on
// the word at +0x88 (read after the first call) when it is not 0, then returns C00060(self) when bit 0 of flags is set and 0
// otherwise.
uint64_t Common_DeletingDtorLinked88_C00773(gptr<void> self, uint64_t flags)
{
    ShortD3_C00775(self, 0u);
    const uint32_t linked = field<uint32_t>(self, 0x88);
    if (linked != 0u)
        ShortD3_C00775(gptr<void>(linked), 0u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x131bb8, mugen-1 0x132538, mugen-2 0x132278, eigou-1 0x132698, eigou-2 0x132538; cluster C00883
// descriptive name: acquires two entry angles through C00826 (size 0x400, angle 0, t0 0, t1 0): into self with the value a1 and
// into the word self + 4 with the value a2. Returns what the second call returns (a tail call).
int32_t Common_AcquireEntryAnglePair_C00883(gptr<void> self, int32_t first, int32_t second)
{
    (void)Common_AcquireEntryAngle(self, first, 0x400u, 0, 0u, 0u);
    return Common_AcquireEntryAngle(gptr<void>(self.addr + 4u), second, 0x400u, 0, 0u, 0u);
}
GA2_END_DISC_NS
