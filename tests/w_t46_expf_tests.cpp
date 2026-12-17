// Art-free test of Libc_ieee754_expf (C05490; mugen-1, eigou-1 and eigou-2 only). The expected bit patterns were produced by an
// independent model of the instruction listing (float32 steps in the listing's order, written separately from the native; see
// the table of the cases below: both thresholds of every branch, +-infinity, NaN bit patterns, the k = 0 / +-1 / large-k
// ranges, k below -125 and random inputs over the whole range). Each result is also compared with the double precision exp:
// the polynomial is accurate to a few units in the last place, so a gross error in either the model or the native shows.
#include "ga2gen.h"

#include "test_support.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#include "ga2/data_addr_wave_t46.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#endif

GA2_BEGIN_DISC_NS
namespace tests
{
    int runWT46ExpfTests()
    {
        const int before = ::ga2test::counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        ::ga2test::installArena();
        auto put = [](uint32_t address, uint32_t bits) { std::memcpy(::ga2test::mem(address), &bits, 4); };
        put(kData_Tbl_ExpfHalf, 0x3f000000u);
        put(kData_Tbl_ExpfHalf + 4u, 0xbf000000u);
        put(kData_Tbl_ExpfLn2Hi, 0x3f317180u);
        put(kData_Tbl_ExpfLn2Hi + 4u, 0xbf317180u);
        put(kData_Tbl_ExpfLn2Lo, 0x3717f7d1u);
        put(kData_Tbl_ExpfLn2Lo + 4u, 0xb717f7d1u);
        put(kData_Val_ExpfOverflow, 0x7f7fffffu);
        const uint32_t cases[][2] = {
            {0x42b2d4fcu, 0x7fffffecu},
            {0x42b2d4fdu, 0x7f7fffffu},
            {0x42b2d4fbu, 0x7fffff6cu},
            {0x7f800000u, 0x7f7fffffu},
            {0x7fc00000u, 0x7f7fffffu},
            {0x7f800001u, 0x7f7fffffu},
            {0x7f7fffffu, 0x7f7fffffu},
            {0xc2aeac50u, 0x007fffe6u},
            {0xc2aeac51u, 0x00000000u},
            {0xc2aeac4fu, 0x00800025u},
            {0xff800000u, 0x00000000u},
            {0xffc00000u, 0x00000000u},
            {0x80000000u, 0x3f800000u},
            {0x00000000u, 0x3f800000u},
            {0x3eb17218u, 0x3fb504f3u},
            {0x3eb17219u, 0x3fb504f4u},
            {0xbeb17218u, 0x3f3504f3u},
            {0xbeb17219u, 0x3f3504f3u},
            {0x3f851591u, 0x403504f2u},
            {0x3f851592u, 0x403504f3u},
            {0xbf851591u, 0x3eb504f4u},
            {0xbf851592u, 0x3eb504f3u},
            {0x317fffffu, 0x3f800000u},
            {0x31800000u, 0x3f800000u},
            {0xb17fffffu, 0x3f800000u},
            {0xb1800000u, 0x3f800000u},
            {0x00000001u, 0x3f800000u},
            {0x80000001u, 0x3f800000u},
            {0x007fffffu, 0x3f800000u},
            {0xc2fe0000u, 0x00000000u},
            {0xc2d00000u, 0x00000000u},
            {0x42b00000u, 0x7ef882b7u},
            {0x3f800000u, 0x402df854u},
            {0xbf800000u, 0x3ebc5ab2u},
            {0x2edbe6ffu, 0x3f800000u},
            {0xaedbe6ffu, 0x3f800000u},
            {0x3dcccccdu, 0x3f8d763eu},
            {0xbdcccccdu, 0x3f67a36du},
            {0x3e99999au, 0x3facc82cu},
            {0xbe99999au, 0x3f3da643u},
            {0x3eb1719fu, 0x3fb504c8u},
            {0xbeb1719fu, 0x3f35051eu},
            {0x3f000000u, 0x3fd3094cu},
            {0xbf000000u, 0x3f1b4598u},
            {0x3f19999au, 0x3fe93b31u},
            {0xbf19999au, 0x3f0c7eebu},
            {0x3f666666u, 0x401d6a23u},
            {0xbf666666u, 0x3ed029e6u},
            {0x3f8514e4u, 0x403503fdu},
            {0xbf8514e4u, 0x3eb505e9u},
            {0x3f99999au, 0x40547cccu},
            {0xbf99999au, 0x3e9a3620u},
            {0x40000000u, 0x40ec7326u},
            {0xc0000000u, 0x3e0a9555u},
            {0x40533333u, 0x41d8e6aeu},
            {0xc0533333u, 0x3d1712ceu},
            {0x41200000u, 0x46ac14eeu},
            {0xc1200000u, 0x383e6bceu},
            {0x41a40000u, 0x4e3eb628u},
            {0xc1a40000u, 0x30abd1d8u},
            {0x42480000u, 0x638c881fu},
            {0xc2480000u, 0x1b692bebu},
            {0x428c8000u, 0x72231150u},
            {0xc28c8000u, 0x0cc8f282u},
            {0x42a00000u, 0x792abbceu},
            {0x42b16666u, 0x7f7a37fcu},
            {0x42b170a4u, 0x7f7f4648u},
            {0xc2a00000u, 0x05bfecbau},
            {0xc2aa0000u, 0x022586e0u},
            {0xc2ad0000u, 0x0113bc74u},
            {0xc2ad3333u, 0x0105ad69u},
            {0xc2ad6666u, 0x00f1e9b9u},
            {0xc2ae0000u, 0x00b33686u},
            {0xc2ae999au, 0x0084c38au},
            {0xc2b00000u, 0x00000000u},
            {0xc2b40000u, 0x00000000u},
            {0xc2be0000u, 0x00000000u},
            {0xc2c80000u, 0x00000000u},
            {0xc2ce0000u, 0x00000000u},
            {0xc2cfcccdu, 0x00000000u},
            {0xc2cff0a4u, 0x00000000u},
            {0xc2ad47aeu, 0x01006f8au},
            {0xc2ad428fu, 0x0101ba0fu},
            {0x428d9031u, 0x728abedcu},
            {0xc2b230c2u, 0x00000000u},
            {0xc24d937eu, 0x1a675fa0u},
            {0x4180231cu, 0x4b09ef91u},
            {0x429888f4u, 0x7682c156u},
            {0xc2af35e6u, 0x00000000u},
            {0x418b87e0u, 0x4c0f43d6u},
            {0x4236bdccu, 0x607085a9u},
            {0xc0a9532bu, 0x3ba4fa15u},
            {0x4221d914u, 0x5ca5ea9au},
            {0x4283dea5u, 0x6f0b7a26u},
            {0xc0f54535u, 0x39f5f150u},
            {0x4245aab0u, 0x631cd8b2u},
            {0xc2bab418u, 0x00000000u},
            {0x4213d659u, 0x5a1fe69au},
            {0x4234ae50u, 0x600fb1d5u},
            {0xc2b657b5u, 0x00000000u},
            {0xc2a77279u, 0x03144da7u},
            {0xc1e5b1a0u, 0x2abf0a25u},
            {0xc2244271u, 0x21d826a3u},
            {0xc25db2f7u, 0x178380edu},
            {0x426abd6au, 0x69cae2b0u},
            {0xc2cd453au, 0x00000000u},
            {0xc28a182bu, 0x0da74261u},
            {0x41998674u, 0x4d4df719u},
            {0xc1399be3u, 0x3719b213u},
            {0xc0e8f4abu, 0x3a34b0a0u},
            {0x41db612du, 0x533cffa1u},
            {0xc2ba8fb8u, 0x00000000u},
            {0x421683a8u, 0x5a9c1fd8u},
            {0x41b0b5f8u, 0x4f698838u},
            {0x428b6695u, 0x71bc3b08u},
            {0x41804b40u, 0x4b0caa7fu},
            {0x42aec1d7u, 0x7e857f3bu},
            {0xc1006f51u, 0x39ab29dfu},
            {0x420c47c7u, 0x58c166afu},
            {0xc2bf5d79u, 0x00000000u},
            {0xc257bba5u, 0x18921892u},
            {0xc28d3700u, 0x0c8c8edfu},
            {0x3f9ca69eu, 0x40599ce8u},
            {0xc18bff1du, 0x32d7c95eu},
            {0xc2859451u, 0x0f47dca1u},
            {0xc16837a7u, 0x35058ec9u},
            {0xc29d123bu, 0x06cf83c7u},
            {0xc187433au, 0x3342fa3fu},
            {0x42a14e02u, 0x79a3e8e9u},
            {0xc0ac9c2eu, 0x3b94e15du},
            {0xc18a2584u, 0x3307f6d6u},
            {0xc1293439u, 0x37d63f8eu},
            {0xc260fbfcu, 0x16e75eddu},
            {0x40e91f54u, 0x44b64bd2u},
            {0xc292f3b1u, 0x0a7f659bu},
            {0xc2a9766du, 0x02588d72u},
            {0xc113792du, 0x38d04e44u},
            {0xc29c7da4u, 0x070ab1a8u},
            {0x41d659bdu, 0x52c99805u},
            {0x416dc3dbu, 0x4a2d8378u},
            {0xc161a618u, 0x35495af2u},
            {0xc2824006u, 0x10840098u},
            {0xc1d41a52u, 0x2c574687u},
            {0x3f887a8cu, 0x4039e24fu},
            {0x3ee607d9u, 0x3fc89965u},
            {0x3f3ed8d3u, 0x4006e10fu},
            {0xbf565780u, 0x3edda3b3u},
            {0x3f903166u, 0x40456e69u},
            {0xbea98583u, 0x3f37d7beu},
            {0xbe991708u, 0x3f3dd6a6u},
            {0xbe955a0du, 0x3f3f3ac7u},
            {0xbf76136fu, 0x3ec3cca4u},
            {0x3f160af3u, 0x3fe60345u},
            {0xbf0e9cf2u, 0x3f12a824u},
            {0xbc944b25u, 0x3f7b6853u},
            {0x3f845f84u, 0x40340433u},
            {0x3e91434cu, 0x3fa9fdc1u},
            {0x3f770599u, 0x4027f97au},
            {0xbf3759f5u, 0x3efa2971u},
            {0xbe3d0c11u, 0x3f54d827u},
            {0x3ed83ac5u, 0x3fc343a4u},
            {0xbed1ef2eu, 0x3f29e3c5u},
            {0x3d6048dau, 0x3f87344fu},
            {0xbf7d77bfu, 0x3ebe3a05u},
            {0x3e917537u, 0x3faa0e54u},
            {0xbde5a0eau, 0x3f64d8dcu},
            {0x3f77e738u, 0x40288dc6u},
            {0xbe7e82d3u, 0x3f47a9c2u},
            {0x3d82dcffu, 0x3f887228u},
            {0x3e99326du, 0x3faca55eu},
            {0x3eec364du, 0x3fcb0926u},
            {0xbecd0c74u, 0x3f2b84c4u},
            {0x3e7af940u, 0x3fa38cecu},
            {0xbf046643u, 0x3f18a051u},
            {0xbf937b79u, 0x3ea1c2c8u},
            {0x3f82837bu, 0x40316b8eu},
            {0x3f2bad34u, 0x3ffa4ba0u},
            {0xbecbc203u, 0x3f2bf39au},
            {0xbf952f10u, 0x3e9f9ff1u},
            {0x3d588773u, 0x3f86f2d6u},
            {0xbe06c1d6u, 0x3f606eeeu},
            {0x3e40152bu, 0x3f9a68f2u},
            {0xbeb414eau, 0x3f3416fau},
        };

        for (const auto &c : cases)
        {
            float x;
            std::memcpy(&x, &c[0], 4);
            const float got = Libc_ieee754_expf(x);
            uint32_t gotBits;
            std::memcpy(&gotBits, &got, 4);
            GA2T_CHECK(gotBits == c[1]);
            // coarse independent check against the library exp where the result is a normal number
            const double xd = x;
            if (std::isfinite(xd) && xd > -87.0 && xd < 88.5)
            {
                const double reference = std::exp(xd);
                GA2T_CHECK(std::fabs(static_cast<double>(got) - reference) <= reference * 2e-6);
            }
        }
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT46ExpfTests);
}
GA2_END_DISC_NS
