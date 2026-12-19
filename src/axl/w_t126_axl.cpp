// Wave t126, axl: the whole-ring room request (C04530).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x2217b8, mugen-1 0x23b210, mugen-2 0x223268, eigou-1 0x247f10, eigou-2 0x23c280; cluster C04530
// Descriptive name (the callee is Axl_MakeRoomInRing_C04523 and +0x2c is the ring's buffer size there): asks for room for the
// whole buffer size, a1 = lw 0x2c(self) (sign-extended), and tail-calls Axl_MakeRoomInRing_C04523 (its v0 is the result). The
// original's 0x10 byte frame only holds ra (restored before the jump), so the callee runs at the original's sp.
int32_t Axl_MakeRoomForWholeRing_C04530(::ga2::gptr<void> self)
{
    const uint32_t bufferSize = ::ga2::field<uint32_t>(self, 0x2cu);
    return Axl_MakeRoomInRing_C04523(self, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bufferSize))));
}

// orig zettai 0x221400, mugen-1 0x23ae58, mugen-2 0x222eb0, eigou-1 0x247b58, eigou-2 0x23bec8; cluster C04524
// Descriptive name (same ring as Axl_MakeRoomInRing_C04523: +0x28 start, +0x2c size, +0x34 end of the used part, +0x38 used span,
// +0x30 first used address). Allocates a block of `size` bytes rounded up to 16 at the end of the used part of the ring: when the
// rounded size is larger than the buffer the result is 0; when it would run past the buffer end the block starts at the buffer
// start and the room asked for is the tail left plus the size; Axl_MakeRoomInRing_C04523(self, room) returning 0 gives 0. The bounds
// +0x30 / +0x34 / +0x38 are updated (an empty ring: first = start, span = size; else the span grows by the distance the end moved, around
// the buffer end when needed). The block (when its address is not 0) becomes a node of the list of the object at +0x20: node + 0 =
// that object + 0x10 (the list head), node + 4 = its tail (+0x14), the old tail's +0 and the object's +0x14 point at the node,
// node halfword +8 = 0, word +0xc = size (as given), halfword +0xa = `kind` (low half), and the object's count (+0x18) is incremented.
// The result is the node address (0 when none). Frame 0x40: s0 .. s5 at +0 .. +0x28, ra +0x30.
::ga2::gptr<void> Axl_AddRingNode_C04524(::ga2::gptr<void> self, uint32_t kind, uint32_t size)
{
    using ::ga2::at;
    using ::ga2::field;
    const auto reg = [](unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(n))); };
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned n = 0; n < 6u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 8u * n, reg(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, reg(31u));
    const uint32_t rounded = (size + 0xfu) >> 4 << 4;                  // s1
    const uint32_t list = field<uint32_t>(self, 0x20u);                // s3
    const uint32_t bufferSize = field<uint32_t>(self, 0x2cu);          // a2
    if (bufferSize < rounded)
        return ::ga2::gptr<void>(0u);
    uint32_t node = 0u;                                                 // s2
    const uint32_t end = field<uint32_t>(self, 0x34u);                 // v1
    const uint32_t start = field<uint32_t>(self, 0x28u);               // a1
    const uint32_t bufferEnd = start + bufferSize;                      // a0
    uint32_t room;                                                      // a1
    if (bufferEnd < end + rounded)
    {
        node = start;
        room = (bufferEnd - end) + rounded;
    }
    else
    {
        node = end;
        room = rounded;
    }
    if (Axl_MakeRoomInRing_C04523(self, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(room)))) == 0)
        return ::ga2::gptr<void>(0u);
    uint32_t newEnd = node + rounded;                                   // a2
    const uint32_t span = field<uint32_t>(self, 0x38u);                 // a3
    if (span == 0u)
    {
        node = field<uint32_t>(self, 0x28u);
        field<uint32_t>(self, 0x38u) = rounded;
        newEnd = node + rounded;
        field<uint32_t>(self, 0x30u) = node;
    }
    else
    {
        const uint32_t oldEnd = field<uint32_t>(self, 0x34u);           // a1
        uint32_t moved;
        if (oldEnd < newEnd)
            moved = newEnd - oldEnd;
        else
        {
            const uint32_t base = field<uint32_t>(self, 0x28u);         // v0
            moved = ((base + field<uint32_t>(self, 0x2cu)) - oldEnd) + (newEnd - base);
        }
        field<uint32_t>(self, 0x38u) = span + moved;
    }
    field<uint32_t>(self, 0x34u) = newEnd;
    if (node == 0u)
        return ::ga2::gptr<void>(0u);
    const uint32_t tail = at<uint32_t>(list + 0x14u);
    at<uint32_t>(node) = list + 0x10u;
    at<uint32_t>(node + 4u) = tail;
    at<uint32_t>(at<uint32_t>(list + 0x14u)) = node;
    at<uint32_t>(list + 0x14u) = node;
    at<uint16_t>(node + 8u) = 0u;
    at<uint32_t>(node + 0xcu) = size;
    at<uint16_t>(node + 0xau) = static_cast<uint16_t>(kind);
    at<uint32_t>(list + 0x18u) = at<uint32_t>(list + 0x18u) + 1u;
    return ::ga2::gptr<void>(node);
}

GA2_END_DISC_NS
