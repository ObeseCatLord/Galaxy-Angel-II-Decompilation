// Small searches of the game proper (wave t53): the nearest record of a range to a point, and the rounded mean of a word
// over the entries whose ids 1..6 are found in the global entry table. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t53.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::floatFromBits;

// orig zettai 0x001f3300, mugen-1 0x0020c728, mugen-2 0x001f4db8, eigou-1 0x00218d50, eigou-2 0x0020d488; cluster C03905
// self+0x1614 is a table of 0x60 byte records (x at +0x10, z at +0x18). For list u (a1 < 4) the words self+0x1620+8u and
// +0x1624+8u are the first and last record index; the record whose squared distance to (x, z) is <= the running minimum
// (starting at r * r) is the winner (later records win ties). Returns its index, -1 when u >= 4 (unsigned, 64 bit), when the
// range is empty or when no record lies within r.
int32_t Game_FindNearestRecordInRange_C03905(float x, float z, float r, gptr<void> self, uint64_t u)
{
    if (!(u < 4))
        return -1;
    const gptr<void> list(self.addr + (static_cast<uint32_t>(u) << 3));
    const int32_t last = field<int32_t>(list, 0x1624);
    int32_t i = field<int32_t>(list, 0x1620);
    int32_t best = -1;
    if (last < i)
        return best;
    float bestDist = r * r;
    uint32_t rec = static_cast<uint32_t>(i) * 0x60u + field<uint32_t>(self, 0x1614);
    do
    {
        float dx = field<float>(gptr<void>(rec), 0x10) - x;
        float dz = field<float>(gptr<void>(rec), 0x18) - z;
        dx = dx * dx;
        dz = dz * dz;
        const float d = dx + dz;
        rec += 0x60;
        if (d <= bestDist)
        {
            bestDist = d;
            best = i;
        }
        ++i;
    } while (!(last < i));
    return best;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00171d68; cluster C01677
// The game holder global (kData_GameHolder_t53) points at a table of 100 entry pointers at +0x178. For each id 1..6 the first non-null entry
// whose word +0x170 equals the id is found; its word +0x758 (0 when negative) is added to a sum and counted. Returns the
// rounded mean: sum / count (signed 32-bit division) converted to float and rounded half away from zero (+-0.5, cvt.w.s
// truncation); 0 when nothing was found.
int32_t Game_MeanOfFoundEntryWords_C01677()
{
    const uint32_t table = at<uint32_t>(kData_GameHolder_t53);
    int32_t count = 0;
    int32_t sum = 0;
    for (int32_t id = 1; id < 7; ++id)
    {
        uint32_t entry = 0;
        for (int32_t k = 0; k < 100; ++k)
        {
            const uint32_t e = at<uint32_t>(table + 0x178u + static_cast<uint32_t>(k) * 4u);
            if (e != 0 && field<int32_t>(gptr<void>(e), 0x170) == id)
            {
                entry = e;
                break;
            }
        }
        if (entry != 0)
        {
            int32_t v = field<int32_t>(gptr<void>(entry), 0x758);
            ++count;
            if (v < 0)
                v = 0;
            sum = static_cast<int32_t>(static_cast<uint32_t>(sum) + static_cast<uint32_t>(v));
        }
    }
    if (count == 0)
        return 0;
    const float mean = static_cast<float>(sum / count);
    if (0.0f <= mean)
        return ::ga2::cvtWS(mean + floatFromBits(0x3F000000u));
    return ::ga2::cvtWS(mean - floatFromBits(0x3F000000u));
}
#endif
GA2_END_DISC_NS
