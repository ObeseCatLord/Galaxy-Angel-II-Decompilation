// Wave t108, game: seven small routines of the adventure / event mode area (0x37xx - 0x40xx): the node pair reset C03733, the follow
// snap C03877, the timed state step C03796, the list search C04014 and the three lazy singleton setters C03802 / C03803 / C03807.
// Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The prologue of C03802 / C03803 / C03807: the word kData_Ptr_RmbInfoWinMgr_t108 (the pointer variable of C03665, the object of
    // Game_InitObject2D6308) is read, and when it is 0 a block of the default heap (0x84 bytes, 0x88 on mugen-1 and both eigou discs)
    // is initialised and stored to the word. Returns the object (the register the listing keeps in s0 or a0).
    uint32_t rmbInfoWinMgr(uint64_t size)
    {
        uint32_t object = at<uint32_t>(kData_Ptr_RmbInfoWinMgr_t108);
        if (object == 0u)
        {
            object = C00059(size).addr;
            Game_InitObject2D6308(gptr<void>(object));
            at<uint32_t>(kData_Ptr_RmbInfoWinMgr_t108) = object;
        }
        return object;
    }
}

// orig zettai 0x001e8138, mugen-1 0x00200818, mugen-2 0x001e9be0, eigou-1 0x0020b208, eigou-2 0x00201418; cluster C03733
// descriptive name: the nine floats at +0x44 .. +0x64 (+0x48 .. +0x68 on eigou-1; stored in the listing's order: +0, +0x18, +0xc, +0x10,
// +8, +4, +0x1c, +0x20, +0x14 of that base) are cleared to 0.0, then Game_SetRaHandleNodePairs_C03712(self) runs (the last store is
// in its call's delay slot, so it happens before the call). Returns nothing (v0 holds the base address, scratch).
void Game_ClearFloatsAndSetRaHandleNodePairs_C03733(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBase = 0x48u;
#else
    constexpr uint32_t kBase = 0x44u;
#endif
    field<uint32_t>(self, kBase + 0x00u) = 0u;
    field<uint32_t>(self, kBase + 0x18u) = 0u;
    field<uint32_t>(self, kBase + 0x0Cu) = 0u;
    field<uint32_t>(self, kBase + 0x10u) = 0u;
    field<uint32_t>(self, kBase + 0x08u) = 0u;
    field<uint32_t>(self, kBase + 0x04u) = 0u;
    field<uint32_t>(self, kBase + 0x1Cu) = 0u;
    field<uint32_t>(self, kBase + 0x20u) = 0u;
    field<uint32_t>(self, kBase + 0x14u) = 0u;
    Game_SetRaHandleNodePairs_C03712(self);
}

// orig zettai 0x001f0888, mugen-1 0x00209cb0, mugen-2 0x001f2340, eigou-1 0x002162d8, eigou-2 0x0020aa10; cluster C03877
// descriptive name: Game_FollowRaHandleNode_C03866(self, 1) (snap set; a1 = 1 is a whole register). The listing also clears f12, which
// the callee does not read. Returns nothing.
void Game_FollowRaHandleNodeSnap_C03877(gptr<void> self)
{
    Game_FollowRaHandleNode_C03866(self, 1u);
}

// orig zettai 0x001edca0, mugen-1 0x00206c68, mugen-2 0x001ef758, eigou-1 0x00212e20, eigou-2 0x002078d0; cluster C03796
// descriptive name: a timed state step. With the float +0x44 (+0x48 eigou-1) equal to 0.0 nothing happens. Otherwise the float +0x50
// (+0x54) becomes 0.0 when the signed whole register count (a3) is not positive, else (float)(int32 *src) / 1000.0 (0x447A0000, DIV.S);
// the float +0x54 (+0x58) is cleared and the word +0x44 (+0x48) cleared too. When the float +0x50 is not above 0.0 (c.le.s against the
// value just read from +0x54) both +0x64 and +0x60 (+0x68 / +0x64) are set to that 0.0 and Game_SetRaHandleNodePairs_C03712(self) runs.
// Always returns 0 (the 64-bit zero the listing leaves in v0). a1 and a2 are not read.
uint64_t Game_StepTimedState_C03796(gptr<void> self, uint64_t unk_a1, uint64_t unk_a2, int64_t count, gptr<void> src)
{
    (void)unk_a1;
    (void)unk_a2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x48u, kTime = 0x54u, kZero = 0x58u, kOutA = 0x68u, kOutB = 0x64u;
#else
    constexpr uint32_t kFlag = 0x44u, kTime = 0x50u, kZero = 0x54u, kOutA = 0x64u, kOutB = 0x60u;
#endif
    if (field<float>(self, kFlag) == 0.0f) // c.eq.s against f1 = 0.0
        return 0u;
    if (count <= 0) // blezl: the delay slot stores f1 (0.0) only when taken
        field<uint32_t>(self, kTime) = 0u;
    else
    {
        const float milliseconds = static_cast<float>(field<int32_t>(src, 0)); // cvt.s.w
        field<float>(self, kTime) = ::ga2::fdivS(milliseconds, ::ga2::floatFromBits(0x447A0000u)); // div.s
    }
    field<uint32_t>(self, kZero) = 0u;
    const float f0 = field<float>(self, kTime);
    const float f1 = field<float>(self, kZero);
    field<uint32_t>(self, kFlag) = 0u; // delay slot of bc1f
    if (f0 <= f1)                      // c.le.s
    {
        field<float>(self, kOutA) = f1;
        field<float>(self, kOutB) = f1;
        Game_SetRaHandleNodePairs_C03712(self);
    }
    return 0u;
}

// orig zettai 0x001fc248, mugen-1 0x002157f8, mugen-2 0x001fdcf0, eigou-1 0x00222170, eigou-2 0x00216558; cluster C04014
// descriptive name: when Game_HasFlag2At8_C04537(self) is zero the result is 0. Otherwise the circular list headed at self + 0x10 (its
// first link is the word there) is walked; the first node whose halfword +0xA equals 4 gives the result node + 0x10, else 0.
gptr<void> Game_FindListEntryOfKind4_C04014(gptr<void> self)
{
    if (Game_HasFlag2At8_C04537(self) == 0u)
        return gptr<void>(0u);
    const uint32_t head = self.addr + 0x10u;
    uint32_t node = at<uint32_t>(head);
    if (node == head)
        return gptr<void>(0u);
    while (true)
    {
        if (field<uint16_t>(gptr<void>(node), 0xA) == 4u)
            return gptr<void>(node + 0x10u);
        node = at<uint32_t>(node);
        if (node == head)
            return gptr<void>(0u);
    }
}

// orig zettai 0x001edfd0, mugen-1 0x00206f98, mugen-2 0x001efa88, eigou-1 0x002131d8, eigou-2 0x00207c00; cluster C03802
// descriptive name: the singleton (rmbInfoWinMgr above) gets Game_SetWordBit2_C03952 (bit 2 of its word +4); returns 3.
int32_t Game_SetRmbInfoWinMgrBit2_C03802()
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSize = 0x84u;
#else
    constexpr uint32_t kSize = 0x88u;
#endif
    const uint32_t object = rmbInfoWinMgr(kSize);
    (void)Game_SetWordBit2_C03952(gptr<void>(object));
    return 3;
}

// orig zettai 0x001ee030, mugen-1 0x00206ff8, mugen-2 0x001efae8, eigou-1 0x00213238, eigou-2 0x00207c60; cluster C03803
// descriptive name: the sibling of C03802 with Game_SetWordBit8_C03953 (bit 8 of the word +4); returns 3.
int32_t Game_SetRmbInfoWinMgrBit8_C03803()
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSize = 0x84u;
#else
    constexpr uint32_t kSize = 0x88u;
#endif
    const uint32_t object = rmbInfoWinMgr(kSize);
    (void)Game_SetWordBit8_C03953(gptr<void>(object));
    return 3;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00207218, eigou-1 0x00213458, eigou-2 0x00207e80; cluster C03807 (absent on zettai and mugen-2)
// descriptive name: the singleton (rmbInfoWinMgr above) gets its word +0x7c set to the word at the address in t0 (the fifth integer
// argument; read after the singleton was created); returns 3. a0 .. a3 are not read.
int32_t Game_SetRmbInfoWinMgrWord7C_C03807(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3, gptr<void> src)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    (void)unk_a3;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSize = 0x84u;
#else
    constexpr uint32_t kSize = 0x88u;
#endif
    const uint32_t object = rmbInfoWinMgr(kSize);
    field<uint32_t>(gptr<void>(object), 0x7C) = field<uint32_t>(src, 0);
    return 3;
}
#endif
GA2_END_DISC_NS
