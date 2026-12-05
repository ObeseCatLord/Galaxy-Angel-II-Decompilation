// World-point helpers of the game proper (wave t3): an object has a state word at +0x16c (family B/C) or, on zettai and mugen-2,
// a range code from Game_RangeBaseOfWord168 (the word at +0x168); in state 10 (0x14 on eigou-1, range base 10 on zettai and
// mugen-2) the point comes from Game_ComputeWorldPoint of an embedded object, otherwise from the vector of the object plus a
// translation of the record Common_CurrentRecordWord4 names. Offsets of the families (A = zettai + mugen-2, B = mugen-1 +
// eigou-2, C = eigou-1) are from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // out = (vec + record translation at +0x18..+0x20) with out.w = 1.0, in the order the original stores them (x, y, w, z).
    inline void storeShifted(gptr<void> out, gptr<void> vec, uint32_t rec)
    {
        const uint32_t a0 = field<uint32_t>(gptr<void>(rec), 0x20);
        const gptr<void> obj(a0);
        const float one = ::ga2::floatFromBits(0x3f800000u);
        const float x = field<float>(vec, 0) + field<float>(obj, 0x18);
        field<float>(out, 0) = x;
        const float y = field<float>(vec, 4) + field<float>(obj, 0x1C);
        field<float>(out, 4) = y;
        field<float>(out, 0xC) = one;
        const float z = field<float>(vec, 8) + field<float>(obj, 0x20);
        field<float>(out, 8) = z;
    }
}

// orig mugen-1 0x001928b0, eigou-1 0x00197f38, eigou-2 0x00193410; cluster 2221
// With the state word at +0x16c equal to 10 (0x14 on eigou-1): out = Game_ComputeWorldPoint of the embedded object at +0x6b0
// (+0x790 on eigou-1). Otherwise out = the vector at +0x190 plus the translation (+0x18, +0x1c, +0x20) of the object at +0x20
// of the record Common_CurrentRecordWord4 names for the word at +0x68c (+0x76c), with out.w = 1.0.
void Game_ComputeObjectPoint(gptr<void> self, gptr<void> out)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kState = 0x14, kSub = 0x790, kRec = 0x76C;
#else
    constexpr uint32_t kState = 0xA, kSub = 0x6B0, kRec = 0x68C;
#endif
    if (field<uint32_t>(self, 0x16C) == kState)
    {
        Game_ComputeWorldPoint(gptr<void>(self.addr + kSub), out);
        return;
    }
    const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, kRec)));
    storeShifted(out, gptr<void>(self.addr + 0x190u), rec);
}

// orig zettai 0x00185a80, mugen-2 0x00187520; cluster 6921
// The float at +0x680 when Game_RangeBaseOfWord168 is 10; otherwise the float at +0x24 of the object at +0x20 of the record
// Common_CurrentRecordWord4 names for the word at +0x62c.
float Game_GetFloatByRange168(gptr<void> self)
{
    if (Game_RangeBaseOfWord168(self) == 0xA)
        return field<float>(self, 0x680);
    const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, 0x62C)));
    const uint32_t obj = field<uint32_t>(gptr<void>(rec), 0x20);
    return field<float>(gptr<void>(obj), 0x24);
}

// orig zettai 0x00185ac0, mugen-2 0x00187560; cluster 6922
// As Game_ComputeObjectPoint for zettai and mugen-2: range base 10 (Game_RangeBaseOfWord168) -> out = Game_ComputeWorldPoint of
// the embedded object at +0x650; otherwise out = the vector at +0x180 plus the translation of the record for the word at
// +0x62c, out.w = 1.0.
void Game_ComputeObjectPointByRange(gptr<void> self, gptr<void> out)
{
    if (Game_RangeBaseOfWord168(self) == 0xA)
    {
        Game_ComputeWorldPoint(gptr<void>(self.addr + 0x650u), out);
        return;
    }
    const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, 0x62C)));
    storeShifted(out, gptr<void>(self.addr + 0x180u), rec);
}

// orig zettai 0x00185860, mugen-2 0x00187300; cluster 6917
// Tests the object's world point against the six planes of the game object (+0x460) with Common_TestSixPlanes: the limit is the
// float Game_GetFloatByRange168 returns (the same selection by Game_RangeBaseOfWord168), the point the one of
// Game_ComputeObjectPointByRange, built in a 16-byte stack local. Returns the test's result.
int32_t Game_TestObjectInPlanes(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the point is at its sp + 0
    float limit;
    if (Game_RangeBaseOfWord168(self) == 0xA)
    {
        limit = field<float>(self, 0x680);
    }
    else
    {
        const uint32_t rec0 = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, 0x62C)));
        const uint32_t obj0 = field<uint32_t>(gptr<void>(rec0), 0x20);
        limit = field<float>(gptr<void>(obj0), 0x24);
    }
    const gptr<void> point(frame.addr());
    if (Game_RangeBaseOfWord168(self) == 0xA)
    {
        Game_ComputeWorldPoint(gptr<void>(self.addr + 0x650u), point);
    }
    else
    {
        const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, 0x62C)));
        storeShifted(point, gptr<void>(self.addr + 0x180u), rec);
    }
    const uint32_t game = at<uint32_t>(kData_GamePtr_2cca6c);
    return Common_TestSixPlanes(gptr<float>(game + 0x460u), frame.ptr<float>(0), limit);
}
GA2_END_DISC_NS
