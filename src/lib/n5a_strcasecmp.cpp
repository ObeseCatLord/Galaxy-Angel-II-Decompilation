// strcasecmp of the program's C library (N5, group a): newlib's strcasecmp with the ctype table lookup (class bit 0 = upper
// case letter, folded by adding 0x20). The table is the newlib `_ctype_ + 1` array: entry for character c at +c.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // Address of the ctype table's entry for character 0 (_ctype_ + 1; read as 0x4e51e9 on zettai by lui/lbu). The
    // data object is not in db/data-zettai.tsv, so the per-disc addresses are those of the listing of each disc
    // (the `lui`/`lbu` immediates of the recompiled strcasecmp: 0x4e51e9, 0x502db9, 0x4e6e89, 0x511629, 0x504249).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCtype = 0x004e51e9u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCtype = 0x00502db9u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCtype = 0x004e6e89u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCtype = 0x00511629u;
#else // EIGOU_2
    constexpr uint32_t kCtype = 0x00504249u;
#endif

    // the character with its upper-case class bit folded (the first compares use the signed byte, as lb does)
    int32_t foldSigned(int32_t c)
    {
        const uint32_t cls = ::ga2::load<uint8_t>(kCtype + static_cast<uint32_t>(c));
        return (cls & 1u) ? c + 0x20 : c;
    }
}

// orig zettai 0x002689d8, mugen-1 0x002845e0, mugen-2 0x0026a488, eigou-1 0x00291360, eigou-2 0x00285650; cluster 5668
// strcasecmp (SDK symbol database match): compares the strings case-insensitively byte by byte (signed bytes while they
// are equal), then returns the difference of the two folded unsigned bytes at the first difference (or the end of a).
int32_t Libc_strcasecmp(gptr<const char> a, gptr<const char> b)
{
    uint32_t t0 = a.addr;
    uint32_t t1 = b.addr;
    int32_t c = ::ga2::load<int8_t>(t0);
    if (c != 0)
    {
        int32_t d = ::ga2::load<int8_t>(t1);
        if (foldSigned(c) == foldSigned(d))
        {
            for (;;)
            {
                t0 = t0 + 1;
                t1 = t1 + 1;
                c = ::ga2::load<int8_t>(t0);
                if (c == 0)
                    break;
                d = ::ga2::load<int8_t>(t1);
                if (foldSigned(c) != foldSigned(d))
                    break;
            }
        }
    }
    int32_t x = ::ga2::load<uint8_t>(t0);
    int32_t y = ::ga2::load<uint8_t>(t1);
    if ((::ga2::load<uint8_t>(kCtype + static_cast<uint32_t>(x)) & 1u) != 0)
        x = x + 0x20;
    if ((::ga2::load<uint8_t>(kCtype + static_cast<uint32_t>(y)) & 1u) != 0)
        y = y + 0x20;
    return x - y;
}
GA2_END_DISC_NS
