// The common library's random number generator and a table lookup by angle (N5, group B). Names are descriptive; the
// generator is an additive lagged generator over 521 words (lags 32 and 489, xor) with an index word.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
}

// orig zettai 0x00107758, mugen-1 0x001077b8, mugen-2 0x001077e0, eigou-1 0x001077b8, eigou-2 0x001077b8; cluster 144
// Steps the index word; once it passes the end of the 521 word state (0x209) the state is mixed (words 0..31 get the
// words 489..520 xored in, then every word from 32 on gets the word 32 places before it xored in, in ascending order)
// and the index restarts at 0. Returns the state word at the index.
uint32_t Common_RandomNextWord()
{
    const int32_t index = at<int32_t>(kData_RandomIndex) + 1;
    at<int32_t>(kData_RandomIndex) = index;
    if (!(index < 0x209))
    {
        uint32_t p = kData_RandomState;
        for (int32_t n = 0x1f; n >= 0;)
        {
            uint32_t v = at<uint32_t>(p);
            --n;
            v ^= at<uint32_t>(p + 0x7a4u);
            at<uint32_t>(p) = v;
            p += 4u;
        }
        p = kData_RandomState + 0x80u;
        for (int32_t n = 0x1e8; n >= 0;)
        {
            uint32_t v = at<uint32_t>(p);
            --n;
            v ^= at<uint32_t>(p - 0x80u);
            at<uint32_t>(p) = v;
            p += 4u;
        }
        at<int32_t>(kData_RandomIndex) = 0;
    }
    return at<uint32_t>(kData_RandomState + static_cast<uint32_t>(at<int32_t>(kData_RandomIndex)) * 4u);
}

// orig zettai 0x001077f8, mugen-1 0x00107858, mugen-2 0x00107880, eigou-1 0x00107858, eigou-2 0x00107858; cluster 145
// The next random word shifted right by one (a non-negative 31 bit value).
uint32_t Common_RandomNext31()
{
    const uint32_t v = Common_RandomNextWord();
    return v >> 1;
}

// orig zettai 0x00104448, mugen-1 0x001044a8, mugen-2 0x001044d0, eigou-1 0x001044a8, eigou-2 0x001044a8; cluster 68
// The float of a 1024 entry table (at kData_Table1024Anchor + 0x10, see db/n5/b.data.tsv: the address is in no data
// object of the database) for an angle in radians: the angle
// times 0x4322f983 (1024 / 2 pi as a float) converted with truncation, taken modulo 1024.
float Common_LookupTable1024(float angle)
{
    const float scaled = angle * ::ga2::floatFromBits(0x4322f983u);
    const int32_t i = ::ga2::cvtWS(scaled);
    const uint32_t idx = static_cast<uint32_t>(i) & 0x3ffu;
    return at<float>(kData_Table1024Anchor + 0x10u + (idx << 2));
}
GA2_END_DISC_NS
