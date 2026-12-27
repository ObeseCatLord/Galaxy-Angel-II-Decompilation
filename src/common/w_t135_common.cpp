// t135, common: the node world-matrix update C00777, the flag-word applier C00107 (it skips the listed indices), the scene-control
// element insertion CSceneControl::vfn_13 (C00050) and the request-block setter C04275. Names are descriptive except where a vtable
// name (RTTI, db/vtables.tsv) is cited; every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t135.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The sign-extended 64-bit register an `lw` leaves.
    inline uint64_t sext(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The four rows at `object` multiplied by the matrix at `matrix` (its rows in vf4..vf7: ACC = vf4 * x; ACC += vf5 * y;
    // ACC += vf6 * z; vf9 = ACC + vf7 * w, per row) and stored at object + 0x40; vf4..vf9 and ACC are left as the loop leaves them.
    void multiplyRows(uint32_t matrix, uint32_t object)
    {
        const vu0::Vec vf4 = vu0::lqc2(matrix);
        const vu0::Vec vf5 = vu0::lqc2(matrix + 0x10u);
        const vu0::Vec vf6 = vu0::lqc2(matrix + 0x20u);
        const vu0::Vec vf7 = vu0::lqc2(matrix + 0x30u);
        vu0::Vec vf8 = vu0::reg(8);
        vu0::Vec vf9 = vu0::reg(9);
        vu0::Vec acc = vu0::acc();
        for (uint32_t row = 0; row < 4u; ++row)
        {
            vf8 = vu0::lqc2(object + 0x10u * row);
            acc = vu0::mula<vu0::XYZW>(acc, vf4, vu0::bc<vu0::x>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf5, vu0::bc<vu0::y>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf6, vu0::bc<vu0::z>(vf8));
            vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, vu0::bc<vu0::w>(vf8));
            vu0::sqc2(object + 0x40u + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
    }

    // lq t0..t3 from the object, sq t0..t3 to object + 0x40 (the low four address bits are ignored).
    void copyRows(uint32_t object)
    {
        const __m128i q0 = ::ga2::load128(object & ~15u);
        const __m128i q1 = ::ga2::load128((object + 0x10u) & ~15u);
        const __m128i q2 = ::ga2::load128((object + 0x20u) & ~15u);
        const __m128i q3 = ::ga2::load128((object + 0x30u) & ~15u);
        ::ga2::store128((object + 0x40u) & ~15u, q0);
        ::ga2::store128((object + 0x50u) & ~15u, q1);
        ::ga2::store128((object + 0x60u) & ~15u, q2);
        ::ga2::store128((object + 0x70u) & ~15u, q3);
    }
}

// orig zettai 0x12cad8, mugen-1 0x12d350, mugen-2 0x12d198, eigou-1 0x12d4b0, eigou-2 0x12d350; cluster C00777
// Descriptive name: the object's local matrix (four rows at +0) becomes its world matrix at +0x40: with a parent (the word +0x80)
// every row is multiplied by the parent's matrix at +0x40 (ACC = vf4 * x; ACC += vf5 * y; ACC += vf6 * z; vf9 = ACC + vf7 * w,
// the rows of the parent in vf4..vf7), without one the four quadwords are copied. Then the word +0x8C gets the global counter
// (kData_Word_Counter_2b6940_t135) and, when the callback at +0x90 is set and the busy word +0x98 is zero, the busy word is set to
// 1 around the call callback(self, word +0x94) and cleared. The original keeps s0 and ra in a 0x10 byte frame around the call.
void Common_UpdateWorldMatrix_C00777(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t parent = field<uint32_t>(self, 0x80);
    if (parent != 0u)
        multiplyRows(parent + 0x40u, object);
    else
        copyRows(object);
    const uint32_t callback = field<uint32_t>(self, 0x90);
    field<uint32_t>(self, 0x8C) = at<uint32_t>(kData_Word_Counter_2b6940_t135);
    if (callback != 0u && field<uint32_t>(self, 0x98) == 0u)
    {
        const int32_t argument = field<int32_t>(self, 0x94);
        field<uint32_t>(self, 0x98) = 1u;
        ::ga2::call<void(gptr<void>, int32_t)>(callback, self, argument);
        field<uint32_t>(self, 0x98) = 0u;
    }
}

// orig zettai 0x106378, mugen-1 0x1063d8, mugen-2 0x106400, eigou-1 0x1063d8, eigou-2 0x1063d8; cluster C00107
// Descriptive name: for every index 0..255 that is none of the `count` words at `list`, Common_ApplyFlagWordToLinkChain_C06107(self,
// pointer to the word `flags` (stored at the base of the frame), index). The listed words are compared as sign-extended 32 bit
// values against the 64 bit index, `count` is a 64 bit signed count (BLEZ, SLT). The original's frame is 0x40 bytes (s0..s3, ra).
void Common_ApplyFlagWordSkipListed_C00107(gptr<void> self, int32_t flags, gptr<void> list, int64_t count)
{
    ::ga2::GuestFrame frame(0x40u);
    at<uint32_t>(frame.addr()) = static_cast<uint32_t>(flags);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kRa);
    int64_t index = 0;
    do
    {
        bool listed = false;
        if (count > 0)
        {
            uint32_t entry = list.addr;
            int64_t i = 0;
            while (true)
            {
                const int32_t word = at<int32_t>(entry);
                entry += 4u;
                if (static_cast<int64_t>(word) == index)
                {
                    listed = true;
                    break;
                }
                ++i;
                if (!(i < count))
                    break;
            }
        }
        if (!listed)
            Common_ApplyFlagWordToLinkChain_C06107(self, gptr<void>(frame.addr()), static_cast<int32_t>(index));
        ++index;
    } while (index < 0x100);
}

// orig zettai 0x1033c8, mugen-1 0x103428, mugen-2 0x103450, eigou-1 0x103428, eigou-2 0x103428; cluster C00050
// CSceneControl::vfn_13 (vtable slot 13, RTTI name from db/vtables.tsv). Does nothing when the 64 bit `index` is negative. Else the
// element factory behind the object at word +0 (its vtable entry +8: halfword adjustment, function at +4) receives the scene index and returns a
// new element; its word +0 is set to self and the pair (element, index) is appended at the end pointer (word +0x1C) of the
// vector at +0x14 (word +0x20 is its capacity end): at the end of the capacity Common_VectorInsertAux8_C06064(self + 0x14,
// the end pointer, the pair), else the pair is stored (one 8 byte copy) and the end pointer advances by 8 (to 8 when it was
// null). Then, when `mode` (64 bit) is 1, the element's vtable entry +0x30 is called with (adjusted element, arg), and always
// the entry +8 with (adjusted element, arg). The frame holds the pair at +0 (element) / +4 (index; -1 until the factory returned)
// and the caller's s0..s3 and ra (0x40 bytes).
void CSceneControl_vfn_13(gptr<void> self, int64_t index, int64_t mode, uint64_t arg)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kRa);
    if (index < 0)
        return;
    const uint32_t factoryObject = field<uint32_t>(self, 0);
    at<uint32_t>(frame.addr() + 4u) = 0xFFFFFFFFu;
    const uint32_t factoryEntry = field<uint32_t>(gptr<void>(factoryObject), 0) + 8u;
    const int16_t factoryAdjust = field<int16_t>(gptr<void>(factoryEntry), 0);
    const uint32_t factory = field<uint32_t>(gptr<void>(factoryEntry), 4);
    // The original keeps the incoming scene index in a1 through the factory call.
    const uint32_t element = ::ga2::call<uint32_t(gptr<void>, int64_t)>(
        factory, gptr<void>(factoryObject + static_cast<uint32_t>(static_cast<int32_t>(factoryAdjust))), index);
    const uint32_t vector = self.addr + 0x14u;
    const uint32_t end = field<uint32_t>(self, 0x1C);
    const uint32_t capacityEnd = field<uint32_t>(self, 0x20);
    at<uint32_t>(frame.addr() + 4u) = static_cast<uint32_t>(index);
    at<uint32_t>(element) = self.addr;
    at<uint32_t>(frame.addr()) = element;
    if (end == capacityEnd)
    {
        Common_VectorInsertAux8_C06064(gptr<void>(vector), sext(end), gptr<const void>(frame.addr()));
    }
    else
    {
        if (end != 0u)
        {
            at<uint64_t>(end) = at<uint64_t>(frame.addr()); // ldl/ldr + sdl/sdr: one unaligned doubleword copy
            field<uint32_t>(self, 0x1C) = field<uint32_t>(self, 0x1C) + 8u;
        }
        else
        {
            field<uint32_t>(self, 0x1C) = 8u;
        }
    }
    if (mode == 1)
    {
        const uint32_t object = at<uint32_t>(frame.addr());
        const uint32_t entry = field<uint32_t>(gptr<void>(object), 4) + 0x30u;
        const int16_t adjust = field<int16_t>(gptr<void>(entry), 0);
        const uint32_t function = field<uint32_t>(gptr<void>(entry), 4);
        ::ga2::call<void(gptr<void>, uint64_t)>(function, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))), arg);
    }
    const uint32_t object = at<uint32_t>(frame.addr());
    const uint32_t entry = field<uint32_t>(gptr<void>(object), 4) + 8u;
    const int16_t adjust = field<int16_t>(gptr<void>(entry), 0);
    const uint32_t function = field<uint32_t>(gptr<void>(entry), 4);
    ::ga2::call<void(gptr<void>, uint64_t)>(function, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))), arg);
}

// orig zettai 0x20f410, mugen-1 0x228c40, mugen-2 0x210ec0, eigou-1 0x235940, eigou-2 0x229cb0; cluster C04275
// Descriptive name: a0 is not read (the first instructions overwrite it). Sets the byte kData_Byte_Flag_2ce3f4_t135 to 1 and copies
// seven words of `request` into the block kData_Block_Request_2cec40_t135 (words 0..3 to +0..+0xC, words 4..6 to +0x20..+0x28).
// When the block's word +0 is 999 the data cache range [word +0x20, word +0x20 + word +8 - 1] is invalidated
// (Sce_InvalidateDataCacheRange, 32 bit sums sign-extended). Otherwise, with the function pointer kData_Ptr_Callback_2ce3ec_t135 set,
// the result block's words +8 and +0x18 are cleared, the busy word is set to 1, callback() runs and the result block's word +4
// gets (v0 & ~0xF), the busy word is cleared and a state word +0x10 of the request block is set to the low nibble when it is 2 or
// 4; with no callback the result block's word +4 is cleared. A state of 3 becomes 2; the result block's word +0 is then 0 when
// the state is 2, else 1. Returns the address of the result block.
gptr<void> Common_SetRequestBlock_C04275(uint64_t unusedA0, gptr<const void> request)
{
    (void)unusedA0;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kRa);
    const uint32_t block = kData_Block_Request_2cec40_t135;
    const uint32_t result = kData_Block_Result_7ede80_t135;
    at<uint8_t>(kData_Byte_Flag_2ce3f4_t135) = 1u;
    const uint32_t source = request.addr;
    at<uint32_t>(block + 0x00u) = at<uint32_t>(source + 0x00u);
    at<uint32_t>(block + 0x04u) = at<uint32_t>(source + 0x04u);
    at<uint32_t>(block + 0x08u) = at<uint32_t>(source + 0x08u);
    at<uint32_t>(block + 0x0Cu) = at<uint32_t>(source + 0x0Cu);
    at<uint32_t>(block + 0x20u) = at<uint32_t>(source + 0x10u);
    at<uint32_t>(block + 0x24u) = at<uint32_t>(source + 0x14u);
    at<uint32_t>(block + 0x28u) = at<uint32_t>(source + 0x18u);
    if (static_cast<int32_t>(at<uint32_t>(block)) == 999)
    {
        const uint32_t first = at<uint32_t>(block + 0x20u);
        const uint32_t last = first + at<uint32_t>(block + 0x08u) - 1u;
        Sce_InvalidateDataCacheRange(sext(first), sext(last));
        return gptr<void>(result);
    }
    const uint32_t callback = at<uint32_t>(kData_Ptr_Callback_2ce3ec_t135);
    if (callback != 0u)
    {
        at<uint32_t>(result + 0x08u) = 0u;
        at<uint32_t>(kData_Word_Busy_2ce3f0_t135) = 1u;
        at<uint32_t>(result + 0x18u) = 0u;
        const uint64_t answer = ::ga2::call<uint64_t()>(callback);
        at<uint32_t>(result + 0x04u) = static_cast<uint32_t>(answer & ~uint64_t{15});
        at<uint32_t>(kData_Word_Busy_2ce3f0_t135) = 0u;
        const uint64_t nibble = answer & 15u;
        if (nibble == 2u || nibble == 4u)
            at<uint32_t>(block + 0x10u) = static_cast<uint32_t>(nibble);
    }
    else
    {
        at<uint32_t>(result + 0x04u) = 0u;
    }
    if (at<uint32_t>(block + 0x10u) == 3u)
        at<uint32_t>(block + 0x10u) = 2u;
    at<uint32_t>(result) = (at<uint32_t>(block + 0x10u) == 2u) ? 0u : 1u;
    return gptr<void>(result);
}

// orig zettai 0x12b8f0, mugen-1 0x12c168, mugen-2 0x12bfb0, eigou-1 0x12c2c8, eigou-2 0x12c168; cluster C00753
// Descriptive name: the chain version of C00777. The ancestors of the object (word +0x80 is the parent) are stacked in the frame
// (self at +0, the root last). The root (no parent word) with a zero stamp (+0x8C) gets its local matrix copied to +0x40, the global
// counter (kData_Word_Counter_2b6940_t135) incremented into its stamp and its callback (+0x90, busy word +0x98, argument +0x94) run;
// the dirty flag is then set and the walk's stamp is the root's. Walking down the chain, a child is recomputed (rows multiplied by
// the previous node's matrix at +0x40, stamp = the counter, callback as above) when the dirty flag is set or when its stamp is
// older than the walk's (the 32 bit difference has bit 31 set: the counter is then incremented and the flag set; else the walk's
// stamp becomes the child's). Returns the dirty flag (0 or 1). The frame is 0x150 bytes: the node stack at +0 (64 words, as the
// original), s0..s7, fp, ra at +0x100..+0x148.
int32_t Common_UpdateWorldMatrixChain_C00753(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x150u);
    const uint32_t stack = frame.addr();
    w114::save(frame, 0x108, w114::kS1);
    w114::save(frame, 0x118, w114::kS3);
    w114::save(frame, 0x128, w114::kS5);
    w114::save(frame, 0x130, 22u);
    w114::save(frame, 0x138, 23u);
    w114::save(frame, 0x140, 30u);
    w114::save(frame, 0x148, w114::kRa);
    w114::save(frame, 0x100, w114::kS0);
    w114::save(frame, 0x110, w114::kS2);
    w114::save(frame, 0x120, w114::kS4);
    const uint32_t counterAddress = kData_Word_Counter_2b6940_t135;
    uint32_t node = self.addr; // s0
    int32_t depth = 0;         // s2
    uint32_t slot = stack;
    do
    {
        at<uint32_t>(slot) = node;
        slot += 4u;
        node = at<uint32_t>(node + 0x80u);
        depth = depth + 1;
    } while (node != 0u);
    depth = depth - 1;
    node = at<uint32_t>(stack + (static_cast<uint32_t>(depth) << 2));
    uint32_t stamp = at<uint32_t>(node + 0x8Cu); // v0
    uint32_t dirty = 0u;                          // s4
    const auto runCallback = [&](uint32_t object) {
        const uint32_t callback = at<uint32_t>(object + 0x90u);
        if (callback != 0u && at<uint32_t>(object + 0x98u) == 0u)
        {
            at<uint32_t>(object + 0x98u) = 1u;
            const int32_t argument = at<int32_t>(object + 0x94u);
            ::ga2::call<void(gptr<void>, int32_t)>(callback, gptr<void>(object), argument);
            at<uint32_t>(object + 0x98u) = 0u;
        }
    };
    if (stamp == 0u)
    {
        copyRows(node);
        const uint32_t counter = at<uint32_t>(counterAddress) + 1u;
        at<uint32_t>(counterAddress) = counter;
        at<uint32_t>(node + 0x8Cu) = counter;
        runCallback(node);
        stamp = at<uint32_t>(node + 0x8Cu);
        dirty = 1u;
    }
    uint32_t walk = stamp; // s3
    if (depth != 0)
    {
        uint32_t cursor = stack + (static_cast<uint32_t>(depth) << 2); // s1
        uint32_t previous = node;                                       // v0
        do
        {
            cursor -= 4u;
            const uint32_t parentMatrix = previous + 0x40u; // v1
            depth = depth - 1;
            node = at<uint32_t>(cursor);
            if (dirty == 0u)
            {
                const uint32_t childStamp = at<uint32_t>(node + 0x8Cu);
                if (((childStamp - walk) & 0x80000000u) == 0u)
                {
                    walk = childStamp;
                }
                else
                {
                    at<uint32_t>(counterAddress) = at<uint32_t>(counterAddress) + 1u;
                    dirty = 1u;
                }
            }
            if (dirty != 0u)
            {
                multiplyRows(parentMatrix, node);
                at<uint32_t>(node + 0x8Cu) = at<uint32_t>(counterAddress);
                runCallback(node);
            }
            at<uint32_t>(cursor) = node; // the delay slot of the loop branch
            previous = node;
        } while (depth != 0);
    }
    return static_cast<int32_t>(dirty);
}
GA2_END_DISC_NS
