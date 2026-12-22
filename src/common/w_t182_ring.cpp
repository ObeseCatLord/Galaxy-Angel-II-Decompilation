// t182: ring buffer writers over C05098 (the two free spans) and a forward to C05089.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t signRing182(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // and 0x0fffffff, or 0x20000000: the uncached view of a span's address
    uint32_t uncached182(uint32_t address) { return (address & 0x0fffffffu) | 0x20000000u; }
}

// orig zettai 0x00246df0, mugen-1 0x002609f0, mugen-2 0x002488a0, eigou-1 0x0026d730, eigou-2 0x00261a60; cluster C05103
// A frame is opened and closed and the function leaves with a plain `j` to C05089 (self passed on in a0). The cluster's
// bytes also hold an unreferenced second body (entry + 0x18, adding the two span sizes of C05098): no word of any disc
// jumps or points to it, so it has no native. C05089 reads self from the register, so it is set when a C++ caller's differs.
// Descriptive name.
int32_t Common_ForwardRingTotal_C05103(gptr<void> self)
{
    if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[4])) != self.addr)
        ::ga2::abi::setScalarReg(ctx->r[4], signRing182(self.addr));
    return C05089(self);
}

// orig zettai 0x00246e40, mugen-1 0x00260a40, mugen-2 0x002488f0, eigou-1 0x0026d780, eigou-2 0x00261ab0; cluster C05104
// Appends four fixed bytes to the ring at self when its two free spans hold at least 4 (signed sum): copies them through
// the uncached views (C05106), advances (C05099), rounds up (C05090), sets the state word +0x50 to 2 if it is 0 and returns
// 1; else returns 0. Descriptive name. Frame 0x30: the bytes +0, the spans +0x10 .. +0x1c, s0 +0x20, ra +0x28.
int32_t Common_PadRing_C05104(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    at<uint32_t>(sp) = at<uint32_t>(kData_Word_RingPadding_t182);
    (void)Game_GetRingSpansForward_C05098(self, gptr<uint32_t>(sp + 0x10u), gptr<uint32_t>(sp + 0x14u),
                                          gptr<uint32_t>(sp + 0x18u), gptr<uint32_t>(sp + 0x1cu));
    const uint32_t firstSize = at<uint32_t>(sp + 0x14u);
    const uint32_t secondSize = at<uint32_t>(sp + 0x1cu);
    if (static_cast<int32_t>(firstSize + secondSize) < 4)
        return 0;
    const int32_t copied = Common_CopyTwoPartsToSplitBuffer_C05106(
        gptr<void>(uncached182(at<uint32_t>(sp + 0x10u))), static_cast<int32_t>(firstSize),
        gptr<void>(uncached182(at<uint32_t>(sp + 0x18u))), static_cast<int32_t>(secondSize), gptr<const void>(sp), 4,
        gptr<const void>(0u), 0);
    Game_C05083Forward_C05099(self, signRing182(static_cast<uint32_t>(copied)));
    (void)C05090(self);
    if (field<uint32_t>(self, 0x50) == 0u)
        field<uint32_t>(self, 0x50) = 2u;
    return 1;
}

// orig zettai 0x00244b58, mugen-1 0x0025e758, mugen-2 0x00246608, eigou-1 0x0026b470, eigou-2 0x0025f7c8; cluster C05049
// Writes what is pending of `input` into the fixed ring: of a { base +0, size +0xc } pair and a state { done +8, room +0xc }
// the first part is min(base + size - done, room) (unsigned) from `done`, the second the rest of `room` from `base`; both
// are copied into the ring's free spans (C05048), the ring advances by what was copied, and the result is whether anything
// was. The first argument is not read. Descriptive name. Frame 0x40: the spans +0 .. +0xc, s0 .. s4 +0x10 .. +0x30, ra +0x38.
int32_t Common_RingWritePending_C05049(gptr<void> unused, gptr<void> state, gptr<void> input)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kRa);
    const uint32_t base = field<uint32_t>(input, 0x0);
    uint32_t first = field<uint32_t>(input, 0xc);
    const uint32_t done = field<uint32_t>(state, 0x8);
    const uint32_t room = field<uint32_t>(state, 0xc);
    first = base + first - done;
    if (room < first)
        first = room;
    const gptr<void> ring(kData_Obj_Ring_t182);
    (void)Game_GetRingSpansForward_C05098(ring, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 4u), gptr<uint32_t>(sp + 8u),
                                          gptr<uint32_t>(sp + 0xcu));
    const uint32_t firstSpan = at<uint32_t>(sp);
    const uint32_t secondSpan = at<uint32_t>(sp + 8u);
    const int32_t firstSpanSize = at<int32_t>(sp + 4u);
    const uint32_t rest = room - first;
    const int32_t secondSpanSize = at<int32_t>(sp + 0xcu);
    const int32_t copied = Common_CopyTwoPartsToSplitBuffer(
        gptr<void>(uncached182(firstSpan)), firstSpanSize, gptr<void>(uncached182(secondSpan)), secondSpanSize,
        gptr<const void>(done), static_cast<int32_t>(first), gptr<const void>(base), static_cast<int32_t>(rest));
    Game_C05083Forward_C05099(ring, signRing182(static_cast<uint32_t>(copied)));
    return 0 < copied ? 1 : 0;
}
GA2_END_DISC_NS
