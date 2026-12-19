// t124, game (c): C03643 and C03644, two per-frame steps of the CG time of an advance-mode object that both create the history
// manager (AdvMode::CAdvHistoryMgr, a 0x14 byte object behind a global pointer) on first use.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t124.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    gptr<void> word(gptr<void> self, uint32_t off) { return gptr<void>(field<uint32_t>(self, off)); }
    float fl(gptr<void> self, uint32_t off) { return field<float>(self, off); }
    void putFloat(gptr<void> self, uint32_t off, float v) { field<float>(self, off) = v; }
    float fbits(uint32_t bits) { return ::ga2::floatFromBits(bits); }

    // The history manager: the pointer word, created on first use (C00059(0x14) and its constructor C04016, the word stored last).
    gptr<void> historyManager()
    {
        const gptr<void> slot(kData_Ptr_HistoryMgr_t124);
        gptr<void> manager = word(slot, 0);
        if (manager.addr == 0u)
        {
            const gptr<void> fresh = C00059(0x14u);
            manager = fresh;
            AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(fresh);
            field<uint32_t>(slot, 0) = fresh.addr;
        }
        return manager;
    }

    // 22 * x with the 32 bit wrap of the shift / add sequence of the listing: ((x << 1) + x) << 2, minus x, << 1.
    uint32_t times22(uint32_t x)
    {
        uint32_t v = x << 1;
        v += x;
        v <<= 2;
        v -= x;
        return v << 1;
    }

    // The tail both functions end with (the inlined body of C03654): t = Cg_GetEndTime(manager +0x50, object +0x5c); n = word +0xa8,
    // k = word +0xa4. v = (n - k) / n * t (0 when n is 0), kept at most t - 1/60 (0x3c888888) while k is not 0 and at least 1/60
    // while k != n. flag (all 64 bits) != 0: stores v to +0xdc, +0xd8 and +0xd4 and 0.25 to +0xe0, then Cg_SetTime(v) of the object
    // (a tail jump: v0 is its result, not meaningful here). flag == 0: +0xd8 = v, +0xdc = the old +0xd4, +0xe0 = 0.
    void finishCgTime(gptr<void> self, int64_t flag)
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
        const float limit = fbits(0x3C888888u);
        float low = end - limit; // f0
        if (low < v)
        {
            if (field<int32_t>(self, 0xA4) != 0)
                v = low;
        }
        low = fbits(0x3C888888u);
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
            (void)Cg_SetTime(v, word(self, 0x50), word(self, 0x5C));
            return;
        }
        const uint32_t old = field<uint32_t>(self, 0xD4);
        field<uint32_t>(self, 0xD8) = ::ga2::bitsOfFloat(v);
        field<uint32_t>(self, 0xDC) = old;
        field<uint32_t>(self, 0xE0) = 0u;
    }
}

// orig zettai 0x001e2460, mugen-1 0x001faa28, mugen-2 0x001e3f08, eigou-1 0x00205260, eigou-2 0x001fb608; cluster C03643
// descriptive name (gap range, owner game; the history manager is AdvMode::CAdvHistoryMgr by the vtable its constructor stores).
// With the manager m (created on first use) and k = word +0xa4: s = Game_SumListSpanValues_C03998(m, k - 1) + k, w = 22 * s as a
// float (f12), e = the halfword result of C04015(Game_C04024(m, k)), t = the float at +0xc8. When w < t: flag (a1, all 64 bits)
// zero stores +0xd0 = t, +0xcc = w, +0xe4 = 0; else +0xcc = +0xc8 = +0xd0 = w. Otherwise, when t + 440.0 < w + 22 * e as a float:
// flag zero stores +0xd0 = t, +0xe4 = 0 and +0xcc = w - (float)(0x1b8 - 22 * e); else +0xd0 = +0xcc = +0xc8 = that value; (nothing is
// stored when it is not). Then ShortC1_C03655(self, e, flag, w) and the common tail (finishCgTime, the body of C03654).
// v0 is not meaningful (the Cg_SetTime result on the flag path).
void Game_StepHistoryCgTime_C03643(gptr<void> self, int64_t flag)
{
    const gptr<void> manager = historyManager();
    const int32_t k = field<int32_t>(self, 0xA4); // s1
    const int32_t sum = Game_SumListSpanValues_C03998(manager, static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(k) - 1u)));
    const gptr<void> entry = Game_C04024(manager, static_cast<int64_t>(k));
    const int32_t e = static_cast<int32_t>(C04015(entry)); // a1 (the halfword result, sign extended)
    const int32_t again = field<int32_t>(self, 0xA4);
    const float t = fl(self, 0xC8); // f2
    const int32_t s = static_cast<int32_t>(static_cast<uint32_t>(sum) + static_cast<uint32_t>(again));
    const float w = static_cast<float>(static_cast<int32_t>(times22(static_cast<uint32_t>(s)))); // f12
    if (w < t)
    {
        if (flag == 0)
        {
            putFloat(self, 0xD0, t);
            putFloat(self, 0xCC, w);
            field<uint32_t>(self, 0xE4) = 0u;
        }
        else
        {
            putFloat(self, 0xCC, w);
            putFloat(self, 0xC8, w);
            putFloat(self, 0xD0, w);
        }
    }
    else
    {
        const float limit = t + fbits(0x43DC0000u); // f1
        const uint32_t v1 = times22(static_cast<uint32_t>(e));
        const float total = w + static_cast<float>(static_cast<int32_t>(v1)); // f0
        if (limit < total)
        {
            const uint32_t v0 = 0x1B8u - v1;
            const float adjusted = w - static_cast<float>(static_cast<int32_t>(v0));
            if (flag == 0)
            {
                putFloat(self, 0xD0, t);
                field<uint32_t>(self, 0xE4) = 0u;
                putFloat(self, 0xCC, adjusted);
            }
            else
            {
                putFloat(self, 0xD0, adjusted);
                putFloat(self, 0xCC, adjusted);
                putFloat(self, 0xC8, adjusted);
            }
        }
    }
    // the original passes the whole register as the selector; the callee native takes a u32, so the 64 bit test is made here
    ShortC1_C03655(self, static_cast<uint32_t>(e), flag != 0 ? 1u : 0u, w);
    finishCgTime(self, flag);
}

// orig zettai 0x001e26c8, mugen-1 0x001fac90, mugen-2 0x001e4170, eigou-1 0x002054c8, eigou-2 0x001fb870; cluster C03644
// descriptive name (gap range, owner game): the sibling of C03643 on the word +0xa8. With the manager m and n = word +0xa8:
// f20 = 22 * (Game_SumListSpanValues_C03998(m, n - 1) + n) as a float, e = the halfword result of C04015(Game_C04024(m, n)), then
// +0xcc = f20 (when Game_GetBit0OfWord48_C03658(self) is zero and the word +0xec is 10 (12 on eigou-1)), else f20 - 352.0 (plus
// (float)(22 * e - 88) when e >= 5 and C03658 is nonzero). With the flag (a1, all 64 bits) nonzero +0xd0 = +0xc8 = +0xcc, with it
// zero +0xe4 = 0 and +0xd0 = the old +0xc8. Then d = f20 - +0xcc and u = (float)(22 * e) + 10.0: +0xb0 = d, +0xbc = u; flag nonzero:
// +0xb4 = +0xac = d, +0xc0 = +0xb8 = u; zero: +0xb4 = the old +0xac, +0xc0 = the old +0xb8. Then the common tail (finishCgTime).
// v0 is not meaningful (the Cg_SetTime result on the flag path).
void Game_StepHistoryCgTime_C03644(gptr<void> self, int64_t flag)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWord = 0xCu;
#else
    constexpr uint32_t kWord = 0xAu;
#endif
    const gptr<void> manager = historyManager();
    const int32_t n = field<int32_t>(self, 0xA8); // s0, then s0 = e
    const int32_t sum = Game_SumListSpanValues_C03998(manager, static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(n) - 1u)));
    const int32_t again = field<int32_t>(self, 0xA8);
    const uint32_t total = static_cast<uint32_t>(sum) + static_cast<uint32_t>(again);
    const float f20 = static_cast<float>(static_cast<int32_t>(times22(total)));
    const gptr<void> entry = Game_C04024(manager, static_cast<int64_t>(n));
    const int32_t e = static_cast<int32_t>(C04015(entry)); // s0
    const uint32_t bit = Game_GetBit0OfWord48_C03658(self);
    float cc;
    const float base = f20 - fbits(0x43B00000u); // 352.0
    if (bit != 0u)
    {
        if (e < 5)
            cc = base;
        else
            cc = base + static_cast<float>(static_cast<int32_t>(times22(static_cast<uint32_t>(e)) - 0x58u));
    }
    else
    {
        if (field<uint32_t>(self, 0xEC) == kWord)
            cc = f20;
        else
            cc = base;
    }
    putFloat(self, 0xCC, cc);
    float f0;
    if (flag != 0)
    {
        f0 = fl(self, 0xCC);
        putFloat(self, 0xD0, f0);
        putFloat(self, 0xC8, f0);
    }
    else
    {
        f0 = fl(self, 0xC8);
        field<uint32_t>(self, 0xE4) = 0u;
        putFloat(self, 0xD0, f0);
        f0 = fl(self, 0xCC);
    }
    const float d = f20 - f0; // f2
    const float u = static_cast<float>(static_cast<int32_t>(times22(static_cast<uint32_t>(e)))) + fbits(0x41200000u);
    putFloat(self, 0xB0, d);
    putFloat(self, 0xBC, u);
    if (flag != 0)
    {
        putFloat(self, 0xB4, d);
        putFloat(self, 0xC0, u);
        putFloat(self, 0xAC, d);
        putFloat(self, 0xB8, u);
    }
    else
    {
        const float oldAc = fl(self, 0xAC);
        const float oldB8 = fl(self, 0xB8);
        putFloat(self, 0xB4, oldAc);
        putFloat(self, 0xC0, oldB8);
    }
    finishCgTime(self, flag);
}

GA2_END_DISC_NS
