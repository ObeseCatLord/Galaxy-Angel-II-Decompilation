// Cg object controls of the game proper (wave t48): a start / reset pair of two Cg objects driven by a state word, the
// COmakeSoundTest vtable slot 7 that starts or hides its Cg objects, and a per-frame step that derives a time from two counters
// and the object's end time. Names are descriptive (no symbols) except the vtable slot (RTTI, db/vtables.tsv). Every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A guest pointer held in the word at `off` of the object.
    gptr<void> word(gptr<void> self, uint32_t off)
    {
        return gptr<void>(field<uint32_t>(self, off));
    }
}

// orig zettai 0x001d2ad8, mugen-1 0x001ead08, mugen-2 0x001d4578, eigou-1 0x001f4cf8, eigou-2 0x001eb8e8; cluster C03339
// Two Cg objects (manager +0x48, objects +0x50 and +0x4c) switched by flag (all 64 bits, only 0 and 1 act) with the state word
// at +0x70. flag 1: state 1 nothing; state 0 Cg_Start(0.0, mode 1) of +0x50, any other state Cg_SetVisible(+0x50, 1) and
// Cg_SetTime(Cg_GetDuration); then Cg_SetVisible(+0x4c, 0) and state = 1. flag 0: state 0 nothing; state 1 Cg_SetBits(+0x50, 0)
// and Cg_SetVisible(+0x4c, 0); any other state Cg_Start(0.0, mode 1) of +0x4c and Cg_SetVisible(+0x50, 0); then state = 0.
// v0 is not meaningful (left by the last call).
void Game_SwitchCgPair_C03339(gptr<void> self, int64_t flag)
{
    if (flag == 1)
    {
        const int32_t state = field<int32_t>(self, 0x70);
        if (static_cast<int64_t>(state) == flag)
            return;
        if (state == 0)
        {
            Cg_Start(0.0f, word(self, 0x48), word(self, 0x50), 1);
        }
        else
        {
            Cg_SetVisible(word(self, 0x48), word(self, 0x50), 1);
            const float duration = Cg_GetDuration(word(self, 0x48), word(self, 0x50));
            Cg_SetTime(duration, word(self, 0x48), word(self, 0x50));
        }
        Cg_SetVisible(word(self, 0x48), word(self, 0x4C), 0);
        field<uint32_t>(self, 0x70) = 1u;
        return;
    }
    if (flag != 0)
        return;
    const int32_t state = field<int32_t>(self, 0x70);
    if (state == 0)
        return;
    if (state == 1)
    {
        Cg_SetBits(word(self, 0x48), word(self, 0x50), 0u);
        Cg_SetVisible(word(self, 0x48), word(self, 0x4C), 0);
    }
    else
    {
        Cg_Start(0.0f, word(self, 0x48), word(self, 0x4C), 1);
        Cg_SetVisible(word(self, 0x48), word(self, 0x50), 0);
    }
    field<uint32_t>(self, 0x70) = 0u;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001466e8; cluster C01133
// COmakeSoundTest vtable slot 7 (RTTI, db/vtables.tsv). With the word +0xc set: Cg_Start(0.0, mode 1) of the object +0x14 and
// Cg_SetVisible(0) of +0x18, +0x3c and +0x40 on the manager +4; otherwise Cg_Start(0.0, mode 2) of +0x14, +0x18 and +0x1c and
// Cg_SetVisible(0) of +0x3c and +0x40. Returns the result of Game_UpdateCgFadeState_C01134(self) (a tail call on the first path).
// f20 is saved and restored by the original; the second path loads it with 0.0 for the Cg_Start time.
uint32_t COmakeSoundTest_vfn_7(gptr<void> self)
{
    if (field<uint32_t>(self, 0xC) != 0u)
    {
        Cg_Start(0.0f, word(self, 4), word(self, 0x14), 1);
        Cg_SetVisible(word(self, 4), word(self, 0x18), 0);
        Cg_SetVisible(word(self, 4), word(self, 0x3C), 0);
        Cg_SetVisible(word(self, 4), word(self, 0x40), 0);
        return Game_UpdateCgFadeState_C01134(self);
    }
    Cg_Start(0.0f, word(self, 4), word(self, 0x14), 2);
    Cg_Start(0.0f, word(self, 4), word(self, 0x18), 2);
    Cg_Start(0.0f, word(self, 4), word(self, 0x1C), 2);
    Cg_SetVisible(word(self, 4), word(self, 0x3C), 0);
    Cg_SetVisible(word(self, 4), word(self, 0x40), 0);
    return Game_UpdateCgFadeState_C01134(self);
}
#endif

// orig zettai 0x001e3e18, mugen-1 0x001fc438, mugen-2 0x001e58c0, eigou-1 0x00206c70, eigou-2 0x001fd018; cluster C03654
// t = Cg_GetEndTime(manager +0x50, object +0x5c); n = word +0xa8, k = word +0xa4. v = (n - k) / n * t (0 when n is 0), kept
// at most t - 1/60 (0x3c888888) while k is not 0 and at least 1/60 while k != n. flag (all 64 bits) != 0: stores v to +0xdc,
// +0xd8 and +0xd4 and 0.25 to +0xe0, then Cg_SetTime(v) of the object. flag == 0: +0xd8 = v, +0xdc = the old +0xd4, +0xe0 = 0.
// v0 is not meaningful (the Cg_SetTime result on the first path).
void Game_StepCgTimeFromCounters_C03654(gptr<void> self, int64_t flag)
{
    const float end = Cg_GetEndTime(word(self, 0x50), word(self, 0x5C)); // f2
    const int32_t n = field<int32_t>(self, 0xA8);
    float v = 0.0f; // f1
    if (n != 0)
    {
        const int32_t k = field<int32_t>(self, 0xA4);
        const float count = static_cast<float>(n);
        const float done = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(n) - static_cast<uint32_t>(k)));
        v = ::ga2::fdivS(done, count) * end;
    }
    const float limit = ::ga2::floatFromBits(0x3C888888u);
    float low = end - limit; // f0
    if (low < v)
    {
        if (field<int32_t>(self, 0xA4) != 0)
            v = low;
    }
    low = ::ga2::floatFromBits(0x3C888888u);
    if (v < low)
    {
        if (field<int32_t>(self, 0xA4) != n)
            v = low;
    }
    if (flag != 0)
    {
        field<uint32_t>(self, 0xDC) = ::ga2::bitsOfFloat(v);
        field<uint32_t>(self, 0xE0) = 0x3E800000u;
        field<uint32_t>(self, 0xD8) = ::ga2::bitsOfFloat(v);
        field<uint32_t>(self, 0xD4) = ::ga2::bitsOfFloat(v);
        Cg_SetTime(v, word(self, 0x50), word(self, 0x5C));
        return;
    }
    const uint32_t old = field<uint32_t>(self, 0xD4);
    field<uint32_t>(self, 0xD8) = ::ga2::bitsOfFloat(v);
    field<uint32_t>(self, 0xDC) = old;
    field<uint32_t>(self, 0xE0) = 0u;
}
GA2_END_DISC_NS
