// Game objects that drive an image-manager object (wave t16; see src/game/n4c_cg.cpp for the layout): a timed colour start,
// a per-slot start or bit change, and two flag setters with a timer word that follow the same pattern.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    gptr<void> word(gptr<void> self, uint32_t off) { return gptr<void>(field<uint32_t>(self, off)); }

    // The float at +0x98 (+0xa4 on mugen-1, eigou-1, eigou-2) of the two flag setters.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTimerOff = 0x98;
#else
    constexpr uint32_t kTimerOff = 0xA4;
#endif

    // The common body of Game_SetBit1OfWord0AndTimer / Game_SetBit4OfWord0AndTimer: `current` is the callee's bit value,
    // mask the bit, fresh the float stored for a fast change and limit the float above which it is cleared.
    void setBitAndTimer(gptr<void> self, uint32_t current, int64_t on, int64_t fast, uint32_t mask, uint32_t freshBits, float limit)
    {
        if (static_cast<uint64_t>(current) == (on != 0 ? 1u : 0u))
            return;
        if (on == 0)
        {
            field<uint32_t>(self, 0) = field<uint32_t>(self, 0) & ~mask;
            return;
        }
        field<uint32_t>(self, 0) = field<uint32_t>(self, 0) | mask;
        if (fast != 0)
        {
            field<uint32_t>(self, kTimerOff) = freshBits;
            return;
        }
        const float cur = field<float>(self, kTimerOff);
        if (cur < 0.0f)
            field<float>(self, kTimerOff) = 0.0f;
        else if (limit < cur)
            field<float>(self, kTimerOff) = 0.0f;
    }

    float bitsToFloat(uint32_t b)
    {
        float f;
        __builtin_memcpy(&f, &b, 4);
        return f;
    }
}

// orig zettai 0x001e84a8, mugen-1 0x00200b88, mugen-2 0x001e9f50, eigou-1 0x0020b5c8, eigou-2 0x00201788; cluster C03743
// Starts a timed fade of the object at +4 of the manager at +0. t is the length (f12), colour the packed colour word (red, green,
// blue in the low three bytes, alpha in the top byte), key a word kept at +0x10 and passed to Common_ReinsertSortedNodeIfAny,
// flag (whole 64-bit register) selects mode 1 (non-zero) or 2 at +0xc. With t == 0.0 and mode 1 already set it only does
// Game_HideCgAndClearMode (a tail call). Else the elapsed time (+0x18) is cleared, then t (+0x14), colour (+8), key (+0x10) and
// mode (+0xc) are stored; when t equals the elapsed time read back (0.0) both floats become 1.0. The alpha passed on is the top
// byte, except 0 for flag == 0 with t different from that elapsed time. Calls Common_ReinsertSortedNodeIfAny(mgr, obj, key, 0),
// Cg_SetColor (red, green, blue, alpha) and Cg_SetVisible(1); returns the Cg_SetVisible result as the original leaves it in v0.
uint32_t Game_StartCgFadeTimed(float t, gptr<void> self, uint32_t colour, uint32_t key, int64_t flag)
{
    uint32_t alpha = colour >> 24;
    if (t == 0.0f)
    {
        if (field<uint32_t>(self, 0xC) == 1u)
            return Game_HideCgAndClearMode(self);
        field<uint32_t>(self, 0x18) = 0u;
    }
    else
    {
        field<uint32_t>(self, 0x18) = 0u;
    }
    field<float>(self, 0x14) = t;
    const float elapsed = field<float>(self, 0x18);
    const uint32_t mode = flag == 0 ? 2u : 1u;
    field<uint32_t>(self, 8) = colour;
    field<uint32_t>(self, 0x10) = key;
    field<uint32_t>(self, 0xC) = mode;
    if (t == elapsed)
    {
        field<float>(self, 0x14) = 1.0f;
        field<float>(self, 0x18) = 1.0f;
    }
    if (flag == 0 && !(t == elapsed))
        alpha = 0u;
    Common_ReinsertSortedNodeIfAny(word(self, 0), word(self, 4), key, 0u);
    Cg_SetColor(word(self, 0), word(self, 4), colour & 0xFFu, (colour >> 8) & 0xFFu, (colour >> 16) & 0xFFu, alpha);
    return Cg_SetVisible(word(self, 0), word(self, 4), 1);
}

// orig zettai 0x00202c30, mugen-1 0x0021c320, mugen-2 0x002046d8, eigou-1 0x00228fd8, eigou-2 0x0021d390; cluster C04139
// Slot idx (unsigned 64-bit, below 8) of the 16-byte slots from +0x40: nothing when the slot's word at +0x10 is negative.
// Otherwise bit 0 of its flag word (+0xc) is cleared and, for flag (whole register) == 0, bit 1 is set and
// Cg_SetBits(manager +0x48, the slot's object at +0x18, 0) is called; else Cg_Start(0.0, manager, object, 2). v0 is not meaningful.
void Game_StartCgOrSetBitsOfSlot(gptr<void> self, uint64_t idx, int64_t flag)
{
    if (idx >= 8u)
        return;
    const uint32_t off = static_cast<uint32_t>(idx) * 16u + 0x40u;
    if (field<int32_t>(self, off + 0x10) < 0)
        return;
    const uint32_t w = field<uint32_t>(self, off + 0xC) & 0xFFFFFFFEu;
    const uint32_t withBit = w | 2u;
    field<uint32_t>(self, off + 0xC) = w;
    if (flag == 0)
    {
        field<uint32_t>(self, off + 0xC) = withBit;
        Cg_SetBits(word(self, 0x48), word(self, off + 0x18), 0u);
    }
    else
    {
        Cg_Start(0.0f, word(self, 0x48), word(self, off + 0x18), 2);
    }
}

// orig zettai 0x001d1ec0, mugen-1 0x001e9f80, mugen-2 0x001d3960, eigou-1 0x001f3f38, eigou-2 0x001eab60; cluster C03315
// When bit 1 of the word at +0 (Game_GetBit1OfWord0) differs from on != 0 (whole 64-bit register): on == 0 clears the bit; on
// sets it and then, for fast != 0 (whole register), stores the float 0x3dcccccc at +0x98 (+0xa4), else resets that float to 0.0
// when it is negative or above 0x3dcccccc.
void Game_SetBit1OfWord0AndTimer(gptr<void> self, int64_t on, int64_t fast)
{
    const uint32_t cur = Game_GetBit1OfWord0(self);
    setBitAndTimer(self, cur, on, fast, 2u, 0x3DCCCCCCu, bitsToFloat(0x3DCCCCCCu));
}

// orig mugen-1 0x001ea048, eigou-1 0x001f4000, eigou-2 0x001eac28; cluster C03317
// As Game_SetBit1OfWord0AndTimer for bit 4 (Game_GetBit4OfWord0, mask 0x10) and the float 0x3d088888.
void Game_SetBit4OfWord0AndTimer(gptr<void> self, int64_t on, int64_t fast)
{
    const uint32_t cur = Game_GetBit4OfWord0(self);
    setBitAndTimer(self, cur, on, fast, 0x10u, 0x3D088888u, bitsToFloat(0x3D088888u));
}
GA2_END_DISC_NS
