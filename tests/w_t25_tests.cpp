// Art-free tests for the 25 event-word handlers. Addresses below are calculated from each disc listing.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t25.h"
#include "test_support.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests { using namespace ::ga2test;
namespace {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr int32_t kExpectedLuiV0 = 0x007f0000;
#else
constexpr int32_t kExpectedLuiV0 = 0x00510000;
#endif

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t expected[] = {0x007eb668u, 0x007eb670u, 0x007eb678u, 0x007eb680u, 0x007eb688u, 0x007eb690u, 0x007eb698u, 0x007eb6a0u, 0x007eb6a8u, 0x007eb6b0u, 0x007eb6c0u, 0x007eb6c8u, 0x007eb7a0u, 0x007eb7a8u, 0x007eb7c0u, 0x007eb7c8u, 0x007eb860u, 0x007eb868u, 0x007eb870u, 0x007eb878u, 0x007eb880u, 0x007eb888u, 0x007eb890u, 0x007eb898u, 0x007eb8a0u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t expected[] = {0x007ed2f8u, 0x007ed300u, 0x007ed308u, 0x007ed310u, 0x007ed318u, 0x007ed320u, 0x007ed328u, 0x007ed330u, 0x007ed338u, 0x007ed340u, 0x007ed350u, 0x007ed358u, 0x007ed430u, 0x007ed438u, 0x007ed450u, 0x007ed458u, 0x007ed4f0u, 0x007ed4f8u, 0x007ed500u, 0x007ed508u, 0x007ed510u, 0x007ed518u, 0x007ed520u, 0x007ed528u, 0x007ed530u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t expected[] = {0x005091d8u, 0x005091e0u, 0x005091e8u, 0x005091f0u, 0x005091f8u, 0x00509200u, 0x00509208u, 0x00509210u, 0x00509218u, 0x00509220u, 0x00509230u, 0x00509238u, 0x00509250u, 0x00509258u, 0x005092c8u, 0x005092d0u, 0x005092e8u, 0x005092f0u, 0x005092f8u, 0x00509300u, 0x00509308u, 0x00509310u, 0x00509318u, 0x00509320u, 0x00509328u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t expected[] = {0x00517a60u, 0x00517a68u, 0x00517a70u, 0x00517a78u, 0x00517a80u, 0x00517a88u, 0x00517a90u, 0x00517a98u, 0x00517aa0u, 0x00517aa8u, 0x00517ab8u, 0x00517ac0u, 0x00517ad8u, 0x00517ae0u, 0x00517b50u, 0x00517b58u, 0x00517b70u, 0x00517b78u, 0x00517b80u, 0x00517b88u, 0x00517b90u, 0x00517b98u, 0x00517ba0u, 0x00517ba8u, 0x00517bb0u};
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t expected[] = {0x0050a658u, 0x0050a660u, 0x0050a668u, 0x0050a670u, 0x0050a678u, 0x0050a680u, 0x0050a688u, 0x0050a690u, 0x0050a698u, 0x0050a6a0u, 0x0050a6b0u, 0x0050a6b8u, 0x0050a6d0u, 0x0050a6d8u, 0x0050a748u, 0x0050a750u, 0x0050a768u, 0x0050a770u, 0x0050a778u, 0x0050a780u, 0x0050a788u, 0x0050a790u, 0x0050a798u, 0x0050a7a0u, 0x0050a7a8u};
#endif

void checkAddresses() {
    GA2T_CHECK(kData_Word_7eb668 == expected[0]);
    GA2T_CHECK(kData_Word_7eb670 == expected[1]);
    GA2T_CHECK(kData_Word_7eb678 == expected[2]);
    GA2T_CHECK(kData_Word_7eb680 == expected[3]);
    GA2T_CHECK(kData_Word_7eb688 == expected[4]);
    GA2T_CHECK(kData_Word_7eb690 == expected[5]);
    GA2T_CHECK(kData_Word_7eb698 == expected[6]);
    GA2T_CHECK(kData_Word_7eb6a0 == expected[7]);
    GA2T_CHECK(kData_Word_7eb6a8 == expected[8]);
    GA2T_CHECK(kData_Word_7eb6b0 == expected[9]);
    GA2T_CHECK(kData_Word_7eb6c0 == expected[10]);
    GA2T_CHECK(kData_Word_7eb6c8 == expected[11]);
    GA2T_CHECK(kData_Word_7eb7a0 == expected[12]);
    GA2T_CHECK(kData_Word_7eb7a8 == expected[13]);
    GA2T_CHECK(kData_Word_7eb7c0 == expected[14]);
    GA2T_CHECK(kData_Word_7eb7c8 == expected[15]);
    GA2T_CHECK(kData_Word_7eb860 == expected[16]);
    GA2T_CHECK(kData_Word_7eb868 == expected[17]);
    GA2T_CHECK(kData_Word_7eb870 == expected[18]);
    GA2T_CHECK(kData_Word_7eb878 == expected[19]);
    GA2T_CHECK(kData_Word_7eb880 == expected[20]);
    GA2T_CHECK(kData_Word_7eb888 == expected[21]);
    GA2T_CHECK(kData_Word_7eb890 == expected[22]);
    GA2T_CHECK(kData_Word_7eb898 == expected[23]);
    GA2T_CHECK(kData_Word_7eb8a0 == expected[24]);
}

void test_C02547() {
    constexpr uint32_t target = kData_Word_7eb668;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb668(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb668(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb668(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb668(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb668(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02564() {
    constexpr uint32_t target = kData_Word_7eb670;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb670(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb670(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb670(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb670(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb670(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02574() {
    constexpr uint32_t target = kData_Word_7eb678;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb678(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb678(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb678(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb678(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb678(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02581() {
    constexpr uint32_t target = kData_Word_7eb680;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb680(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb680(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb680(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb680(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb680(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02591() {
    constexpr uint32_t target = kData_Word_7eb688;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb688(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb688(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb688(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb688(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb688(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02598() {
    constexpr uint32_t target = kData_Word_7eb690;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb690(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb690(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb690(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb690(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb690(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02608() {
    constexpr uint32_t target = kData_Word_7eb698;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb698(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb698(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb698(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb698(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb698(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02617() {
    constexpr uint32_t target = kData_Word_7eb6a0;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a0(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a0(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a0(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a0(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a0(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02624() {
    constexpr uint32_t target = kData_Word_7eb6a8;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a8(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a8(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a8(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a8(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6a8(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02634() {
    constexpr uint32_t target = kData_Word_7eb6b0;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6b0(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6b0(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6b0(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6b0(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6b0(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02657() {
    constexpr uint32_t target = kData_Word_7eb6c0;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c0(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c0(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c0(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c0(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c0(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02667() {
    constexpr uint32_t target = kData_Word_7eb6c8;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c8(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c8(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c8(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c8(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb6c8(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02699() {
    constexpr uint32_t target = kData_Word_7eb7a0;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a0(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a0(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a0(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a0(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a0(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02710() {
    constexpr uint32_t target = kData_Word_7eb7a8;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a8(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a8(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a8(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a8(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7a8(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02749() {
    constexpr uint32_t target = kData_Word_7eb7c0;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c0(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c0(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c0(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c0(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c0(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02755() {
    constexpr uint32_t target = kData_Word_7eb7c8;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c8(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c8(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c8(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c8(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb7c8(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02828() {
    constexpr uint32_t target = kData_Word_7eb860;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb860(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb860(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb860(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb860(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb860(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02942() {
    constexpr uint32_t target = kData_Word_7eb868;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb868(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb868(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb868(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb868(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb868(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02951() {
    constexpr uint32_t target = kData_Word_7eb870;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb870(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb870(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb870(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb870(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb870(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02960() {
    constexpr uint32_t target = kData_Word_7eb878;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb878(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb878(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb878(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb878(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb878(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02986() {
    constexpr uint32_t target = kData_Word_7eb880;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb880(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb880(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb880(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb880(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb880(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C02995() {
    constexpr uint32_t target = kData_Word_7eb888;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb888(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb888(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb888(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb888(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb888(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C03002() {
    constexpr uint32_t target = kData_Word_7eb890;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb890(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb890(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb890(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb890(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb890(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C03010() {
    constexpr uint32_t target = kData_Word_7eb898;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb898(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb898(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb898(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb898(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb898(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

void test_C03016() {
    constexpr uint32_t target = kData_Word_7eb8a0;
    *mem(target) = 0x78; *mem(target + 1) = 0x56; *mem(target + 2) = 0x34; *mem(target + 3) = 0x12;
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb8a0(1, 0xfffe) == 1); GA2T_CHECK(*mem(target) == 0x78 && *mem(target + 3) == 0x12);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb8a0(2, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb8a0(0x100000001ll, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb8a0(1, 0x100000000ll + 0xffff) == 1); GA2T_CHECK(*mem(target) == 0x78);
    GA2T_CHECK(Game_ClearWordOnEvent1FFFF_7eb8a0(1, 0xffff) == kExpectedLuiV0); GA2T_CHECK(*mem(target) == 0 && *mem(target + 3) == 0);
}

} // namespace

int runWt25Events() { installArena(); const int before = counters().failures; checkAddresses();
    test_C02547();
    test_C02564();
    test_C02574();
    test_C02581();
    test_C02591();
    test_C02598();
    test_C02608();
    test_C02617();
    test_C02624();
    test_C02634();
    test_C02657();
    test_C02667();
    test_C02699();
    test_C02710();
    test_C02749();
    test_C02755();
    test_C02828();
    test_C02942();
    test_C02951();
    test_C02960();
    test_C02986();
    test_C02995();
    test_C03002();
    test_C03010();
    test_C03016();
    return counters().failures - before;
}
GA2T_REGISTER(runWt25Events);
} // namespace tests
GA2_END_DISC_NS
