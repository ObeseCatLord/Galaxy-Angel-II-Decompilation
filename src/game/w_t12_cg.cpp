// Functions of the game proper that call the Cg object functions (wave t12): the three-record summary of C07199, the effect
// timer step of C03288 and the slot readiness test of C03557. Names are descriptive (the objects' classes are not decompiled).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t4.h"
#include "ga2/data_addr_wave_t12.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // ldl/ldr and sdl/sdr pairs: an unaligned 8-byte load and store.
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v)
    {
        std::memcpy(&at<uint8_t>(addr), &v, 8);
    }
}

// orig zettai 0x001d7830, mugen-2 0x001d92d8; cluster C07199
// Summarises the three object records the pointers at +0x50 (8 bytes apart) name into three 6 byte entries at out: a null
// pointer gives (halfword -1, halfword 0, byte 0, byte 0); otherwise the halfwords are the low 16 bits of the record's words
// at +8 and +0xc, byte 4 is Cg_GetWord0C(record +4, record +0x18) - 0x4b0 and byte 5 is 1 when Game_GetBit1OfWord0 of the
// pointer at record +0x10 is not zero (else 0).
void Game_FillThreeRecordSummaries(gptr<void> self, gptr<void> out)
{
    uint32_t p = self.addr + 0x50u;
    uint32_t o = out.addr;
    int32_t n = 2;
    do
    {
        const uint32_t rec = field<uint32_t>(gptr<void>(p), 0);
        p += 8u;
        if (rec == 0u)
        {
            field<uint16_t>(gptr<void>(o), 0) = 0xffffu;
            field<uint16_t>(gptr<void>(o), 2) = 0;
            field<uint8_t>(gptr<void>(o), 4) = 0;
            field<uint8_t>(gptr<void>(o), 5) = 0;
        }
        else
        {
            const uint32_t w8 = field<uint32_t>(gptr<void>(rec), 8);
            const uint32_t wc = field<uint32_t>(gptr<void>(rec), 0xc);
            const uint32_t mgr = field<uint32_t>(gptr<void>(rec), 4);
            field<uint16_t>(gptr<void>(o), 0) = static_cast<uint16_t>(w8);
            field<uint16_t>(gptr<void>(o), 2) = static_cast<uint16_t>(wc);
            const uint32_t id = Cg_GetWord0C(gptr<void>(mgr), gptr<void>(field<uint32_t>(gptr<void>(rec), 0x18)));
            field<uint8_t>(gptr<void>(o), 5) = 0;
            field<uint8_t>(gptr<void>(o), 4) = static_cast<uint8_t>(id - 0x4b0u);
            if (Game_GetBit1OfWord0(gptr<void>(field<uint32_t>(gptr<void>(rec), 0x10))) != 0u)
                field<uint8_t>(gptr<void>(o), 5) = static_cast<uint8_t>(field<uint8_t>(gptr<void>(o), 5) | 1u);
        }
        n = n - 1;
        o += 6u;
    } while (n >= 0);
}

// orig zettai 0x001cf7a8, mugen-1 0x001e72b0, mugen-2 0x001d1248, eigou-1 0x001f1200, eigou-2 0x001e7e90; cluster C03288
// Timer step (dt is f12). dt <= 0: hides the Cg object the selector at +0xe0 names (the pointers at +0x50, the manager is the
// word at +0x48; a negative selector hides nothing), zeroes the floats at +0x164, +0x100 and +0xfc, the word at +0x1a8, sets
// the float at +0x1a4 to -1.0 and the selector to -1. dt > 0 and the word at +0x1a8 not zero: copies 32 bytes +0xe0 -> +0x104
// and the word +0x100 -> +0x124, loads the 36 byte entry (index at +0x1ac) of the table kData_EffectTable36_2e46a8 into +0x128
// (32 bytes) and +0x148 (a word, then overwritten with 0.0 as is +0x144), copies 28 bytes of +0x14c to +0x168, then copies 28
// bytes to +0x184 from +0x14c when the float at +0x18 of the 28 byte entry of kData_EffectTable28_2e48c8 is 0.0, else from that
// entry, and stores 0.0 at +0x19c, dt at +0x1a0 and zeroes the words at +0x1a8 and +0x1a4. Offsets from +0xe0 on are 0x18
// higher on eigou-1.
void Game_StepEffectTimer(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t S = 0x18u;
#else
    constexpr uint32_t S = 0u;
#endif
    const float zero = 0.0f;
    const uint32_t s = self.addr;
    if (dt <= zero)
    {
        const int32_t sel = field<int32_t>(self, 0xe0u + S);
        if (!(sel < 0))
        {
            const uint32_t mgr = field<uint32_t>(self, 0x48);
            const uint32_t obj = field<uint32_t>(gptr<void>(s + (static_cast<uint32_t>(sel) << 2)), 0x50);
            Cg_SetVisible(gptr<void>(mgr), gptr<void>(obj), 0);
        }
        field<float>(self, 0x164u + S) = zero;
        field<uint32_t>(self, 0x1a8u + S) = 0u;
        field<float>(self, 0x100u + S) = zero;
        field<float>(self, 0xfcu + S) = zero;
        field<uint32_t>(self, 0x1a4u + S) = 0xbf800000u; // -1.0f
        field<int32_t>(self, 0xe0u + S) = -1;
        return;
    }
    if (field<uint32_t>(self, 0x1a8u + S) == 0u)
        return;
    {
        const uint64_t q0 = load64(s + 0xe0u + S);
        const uint64_t q1 = load64(s + 0xe8u + S);
        const uint64_t q2 = load64(s + 0xf0u + S);
        const uint64_t q3 = load64(s + 0xf8u + S);
        store64(s + 0x104u + S, q0);
        store64(s + 0x10cu + S, q1);
        store64(s + 0x114u + S, q2);
        store64(s + 0x11cu + S, q3);
    }
    field<uint32_t>(self, 0x124u + S) = field<uint32_t>(self, 0x100u + S);
    const uint32_t a1 = s + 0x14cu + S;
    const uint32_t idx = field<uint32_t>(self, 0x1acu + S);
    const uint32_t e36 = kData_EffectTable36_2e46a8 + ((idx << 3) + idx) * 4u;
    {
        const uint64_t q0 = load64(e36);
        const uint64_t q1 = load64(e36 + 8u);
        const uint64_t q2 = load64(e36 + 0x10u);
        const uint64_t q3 = load64(e36 + 0x18u);
        store64(s + 0x128u + S, q0);
        store64(s + 0x130u + S, q1);
        store64(s + 0x138u + S, q2);
        store64(s + 0x140u + S, q3);
    }
    field<uint32_t>(self, 0x148u + S) = at<uint32_t>(e36 + 0x20u);
    field<float>(self, 0x144u + S) = zero;
    field<float>(self, 0x148u + S) = zero;
    {
        const uint64_t q0 = load64(a1);
        const uint64_t q1 = load64(a1 + 8u);
        const uint64_t q2 = load64(a1 + 0x10u);
        const uint32_t w = at<uint32_t>(a1 + 0x18u);
        store64(s + 0x168u + S, q0);
        store64(s + 0x170u + S, q1);
        store64(s + 0x178u + S, q2);
        field<uint32_t>(self, 0x180u + S) = w;
    }
    const uint32_t idx2 = field<uint32_t>(self, 0x1acu + S);
    const uint32_t e28 = kData_EffectTable28_2e48c8 + ((idx2 << 3) - idx2) * 4u;
    const uint32_t src = (at<float>(e28 + 0x18u) == zero) ? a1 : e28;
    {
        const uint64_t q0 = load64(src);
        const uint64_t q1 = load64(src + 8u);
        const uint64_t q2 = load64(src + 0x10u);
        const uint32_t w = at<uint32_t>(src + 0x18u);
        store64(s + 0x184u + S, q0);
        store64(s + 0x18cu + S, q1);
        store64(s + 0x194u + S, q2);
        field<uint32_t>(self, 0x19cu + S) = w;
    }
    field<float>(self, 0x19cu + S) = zero;
    field<float>(self, 0x1a0u + S) = dt;
    field<uint32_t>(self, 0x1a8u + S) = 0u;
    field<uint32_t>(self, 0x1a4u + S) = 0u;
}

// orig zettai 0x001dd040, mugen-1 0x001f56c8, mugen-2 0x001deae8, eigou-1 0x001ffb18, eigou-2 0x001f62a8; cluster C03557
// Readiness of slot n (0..3; a larger n gives 1) of the 0xa0 byte entries at +0x50: 0 unless Game_LastEntryHighByteIs80 or
// Game_IsWord1C08Zero holds for the word at the entry's +0; 1 when the entry's word +0xc is zero or the word at +0x14 is
// zero (+0x60 + n * 0xa0 + 4); otherwise 0 when Common_IsSlotFlagSet(*kData_AdvTextSlotFlags_2b68e0, word +0xc) holds, else
// 1 when the float at +0x60 + n * 0xa0 is at least 1.0 and 0 if it is below.
uint32_t Game_IsSlotReady(gptr<void> self, int64_t n)
{
    const uint32_t k = static_cast<uint32_t>(n);
    const uint32_t scaled = ((k << 2) + k) << 5; // n * 0xa0
    if (!(static_cast<uint64_t>(n) < 4u))
        return 1u;
    const uint32_t entry = self.addr + scaled + 0x50u;
    const uint32_t first = field<uint32_t>(gptr<void>(entry), 0);
    if (Game_LastEntryHighByteIs80(gptr<void>(first)) == 0u)
    {
        if (Game_IsWord1C08Zero(gptr<void>(first)) == 0u)
            return 0u;
    }
    const int32_t id = field<int32_t>(gptr<void>(entry), 0xc);
    if (id == 0)
        return 1u;
    const uint32_t other = self.addr + scaled + 0x60u;
    if (field<uint32_t>(gptr<void>(other), 4) == 0u)
        return 1u;
    if (Common_IsSlotFlagSet(gptr<void>(at<uint32_t>(kData_AdvTextSlotFlags_2b68e0)), id) != 0u)
        return 0u;
    return (1.0f <= field<float>(gptr<void>(other), 0)) ? 1u : 0u;
}
GA2_END_DISC_NS
