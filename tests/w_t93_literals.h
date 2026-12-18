#pragma once
// The per-disc data addresses of the t93 listings (lui + immediate of each disc's instruction listing), asserted against the
// generated header so a wrong header entry fails to compile.
#include "ga2/data_addr_wave_t93.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
#if GA2_DISC_IS(ZETTAI)
    // literals of the listings of this disc (lui + immediate)
    inline constexpr struct { uint32_t half2ce120,word2ce3e0,buf7ec200,str2e6b88,str2e6b38,str2e6b68,word2ce3f0,byte2ce3f4,word2cdc28,word2cdc1c,word2cdc20,str2e7e60,str2e7e90,str2e7eb8,word2cfdc8,word825a48,word825a4c,word825a50,buf827640,word2d1bd8; } kListing{
        0x2ce120u, 0x2ce3e0u, 0x7ec200u, 0x2e6b88u, 0x2e6b38u, 0x2e6b68u, 0x2ce3f0u, 0x2ce3f4u, 0x2cdc28u, 0x2cdc1cu, 0x2cdc20u, 0x2e7e60u, 0x2e7e90u, 0x2e7eb8u, 0x2cfdc8u, 0x825a48u, 0x825a4cu, 0x825a50u, 0x827640u, 0x2d1bd8u};
#elif GA2_DISC_IS(MUGEN_1)
    // literals of the listings of this disc (lui + immediate)
    inline constexpr struct { uint32_t half2ce120,word2ce3e0,buf7ec200,str2e6b88,str2e6b38,str2e6b68,word2ce3f0,byte2ce3f4,word2cdc28,word2cdc1c,word2cdc20,str2e7e60,str2e7e90,str2e7eb8,word2cfdc8,word825a48,word825a4c,word825a50,buf827640,word2d1bd8; } kListing{
        0x2ea720u, 0x2ea9e0u, 0x509d40u, 0x304318u, 0x3042c8u, 0x3042f8u, 0x2ea9f0u, 0x2ea9f4u, 0x2ea228u, 0x2ea21cu, 0x2ea220u, 0x3055f0u, 0x305620u, 0x305648u, 0x2ec3c8u, 0x543588u, 0x54358cu, 0x543590u, 0x545180u, 0x2ee1d8u};
#elif GA2_DISC_IS(MUGEN_2)
    // literals of the listings of this disc (lui + immediate)
    inline constexpr struct { uint32_t half2ce120,word2ce3e0,buf7ec200,str2e6b88,str2e6b38,str2e6b68,word2ce3f0,byte2ce3f4,word2cdc28,word2cdc1c,word2cdc20,str2e7e60,str2e7e90,str2e7eb8,word2cfdc8,word825a48,word825a4c,word825a50,buf827640,word2d1bd8; } kListing{
        0x2cfc20u, 0x2cfee0u, 0x7ede80u, 0x2e8828u, 0x2e87d8u, 0x2e8808u, 0x2cfef0u, 0x2cfef4u, 0x2cf728u, 0x2cf71cu, 0x2cf720u, 0x2e9b00u, 0x2e9b30u, 0x2e9b58u, 0x2d18c8u, 0x8276c8u, 0x8276ccu, 0x8276d0u, 0x8292c0u, 0x2d36d8u};
#elif GA2_DISC_IS(EIGOU_1)
    // literals of the listings of this disc (lui + immediate)
    inline constexpr struct { uint32_t half2ce120,word2ce3e0,buf7ec200,str2e6b88,str2e6b38,str2e6b68,word2ce3f0,byte2ce3f4,word2cdc28,word2cdc1c,word2cdc20,str2e7e60,str2e7e90,str2e7eb8,word2cfdc8,word825a48,word825a4c,word825a50,buf827640,word2d1bd8; } kListing{
        0x2f8820u, 0x2f8ae0u, 0x5185c0u, 0x312b80u, 0x312b30u, 0x312b60u, 0x2f8af0u, 0x2f8af4u, 0x2f8328u, 0x2f831cu, 0x2f8320u, 0x313e58u, 0x313e88u, 0x313eb0u, 0x2fa4c8u, 0x551e08u, 0x551e0cu, 0x551e10u, 0x553a00u, 0x2fc2d8u};
#else
    // literals of the listings of this disc (lui + immediate)
    inline constexpr struct { uint32_t half2ce120,word2ce3e0,buf7ec200,str2e6b88,str2e6b38,str2e6b68,word2ce3f0,byte2ce3f4,word2cdc28,word2cdc1c,word2cdc20,str2e7e60,str2e7e90,str2e7eb8,word2cfdc8,word825a48,word825a4c,word825a50,buf827640,word2d1bd8; } kListing{
        0x2eb7e0u, 0x2ebaa0u, 0x50b1c0u, 0x3057a8u, 0x305758u, 0x305788u, 0x2ebab0u, 0x2ebab4u, 0x2eb2e8u, 0x2eb2dcu, 0x2eb2e0u, 0x306a80u, 0x306ab0u, 0x306ad8u, 0x2ed488u, 0x544a08u, 0x544a0cu, 0x544a10u, 0x546600u, 0x2ef298u};
#endif

    static_assert(kData_Half_2ce120_t93 == kListing.half2ce120 && kData_Word_2ce3e0_t93 == kListing.word2ce3e0 && kData_Buf_7ec200_t93 == kListing.buf7ec200);
    static_assert(kData_Str_2e6b88_t93 == kListing.str2e6b88 && kData_Str_2e6b38_t93 == kListing.str2e6b38 && kData_Str_2e6b68_t93 == kListing.str2e6b68);
    static_assert(kData_Word_2ce3f0_t93 == kListing.word2ce3f0 && kData_Byte_2ce3f4_t93 == kListing.byte2ce3f4 && kData_Word_2cdc28_t93 == kListing.word2cdc28);
    static_assert(kData_Word_2cdc1c_t93 == kListing.word2cdc1c && kData_Word_2cdc20_t93 == kListing.word2cdc20 && kData_Str_2e7e60_t93 == kListing.str2e7e60);
    static_assert(kData_Str_2e7e90_t93 == kListing.str2e7e90 && kData_Str_2e7eb8_t93 == kListing.str2e7eb8 && kData_Word_2cfdc8_t93 == kListing.word2cfdc8);
    static_assert(kData_Word_825a48_t93 == kListing.word825a48 && kData_Word_825a4c_t93 == kListing.word825a4c && kData_Word_825a50_t93 == kListing.word825a50);
    static_assert(kData_Buf_827640_t93 == kListing.buf827640 && kData_Word_2d1bd8_t93 == kListing.word2d1bd8);
}
GA2_END_DISC_NS
