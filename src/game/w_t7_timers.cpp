// Game_StepTwoTimersAndCounter (wave t7, cluster C03307): the per-frame step of two timers and a random counter of an animated object.
// The object keeps a flag word at +0, two float timers and a counter (+0x98, +0x9c, +0xa0 with the halfword limit at +0x36 on
// zettai and mugen-2; +0xa4, +0xa8, +0xac and +0x42 on mugen-1, eigou-1 and eigou-2, whose code also differs in the flag tests
// and the first timer's limit). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::floatFromBits;

    // The counter update shared by both forms: counter = (counter + rnd % h + 1) % (h + 1), signed 32-bit divisions (the
    // original stores the sum first). h is the halfword limit re-read after the random call; a zero h would trap (`break 0, 7`),
    // which the original's earlier test (h >= 2) rules out.
    void advanceCounter(gptr<void> self, uint32_t offCounter, uint32_t offHalf, uint32_t rndBits)
    {
        const int32_t rnd = static_cast<int32_t>(rndBits);
        const int32_t h = field<int16_t>(self, offHalf);
        const int32_t rem = rnd % h;
        const uint32_t sum = field<uint32_t>(self, offCounter) + static_cast<uint32_t>(rem) + 1u;
        const int32_t h1 = h + 1;
        field<uint32_t>(self, offCounter) = sum;
        field<uint32_t>(self, offCounter) = static_cast<uint32_t>(static_cast<int32_t>(sum) % h1);
    }

    // -3.0 - (float)(int)rnd * 2^-31, the random restart value of the first timer.
    float restartValue(uint32_t rndBits)
    {
        const float scale = floatFromBits(0x30000000u);
        float f1 = static_cast<float>(static_cast<int32_t>(rndBits));
        const float m3 = floatFromBits(0xC0400000u);
        f1 = f1 * scale;
        return m3 - f1;
    }
}

// orig zettai 0x001d1740, mugen-1 0x001e9298, mugen-2 0x001d31e0, eigou-1 0x001f3250, eigou-2 0x001e9e78; cluster C03307
// Step of dt (f12). zettai and mugen-2: with bit 1 of the flag word the first timer (+0x98) grows by dt and is limited to 0.1
// (0x3dcccccc); without it, it grows by dt and, when it exceeds 2.0, restarts at a random negative value. When bit 0 of the flags
// is clear the counter (+0xa0) is cleared. With bit 0 set and the halfword at +0x36 at least 2 the second timer (+0x9c) grows by
// dt, and when it reaches 0x3deeeeee it is cleared and the counter advances by a random step modulo the halfword + 1.
// The other discs: the limit of the first timer (+0xa4) is 0.1 with bit 1 set, 0x3d088888 with bit 4 (Game_GetBit4OfWord0)
// set, and else it restarts at 2.0 as above; the counter (+0xac) is cleared unless the flags have bit 0 or 3 set; bit 3 stops
// the step; the second timer (+0xa8) and the halfword at +0x42 work as above.
void Game_StepTwoTimersAndCounter(gptr<void> self, float dt)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t bit1 = Game_GetBit1OfWord0(self);
    float f0 = field<float>(self, 0x98);
    if (bit1 != 0)
    {
        const float f1 = floatFromBits(0x3DCCCCCCu);
        f0 = f0 + dt;
        field<float>(self, 0x98) = f0;
        if (f1 <= f0)
            field<float>(self, 0x98) = f1;
    }
    else
    {
        const float f1 = floatFromBits(0x40000000u);
        f0 = f0 + dt;
        field<float>(self, 0x98) = f0;
        if (f1 < f0)
        {
            const uint32_t rnd = Axl_NextRandomFromGlobalState();
            field<float>(self, 0x98) = restartValue(rnd);
        }
    }
    const uint32_t v1 = field<uint32_t>(self, 0);
    if (((v1 ^ 1u) & 1u) != 0)
        field<uint32_t>(self, 0xA0) = 0;
    if (field<int16_t>(self, 0x36) < 2)
        return;
    if ((v1 & 1u) == 0)
        return;
    float g0 = field<float>(self, 0x9C);
    const float g1 = floatFromBits(0x3DEEEEEEu);
    g0 = g0 + dt;
    field<float>(self, 0x9C) = g0;
    if (!(g1 <= g0))
        return;
    field<uint32_t>(self, 0x9C) = 0;
    const uint32_t rnd = Axl_NextRandomFromGlobalState();
    advanceCounter(self, 0xA0, 0x36, rnd);
#else
    float f1;
    float f0;
    bool joined = false;
    if (Game_GetBit1OfWord0(self) != 0)
    {
        f1 = floatFromBits(0x3DCCCCCCu);
        f0 = field<float>(self, 0xA4);
        joined = true;
    }
    else
    {
        const uint32_t bit4 = Game_GetBit4OfWord0(self);
        f0 = field<float>(self, 0xA4);
        f1 = floatFromBits(0x3D088888u);
        if (bit4 != 0)
            joined = true;
    }
    if (joined)
    {
        f0 = f0 + dt;
        field<float>(self, 0xA4) = f0;
        if (!(f1 < f0))
            f1 = f0;
        field<float>(self, 0xA4) = f1;
    }
    else
    {
        f1 = floatFromBits(0x40000000u);
        f0 = f0 + dt;
        field<float>(self, 0xA4) = f0;
        if (f1 < f0)
        {
            const uint32_t rnd = Axl_NextRandomFromGlobalState();
            field<float>(self, 0xA4) = restartValue(rnd);
        }
    }
    if ((field<uint32_t>(self, 0) & 9u) == 0)
        field<uint32_t>(self, 0xAC) = 0;
    const uint32_t v1 = field<uint32_t>(self, 0);
    if ((v1 & 8u) != 0)
        return;
    if (field<int16_t>(self, 0x42) < 2)
        return;
    if ((v1 & 1u) == 0)
        return;
    float g0 = field<float>(self, 0xA8);
    const float g1 = floatFromBits(0x3DEEEEEEu);
    g0 = g0 + dt;
    field<float>(self, 0xA8) = g0;
    if (!(g1 <= g0))
        return;
    field<uint32_t>(self, 0xA8) = 0;
    const uint32_t rnd = Axl_NextRandomFromGlobalState();
    advanceCounter(self, 0xAC, 0x42, rnd);
#endif
}
GA2_END_DISC_NS
