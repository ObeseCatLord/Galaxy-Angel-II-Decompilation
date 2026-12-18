// Small functions of the game proper (wave t83): the swing reset of C02179 (mugen-1, eigou-1, eigou-2), the third matrix row of a
// random rotation C02242 (the same three discs), the sorted node attach C04179 and the task group record fill C06122. Names are
// descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register; the task group routines take the whole register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0018ce18, eigou-1 0x00192408, eigou-2 0x0018d938; cluster C02179
// Runs Game_UpdateFloats244From16C(self), clears the word at +0x1d0, copies the word at +0x244 to +0x248 (eigou-1: +0x250 to
// +0x254), then steps the swing with Game_StepSwingRotation(self, dt) (dt = f12 passes through both calls: the first call's
// delay slot saves it in f20).
void Game_ResetFloatsAndStepSwing_C02179(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSrc = 0x250u, kDst = 0x254u;
#else
    constexpr uint32_t kSrc = 0x244u, kDst = 0x248u;
#endif
    Game_UpdateFloats244From16C(self);
    const uint32_t word = field<uint32_t>(self, kSrc);
    field<uint32_t>(self, 0x1d0) = 0u;
    field<uint32_t>(self, kDst) = word;
    Game_StepSwingRotation(self, dt);
}

// orig mugen-1 0x00194030, eigou-1 0x001996d0, eigou-2 0x00194b90; cluster C02242
// Makes a random rotation of the matrix a1 (Game_RandomRotateMatrix_C02239 with out = the 0x50 byte frame, range = f12,
// prev = f13, all four passed through unchanged) and copies its third row (frame + 0x20) to the quadword at a0. Returns the
// callee's result (f0 stays as it left it). t9 holds the copied row, as the original's LQ leaves it.
float Game_RandomRotationRow2_C02242(gptr<void> dst, gptr<void> in, float range, float prev)
{
    ::ga2::GuestFrame frame(0x50);
    const float angle = Game_RandomRotateMatrix_C02239(range, prev, frame.ptr<void>(0), in);
    const __m128i row = ::ga2::load128(frame.addr() + 0x20u);
    ::ga2::setGpr128(25u, row);
    ::ga2::store128(dst.addr, row);
    return angle;
}
#endif

// orig zettai 0x00204828, mugen-1 0x0021df58, mugen-2 0x002062d0, eigou-1 0x0022ac10, eigou-2 0x0021efc8; cluster C04179
// Allocates a sorted node from the list head in the word +0x10 of self (Common_AllocSortedNode(head, tag, self, 1, key) with the
// key in t0) and keeps it in the word +0x14 of self. The tag (a1) is the lui / addiu pair of the listing: zettai 0x297168,
// mugen-1 0x2b3620, mugen-2 0x298c78, eigou-1 0x2c1690, eigou-2 0x2b46a0; no object of the data tables holds it (it is
// code-like, as in Game_InitParticleEffect_C03509).
void Game_AttachSortedNode_C04179(gptr<void> self, uint32_t key)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTag = 0x290000u + 0x7168u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTag = 0x2B0000u + 0x3620u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTag = 0x2A0000u - 0x7388u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTag = 0x2C0000u + 0x1690u;
#else // EIGOU_2
    constexpr uint32_t kTag = 0x2B0000u + 0x46A0u;
#endif
    const uint32_t head = field<uint32_t>(self, 0x10);
    const gptr<void> node = Common_AllocSortedNode(gptr<void>(head), kTag, self.addr, 1u, key);
    field<uint32_t>(self, 0x14) = node.addr;
}

// orig zettai 0x002803f0, mugen-1 0x0029bf50, mugen-2 0x00281eb0, eigou-1 0x002a8cd0, eigou-2 0x0029cfd0; cluster C06122
// descriptive name (the fill beside Game_FillTaskGroupRecords_C06120, same record assignment): assigns the 0x10 byte task
// group record `other` to every record in [first, last) with Game_AssignTaskGroupTree_C06113(record, other). first, last and
// other are whole registers; the cursor steps by 0x10 with a 32 bit add (sign-extended) and the loop ends when it equals last
// as a register (nothing is assigned when they are equal at the start). v0 is the last callee's result and is not returned.
void Game_AssignTaskGroupRecords_C06122(uint64_t first, uint64_t last, uint64_t other)
{
    if (first == last)
        return;
    do
    {
        const uint64_t record = first;
        first = widen(static_cast<uint32_t>(first) + 0x10u);
        (void)Game_AssignTaskGroupTree_C06113(record, other);
    } while (first != last);
}
GA2_END_DISC_NS
