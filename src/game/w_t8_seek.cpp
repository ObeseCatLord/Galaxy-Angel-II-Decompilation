// Stream seeks and Cg visibility setters of the game proper (wave t8). Three functions seek the stream object they get to
// the first word of its table (Common_SeekStream(self, Common_GetTableWord(self, 0))) when a state word of the game object
// (the global pointer kData_GamePtr_2cca6c) has a given value; a fourth does it unless the current slot is busy; two more work
// on the record the word at +0x60 points to. Families: A = zettai + mugen-2, B = mugen-1 + eigou-2, C = eigou-1.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    inline gptr<void> gameObject()
    {
        return gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c));
    }

    // Common_SeekStream(self, Common_GetTableWord(self, 0)), the tail the four seekers share.
    inline void seekToFirstWord(gptr<void> self)
    {
        const gptr<uint32_t> s(self.addr);
        Common_SeekStream(s, static_cast<int32_t>(Common_GetTableWord(s, 0)));
    }
}

// orig zettai 0x001bd108, mugen-1 0x001c03d8, mugen-2 0x001beba8, eigou-1 0x001c7630, eigou-2 0x001c0f70; cluster 2846
// When the state word of the game object (+0x160, +0x164 on mugen-1 / eigou-1 / eigou-2) is 1: seek self to its first table word.
// Returns 0.
uint32_t Game_SeekStreamIfStateIs1(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kState = 0x160;
#else
    constexpr uint32_t kState = 0x164;
#endif
    if (field<int32_t>(gameObject(), kState) == 1)
        seekToFirstWord(self);
    return 0u;
}

// orig zettai 0x001bd298, mugen-1 0x001c0568, mugen-2 0x001bed38, eigou-1 0x001c77c0, eigou-2 0x001c1100; cluster 2851
// The same when the state word (+0x618, +0xaa8 on mugen-1 / eigou-2, +0xbb4 on eigou-1) is 7. Returns 0.
uint32_t Game_SeekStreamIfStateIs7(gptr<void> self)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kState = 0xBB4;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kState = 0xAA8;
#else
    constexpr uint32_t kState = 0x618;
#endif
    if (field<int32_t>(gameObject(), kState) == 7)
        seekToFirstWord(self);
    return 0u;
}

// orig zettai 0x001bd6b8, mugen-1 0x001c09d8, mugen-2 0x001bf158, eigou-1 0x001c7c30, eigou-2 0x001c1570; cluster 2864
// The same when the state word of C02851 is 5. Returns 0.
uint32_t Game_SeekStreamIfStateIs5(gptr<void> self)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kState = 0xBB4;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kState = 0xAA8;
#else
    constexpr uint32_t kState = 0x618;
#endif
    if (field<int32_t>(gameObject(), kState) == 5)
        seekToFirstWord(self);
    return 0u;
}

// orig zettai 0x001bbfd0, mugen-2 0x001bda70; cluster 7140
// Seeks self to its first table word unless the current slot record is busy: the slot is the signed byte
// Common_GetIndexedByte2(self, 0) (the game object's word +0x544 when that is negative), the record
// Game_GetTableWord174(game, slot); busy = record non-zero, its word +0x364 non-zero and its word +0x1d0 positive. Returns 0.
uint32_t Game_SeekStreamUnlessSlotBusy(gptr<void> self)
{
    const int32_t b = Common_GetIndexedByte2(self, 0u);
    uint32_t rec;
    if (b >= 0)
    {
        rec = Game_GetTableWord174(gameObject(), b);
    }
    else
    {
        const gptr<void> game = gameObject();
        rec = Game_GetTableWord174(game, static_cast<int32_t>(field<uint32_t>(game, 0x544)));
    }
    if (rec != 0u && field<uint32_t>(gptr<void>(rec), 0x364) != 0u && field<int32_t>(gptr<void>(rec), 0x1D0) > 0)
        return 0u;
    seekToFirstWord(self);
    return 0u;
}

// orig zettai 0x001a0768, mugen-2 0x001a2208; cluster 7011
// When the word at +0x60 (a Cg object) is set: Cg_SetVisible(the Cg manager Game_GetWord458(game), that object, flag); returns
// its result, else 0.
uint32_t Game_SetVisibleOfWord60(gptr<void> self, int32_t flag)
{
    if (field<uint32_t>(self, 0x60) == 0u)
        return 0u;
    const uint32_t mgr = Game_GetWord458(gameObject());
    return Cg_SetVisible(gptr<void>(mgr), gptr<void>(field<uint32_t>(self, 0x60)), flag);
}

// orig zettai 0x001a23b0, mugen-2 0x001a3e50; cluster 7013
// Sets the word at +0xd0 of the record the word at +0x60 points to to 1 when Game_GetWord448(game) is 0, else to 0. v0 is left as
// the original has it: 1, or the record pointer when the word was non-zero.
uint32_t Game_SetWordD0OfWord60(gptr<void> self)
{
    const uint32_t w = Game_GetWord448(gameObject());
    if (w != 0u)
    {
        const uint32_t rec = field<uint32_t>(self, 0x60);
        field<uint32_t>(gptr<void>(rec), 0xD0) = 0u;
        return rec;
    }
    const uint32_t rec = field<uint32_t>(self, 0x60);
    field<uint32_t>(gptr<void>(rec), 0xD0) = 1u;
    return 1u;
}
GA2_END_DISC_NS
