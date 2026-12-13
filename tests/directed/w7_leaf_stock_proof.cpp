#include "ga2gen.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t27.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>

#include "ga2_w7_leaf_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = 0x00100000u;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = 0x00080000u;
const uint32_t g_ps2RecompiledFunctionTableEnd =
    g_ps2RecompiledFunctionTableBase + 4u * g_ps2RecompiledFunctionTableSlotCount;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[0x00080000u]{};

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kHalt = 0x00100100u;
    constexpr uint32_t kObject = 0x00900000u;
    constexpr uint32_t kStack = 0x01fc0000u;
    constexpr uint32_t kStackScan = kStack - 0x180u;
    constexpr size_t kGuestBytes = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);
    constexpr std::array<uint32_t, 9> kFillSizes{0u, 7u, 8u, 16u, 31u, 32u, 47u, 65u, 47u};
    constexpr std::array<uint32_t, 3> kSaveInitOffsets{0u, 8u, 12u};
    constexpr std::array<uint32_t, 3> kSaveResetOffsets{0x10u, 0x18u, 0x20u};
    constexpr std::array<int32_t, 17> kRecordKinds{
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 14, -1, INT32_MIN
    };
    constexpr std::array<uint32_t, 13> kRecordJumpOffsets{
        0x30u, 0x38u, 0xa8u, 0x90u, 0x40u, 0x48u, 0x50u,
        0x60u, 0x70u, 0x80u, 0x90u, 0x98u, 0xa8u
    };
    constexpr std::array<uint32_t, 5> kRecordJumpTables{
        0x2e5f50u, 0x3036e0u, 0x2e7bf0u, 0x311f20u, 0x304b60u
    };
    constexpr std::array<uint32_t, 5> kSizeTables{
        0x2cdb58u, 0x2ea188u, 0x2cf678u, 0x2f8288u, 0x2eb238u
    };
    constexpr std::array<uint32_t, 5> kFileSoundModeWords{
        0x7f65b0u, 0x5140f0u, 0x7f8230u, 0x522970u, 0x515570u
    };
    constexpr uint32_t kFileSoundSentinel = 0x98765432u;
    constexpr std::array<uint32_t, 5> kAllocationCounters{
        0x2cedb0u, 0x2eb3b0u, 0x2d08b0u, 0x2f94b0u, 0x2ec470u
    };
    constexpr std::array<uint32_t, 3> kAllocationCounterSeeds{0x7fffffffu, UINT32_MAX, 7u};
    constexpr uint32_t kAllocatorFillWord = 0x81b2c3d4u;
    constexpr uint32_t kHeapLeft = kObject + 0x150u;
    constexpr uint32_t kHeapRoot = kObject + 0x210u;
    constexpr uint32_t kHeapEieClear = 0x80000000u;
    constexpr std::array<uint32_t, 5> kAllocatorDebug{
        0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u
    };
    constexpr std::array<uint32_t, 5> kAllocatorDebugName{
        0x2d7420u, 0x2f3c30u, 0x2d8fa8u, 0x301eb0u, 0x2f4d30u
    };
    constexpr uint32_t kDefaultHeap = kAllocatorDebug[GA2_DISC] + 0x18u;
    struct HeapAllocCase
    {
        uint32_t bytes, alignment, result, blockSize, label;
        bool fromEnd, fill, redirect, empty;
    };
    constexpr std::array<HeapAllocCase, 12> kHeapAllocations{{
        {0x50u, 0x10u, 0x210u, 0x50u, 0u, false, false, false, false},
        {0x50u, 0x10u, 0x340u, 0x50u, 0u, true, false, false, false},
        {0x170u, 0x10u, 0x210u, 0x180u, 0u, false, false, false, false},
        {0x50u, 0x40u, 0x240u, 0x80u, 0u, false, false, false, false},
        {0x50u, 0x40u, 0x240u, 0x80u, 0u, false, true, false, false},
        {0x50u, 0x10u, 0u, 0u, 0u, false, false, false, true},
        {0x50u, 0u, 0x210u, 0x50u, 0u, false, false, false, false},
        {0x50u, 0x11u, 0x220u, 0x60u, 0u, false, false, false, false},
        {0x50u, 0x10u, 0x210u, 0x50u, 0u, false, false, true, false},
        {0u, 0x10u, 0x210u, 0u, 0u, false, false, false, false},
        {0x50u, 0x10u, 0x210u, 0x50u, 0x701u, false, false, false, false},
        {0x50u, 0x10u, 0x210u, 0x50u, 0x700u, false, false, false, false},
    }};
    constexpr std::array<unsigned, 5> kHeapWrapperCases{0u, 2u, 5u, 8u, 9u};
    constexpr std::array<unsigned, 3> kHeapBackWrapperCases{1u, 5u, 9u};
    constexpr std::array<unsigned, 3> kDefaultReleaseCases{0u, 3u, 5u};
    bool releaseWrapper(std::string_view cluster)
    {
        return cluster == "C00024" || cluster == "C00026" || cluster == "C00060" || cluster == "C00062";
    }
    bool deletingWrapper(std::string_view cluster)
    {
        return cluster == "C00446" || cluster == "C00910" || cluster == "C01950" ||
               cluster == "C06179" || cluster == "C06529";
    }
    constexpr uint32_t kRefOwner = 0x800u;
    constexpr uint32_t kRefData = 0x210u;
    constexpr unsigned kHeapRefCases = 5u;
    constexpr uint32_t kPoolOwner = 0x1400u, kPoolBlock = 0x210u;
    constexpr uint32_t kEarlierPool = kObject + 0x1500u, kEarlierEntry = kObject + 0x1550u;
    constexpr uint32_t kListOwner = 0x800u, kListSentinel = 0x840u, kListNext = 0x850u;
    constexpr uint32_t kListPayload = 0xd07f9a45u;
    constexpr uint32_t kListLabels[]{0x2b6668u, 0x2d2b68u, 0x2b8168u, 0x2e0be8u, 0x2d3be8u};
    constexpr uint32_t kReleaseTables[]{0x4e90f8u, 0x506c78u, 0x4ead78u, 0x5154f8u, 0x5080f8u};
    constexpr uint32_t kReleaseRecord = kReleaseTables[GA2_DISC] + 0x28u;
    constexpr uint32_t kRecordSource = 0x1400u, kRecordDestination = 0x1500u;
    constexpr uint32_t kRecordParent = 0x1b00u;
    constexpr uint32_t kRecordData = GA2_DISC_IS(EIGOU_1) ? 0x1804u : 0x1803u;
    constexpr uint32_t kRecordData2 = GA2_DISC_IS(EIGOU_1) ? 0x1904u : 0x1905u;
    constexpr uint32_t kRecordStride = GA2_DISC_IS(EIGOU_1) ? 36u : 32u;
    constexpr unsigned kRecordCopyCases = 6u;
    constexpr uint32_t kRecordLabels[]{0x2ccb04u, 0x2e9054u, 0x2ce624u, 0x2f7104u, 0x2ea104u};
    constexpr uint32_t kAssignOld = 0x210u, kAssignNew = 0x320u, kAssignSecond = 0x1e10u;
    struct AssignCase { uint32_t count, previous, capacity; };
    constexpr std::array<AssignCase, 6> kAssignCases{{
        {3u, 3u, 4u}, {3u, 2u, 2u}, {3u, 2u, 4u}, {2u, 4u, 4u}, {0u, 3u, 4u}, {3u, 0u, 0u},
    }};
    constexpr std::array<AssignCase, 7> kOuterAssignCases{{
        {3u, 3u, 3u}, {3u, 2u, 2u}, {3u, 2u, 4u}, {2u, 4u, 4u},
        {0u, 3u, 4u}, {3u, 2u, 2u}, {3u, 0u, 4u},
    }};
    constexpr uint32_t kOuterRecords = 0x1600u, kOuterStride = 0x18u;
    constexpr uint32_t kOuterBatchOld = 0x1c00u, kOuterBatchSpacing = 0x100u;
    struct OwnedInsertCase { uint32_t used, capacity, position, count; };
    constexpr std::array<OwnedInsertCase, 7> kOwnedInsertCases{{
        {3u, 8u, 1u, 0u}, {3u, 8u, 3u, 2u}, {4u, 8u, 1u, 1u},
        {4u, 8u, 3u, 3u}, {3u, 3u, 1u, 2u}, {3u, 3u, 1u, 2u},
        {3u, 8u, 3u, 1u},
    }};
    struct StrlenCase { uint32_t offset, length; };
    constexpr std::array<StrlenCase, 8> kStrlenCases{{
        {0x100u, 0u}, {0x110u, 13u}, {0x140u, 54u}, {0x188u, 0u},
        {0x198u, 7u}, {0x1b8u, 30u}, {0x1f1u, 19u}, {0x21fu, 1u},
    }};
    constexpr std::array<int32_t, 7> kIntFindKeys{8, -5, 8, 21, 0, 22, -6};
    constexpr std::array<uint32_t, kIntFindKeys.size()> kIntFindOut{0x180u, 0x240u, 0x200u, 0x280u, 0x180u, 0x180u, 0x180u};
    constexpr std::array<std::string_view, 7> kNamedKeys{"Aa", "B<", "Aa", "Other", "Last", "", "Last"};
    constexpr std::array<std::string_view, 5> kNamedEntries{"B<", "Aa", "", "OtherSection", "Last"};
    constexpr std::array<uint32_t, kNamedKeys.size()> kNamedResults{0u, 0x400u, 0x410u, 0x4f0u, 0x440u, 0x420u, 0x4f0u};
    constexpr std::array<std::string_view, 7> kSectionQueries{"Aa", "Aa", "", "Aa", "Missing", "\x80" "Z", "B<"};
    constexpr std::array<std::string_view, 6> kSections{"Other", "B<", "Aa", "", "\x80" "Z", "Aa"};
    constexpr std::array<int32_t, kSectionQueries.size()> kSelectedSections{-1, -1, 3, 2, -1, 4, 1};
    constexpr std::array<uint32_t, 3> kCloseFlags{3u, 1u, 0xf1234567u};
    constexpr std::array<uint32_t, 5> kStdioCallbacks{
        0x268868u, 0x284470u, 0x26a318u, 0x2911f0u, 0x2854e0u
    };
    constexpr std::array<uint32_t, 5> kStdioCleanup{
        0x265810u, 0x281418u, 0x2672c0u, 0x28e198u, 0x282488u
    };
    constexpr uint32_t kStdioData = 0x31572244u;
    constexpr std::array<uint32_t, 5> kFormatLocales{
        0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u
    };
    struct DoubleClassCase { uint64_t bits; bool infinity, nan; };
    constexpr std::array<DoubleClassCase, 10> kDoubleClassCases{{
        {0x0000000000000000ull, false, false}, {0x8000000000000000ull, false, false},
        {0x0000000000000001ull, false, false}, {0xffefffffffffffffull, false, false},
        {0x7ff0000000000000ull, true, false}, {0xfff0000000000000ull, true, false},
        {0x7ff0000000000001ull, false, true}, {0x7ff8000000000000ull, false, true},
        {0xfff8000000000001ull, false, true}, {0x7fefffffffffffffull, false, false},
    }};

    struct DoubleWordCase
    {
        uint64_t bits;
        int32_t signedResult;
        uint32_t unsignedResult;
        uint32_t cls;
        int32_t exponent;
        uint64_t fraction;
    };
    constexpr uint64_t kDoubleHiddenBit = 0x1000000000000000ull;
    constexpr std::array<DoubleWordCase, 18> kDoubleWordCases{{
        {0x0000000000000000ull, 0, 0u, 2u, 0, 0u},
        {0x8000000000000000ull, 0, 0u, 2u, 0, 0u},
        {0x0000000000000001ull, 0, 0u, 2u, 0, 0u},
        {0x800fffffffffffffull, 0, 0u, 2u, 0, 0u},
        {std::bit_cast<uint64_t>(0.75), 0, 0u, 3u, -1, 0x1800000000000000ull},
        {std::bit_cast<uint64_t>(-0.75), 0, 0u, 3u, -1, 0x1800000000000000ull},
        {std::bit_cast<uint64_t>(3.75), 3, 3u, 3u, 1, 0x1e00000000000000ull},
        {std::bit_cast<uint64_t>(-3.75), -3, 0u, 3u, 1, 0x1e00000000000000ull},
        {std::bit_cast<uint64_t>(2147483647.0), INT32_MAX, 2147483647u, 3u, 30, 0x1fffffffc0000000ull},
        {std::bit_cast<uint64_t>(-2147483647.0), -2147483647, 0u, 3u, 30, 0x1fffffffc0000000ull},
        {std::bit_cast<uint64_t>(2147483648.0), INT32_MAX, 2147483648u, 3u, 31, kDoubleHiddenBit},
        {std::bit_cast<uint64_t>(-2147483648.0), INT32_MIN, 0u, 3u, 31, kDoubleHiddenBit},
        {std::bit_cast<uint64_t>(4294967295.0), INT32_MAX, UINT32_MAX, 3u, 31, 0x1fffffffe0000000ull},
        {std::bit_cast<uint64_t>(4294967296.0), INT32_MAX, UINT32_MAX, 3u, 32, kDoubleHiddenBit},
        {0x7ff0000000000000ull, INT32_MAX, UINT32_MAX, 4u, 1023, kDoubleHiddenBit},
        {0xfff0000000000000ull, INT32_MIN, 0u, 4u, 1023, kDoubleHiddenBit},
        {0xfff80000000a7130ull, 0, 0u, 1u, 1023, 0x00080000000a7130ull},
        {0x7ff0000000000123ull, 0, 0u, 0u, 1023, 0x123u},
    }};
    constexpr uint32_t kUnpackedResult = 0x1c0u;
    constexpr uint32_t kUnpackedExponentSeed = 0x628ac631u;
    constexpr uint64_t kUnpackedFractionSeed = 0x793822ade14562f1ull;
    constexpr std::array<uint32_t, 3> kReentCases{kObject, 0u, 0x80000004u};

    struct LimbCompareCase
    {
        unsigned leftCount, rightCount;
        std::array<uint32_t, 3> left, right;
        int32_t expected;
    };
    constexpr std::array<LimbCompareCase, 8> kLimbCompareCases{{
        {0, 0, {}, {}, 0}, {1, 3, {5}, {5, 6, 7}, -2}, {3, 1, {5, 6, 7}, {5}, 2},
        {3, 3, {1, 2, 3}, {1, 2, 3}, 0},
        {1, 1, {UINT32_MAX}, {1}, 1}, {1, 1, {1}, {UINT32_MAX}, -1},
        {3, 3, {0, 4, 9}, {1, 4, 9}, -1}, {3, 3, {1, 5, 9}, {2, 4, 9}, 1},
    }};

    struct ExponentCase { int32_t exponent; std::string_view expected; };
    constexpr std::array<ExponentCase, 8> kExponentCases{{
        {0, "e+00"}, {-3, "e-03"}, {9, "E+09"}, {10, "E+10"},
        {-99, "e-99"}, {100, "e+100"}, {-324, "E-324"}, {123456789, "e+123456789"},
    }};
    constexpr uint32_t kExponentOutput = 0x120u;

    constexpr uint32_t kLoaderObject = 0x600u, kLoaderReader = 0x680u, kLoaderTree = 0x700u;
    constexpr uint32_t kLoaderStringSeed = 0x13572244u;
    constexpr uint32_t kLoaderTupleWord = 0x1234u;
    struct LoaderCase { uint32_t initial, capacity, count; bool closed, priority; uint8_t strings; };
    constexpr std::array<LoaderCase, 7> kLoaderCases{{
        {0, 3, 0, true, false, 0},
        {3, 3, 0, false, true, 0},
        {0, 3, 1, false, true, 0},
        {3, 3, 3, false, true, 5},
        {1, 1, 3, false, true, 0},
        {3, 3, 1, false, true, 1},
        {1, 3, 1, false, false, 0},
    }};
    constexpr std::array<std::string_view, 3> kLoaderTuples{
        "1,2,3,-4,5,4660,7", "23,24,25,8,27,4660,29", "34,35,36,9,38,4660,40"
    };
    constexpr std::array<int32_t, 3> kLoaderTreeKeys{-4, 8, 9};
    constexpr std::array<std::string_view, 3> kLoaderStrings{"alpha", "", "second text"};
    constexpr uint32_t kLoaderRoot = 0x790u, kLoaderNode = 0x7c0u;
    constexpr uint32_t kLoaderFound = 0x10212000u, kLoaderMissing = 0x30213000u;

    struct MultiplyCase { uint64_t left, right; };
    constexpr std::array<MultiplyCase, 6> kMultiplyCases{{
        {0u, 0u}, {37u, 13u}, {UINT64_MAX, UINT64_MAX},
        {0x8000000000000001ull, 0x00000000fffffff1ull},
        {0x12345678fedcba98ull, 0xdeadbeefcafebabeull},
        {0xffffffff00000000ull, 0x8000000080000000ull},
    }};
    struct QuotientCase { uint64_t numerator, divisor; };
    constexpr std::array<QuotientCase, 28> kQuotientCases{{
        {0u, 1u}, {7u, 3u}, {0xffffffffu, 0xffffu},
        {0x10ffffffffull, 17u}, {0x7fffffffffffffffull, 10u},
        {0x8000000000000000ull, 16u}, {UINT64_MAX, 36u},
        {UINT64_MAX, 1u}, {UINT64_MAX, 0x10000u},
        {UINT64_MAX, 0x80000000u}, {UINT64_MAX, 0xffffffffu},
        {0x7ffffffeffff0000ull, 0x80000000u},
        {0x00000000ffffffffull, 0x100000011ull},
        {0x7fedcba987654321ull, 0x8000000000000000ull},
        {0x8000000000000001ull, 0x8000000000000002ull},
        {0x8000000000000002ull, 0x8000000000000001ull},
        {UINT64_MAX, UINT64_MAX}, {UINT64_MAX, 0x100000011ull},
        {0x789abcdf01234567ull, 0x123456789ull},
        {0xfedcba9854321010ull, 0x7fffffffedffffffull},
        {0xfedcba9854321010ull, 0x111111111ull},
        {0x523991673f72d1cfull, 0xdb44baull},
        {0xa5075139dfedc539ull, 0x79db388139ull},
        // Force two corrections of one trial digit in the narrow and wide divisor paths,
        // then a decrement from the final normalized 64-bit product comparison.
        {0xd09ab706bbd9d0dull, 0x5c7b7d26ull},
        {0x21d3987c132f51beull, 0x270f36a8a937ull},
        {0xa3349d36f9452cecull, 0x64b453d13ull},
        {7u, 0u}, {UINT64_MAX, 0u},
    }};
    constexpr std::array<QuotientCase, 4> kRemainderZeroFrameCases{{
        {0xd09ab706bbd9d0dull, 0x5c7b7d26ull},
        {0x21d3987c132f51beull, 0x270f36a8a937ull},
        {0x8000000000000001ull, 0x8000000000000002ull},
        {0x00000000ffffffffull, 0x100000011ull},
    }};
    constexpr uint64_t kRemainderFrameSentinel = 0x8877665544332211ull;
    struct ParseLongCase
    {
        std::string_view text;
        int64_t base;
        int64_t expected;
        uint32_t used;
        bool overflow;
        bool saveEnd;
    };
    constexpr std::array<ParseLongCase, 14> kParseLongCases{{
        {"", 0, 0, 0u, false, true},
        {" \t-0x1f!", 0, -31, 7u, false, true},
        {"+0779", 0, 63, 4u, false, true},
        {"9223372036854775807.", 0, INT64_MAX, 19u, false, true},
        {"92233720368547758082!", 10, INT64_MAX, 20u, true, true},
        {"-9223372036854775808:", 0, INT64_MIN, 20u, false, true},
        {"-922337203685477580999!", 10, INT64_MIN, 22u, true, true},
        {" +bad", 0, 0, 0u, false, true},
        {"0x?", 0, 0, 0u, false, true},
        {"aZ10", 36, 511956, 4u, false, true},
        {"+1012", 2, 5, 4u, false, false},
        {"7F", 16, 127, 2u, false, true},
        {"\x80", 0, 0, 0u, false, true},
        {"  42", 0, 42, 4u, false, true},
    }};
    constexpr std::array<ParseLongCase, 18> kParseUnsignedCases{{
        {"", 0, 0, 0u, false, true},
        {"9223372036854775808.", 10, INT64_MIN, 19u, false, true},
        {"18446744073709551614.", 10, -2, 20u, false, true},
        {"18446744073709551615!", 0, -1, 20u, false, true},
        {"18446744073709551616.", 10, -1, 20u, true, true},
        {"1844674407370955161999!", 10, -1, 22u, true, true},
        {"-18446744073709551615/", 10, 1, 21u, false, true},
        {"-18446744073709551616/", 10, -1, 21u, true, true},
        {"-9223372036854775809!", 10, INT64_MAX, 20u, false, true},
        {" \t-0X1F?", 0, -31, 7u, false, true},
        {"+0779", 0, 63, 4u, false, true},
        {"0xFFFFFFFFFFFFFFFF;", 16, -1, 18u, false, true},
        {"2000000000000000000000,", 8, -1, 22u, true, true},
        {"  +bad", 0, 0, 0u, false, true},
        {"0x?", 0, 0, 0u, false, true},
        {"aZ10", 36, 511956, 4u, false, true},
        {"-1012", 2, -5, 4u, false, false},
        {"\x80", 0, 0, 0u, false, true},
    }};
    bool unsignedParse(std::string_view cluster)
    {
        return cluster == "C05681" || cluster == "C05682";
    }

    bool parseLong(std::string_view cluster)
    {
        return cluster == "C05679" || cluster == "C05680" || unsignedParse(cluster);
    }

    const ParseLongCase &parseLongCase(std::string_view cluster, unsigned variant)
    {
        return unsignedParse(cluster) ? kParseUnsignedCases[variant] : kParseLongCases[variant];
    }

    constexpr uint32_t kParseText = 0x100u, kParseEnd = 0x80u, kParseErrno = 0x84u;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kRecordKindEntry = 0x001fa628u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kRecordKindEntry = 0x00213bd8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kRecordKindEntry = 0x001fc0d0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRecordKindEntry = 0x00220550u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kRecordKindEntry = 0x00214938u;
#endif
    constexpr uint32_t kIndexedOutput = 0x480u, kIndexedSentinel = 0x1eaf5eedu, kIndexedDefault = 0x5a5au;
    struct IndexedListCase
    {
        std::string_view text;
        uint32_t capacity, count;
        std::array<int32_t, 3> expected;
        bool overflow{};
    };
    constexpr std::array<IndexedListCase, 9> kIndexedLists{{
        {"1", 3u, 0u, {}}, {"2", 3u, 0u, {}},
        {"1, 2,-3", 3u, 3u, {1, 2, -3}}, {"20,", 3u, 1u, {20}},
        {"7,x", 3u, 1u, {7}}, {"1,2", 1u, 1u, {1}},
        {"9223372036854775808,-9223372036854775808,4294967297", 3u, 3u, {0, 0, 1}, true},
        {"-2147483649", 3u, 1u, {0}}, {"123", 0u, 0u, {}},
    }};
    struct IndexedScalarCase { std::string_view text; int32_t expected; bool overflow{}; };
    constexpr std::array<IndexedScalarCase, 9> kIndexedScalars{{
        {"1", kIndexedDefault}, {"2", kIndexedDefault}, {"", kIndexedDefault},
        {"-17", -17}, {"0x31", 49}, {"-2147483649", 0},
        {"9223372036854775808", 0, true}, {"4294967297", 1}, {"not a number", 0},
    }};

    bool recordCopy(std::string_view cluster)
    {
        return cluster == "C06411" || cluster == "C06412" || cluster == "C06414";
    }
    bool nestedRecordCopy(std::string_view cluster)
    {
        return cluster == "C06415" || cluster == "C06416";
    }

    unsigned releaseCase(std::string_view cluster, unsigned variant)
    {
        return (cluster == "C00060" || cluster == "C00062") ? kDefaultReleaseCases[variant] : variant;
    }

    const HeapAllocCase &allocationCase(std::string_view cluster, unsigned variant)
    {
        if (cluster == "C00063")
        {
            constexpr std::array<unsigned, 5> cases{0u, 1u, 0u, 9u, 5u};
            return kHeapAllocations[cases[variant]];
        }
        if (cluster == "C04484")
        {
            constexpr std::array<unsigned, 3> cases{0u, 9u, 5u};
            return kHeapAllocations[cases[variant]];
        }
        if (cluster == "C00422" || cluster == "C03500")
            return kHeapAllocations[variant == 2u ? 5u : 0u];
        if (cluster == "C00048")
            return kHeapAllocations[variant ? 5u : 0u];
        if (cluster == "C00013")
            return kHeapAllocations[variant];
        return kHeapAllocations[cluster == "C00023" ? kHeapBackWrapperCases[variant] : kHeapWrapperCases[variant]];
    }
    constexpr unsigned kHeapCoalesceCases = 9u;
    constexpr uint32_t kCoalescePrevious = 0x190u;
    constexpr uint32_t kCoalesceCurrent = 0x200u;
    constexpr uint32_t kCoalesceNext = 0x290u;
    constexpr uint32_t kCoalesceEnd = 0x340u;
    struct HeapFreeCase
    {
        uint32_t pointer, releasedHeap, child, second, requested, span;
        bool padding, redirected, fill, mergeNext;
    };
    constexpr uint32_t kReleaseNone = UINT32_MAX;
    constexpr std::array<HeapFreeCase, 10> kHeapFreeCases{{
        {0x210u, 0u,   0u,    0u,    0x50u,      0x300u,      false, false, false, false},
        {0x240u, 0u,   0u,    0u,    0x70u,      0x300u,      true,  false, false, false},
        {0x210u, 0u,   0u,    0u,    0x50u,      0x300u,      false, false, true,  true},
        {0x180u, kReleaseNone, 0u,   0u,    0x50u, 0x300u,    false, false, false, false},
        {0x480u, kReleaseNone, 0u,   0u,    0x50u, 0x300u,    false, false, false, false},
        {0x210u, 0x100u, 0x80u, 0x100u, 0x50u,   0x300u,      false, true,  false, false},
        {0x210u, 0u,   0x80u, 0u,    0x50u,      0x300u,      false, false, false, false},
        {0x210u, 0u,   0x80u, 0u,    0x50u,      0x300u,      false, true,  false, false},
        {0x240u, 0x80u, 0x80u, 0u,   0x70u,      0x300u,      true,  true,  false, false},
        {0x210u, 0u,   0u,    0u,    0x80000070u, 0x80000300u, false, false, false, false},
    }};
    constexpr unsigned kHeapFreeWrapperCases = 6u;
    constexpr uint32_t kReleaseTimer = 0x10000000u;
    constexpr uint32_t kSeededTimer = 0x4b21u;
    constexpr uint64_t kNullReleaseResult = 0x456789abfedcba98ull;
    constexpr uint32_t kHeapRangeObject = 0x800u;
    constexpr uint32_t kHeapRangeArgument = 0x1234abcdu;
    constexpr std::array<uint32_t, 5> kHeapRangeField{
        0x2d3bf0u, 0x2f01f0u, 0x2d56f0u, 0x2fe2f0u, 0x2f12b0u
    };
    struct StringCase
    {
        uint32_t first, second, length, differentAt;
        uint8_t replacement;
    };
    constexpr std::array<StringCase, 9> kStringCases{{
        {0x503u, 0x603u, 2u, 2u, 0u},
        {0x503u, 0x601u, 4u, 2u, 0x80u},
        {0x500u, 0x600u, 4u, 4u, 0u},
        {0x500u, 0x600u, 32u, 32u, 0u},
        {0x500u, 0x600u, 32u, 18u, 0x80u},
        {0x508u, 0x608u, 20u, 20u, 0u},
        {0x508u, 0x608u, 20u, 9u, 'A'},
        {0x503u, 0x601u, 0u, 0u, 'a'},
        {0x500u, 0x600u, 16u, 12u, 'A'},
    }};
    struct HeapInsertCase
    {
        uint32_t item, size, root, rootSize, child, childSize, childLink, parent, expectedLink;
    };
    constexpr std::array<HeapInsertCase, 8> kHeapInserts{{
        {0x300u, 0x40u, 0u, 0u, 0u, 0u, 0u, 0u, 0x28u},
        {0x300u, 0x40u, 0x200u, 0x80u, 0u, 0u, 0u, 0x210u, 0x214u},
        {0x300u, 0x90u, 0x200u, 0x80u, 0u, 0u, 0u, 0x210u, 0x218u},
        {0x180u, 0x80u, 0x200u, 0x80u, 0u, 0u, 0u, 0x210u, 0x214u},
        {0x300u, 0x80u, 0x200u, 0x80u, 0u, 0u, 0u, 0x210u, 0x218u},
        {0x300u, 0x80u, 0x200u, 0x180u, 0x50u, 0x40u, 4u, 0x60u, 0x68u},
        {0x180u, 0x180u, 0x200u, 0x180u, 0x50u, 0x40u, 4u, 0x60u, 0x68u},
        {0x300u, 0x190u, 0x200u, 0x180u, 0x480u, 0x200u, 8u, 0x490u, 0x494u},
    }};
    constexpr uint32_t kRemovedNode = 0x210u;
    constexpr uint32_t kRemoveParent = 0x110u;
    constexpr uint32_t kRemoveLeft = 0x310u;
    constexpr uint32_t kRemoveRight = 0x410u;
    constexpr uint32_t kRemoveInnerLeft = 0x610u;
    struct HeapRemoveCase
    {
        uint32_t parentLink, left, right, largest;
        bool deepPaths;
    };
    constexpr std::array<HeapRemoveCase, 8> kHeapRemoves{{
        {0u, 0u, 0u, 0u, false},
        {kRemoveParent + 4u, 0u, 0u, 0x200u, false},
        {kRemoveParent + 8u, 0u, 0u, 0x200u, false},
        {0u, kRemoveLeft, 0u, 0x40u, false},
        {0u, 0u, kRemoveRight, 0x180u, false},
        {0u, kRemoveLeft, kRemoveRight, 0x180u, false},
        {0u, kRemoveLeft, kRemoveRight, 0x1e0u, true},
        {kRemoveParent + 4u, kRemoveLeft, kRemoveRight, 0x200u, false},
    }};
    struct HeapSearchCase
    {
        const char *label;
        uint32_t size;
        uint64_t align;
        uint32_t rootSize, trapBranch;
        bool hasRoot, hasChain, hasLeft, hasRight, scratchpad;
    };
    constexpr std::array<HeapSearchCase, 14> kHeapSearchCases{{
        {"empty-zero-align", 0x40u, 0u, 0u, 0u, false, false, false, false, false},
        {"single-root", 0x100u, 0x10u, 0x200u, 0u, true, true, false, false, false},
        {"child-direction", 0x60u, 0x10u, 0x200u, 0u, true, true, true, false, false},
        {"scan-and-check", 0x40u, 0x10u, 0x10u, 0u, true, true, false, false, false},
        {"no-fit", 0x1000u, 0x10u, 0x10u, 0u, true, true, false, false, false},
        {"trap-root", 0x40u, 0u, 0x10u, 0x2cu, true, false, false, false, false},
        {"trap-child", 0x40u, 0u, 0xffffffffu, 0xa8u, true, false, true, true, false},
        {"trap-scan-check", 0x40u, 0u, 0x10u, 0x1ccu, true, true, false, false, false},
        {"trap-scan-fast", 0x40u, 0u, 0x80u, 0x134u, true, true, false, false, false},
        {"scratchpad-empty", 0x40u, 0x10u, 0u, 0u, false, false, false, false, true},
        {"scan-without-check", 0x40u, 0x40u, 0x40u, 0u, true, true, false, false, false},
        {"scratchpad-root", 0x100u, 0x10u, 0x200u, 0u, true, false, false, false, true},
        {"wide-zero-divisor", 0x40u, 0x100000000ull, 0x10u, 0u, true, false, false, false, false},
        {"right-tree-recovery", 0x40u, 0x10u, 0x10u, 0u, true, true, false, true, false},
    }};
    struct AllocatorFillCase
    {
        uint32_t offset, size;
        bool interrupts;
    };
    constexpr std::array<AllocatorFillCase, 10> kAllocatorFills{{
        {0x43u, 0u, false}, {0x41u, 1u, false}, {0x42u, 3u, false},
        {0x43u, 4u, false}, {0x41u, 63u, false}, {0x40u, 64u, false},
        {0x40u, 65u, true}, {0x40u, 128u, false}, {0x41u, 137u, true}, {0x43u, 192u, false},
    }};
    struct HeapCopyCase
    {
        uint32_t first, bytes;
        uint64_t destination;
    };
    constexpr std::array<HeapCopyCase, 5> kHeapCopies{{
        {0x100u, 0u, 0x100000000ull + kObject + 0x200u},
        {0x100u, 0x18u, kObject + 0x200u},
        {0x103u, 0x10u, kObject + 0x207u},
        {0x100u, 0x18u, kObject + 0x104u},
        {0x100u, 8u, 0u},
    }};
    struct MoveCase { uint32_t source, destination, bytes; };
    constexpr std::array<MoveCase, 12> kMoveCases{{
        {0x00u, 0x80u, 0u},  {0x00u, 0x80u, 7u},  {0x00u, 0x80u, 8u},
        {0x00u, 0x80u, 31u}, {0x00u, 0x80u, 32u}, {0x00u, 0x80u, 59u},
        {0x00u, 0x80u, 83u}, {0x01u, 0x85u, 56u}, {0x00u, 0x04u, 56u},
        {0x04u, 0x00u, 56u}, {0x00u, 0x00u, 32u}, {0x00u, 0x10u, 16u},
    }};
    constexpr MoveCase kAlignedOverlap{0x00u, 0x10u, 64u};
    uint8_t moveByte(uint32_t offset)
    {
        return static_cast<uint8_t>((offset * 73u) ^ (offset >> 2u));
    }
    constexpr uint32_t kInsertDescriptor = 0x800u, kInsertValue = 0x890u;
    constexpr uint32_t kInsertOld = 0x210u, kInsertNew = 0x260u;
    constexpr uint32_t kInsertedValue = 0x63b721e0u;
    constexpr std::array<uint32_t, 4> kInsertElements{0x1111u, 0x2222u, 0x3333u, 0x4444u};
    constexpr uint32_t kInsertTimer = 0x1234u;
    constexpr std::array<unsigned, 4> kInsertPositions{1u, 0u, 2u, 4u};
    constexpr std::array<std::array<int32_t, 9>, 3> kSizeInputs{{
        {6, 4, 7, 8, 9, 10, 11, 12, 13},
        {1, 2, 3, 0, 14, -1, 7, 5, 9},
        {0, 14, -1, 0, 14, -1, 0, 14, INT32_MIN},
    }};

    struct Outcome
    {
        R5900Context registers{};
        std::array<uint8_t, 0xc000> object{};
        std::array<uint8_t, 0x190> stack{};
        std::array<uint8_t, 0x70> defaultHeap{};
        std::array<uint8_t, 0x28> releaseRecord{};
        std::array<uint8_t, 0x80> lowRam{};
        uint32_t global{};
        uint32_t fileSoundMode{};
        uint32_t allocationCounter{};
        uint64_t cycles{};
        bool halted{};
        bool objectUnchanged{};
    };

    Outcome *g_outcome;

    bool sameDeclaredReturn(const R5900Context &stock, const R5900Context &native, ReturnWidth width)
    {
        switch (width)
        {
        case ReturnWidth::Void:
            return true;
        case ReturnWidth::Word:
            return _mm_cvtsi128_si32(stock.r[2]) == _mm_cvtsi128_si32(native.r[2]);
        case ReturnWidth::Doubleword:
            return _mm_cvtsi128_si64(stock.r[2]) == _mm_cvtsi128_si64(native.r[2]);
        }
        return false;
    }

    bool sameCalleeSaved(const R5900Context &stock, const R5900Context &native)
    {
        constexpr std::array<unsigned, 12> saved{16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30, 31};
        for (unsigned reg : saved)
            if (_mm_cvtsi128_si64(stock.r[reg]) != _mm_cvtsi128_si64(native.r[reg]))
                return false;
        return std::memcmp(stock.f + 20, native.f + 20, 12 * sizeof(float)) == 0;
    }

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &out = *g_outcome;
        out.registers = *ctx;
        std::memcpy(out.object.data(), ram + kObject, out.object.size());
        std::memcpy(out.stack.data(), ram + kStackScan, out.stack.size());
        std::memcpy(out.defaultHeap.data(), ram + kDefaultHeap, out.defaultHeap.size());
        std::memcpy(out.releaseRecord.data(), ram + kReleaseRecord, out.releaseRecord.size());
        std::memcpy(out.lowRam.data(), ram, out.lowRam.size());
        std::memcpy(&out.global, ram + kData_GamePtr_2cca6c_t27, sizeof(out.global));
        std::memcpy(&out.fileSoundMode, ram + kFileSoundModeWords[GA2_DISC], sizeof(out.fileSoundMode));
        std::memcpy(&out.allocationCounter, ram + kAllocationCounters[GA2_DISC], sizeof(out.allocationCounter));
        out.cycles = runtime->eeScheduler().eeCycleCount();
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    void seedHeapSearch(uint8_t *ram, const HeapSearchCase &input)
    {
        const auto write = [ram](uint32_t address, uint32_t word) {
            std::memcpy(ram + address, &word, sizeof(word));
        };
        constexpr std::array<uint32_t, 5> types{2u, 3u, 2u, 3u, 1u};
        constexpr std::array<uint32_t, 5> sizes{0x40u, 0x80u, 0x20u, 0x200u, 0u};
        constexpr uint32_t area = kObject + 0x100u;
        uint32_t end = area;
        uint32_t previous = 0u;
        for (unsigned i = 0; i < types.size(); ++i)
        {
            write(end, previous);
            write(end + 4u, 0u);
            write(end + 8u, types[i]);
            write(end + 12u, sizes[i]);
            previous = sizes[i];
            end += sizes[i] + 0x10u;
        }
        constexpr uint32_t root = kHeapRoot + 0x10u;
        constexpr uint32_t left = kHeapLeft + 0x10u;
        write(kObject + 0x20u, input.hasChain ? area : 0u);
        write(kObject + 0x24u, end - area);
        write(kObject + 0x28u, input.hasRoot ? root : 0u);
        write(root, 0u);
        write(root + 4u, input.hasLeft ? left : 0u);
        write(root + 8u, input.hasRight ? left : 0u);
        write(root + 12u, input.rootSize);
        write(left, root);
        write(left + 4u, 0u);
        write(left + 8u, 0u);
        write(left + 12u, 0x80u);
    }

    bool run(PS2Runtime &runtime, uint8_t *ram, const StockLeaf &leaf, unsigned variant,
             PS2Runtime::RecompiledFunction entry, Outcome &out)
    {
        R5900Context initial{};
        for (unsigned reg = 1; reg < 32; ++reg)
            initial.r[reg] = _mm_set_epi64x(0x1234567800000000ull + reg, 0x7654321000000000ull + reg);
        const auto cluster = std::string_view(leaf.cluster);
        const bool heapSearch = cluster == "C00006" || cluster == "C00007";
        constexpr std::array<uint64_t, 3> flagIndices{31u, 32u, 0x100000001ull};
        constexpr std::array<uint64_t, 3> values{0u, 0x11223344u, 0x100000000ull};
        const uint64_t second = cluster == "C01573" ? flagIndices[variant] : values[variant % values.size()];
        const auto seedLowLane = [&](unsigned reg, uint64_t value)
        {
            initial.r[reg] = _mm_set_epi64x(0x1234567800000000ull + reg, value);
        };
        seedLowLane(4, kObject);
        seedLowLane(5, second);
        seedLowLane(6, variant ? 0xffffffff80cdef12ull : 0u);
        seedLowLane(29, kStack);
        seedLowLane(31, kHalt);
        initial.pc = leaf.pc;
        std::memset(ram + kObject, variant == 0 ? 0x5b : 0xa6, out.object.size());
        if (heapSearch)
        {
            const auto &input = kHeapSearchCases[variant];
            seedHeapSearch(ram, input);
            if (input.scratchpad)
            {
                auto *scratchpad = runtime.memory().getScratchpad();
                if (!scratchpad)
                    return false;
                std::memcpy(scratchpad, ram + kObject, 0x40u);
            }
            seedLowLane(4, input.scratchpad ? 0x70000000u : kObject);
            seedLowLane(5, input.size);
            seedLowLane(6, input.align);
            initial.cop0_status = kHeapEieClear;
            initial.cop0_epc = 0u;
            initial.cop0_cause = 0u;
            initial.hi = 0x12345678u;
            initial.lo = 0xabcdef01u;
        }
        if (cluster == "C00020")
        {
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            seedHeapSearch(ram, kHeapSearchCases[1]);
            seedLowLane(4, variant == 0 ? 0u : kObject);
            if (variant == 2)
                write(kHeapLeft, 0x41u);
            if (variant == 3)
                write(kObject + 0x108u, 4u);
            if (variant == 4)
                write(kObject + 0x24u, 0u);
            if (variant == 5)
                write(kObject + 0x24u, 0x40u);
            if (variant == 6)
                write(kObject + 0x10cu, 0xfffffe00u);
        }
        if (cluster == "C00021")
        {
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            constexpr uint32_t root = kHeapRoot + 0x10u;
            constexpr uint32_t left = kHeapLeft + 0x10u;
            constexpr uint32_t right = kObject + 0x320u;
            constexpr uint32_t grandchild = kObject + 0x3b0u;
            seedHeapSearch(ram, kHeapSearchCases[1]);
            seedLowLane(5, variant >= 3u && variant <= 5u ? 1u : 0u);
            write(right, root);
            write(right + 4u, 0u);
            write(right + 8u, 0u);
            write(grandchild, left);
            write(grandchild + 4u, 0u);
            write(grandchild + 8u, 0u);
            if (variant == 0)
                write(kObject + 0x28u, 0u);
            if (variant == 1)
                write(root, left);
            if (variant == 3)
            {
                write(root + 4u, left);
                write(left + 4u, grandchild);
            }
            if (variant == 4 || variant == 5)
                write(root + 8u, right);
            if (variant == 5 || variant == 9)
                write(root + 4u, left);
            if (variant == 6)
            {
                write(root + 4u, left + 2u);
                write(root + 8u, right + 4u);
            }
            if (variant == 7)
                write(root + 4u, kObject + 0x80u);
            if (variant == 8)
                write(root + 8u, kObject + 0x430u);
            if (variant == 9)
                write(left, 0u);
        }
        if (cluster == "C00009")
        {
            const auto &input = kHeapInserts[variant];
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            seedLowLane(5, kObject + input.item);
            write(0x28u, input.root ? kObject + input.root + 0x10u : 0u);
            write(0x3cu, 0x2003u);
            write(0x40u, 0x3007u);
            write(0x44u, 0x60u);
            write(0x48u, 2u);
            write(input.item + 8u, 0xf1012022u);
            write(input.item + 12u, input.size);
            if (input.root)
            {
                write(input.root + 0x10u, 0u);
                write(input.root + 0x14u, 0u);
                write(input.root + 0x18u, 0u);
                write(input.root + 0x1cu, input.rootSize);
            }
            if (input.child)
            {
                write(input.root + 0x10u + input.childLink, kObject + input.child + 0x10u);
                write(input.child + 0x10u, kObject + input.root + 0x10u);
                write(input.child + 0x14u, 0u);
                write(input.child + 0x18u, 0u);
                write(input.child + 0x1cu, input.childSize);
            }
        }
        if (cluster == "C00008")
        {
            const auto &input = kHeapRemoves[variant];
            const auto addr = [](uint32_t offset) { return offset ? kObject + offset : 0u; };
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            const auto node = [&](uint32_t offset, uint32_t parent, uint32_t left, uint32_t right, uint32_t size) {
                write(offset, addr(parent));
                write(offset + 4u, addr(left));
                write(offset + 8u, addr(right));
                write(offset + 12u, size);
            };
            seedLowLane(5, kObject + kRemovedNode - 0x10u);
            write(0x28u, addr(input.parentLink ? kRemoveParent : kRemovedNode));
            write(0x3cu, 0x500u);
            write(0x40u, 0x700u);
            write(0x44u, 0xffffu);
            write(0x48u, 5u);
            write(kRemovedNode - 8u, 0x91c01313u);
            write(kRemovedNode - 4u, 0x80u);
            node(kRemovedNode, input.parentLink ? kRemoveParent : 0u, input.left, input.right, 0x80u);
            if (input.parentLink)
            {
                node(kRemoveParent, 0u, 0u, 0u, 0x200u);
                write(input.parentLink, addr(kRemovedNode));
            }
            if (input.left)
                node(input.left, kRemovedNode, 0u, 0u, 0x40u);
            if (input.right)
                node(input.right, kRemovedNode, input.deepPaths ? 0x510u : 0u,
                     input.deepPaths ? 0x710u : 0u, 0x180u);
            if (input.deepPaths)
            {
                node(0x510u, kRemoveRight, kRemoveInnerLeft, 0u, 0x100u);
                node(kRemoveInnerLeft, 0x510u, 0u, 0u, 0xc0u);
                node(0x710u, kRemoveRight, 0u, 0x810u, 0x1c0u);
                node(0x810u, 0x710u, 0u, 0u, 0x1e0u);
            }
        }
        if (cluster == "C00017")
        {
            const bool exhausted = variant == 2u;
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            std::memset(ram + kObject, 0, 0x70u);
            write(0x20u, kObject + (exhausted ? 0x1210u : 0x200u));
            write(0x24u, exhausted ? 0x10u : 0x1020u);
            write(0x28u, exhausted ? 0u : kObject + kPoolBlock);
            write(0x2cu, 1u);
            write(0x3cu, exhausted ? 0u : 0x1000u);
            write(0x40u, exhausted ? 0x10u : 0x1010u);
            write(0x44u, exhausted ? 0u : 0x1000u);
            write(0x48u, exhausted ? 0u : 1u);
            write(0x5cu, 0xffffu);
            write(0x60u, 0xffffu);
            for (uint32_t offset = 0x200u; offset < 0x220u; offset += 4u)
                write(offset, 0u);
            write(0x208u, 3u);
            write(0x20cu, 0x1000u);
            write(0x21cu, 0x1000u);
            write(0x1210u, exhausted ? 0u : 0x1000u);
            write(0x1218u, 1u);
            write(0x121cu, 0u);
            write(kPoolOwner, kObject);
            write(kPoolOwner + 4u, variant ? kEarlierPool : 0u);
            write(kPoolOwner + 8u, variant ? kEarlierEntry : 0u);
            write(kPoolOwner + 0x18u, variant ? 3u : 0u);
            const int32_t mode = -1;
            const uint32_t fill = 0u;
            std::memcpy(ram + kAllocatorDebug[GA2_DISC], &mode, sizeof(mode));
            std::memcpy(ram + kAllocatorDebug[GA2_DISC] + 4u, &fill, sizeof(fill));
            seedLowLane(4, kObject + kPoolOwner);
        }
        if (cluster == "C00235")
        {
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + 0x200u);
            write(kDefaultHeap + 0x24u, 0x150u);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x30u, 0x100u);
            write(kDefaultHeap + 0x34u, 0x140u);
            write(kDefaultHeap + 0x38u, 4u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            for (uint32_t i = 0u; i < 4u; ++i)
            {
                const uint32_t header = kObject + kRefData - 16u + i * 0x50u;
                write(header, i ? 0x40u : 0u);
                write(header + 4u, 0x40u);
                write(header + 8u, 2u);
                write(header + 12u, 0x40u);
            }
            write(kObject + 0x340u, 0x40u);
            write(kObject + 0x348u, 1u);
            write(kObject + 0x34cu, 0u);
            write(kObject + kRefOwner, 0xfeedc0deu);
            write(kObject + kRefOwner + 4u, variant == 0u ? 0x10eu : 0x10fu);
            write(kObject + kRefOwner + 12u, kObject + kRefData);
            write(kObject + kRefData, variant == 1u ? 2u : 1u);
            write(kObject + kRefData + 4u, variant == 3u ? 0u : kObject + kRefData + 0x50u);
            write(kObject + kRefData + 8u, variant == 4u ? 0u : kObject + kRefData + 0xa0u);
            write(kObject + kRefData + 12u, variant == 4u ? 0u : kObject + kRefData + 0xf0u);
            seedLowLane(4, kObject + kRefOwner);
        }
        if (cluster == "C06407" || cluster == "C06421")
        {
            const bool batch = cluster == "C06421";
            const auto &input = kAssignCases[batch ? 2u : variant];
            const bool exhausted = !batch && variant == 5u;
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            const auto block = [&](uint32_t offset, uint32_t previous, uint32_t size, uint32_t type) {
                write(kObject + offset, previous);
                write(kObject + offset + 4u, size);
                write(kObject + offset + 8u, type);
                write(kObject + offset + 12u, size);
            };
            const auto descriptor = [&](uint32_t offset, uint32_t pointer, uint32_t used, uint32_t capacity) {
                write(kObject + offset + 4u, pointer);
                write(kObject + offset + 8u, pointer + used * kRecordStride);
                write(kObject + offset + 12u, pointer + capacity * kRecordStride);
            };
            std::memset(ram, 0x6e, out.lowRam.size());
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + (exhausted ? 0x4a0u : 0x200u));
            write(kDefaultHeap + 0x24u, exhausted ? 0x10u : 0x2b0u);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x28u, exhausted ? 0u : kObject + kAssignNew);
            write(kDefaultHeap + 0x30u, exhausted ? 0u : 0x100u);
            write(kDefaultHeap + 0x34u, exhausted ? 0u : 0x110u);
            write(kDefaultHeap + 0x38u, exhausted ? 0u : 1u);
            write(kDefaultHeap + 0x3cu, exhausted ? 0u : 0x180u);
            write(kDefaultHeap + 0x40u, exhausted ? 0x10u : 0x190u);
            write(kDefaultHeap + 0x44u, exhausted ? 0u : 0x180u);
            write(kDefaultHeap + 0x48u, exhausted ? 0u : 1u);
            write(kAllocatorDebug[GA2_DISC], UINT32_MAX);
            write(kAllocatorDebug[GA2_DISC] + 4u, 0u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            write(kRecordLabels[GA2_DISC], kObject + 0x1a00u);
            block(0x200u, 0u, 0x100u, 2u);
            block(0x310u, 0x100u, 0x180u, 3u);
            block(0x4a0u, exhausted ? 0u : 0x180u, 0u, 1u);
            for (unsigned i = 0u; i < 3u; ++i)
                write(kObject + kAssignNew + 4u * i, 0u);
            write(kObject + kAssignNew + 12u, 0x180u);
            for (uint32_t i = 0u; i < input.count * kRecordStride; ++i)
                ram[kObject + kRecordData + i] = moveByte(i);
            const uint32_t field = batch ? 8u : 0u;
            descriptor(kRecordSource + field, kObject + kRecordData, input.count, input.count);
            descriptor(kRecordDestination + field, exhausted ? 0u : kObject + kAssignOld, input.previous, input.capacity);
            if (batch)
            {
                write(kObject + kRecordSource, 0x1147b83du);
                write(kObject + kRecordSource + 4u, 0xa0918723u);
                descriptor(kRecordDestination + 0x18u + field, kObject + kAssignSecond, 0u, 4u);
                seedLowLane(4, kObject + kRecordDestination);
                seedLowLane(5, kObject + kRecordDestination + variant * 0x18u);
                seedLowLane(6, kObject + kRecordSource);
            }
            else
            {
                const uint32_t target = variant == 0u ? kRecordSource : kRecordDestination;
                seedLowLane(4, kObject + target);
                seedLowLane(5, kObject + kRecordSource);
            }
        }
        if (cluster == "C06410" || cluster == "C06423")
        {
            const bool batch = cluster == "C06423";
            const bool exhausted = !batch && variant == 5u;
            const bool nestedPayload = !batch && variant == 2u;
            const auto &input = kOuterAssignCases[batch ? 3u : variant];
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            const auto writeObject = [&](uint32_t offset, uint32_t value) { write(kObject + offset, value); };
            const auto descriptor = [&](uint32_t offset, uint32_t pointer, uint32_t used, uint32_t capacity) {
                writeObject(offset + 4u, pointer);
                writeObject(offset + 8u, pointer + used * kOuterStride);
                writeObject(offset + 12u, pointer + capacity * kOuterStride);
            };
            const auto block = [&](uint32_t offset, uint32_t previous, uint32_t size, uint32_t type) {
                writeObject(offset, previous);
                writeObject(offset + 4u, size);
                writeObject(offset + 8u, type);
                writeObject(offset + 12u, size);
            };
            std::memset(ram, 0x6e, out.lowRam.size());
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + 0x200u);
            write(kDefaultHeap + 0x24u, exhausted ? 0x120u : 0x2b0u);
            write(kDefaultHeap + 0x28u, exhausted ? 0u : kObject + kAssignNew);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x30u, 0x100u);
            write(kDefaultHeap + 0x34u, 0x110u);
            write(kDefaultHeap + 0x38u, 1u);
            write(kDefaultHeap + 0x3cu, exhausted ? 0u : 0x180u);
            write(kDefaultHeap + 0x40u, exhausted ? 0x10u : 0x190u);
            write(kDefaultHeap + 0x44u, exhausted ? 0u : 0x180u);
            write(kDefaultHeap + 0x48u, exhausted ? 0u : 1u);
            write(kAllocatorDebug[GA2_DISC], UINT32_MAX);
            write(kAllocatorDebug[GA2_DISC] + 4u, 0u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            write(kRecordLabels[GA2_DISC], kObject + 0x1a00u);
            write(kRecordLabels[GA2_DISC] + 4u, kObject + 0x1a20u);
            block(0x200u, 0u, 0x100u, 2u);
            block(0x310u, 0x100u, exhausted ? 0u : 0x180u, exhausted ? 1u : 3u);
            if (!exhausted)
            {
                block(0x4a0u, 0x180u, 0u, 1u);
                for (unsigned i = 0u; i < 3u; ++i)
                    writeObject(kAssignNew + 4u * i, 0u);
                writeObject(kAssignNew + 12u, 0x180u);
            }
            const auto record = [&](uint32_t offset, uint32_t value) {
                writeObject(offset, value);
                writeObject(offset + 4u, 0u);
                writeObject(offset + 12u, 0u);
                writeObject(offset + 16u, 0u);
                writeObject(offset + 20u, 0u);
            };
            for (unsigned i = 0u; i < 4u; ++i)
            {
                record(kOuterRecords + i * kOuterStride, 0x71337a86u + i);
                record(kAssignOld + i * kOuterStride, 0x80402913u + i);
                if (batch)
                    for (unsigned j = 0u; j < 2u; ++j)
                        record(kOuterBatchOld + j * kOuterBatchSpacing + i * kOuterStride, 0x9746a024u + i);
            }
            if (nestedPayload)
            {
                constexpr uint32_t inner = kOuterRecords + 2u * kOuterStride;
                writeObject(inner + 12u, kObject + kRecordData);
                writeObject(inner + 16u, kObject + kRecordData + kRecordStride);
                writeObject(inner + 20u, kObject + kRecordData + kRecordStride);
                for (uint32_t i = 0u; i < kRecordStride; ++i)
                    ram[kObject + kRecordData + i] = moveByte(i);
            }
            if (batch)
            {
                writeObject(kRecordSource, 0x09a8b7c6u);
                descriptor(kRecordSource + 4u, kObject + kOuterRecords, input.count, input.count);
                for (unsigned j = 0u; j < 2u; ++j)
                    descriptor(kRecordDestination + 4u + j * 0x14u, kObject + kOuterBatchOld + j * kOuterBatchSpacing,
                               input.previous, input.capacity);
                seedLowLane(4, kObject + kRecordDestination);
                seedLowLane(5, kObject + kRecordDestination + variant * 0x14u);
                seedLowLane(6, kObject + kRecordSource);
            }
            else
            {
                descriptor(kRecordSource, kObject + kOuterRecords, input.count, input.count);
                descriptor(kRecordDestination, kObject + kAssignOld, input.previous, input.capacity);
                seedLowLane(4, kObject + (variant == 0u ? kRecordSource : kRecordDestination));
                seedLowLane(5, kObject + kRecordSource);
            }
        }
        if (cluster == "C06406" || cluster == "C06409" || cluster == "C06404")
        {
            const bool nested = cluster == "C06409", plain = cluster == "C06404";
            const bool oldChild = nested && variant == kOwnedInsertCases.size();
            auto input = kOwnedInsertCases[oldChild ? 4u : variant];
            if (plain && input.capacity == 8u)
                input.capacity = 7u;
            const uint32_t stride = plain ? kRecordStride : nested ? 0x14u : kOuterStride;
            const uint32_t freeHeader = oldChild ? 0x3a0u : 0x310u;
            const uint32_t freePayload = freeHeader + 16u;
            const bool exhausted = variant == 5u;
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            const auto at = [&](uint32_t offset, uint32_t value) { write(kObject + offset, value); };
            const auto block = [&](uint32_t offset, uint32_t previous, uint32_t size, uint32_t type) {
                at(offset, previous);
                at(offset + 4u, size);
                at(offset + 8u, type);
                at(offset + 12u, size);
            };
            std::memset(ram, 0x6e, out.lowRam.size());
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + 0x200u);
            write(kDefaultHeap + 0x24u, exhausted ? 0x120u : 0x2b0u);
            write(kDefaultHeap + 0x28u, exhausted ? 0u : kObject + freePayload);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x30u, oldChild ? 0x180u : 0x100u);
            write(kDefaultHeap + 0x34u, oldChild ? 0x1a0u : 0x110u);
            write(kDefaultHeap + 0x38u, oldChild ? 2u : 1u);
            const uint32_t freeSize = 0x4a0u - freePayload;
            write(kDefaultHeap + 0x3cu, exhausted ? 0u : freeSize);
            write(kDefaultHeap + 0x40u, exhausted ? 0x10u : freeSize + 16u);
            write(kDefaultHeap + 0x44u, exhausted ? 0u : freeSize);
            write(kDefaultHeap + 0x48u, exhausted ? 0u : 1u);
            write(kAllocatorDebug[GA2_DISC], UINT32_MAX);
            write(kAllocatorDebug[GA2_DISC] + 4u, 0u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            write(kRecordLabels[GA2_DISC], kObject + 0x1a00u);
            write(kRecordLabels[GA2_DISC] + 4u, kObject + 0x1a20u);
            block(0x200u, 0u, 0x100u, 2u);
            if (oldChild)
                block(0x310u, 0x100u, 0x80u, 2u);
            block(freeHeader, oldChild ? 0x80u : 0x100u, exhausted ? 0u : freeSize, exhausted ? 1u : 3u);
            if (!exhausted)
            {
                block(0x4a0u, freeSize, 0u, 1u);
                for (unsigned i = 0u; i < 3u; ++i)
                    at(freePayload + 4u * i, 0u);
                at(freePayload + 12u, freeSize);
            }
            at(kRecordDestination + 4u, kObject + kAssignOld);
            at(kRecordDestination + 8u, kObject + kAssignOld + input.used * stride);
            at(kRecordDestination + 12u, kObject + kAssignOld + input.capacity * stride);
            for (unsigned i = 0u; i < input.used; ++i)
            {
                const uint32_t record = kAssignOld + i * stride;
                at(record, 0x51283040u + i);
                at(record + 4u, 0u);
                for (unsigned j = 0; j < 3u; ++j)
                    at(record + (nested ? 8u : 12u) + 4u * j, 0u);
            }
            at(kOuterRecords, 0x87654321u);
            at(kOuterRecords + 4u, 0u);
            const bool deep = variant == 6u;
            if (plain)
            {
                for (unsigned byte = 0; byte < stride; ++byte)
                {
                    ram[kObject + kOuterRecords + byte] = moveByte(byte + 0xe0u);
                    for (unsigned k = 0; k < input.used; ++k)
                        ram[kObject + kAssignOld + k * stride + byte] = moveByte(byte + k * 0x40u);
                }
            }
            else if (nested)
            {
                constexpr uint32_t child = kOuterRecords + 0x80u;
                at(kOuterRecords + 8u, deep ? kObject + child : 0u);
                at(kOuterRecords + 12u, deep ? kObject + child + kOuterStride : 0u);
                at(kOuterRecords + 16u, deep ? kObject + child + kOuterStride : 0u);
                if (deep)
                {
                    at(child, 0x6539cf73u);
                    at(child + 4u, 0u);
                    at(child + 12u, kObject + kRecordData);
                    at(child + 16u, kObject + kRecordData + kRecordStride);
                    at(child + 20u, kObject + kRecordData + kRecordStride);
                }
                if (oldChild)
                {
                    // Put a live child in the old suffix so its copy and release both run.
                    const uint32_t record = kAssignOld + stride;
                    at(record + 8u, kObject + kAssignNew);
                    at(record + 12u, kObject + kAssignNew + kOuterStride);
                    at(record + 16u, kObject + kAssignNew + kOuterStride);
                    at(kAssignNew, 0x6539cf73u);
                    for (const uint32_t field : {4u, 12u, 16u, 20u})
                        at(kAssignNew + field, 0u);
                }
                write(kRecordLabels[GA2_DISC] + 8u, kObject + 0x1a40u);
            }
            else
            {
                at(kOuterRecords + 12u, deep ? kObject + kRecordData : 0u);
                at(kOuterRecords + 16u, deep ? kObject + kRecordData + kRecordStride : 0u);
                at(kOuterRecords + 20u, deep ? kObject + kRecordData + kRecordStride : 0u);
            }
            if (deep)
                for (unsigned i = 0; i < kRecordStride; ++i)
                    ram[kObject + kRecordData + i] = moveByte(i);
            seedLowLane(4, kObject + kRecordDestination);
            seedLowLane(5, kObject + kAssignOld + input.position * stride);
            seedLowLane(6, input.count);
            seedLowLane(7, kObject + (variant == 2u ? kAssignOld + 2u * stride : kOuterRecords));
        }
        if (cluster == "C00238")
        {
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            const auto text = [ram](uint32_t offset, std::string_view value) {
                if (!value.empty())
                    std::memcpy(ram + kObject + offset, value.data(), value.size());
                ram[kObject + offset + value.size()] = 0u;
            };
            const auto hash = [](std::string_view value) {
                uint32_t result{};
                for (unsigned char ch : value)
                    result = result * 37u + ch;
                return result;
            };
            write(4u, variant == 0u ? 1u : 3u);
            write(8u, variant == 4u || variant == 6u ? 1u : 0u);
            write(12u, kObject + 0x100u);
            write(0x108u, kObject + 0x180u);
            write(0x10cu, kObject + 0x200u);
            write(0x110u, 2u);
            write(0x114u, kNamedEntries.size());
            write(0x188u, 0u);
            write(0x194u, variant == 6u ? kNamedEntries.size() : 3u);
            for (unsigned j = 0u; j < kNamedEntries.size(); ++j)
            {
                const uint32_t at = 0x200u + j * 20u;
                const uint32_t name = 0x300u + j * 0x20u;
                text(name, kNamedEntries[j]);
                write(at, hash(kNamedEntries[j]));
                write(at + 8u, kObject + name);
                write(at + 12u, kObject + 0x400u + j * 16u);
            }
            text(0x40u, kNamedKeys[variant]);
            seedLowLane(4, kObject);
            seedLowLane(5, kObject + 0x40u);
            seedLowLane(6, kObject + 0x4f0u);
        }
        if (parseLong(cluster) || cluster == "C00241" || cluster == "C00263" ||
            cluster == "C01803")
        {
            const uint32_t reent = kObject + kParseErrno;
            const uint32_t errnoSeed = 0x12u, endSeed = 0xf0e1d2c3u;
            std::memcpy(ram + kData_ReentVar, &reent, sizeof(reent));
            std::memcpy(ram + reent, &errnoSeed, sizeof(errnoSeed));
            std::memcpy(ram + kObject + kParseEnd, &endSeed, sizeof(endSeed));
            std::memset(ram + kData_CtypeTable - 128u, 0, 256u);
            for (unsigned ch = '0'; ch <= '9'; ++ch) ram[kData_CtypeTable + ch] = 4u;
            for (unsigned ch = 'A'; ch <= 'Z'; ++ch) ram[kData_CtypeTable + ch] = 1u;
            for (unsigned ch = 'a'; ch <= 'z'; ++ch) ram[kData_CtypeTable + ch] = 2u;
            ram[kData_CtypeTable + ' '] = 8u;
            ram[kData_CtypeTable + '\t'] = 8u;
            constexpr uint32_t tables[]{0x4e6018u, 0x503be8u, 0x4e7cb8u, 0x512458u, 0x505078u};
            for (unsigned byte = 0u; byte < 256u; ++byte)
            {
                ram[tables[GA2_DISC] + byte] = static_cast<uint8_t>(std::bit_width(byte));
                ram[tables[GA2_DISC] + 0x100u + byte] = static_cast<uint8_t>(std::bit_width(byte));
            }
        }
        if (cluster == "C00236" || cluster == "C00254")
        {
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            write(0u, 0x39512647u);
            write(8u, 0x40u);
            write(12u, kObject + 0x100u);
            if (cluster == "C00254")
                write(4u, kCloseFlags[variant]);
            else
            {
                const auto text = [ram](uint32_t offset, std::string_view value) {
                    if (!value.empty())
                        std::memcpy(ram + kObject + offset, value.data(), value.size());
                    ram[kObject + offset + value.size()] = 0u;
                };
                write(4u, variant == 0u ? 0u : 1u);
                write(0x108u, kObject + 0x180u);
                write(0x110u, variant == 1u ? 0u : kSections.size());
                for (uint32_t j = 0; j < kSections.size(); ++j)
                {
                    uint32_t hash = 0;
                    for (unsigned char ch : kSections[j])
                        hash = hash * 37u + ch;
                    const uint32_t offset = 0x180u + j * 12u;
                    const uint32_t name = 0x200u + j * 0x20u;
                    text(name, kSections[j]);
                    write(offset, hash);
                    write(offset + 4u, kObject + name);
                    write(offset + 8u, 100u + j);
                }
                text(0x50u, kSectionQueries[variant]);
                seedLowLane(5u, kObject + 0x50u);
            }
        }
        if (cluster == "C05620")
        {
            seedLowLane(4u, kObject + (variant ? 0x104u : 0x100u));
            seedLowLane(5u, variant ? 0xffffffff80005678ull : 4u);
            seedLowLane(6u, variant ? UINT64_MAX : 2u);
            seedLowLane(7u, variant ? 0xfffffffff2345678ull : kStdioData);
        }
        if (cluster == "C05624")
            seedLowLane(4u, kObject + variant * 4u);
        if (cluster == "C05549" || cluster == "C06061")
            seedLowLane(4u, kDoubleWordCases[variant].bits);
        if (cluster == "C05605")
        {
            const auto &input = kDoubleWordCases[variant];
            std::memcpy(ram + kObject + 0x170u, &input.bits, sizeof(input.bits));
            std::memcpy(ram + kObject + kUnpackedResult + 8u, &kUnpackedExponentSeed, sizeof(kUnpackedExponentSeed));
            std::memcpy(ram + kObject + kUnpackedResult + 0x10u, &kUnpackedFractionSeed, sizeof(kUnpackedFractionSeed));
            seedLowLane(4u, kObject + 0x170u);
            seedLowLane(5u, kObject + kUnpackedResult);
        }
        if (cluster == "C05718")
        {
            const auto &input = kLimbCompareCases[variant];
            const auto populate = [ram](uint32_t offset, uint32_t count, const auto &words) {
                std::memcpy(ram + kObject + offset + 0x10u, &count, sizeof(count));
                std::memcpy(ram + kObject + offset + 0x14u, words.data(), words.size() * sizeof(words[0]));
            };
            populate(0x200u, input.leftCount, input.left);
            populate(0x280u, input.rightCount, input.right);
            seedLowLane(4u, kObject + 0x200u);
            seedLowLane(5u, kObject + 0x280u);
        }
        if (cluster == "C06062")
            std::memcpy(ram + kData_ReentVar, &kReentCases[variant], sizeof(uint32_t));
        if (cluster == "C05701" || cluster == "C05703")
        {
            seedLowLane(4u, kReentCases[variant]);
            std::memcpy(ram + kData_ReentVar, &kReentCases[variant], sizeof(uint32_t));
        }
        if (cluster == "C05726" || cluster == "C05727")
            seedLowLane(4u, kDoubleClassCases[variant].bits);
        if (cluster == "C05688")
        {
            const auto &input = kExponentCases[variant];
            seedLowLane(4u, kObject + kExponentOutput);
            seedLowLane(5u, static_cast<uint64_t>(static_cast<int64_t>(input.exponent)));
            seedLowLane(6u, input.expected.front());
        }

        if (cluster == "C01803")
        {
            const auto &input = kLoaderCases[variant];
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            const auto at = [&](uint32_t offset, uint32_t value) { write(kObject + offset, value); };
            const auto text = [ram](uint32_t address, std::string_view value) {
                if (!value.empty())
                    std::memcpy(ram + address, value.data(), value.size());
                ram[address + value.size()] = 0u;
            };

            // A live record buffer followed by a free block for resize and text allocations.
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + 0x200u);
            write(kDefaultHeap + 0x24u, 0x2b0u);
            write(kDefaultHeap + 0x28u, kObject + 0x320u);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x30u, 0x100u);
            write(kDefaultHeap + 0x34u, 0x110u);
            write(kDefaultHeap + 0x38u, 1u);
            write(kDefaultHeap + 0x3cu, 0x180u);
            write(kDefaultHeap + 0x40u, 0x190u);
            write(kDefaultHeap + 0x44u, 0x180u);
            write(kDefaultHeap + 0x48u, 1u);
            write(kAllocatorDebug[GA2_DISC], UINT32_MAX);
            write(kAllocatorDebug[GA2_DISC] + 4u, 0u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            write(kRecordLabels[GA2_DISC], kObject + 0x1a00u);
            write(kRecordLabels[GA2_DISC] + 4u, kObject + 0x1a20u);
            const auto block = [&](uint32_t offset, uint32_t previous, uint32_t size, uint32_t type) {
                at(offset, previous);
                at(offset + 4u, size);
                at(offset + 8u, type);
                at(offset + 12u, size);
            };
            block(0x200u, 0u, 0x100u, 2u);
            block(0x310u, 0x100u, 0x180u, 3u);
            block(0x4a0u, 0x180u, 0u, 1u);
            for (unsigned i = 0; i < 3u; ++i)
                at(0x320u + 4u * i, 0u);
            at(0x32cu, 0x180u);
            at(kLoaderObject + 4u, kLoaderStringSeed);
            at(kLoaderObject + 12u, kObject + kAssignOld);
            at(kLoaderObject + 16u, kObject + kAssignOld + input.initial * kRecordStride);
            at(kLoaderObject + 20u, kObject + kAssignOld + input.capacity * kRecordStride);

            at(kLoaderTree + 4u, kObject + 0x740u);
            at(0x744u, kObject + kLoaderRoot);
            at(0x748u, kObject + kLoaderRoot);
            at(kLoaderRoot + 8u, kObject + kLoaderNode);
            at(kLoaderRoot + 12u, 0u);
            at(kLoaderRoot + 16u, 12u);
            at(kLoaderRoot + 20u, kLoaderMissing);
            at(kLoaderNode + 8u, 0u);
            at(kLoaderNode + 12u, 0u);
            at(kLoaderNode + 16u, 8u);
            at(kLoaderNode + 20u, kLoaderFound);

            constexpr uint32_t priorities[]{0x2e0290u, 0x2fd580u, 0x2e1f30u, 0x30bbb0u, 0x2fe9b0u};
            text(priorities[GA2_DISC], "PRIORITY");
            text(priorities[GA2_DISC] + 0x10u, "NUM");
            at(kLoaderReader + 4u, input.closed ? 1u : 3u);
            at(kLoaderReader + 8u, 0u);
            at(kLoaderReader + 12u, kObject + 0x800u);
            at(0x808u, kObject + 0x830u);
            at(0x80cu, kObject + 0x860u);
            at(0x810u, 1u);
            at(0x838u, 0u);
            unsigned entries = 0;
            const auto add = [&](uint32_t id, std::string_view name, std::string_view value) {
                const uint32_t record = 0x860u + entries * 20u;
                const uint32_t str = 0x980u + entries * 0x40u;
                uint32_t hash = 0;
                for (unsigned char ch : name)
                    hash = hash * 37u + ch;
                text(kObject + str, name);
                text(kObject + str + 0x10u, value);
                at(record, hash);
                at(record + 4u, id);
                at(record + 8u, kObject + str);
                at(record + 12u, kObject + str + 0x10u);
                ++entries;
            };
            if (input.priority)
                add(0x100u, "PRIORITY", "17");
            constexpr std::array<std::string_view, 4> counts{"0", "1", "2", "3"};
            add(0x101u, "NUM", counts[input.count]);
            for (unsigned i = 0; i < input.count; ++i)
                add(i, "TUPLE", kLoaderTuples[i]);
            for (unsigned i = 0; i < input.count; ++i)
                if (input.strings & (1u << i))
                    add(input.count + i, "TEXT", variant == 5u ? "" : kLoaderStrings[i]);
            at(0x814u, entries);

            seedLowLane(4, kObject + kLoaderObject);
            seedLowLane(5, kObject + kLoaderReader);
            seedLowLane(6, kObject + kLoaderTree);
        }
        if (cluster == "C00241" || cluster == "C00263")
        {
            const bool list = cluster == "C00241";
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            const auto text = [ram](uint32_t offset, std::string_view value) {
                if (!value.empty())
                    std::memcpy(ram + kObject + offset, value.data(), value.size());
                ram[kObject + offset + value.size()] = 0u;
            };
            const auto hash = [](std::string_view value) {
                uint32_t result{};
                for (unsigned char ch : value)
                    result = result * 37u + ch;
                return result;
            };
            write(4u, variant == 0u ? 1u : 3u);
            write(8u, 0u);
            write(12u, kObject + 0x100u);
            write(0x108u, kObject + 0x180u);
            write(0x10cu, kObject + 0x200u);
            write(0x110u, 2u);
            write(0x114u, 3u);
            write(0x188u, 0u);
            write(0x194u, 2u);
            for (uint32_t j = 0; j < 2u; ++j)
            {
                const auto name = j == 0 ? std::string_view("OTHER") : std::string_view("VALUE");
                const uint32_t at = 0x200u + j * 20u;
                const uint32_t nameOffset = 0x300u + j * 0x20u;
                text(nameOffset, name);
                write(at, hash(name));
                write(at + 4u, 156u + j);
                write(at + 8u, kObject + nameOffset);
                write(at + 12u, kObject + 0x400u);
            }
            text(0x400u, list ? kIndexedLists[variant].text : kIndexedScalars[variant].text);
            text(0x40u, variant == 1u ? "MISSING" : "VALUE");
            seedLowLane(4u, kObject);
            seedLowLane(5u, list ? (variant == 1u ? 158u : 157u) : kObject + 0x40u);
            seedLowLane(6u, list ? kObject + kIndexedOutput : kIndexedDefault);
            if (list)
            {
                seedLowLane(7u, kIndexedLists[variant].capacity);
                for (uint32_t j = 0; j < 3u; ++j)
                    write(kIndexedOutput + j * 4u, kIndexedSentinel);
            }
        }

        if (parseLong(cluster))
        {
            const auto &input = parseLongCase(cluster, variant);
            if (!input.text.empty())
                std::memcpy(ram + kObject + kParseText, input.text.data(), input.text.size());
            ram[kObject + kParseText + input.text.size()] = 0u;
            const uint32_t reent = kObject + kParseErrno;
            const bool wrapper = cluster == "C05680" || cluster == "C05682";
            if (!wrapper)
                seedLowLane(4u, reent);
            const unsigned args = wrapper ? 4u : 5u;
            seedLowLane(args, kObject + kParseText);
            seedLowLane(args + 1u, input.saveEnd ? kObject + kParseEnd : 0u);
            seedLowLane(args + 2u, input.base);
        }

        if (cluster == "C06055" || cluster == "C06056")
        {
            constexpr uint32_t quotientTables[]{0x4e6018u, 0x503be8u, 0x4e7cb8u, 0x512458u, 0x505078u};
            const bool remainder = cluster == "C06056";
            const uint32_t table = quotientTables[GA2_DISC] + (remainder ? 0x100u : 0u);
            for (unsigned byte = 0u; byte < 256u; ++byte)
                ram[table + byte] = static_cast<uint8_t>(std::bit_width(byte));
            const bool zeroFrame = remainder && variant >= kQuotientCases.size();
            const auto &input = zeroFrame ? kRemainderZeroFrameCases[variant - kQuotientCases.size()] :
                                             kQuotientCases[variant];
            seedLowLane(4, input.numerator);
            seedLowLane(5, input.divisor);
            if (zeroFrame)
            {
                seedLowLane(29, 16u);
                std::memcpy(ram, &kRemainderFrameSentinel, sizeof(kRemainderFrameSentinel));
            }
            if (!input.divisor)
                initial.cop0_status = kHeapEieClear;
        }

        if (cluster == "C05508")
        {
            const auto &input = kMultiplyCases[variant];
            seedLowLane(4, input.left);
            seedLowLane(5, input.right);
        }

        if (cluster == "C05673")
        {
            const auto &input = kStrlenCases[variant];
            std::memset(ram + kObject + input.offset, 0xe3, input.length + 1u);
            ram[kObject + input.offset + input.length] = 0u;
            seedLowLane(4, kObject + input.offset);
        }
        if (cluster == "C00262")
        {
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            write(4u, variant == 0u ? 1u : 3u);
            write(8u, variant == 3u || variant == 5u ? 1u : 0u);
            write(12u, kObject + 0x100u);
            write(0x108u, kObject + 0x180u);
            write(0x10cu, kObject + 0x200u);
            write(0x110u, 2u);
            write(0x114u, 5u);
            write(0x188u, 0u);
            write(0x194u, variant == 5u ? 5u : 3u);
            for (uint32_t i = 0u; i < 5u; ++i)
            {
                write(0x204u + i * 20u, i * 4u + 3u);
                write(0x20cu + i * 20u, kObject + 0x300u + i * 8u);
            }
            constexpr std::array<int32_t, 6> keys{3, 3, 11, 19, 15, 19};
            seedLowLane(4, kObject);
            seedLowLane(5, keys[variant]);
            seedLowLane(6, kObject + 0x340u);
        }
        if (cluster == "C06405" || cluster == "C06541")
        {
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            write(4u, kObject + 0x180u);
            write(0x184u, variant == 0u ? 0u : kObject + 0x200u);
            write(0x208u, kObject + 0x240u);
            write(0x20cu, kObject + 0x280u);
            write(0x210u, 8u);
            write(0x248u, 0u);
            write(0x24cu, 0u);
            write(0x250u, static_cast<uint32_t>(-5));
            write(0x288u, 0u);
            write(0x28cu, 0u);
            write(0x290u, 21u);
            write(0x100u, kIntFindKeys[variant]);
            seedLowLane(4, kObject + 0x104u);
            seedLowLane(5, kObject);
            seedLowLane(6, kObject + 0x100u);
        }
        if (cluster == "C06418" || cluster == "C06419" || cluster == "C06420" || cluster == "C06422")
        {
            std::memset(ram, 0x6e, out.lowRam.size());
            const uint32_t count = variant == 0u ? 0u : variant == 1u ? 1u : 2u;
            const uint32_t from = kObject + kRecordData;
            const uint32_t to = variant == 3u ? 0u : kObject + 0x1c04u;
            for (uint32_t i = 0u; i < count * kRecordStride; ++i)
                ram[from + i] = moveByte(i);
            if (cluster == "C06418" || cluster == "C06420")
            {
                seedLowLane(4, to);
                seedLowLane(5, cluster == "C06420" ? count : to + count * kRecordStride);
                seedLowLane(6, from);
            }
            else
            {
                seedLowLane(4, from);
                seedLowLane(5, from + count * kRecordStride);
                seedLowLane(6, to);
            }
        }
        if (cluster == "C01802")
        {
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + 0x200u);
            write(kDefaultHeap + 0x24u, 0x1c0u);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x30u, 0x180u);
            write(kDefaultHeap + 0x34u, 0x1b0u);
            write(kDefaultHeap + 0x38u, 3u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            for (uint32_t i = 0u; i < 3u; ++i)
            {
                const uint32_t header = kObject + 0x200u + i * 0x90u;
                write(header, i ? 0x80u : 0u);
                write(header + 4u, 0x80u);
                write(header + 8u, 2u);
                write(header + 12u, 0x80u);
            }
            write(kObject + 0x3b0u, 0x80u);
            write(kObject + 0x3b8u, 1u);
            write(kObject + 0x3bcu, 0u);
            const uint32_t start = variant >= 2u ? kObject + 0x330u : 0u;
            write(kObject + 0x214u, variant & 1u ? kObject + 0x2a0u : 0u);
            write(kObject + 0x21cu, start);
            write(kObject + 0x220u, start ? start + kRecordStride * 3u : 0u);
            seedLowLane(4, kObject + 0x210u);
            seedLowLane(5, variant == 3u ? 0x100000001ull : 0u);
        }
        if (cluster == "C03209")
        {
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + 0x200u);
            write(kDefaultHeap + 0x24u, 0xb0u);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x30u, 0x80u);
            write(kDefaultHeap + 0x34u, 0xa0u);
            write(kDefaultHeap + 0x38u, 2u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            for (uint32_t i = 0u; i < 2u; ++i)
            {
                const uint32_t address = kObject + 0x200u + i * 0x50u;
                write(address, i ? 0x40u : 0u);
                write(address + 4u, 0x40u);
                write(address + 8u, 2u);
                write(address + 12u, 0x40u);
            }
            write(kObject + 0x2a0u, 0x40u);
            write(kObject + 0x2a8u, 1u);
            write(kObject + 0x2acu, 0u);
            const uint32_t begin = variant == 0u ? 0u : kObject + 0x260u;
            write(kObject + 0x214u, begin);
            write(kObject + 0x218u, begin + (variant >= 2u ? 0x20u : 0u));
            seedLowLane(4, kObject + 0x210u);
            seedLowLane(5, variant == 3u ? 0x100000001ull : 0u);
        }
        if (deletingWrapper(cluster) || cluster == "C00797" || cluster == "C00219" || cluster == "C00662")
        {
            const auto write = [ram](uint32_t address, uint32_t value) {
                std::memcpy(ram + address, &value, sizeof(value));
            };
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            write(kDefaultHeap - 0xa0u, 0u);
            write(kDefaultHeap + 0x20u, kObject + 0x200u);
            write(kDefaultHeap + 0x24u, 0x120u);
            write(kDefaultHeap + 0x2cu, 1u);
            write(kDefaultHeap + 0x30u, 0x100u);
            write(kDefaultHeap + 0x34u, 0x110u);
            write(kDefaultHeap + 0x38u, 1u);
            write(kAllocatorDebug[GA2_DISC] + 8u, 0u);
            write(kObject + 0x200u, 0u);
            write(kObject + 0x204u, 0x100u);
            write(kObject + 0x208u, 2u);
            write(kObject + 0x20cu, 0x100u);
            write(kObject + 0x310u, 0x100u);
            write(kObject + 0x318u, 1u);
            write(kObject + 0x31cu, 0u);
            constexpr std::array<uint64_t, 3> flags{0u, 0x100000001ull, 0x80000002ull};
            seedLowLane(4, kObject + 0x210u);
            if (deletingWrapper(cluster))
                seedLowLane(5, flags[variant]);
            if (cluster == "C00797" || cluster == "C00662")
            {
                const uint32_t field = cluster == "C00797" ? 8u : 4u;
                write(kObject + kListOwner + field, variant == 1u ? kObject + 0x210u : 0u);
                seedLowLane(4, kObject + kListOwner);
            }
            if (cluster == "C00219")
            {
                std::memset(ram + kReleaseRecord, 0x63, out.releaseRecord.size());
                write(kReleaseRecord, variant == 0u ? 0u : 1u);
                write(kReleaseRecord + 0xcu, kObject + 0x210u);
                write(kReleaseRecord + 0x10u, variant == 1u ? 2u : 1u);
                write(kReleaseRecord + 0x14u, kDefaultHeap);
                seedLowLane(4, variant == 3u ? 0x100000001ull : 1u);
            }
        }
        if (cluster == "C00014" || releaseWrapper(cluster))
        {
            const bool wrapper = releaseWrapper(cluster);
            const unsigned releaseVariant = releaseCase(cluster, variant);
            const auto &input = kHeapFreeCases[wrapper ? (releaseVariant == 2u ? 4u : 0u) : variant];
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            const auto heap = [&](uint32_t offset, uint32_t base, uint32_t child, uint32_t sibling) {
                write(offset + 0x14u, child ? kObject + child : 0u);
                write(offset + 0x18u, sibling ? kObject + sibling : 0u);
                write(offset + 0x20u, kObject + base);
                write(offset + 0x24u, input.span);
                write(offset + 0x28u, 0u);
                write(offset + 0x2cu, 1u);
                write(offset + 0x30u, input.requested);
                write(offset + 0x34u, 0xb0u);
                write(offset + 0x38u, 2u);
                for (uint32_t field = 0x3cu; field <= 0x68u; field += 4u)
                    write(offset + field, 0u);
                write(offset + 0x64u, variant == 8u ? 8u : 0u);
                write(offset + 0x68u, std::bit_cast<uint32_t>(variant == 8u ? 50.f : 0.5f));
            };
            heap(0u, 0x180u, input.child, 0u);
            if (input.child)
                heap(input.child, input.releasedHeap == input.child ? 0x180u : 0x550u, 0u, input.second);
            if (input.second)
                heap(input.second, 0x180u, 0u, 0u);
            write(kCoalesceCurrent, 0u);
            write(kCoalesceCurrent + 4u, 0x50u);
            write(kCoalesceCurrent + 8u, input.redirected ? 0x01000002u : 2u);
            write(kCoalesceCurrent + 0x0cu, 0x80u);
            if (input.padding)
                write(input.pointer - 8u, 0x32u);
            write(kCoalesceNext, 0x80u);
            write(kCoalesceNext + 8u, input.mergeNext ? 3u : 1u);
            write(kCoalesceNext + 0x0cu, 0xa0u);
            if (input.mergeNext)
            {
                write(kCoalesceEnd, 0xa0u);
                write(kCoalesceEnd + 8u, 1u);
                write(kCoalesceEnd + 0x0cu, 0u);
                for (uint32_t link = 0x10u; link < 0x1cu; link += 4u)
                    write(kCoalesceNext + link, 0u);
                write(kCoalesceNext + 0x1cu, 0xa0u);
                write(0x28u, kObject + kCoalesceNext + 0x10u);
                write(0x3cu, 0xa0u);
                write(0x40u, 0xb0u);
                write(0x44u, 0xa0u);
                write(0x48u, 1u);
            }
            const uint32_t fill = input.fill;
            std::memcpy(ram + kAllocatorDebug[GA2_DISC] + 8u, &fill, sizeof(fill));
            seedLowLane(5, kObject + input.pointer);
            if (wrapper)
            {
                if (releaseVariant == 0u)
                {
                    seedLowLane(2, kNullReleaseResult);
                    seedLowLane(5, 0u);
                }
                const uint32_t secondary = releaseVariant >= 4u ? kObject + 0x80u : 0u;
                const uint32_t secondarySlot = kDefaultHeap - 0xa0u;
                std::memcpy(ram + secondarySlot, &secondary, sizeof(secondary));
                if (releaseVariant >= 3u)
                {
                    std::memcpy(ram + kDefaultHeap, ram + kObject, out.defaultHeap.size());
                    seedLowLane(4, kDefaultHeap);
                }
                if (secondary)
                    heap(0x80u, 0x180u, 0u, 0u);
                if (releaseVariant == 5u)
                    write(kCoalesceCurrent + 8u, 0x02000002u);
                if (cluster == "C00060" || cluster == "C00062")
                    seedLowLane(4, releaseVariant == 0u ? 0u : kObject + input.pointer);
            }
            initial.f[0] = 7.f;
            initial.f[1] = -9.f;
            initial.fcr31 = 0x800000u;
        }
        if (cluster == "C00011")
        {
            const bool left = (variant & 1u) != 0;
            const bool right = (variant & 2u) != 0;
            const uint32_t fill = (variant & 4u) != 0;
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            const auto block = [&](uint32_t offset, uint32_t backward, uint32_t flag, uint32_t size) {
                write(offset, backward);
                write(offset + 8u, flag);
                write(offset + 12u, size);
            };
            const auto node = [&](uint32_t offset, uint32_t parent, uint32_t child, uint32_t size) {
                write(offset + 16u, parent);
                write(offset + 20u, 0u);
                write(offset + 24u, child);
                write(offset + 28u, size);
            };
            const uint32_t leftNode = kObject + kCoalescePrevious + 16u;
            const uint32_t rightNode = kObject + kCoalesceNext + 16u;
            block(kCoalescePrevious, 0u, left ? 3u : 2u, 0x60u);
            block(kCoalesceCurrent, variant == 8u ? 0u : 0x60u, 0xab546592u, 0x80u);
            block(kCoalesceNext, 0x80u, right ? 3u : 2u, 0xa0u);
            block(kCoalesceEnd, 0xa0u, 1u, 0u);
            if (left)
                node(kCoalescePrevious, 0u, right ? rightNode : 0u, 0x60u);
            if (right)
                node(kCoalesceNext, left ? leftNode : 0u, 0u, 0xa0u);
            write(0x28u, left ? leftNode : right ? rightNode : 0u);
            write(0x3cu, (left ? 0x60u : 0u) + (right ? 0xa0u : 0u));
            write(0x40u, (left ? 0x70u : 0u) + (right ? 0xb0u : 0u));
            write(0x44u, 0xffffu);
            write(0x48u, unsigned(left) + unsigned(right));
            std::memcpy(ram + kAllocatorDebug[GA2_DISC] + 8u, &fill, sizeof(fill));
            seedLowLane(5, kObject + kCoalesceCurrent);
        }
        if (cluster == "C05671")
        {
            const auto &input = kStringCases[variant];
            uint8_t *first = ram + kObject + input.first;
            uint8_t *second = ram + kObject + input.second;
            std::memset(first, 0, 64u);
            std::memset(second, 0, 64u);
            for (uint32_t i = 0u; i < input.length; ++i)
                first[i] = second[i] = static_cast<uint8_t>('a' + i % 23u);
            second[input.differentAt] = input.replacement;
            seedLowLane(4, kObject + input.first);
            seedLowLane(5, kObject + input.second);
        }
        if (cluster == "C00013" || cluster == "C00022" || cluster == "C00023" || cluster == "C00025" ||
            cluster == "C00059" || cluster == "C00061" || cluster == "C00048" || cluster == "C04484" ||
            cluster == "C00063" || cluster == "C00422" || cluster == "C03500" ||
            recordCopy(cluster) || nestedRecordCopy(cluster))
        {
            const bool rangeInit = cluster == "C00048";
            const bool nested = nestedRecordCopy(cluster);
            const bool records = recordCopy(cluster) || nested;
            const auto &input = records ? kHeapAllocations[variant == 5u ? 5u : 0u] : allocationCase(cluster, variant);
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            const uint32_t heap = input.redirect ? 0x80u : 0u;
            if (input.redirect)
            {
                write(0x0cu, kObject + heap);
                write(0x2cu, 0u);
            }
            write(heap + 0x20u, kObject + (input.empty ? 0x390u : 0x200u));
            write(heap + 0x24u, input.empty ? 0x10u : 0x1a0u);
            write(heap + 0x28u, input.empty ? 0u : kObject + 0x210u);
            write(heap + 0x2cu, 1u);
            for (uint32_t offset = 0x30u; offset <= 0x6cu; offset += 4u)
                write(heap + offset, 0u);
            write(heap + 0x3cu, input.empty ? 0u : 0x180u);
            write(heap + 0x40u, input.empty ? 0u : 0x190u);
            write(heap + 0x44u, input.empty ? 0u : 0x180u);
            write(heap + 0x48u, input.empty ? 0u : 1u);
            write(heap + 0x5cu, 0xffffu);
            write(heap + 0x60u, 0xffffu);
            write(0x200u, 0u);
            write(0x204u, 0u);
            write(0x208u, 3u);
            write(0x20cu, 0x180u);
            write(0x210u, 0u);
            write(0x214u, 0u);
            write(0x218u, 0u);
            write(0x21cu, 0x180u);
            write(0x390u, input.empty ? 0u : 0x180u);
            write(0x398u, 1u);
            write(0x39cu, 0u);
            const int32_t mode = input.label ? 0 : -1;
            const uint32_t fill = input.fill;
            std::memcpy(ram + kAllocatorDebug[GA2_DISC], &mode, sizeof(mode));
            std::memcpy(ram + kAllocatorDebug[GA2_DISC] + 4u, &fill, sizeof(fill));
            if (input.label)
            {
                std::memset(ram + kAllocatorDebugName[GA2_DISC], 0, 16u);
                std::memset(ram + kObject + input.label, 0, 16u);
                ram[kAllocatorDebugName[GA2_DISC]] = 'a';
                ram[kObject + input.label] = 'b';
            }
            seedLowLane(5, input.bytes);
            seedLowLane(6, input.alignment);
            seedLowLane(7, input.label ? kObject + input.label : 0u);
            seedLowLane(10, input.fromEnd);
            seedLowLane(11, 0u);
            if (cluster == "C00022" || cluster == "C00023" || cluster == "C00025")
            {
                seedLowLane(10, 1u);
                seedLowLane(11, 0x80000000u);
            }
            if (cluster == "C00059" || cluster == "C00061" || cluster == "C04484" || cluster == "C00063" ||
                cluster == "C00422" || cluster == "C03500")
            {
                std::memcpy(ram + kDefaultHeap, ram + kObject, out.defaultHeap.size());
                seedLowLane(4, input.bytes);
            }
            if (cluster == "C00063")
            {
                constexpr std::array<uint64_t, 5> directions{0u, 1u, 0x100000001ull, 1u, 1u};
                seedLowLane(5, directions[variant]);
            }
            if (cluster == "C00422" || cluster == "C03500")
            {
                std::memset(ram, 0x6e, out.lowRam.size());
                if (cluster == "C00422")
                {
                    const uint32_t label = 0u;
                    std::memcpy(ram + kListLabels[GA2_DISC], &label, sizeof(label));
                    const uint32_t sentinel = kObject + kListSentinel;
                    const uint32_t next = variant == 0u ? sentinel : kObject + kListNext;
                    write(kListOwner + 0x2cu, sentinel);
                    write(kListSentinel, sentinel);
                    write(kListSentinel + 4u, next);
                    write(kListNext, sentinel);
                    seedLowLane(4, kObject + kListOwner);
                    seedLowLane(5, kListPayload);
                }
                else
                    seedLowLane(4, variant == 0u ? 3u : variant == 1u ? 0u : 7u);
            }
            if (cluster == "C04484")
            {
                const uint32_t count = kAllocationCounterSeeds[variant];
                std::memcpy(ram + kAllocationCounters[GA2_DISC], &count, sizeof(count));
            }
            if (rangeInit)
            {
                std::memcpy(ram + kDefaultHeap, ram + kObject, out.defaultHeap.size());
                const uint32_t label = 0u;
                std::memcpy(ram + kDefaultHeap + 0x90u, &label, sizeof(label));
                seedLowLane(4, kObject + kHeapRangeObject);
                seedLowLane(5, kHeapRangeArgument);
            }
            if (records)
            {
                std::memcpy(ram + kDefaultHeap, ram + kObject, out.defaultHeap.size());
                std::memset(ram, 0x6e, out.lowRam.size());
                const uint32_t label = kObject + 0x1a00u;
                std::memcpy(ram + kRecordLabels[GA2_DISC], &label, sizeof(label));
                std::memcpy(ram + kRecordLabels[GA2_DISC] + 4u, &label, sizeof(label));
                const uint32_t count = variant == 0u ? 0u : variant == 2u || variant == 3u ? 2u : 1u;
                const uint32_t destination = variant == 4u ? 0u : kObject + kRecordDestination;
                for (uint32_t i = 0u; i < 2u; ++i)
                {
                    const uint32_t descriptor = kRecordSource + 0x18u * i;
                    const uint32_t data = i ? kRecordData2 : kRecordData;
                    const uint32_t elements = variant == 1u ? 0u : i ? 1u : 2u;
                    write(descriptor, 0x11345678u + i);
                    write(descriptor + 4u, 0xf0e6d827u + i);
                    write(descriptor + 0xcu, kObject + data);
                    write(descriptor + 0x10u, kObject + data + elements * kRecordStride);
                    for (uint32_t byte = 0u; byte < elements * kRecordStride; ++byte)
                        ram[kObject + data + byte] = moveByte(byte + 0x40u * i);
                    if (nested)
                    {
                        const uint32_t parent = kRecordParent + 0x14u * i;
                        write(parent, 0x7739c22bu + i);
                        write(parent + 8u, kObject + descriptor);
                        write(parent + 12u, kObject + descriptor + (variant == 1u ? 0u : 0x18u));
                    }
                }
                const uint32_t source = kObject + (nested ? kRecordParent : kRecordSource);
                if (cluster == "C06412" || cluster == "C06416")
                {
                    seedLowLane(4, destination);
                    seedLowLane(5, count);
                    seedLowLane(6, source);
                }
                else
                {
                    seedLowLane(4, source);
                    seedLowLane(5, source + count * (nested ? 0x14u : 0x18u));
                    seedLowLane(6, destination);
                }
            }
        }
        if (cluster == "C03738")
        {
            constexpr uint32_t manager = kObject + 0x200u;
            const uint32_t drawable = variant == 4 ? 0u : kObject + 0x100u;
            const int32_t count = variant == 0 ? 1 : -1;
            const uint32_t flags = variant == 1 ? 1u : variant == 2 ? 2u : 0u;
            std::memcpy(ram + kObject, &manager, sizeof(manager));
            std::memcpy(ram + kObject + 4u, &drawable, sizeof(drawable));
            std::memcpy(ram + kObject + 8u, &count, sizeof(count));
            if (drawable)
                std::memcpy(ram + drawable + 0x10u, &flags, sizeof(flags));
        }
        if (cluster == "C01450" || cluster == "C01449")
        {
            struct KeyCase
            {
                int64_t keyA, keyB;
                int32_t fallbackA, storedA, fallbackB, storedB;
            };
            constexpr std::array keyCases{
                KeyCase{5, 7, 0, 5, 0, 7},
                KeyCase{5, 7, 5, 4, 7, 12},
                KeyCase{5, 7, 5, 9, 7, 12},
                KeyCase{5, 7, 3, 4, 7, 12},
                KeyCase{4, 7, 4, 4, 3, 12},
                KeyCase{0x100000005ll, 0x200000007ll, 5, 5, 7, 7},
                KeyCase{-1, -2, 0, -1, 0, -2},
            };
            const auto &input = keyCases[variant];
            seedLowLane(5, input.keyA);
            seedLowLane(6, input.keyB);
            seedLowLane(7, 0x12345678u);
            const std::array words{input.fallbackA, input.storedA, input.fallbackB, input.storedB};
            std::memcpy(ram + kObject + 0x0cu, words.data(), sizeof(words));
        }
        if (cluster == "C01603" || cluster == "C01604")
        {
            constexpr std::array<uint32_t, 3> offsets{0u, 0x10u, 3u};
            seedLowLane(4, kObject + offsets[variant]);
        }
        if (cluster == "C05643")
        {
            seedLowLane(4, kObject + (variant == kFillSizes.size() - 1 ? 3u : 0u));
            seedLowLane(5, 0x123456abu);
            seedLowLane(6, kFillSizes[variant]);
        }
        if (cluster == "C06787")
            seedLowLane(4, kObject + kSaveInitOffsets[variant]);
        if (cluster == "C01562" || cluster == "C01579" || cluster == "C01560" || cluster == "C01545")
            seedLowLane(4, kObject + kSaveResetOffsets[variant]);
        if (cluster == "C00044")
        {
            constexpr std::array<uint64_t, 4> arguments{0u, kObject, kObject, 0x100000000ull + kObject};
            constexpr std::array<uint32_t, 4> members{0u, 0u, 0x80010203u, 0x01234567u};
            seedLowLane(4, arguments[variant]);
            std::memcpy(ram + kObject + 0x50u, &members[variant], sizeof(members[variant]));
        }
        if (leaf.insertionLabel)
        {
            const bool empty = variant == 1u;
            const bool spare = variant == 0u;
            const auto write = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kObject + offset, &value, sizeof(value));
            };
            const auto setHeap = [ram](uint32_t offset, uint32_t value) {
                std::memcpy(ram + kDefaultHeap + offset, &value, sizeof(value));
            };
            const uint32_t old = empty ? 0u : kObject + kInsertOld;
            const uint32_t freeHeader = empty ? 0x200u : 0x250u;
            const uint32_t freeSize = empty ? 0x180u : 0x130u;
            std::memset(ram + kDefaultHeap, 0, out.defaultHeap.size());
            setHeap(0x20u, kObject + 0x200u);
            setHeap(0x24u, 0x1a0u);
            setHeap(0x28u, kObject + freeHeader + 16u);
            setHeap(0x2cu, 1u);
            setHeap(0x30u, empty ? 0u : 0x40u);
            setHeap(0x34u, empty ? 0u : 0x50u);
            setHeap(0x38u, empty ? 0u : 1u);
            setHeap(0x3cu, freeSize);
            setHeap(0x40u, freeSize + 16u);
            setHeap(0x44u, freeSize);
            setHeap(0x48u, 1u);
            write(freeHeader, empty ? 0u : 0x40u);
            write(freeHeader + 4u, 0u);
            write(freeHeader + 8u, 3u);
            write(freeHeader + 12u, freeSize);
            for (uint32_t offset = 16u; offset < 28u; offset += 4u)
                write(freeHeader + offset, 0u);
            write(freeHeader + 28u, freeSize);
            write(0x390u, freeSize);
            write(0x398u, 1u);
            write(0x39cu, 0u);
            if (!empty)
            {
                write(0x200u, 0u);
                write(0x204u, 0x40u);
                write(0x208u, 2u);
                write(0x20cu, 0x40u);
                for (uint32_t i = 0u; i < kInsertElements.size(); ++i)
                    write(kInsertOld + i * 4u, kInsertElements[i]);
            }
            write(kInsertDescriptor + 4u, old);
            write(kInsertDescriptor + 8u, old + (empty ? 0u : 16u));
            write(kInsertDescriptor + 12u, old + (empty ? 0u : spare ? 32u : 16u));
            write(kInsertValue, kInsertedValue);
            const uint32_t secondary = 0u;
            std::memcpy(ram + kDefaultHeap - 0xa0u, &secondary, sizeof(secondary));
            const uint32_t label = kObject + 0x900u;
            std::memcpy(ram + leaf.insertionLabel, &label, sizeof(label));
            const int32_t disableDebug = -1;
            const uint64_t disableFills = 0u;
            std::memcpy(ram + kAllocatorDebug[GA2_DISC], &disableDebug, sizeof(disableDebug));
            std::memcpy(ram + kAllocatorDebug[GA2_DISC] + 4u, &disableFills, sizeof(disableFills));
            seedLowLane(4, kObject + kInsertDescriptor);
            seedLowLane(5, old + kInsertPositions[variant] * 4u);
            seedLowLane(6, kObject + kInsertValue);
        }
        if (cluster == "C05642" || cluster == "C05641")
        {
            const auto &input = variant == kMoveCases.size() ? kAlignedOverlap : kMoveCases[variant];
            seedLowLane(4, kObject + input.destination);
            seedLowLane(5, kObject + input.source);
            seedLowLane(6, input.bytes);
            for (uint32_t i = 0u; i < 0x100u; ++i)
                ram[kObject + i] = moveByte(i);
        }
        if (cluster == "C06078")
        {
            const auto &copy = kHeapCopies[variant];
            seedLowLane(4, kObject + copy.first);
            seedLowLane(5, kObject + copy.first + copy.bytes);
            seedLowLane(6, copy.destination);
            for (uint32_t i = 0u; i < 0x40u; ++i)
                ram[kObject + 0x100u + i] = static_cast<uint8_t>(i ^ 0xa7u);
        }
        if (cluster == "C05810" || cluster == "C05811")
        {
            seedLowLane(4, variant == 2 ? 0x100003343ull : 0x9000041u);
            seedLowLane(5, variant == 2 ? 0xffffffff80000103ull : 0x9000123u);
            initial.cop0_status = variant == 1 ? 0x80010000u : 0x80000000u;
            initial.cop0_taglo = variant == 2 ? 0x800000ffu : 0x090003ffu;
        }
        if (cluster == "C00005")
        {
            const auto &fill = kAllocatorFills[variant];
            seedLowLane(4, kObject + fill.offset);
            seedLowLane(5, kAllocatorFillWord);
            seedLowLane(6, fill.size);
            initial.cop0_status = fill.interrupts ? 0x80010000u : 0x80000000u;
            initial.cop0_taglo = 0x090003ffu;
        }
        if (cluster == "C04431")
        {
            constexpr std::array<int64_t, 8> counts{0, 1, 24, 25, 56, -1, 0x100000001ll, 25};
            seedLowLane(4, counts[variant]);
            seedLowLane(5, kObject);
            seedLowLane(6, variant == counts.size() - 1 ? kObject : kObject + 4u);
        }
        if (cluster == "C04432")
        {
            constexpr std::array<uint64_t, 4> counts{0u, 3u, 0xffffffffu, 0x100000001ull};
            seedLowLane(4, counts[variant]);
        }
        if (cluster == "C04433")
        {
            constexpr std::array<uint64_t, 4> modes{2u, 3u, 0x100000002ull, 0xffffffff80000000ull};
            seedLowLane(4, modes[variant]);
            std::memcpy(ram + kFileSoundModeWords[GA2_DISC], &kFileSoundSentinel, sizeof(kFileSoundSentinel));
        }
        if (cluster == "C03984" || cluster == "C03994" || cluster == "C01579" || cluster == "C01545")
        {
            if (cluster == "C03984")
                seedLowLane(4, kRecordKinds[variant]);
            else
                std::memcpy(ram + kSizeTables[GA2_DISC], kSizeInputs[variant].data(), sizeof(kSizeInputs[variant]));
            uint32_t *table = reinterpret_cast<uint32_t *>(ram + kRecordJumpTables[GA2_DISC]);
            for (unsigned i = 0; i < kRecordJumpOffsets.size(); ++i)
                table[i] = kRecordKindEntry + kRecordJumpOffsets[i];
        }
        if (cluster == "C03736" || cluster == "C07225")
        {
            constexpr uint32_t manager = kObject + 0x200u;
            constexpr uint32_t drawable = kObject + 0x100u;
            constexpr uint32_t event = kObject + 0x300u;
            constexpr uint32_t color = 0x91bc35e7u;
            constexpr int32_t durationMs = -1741;
            constexpr int32_t count = -3;
            const bool handler = cluster == "C07225";
            const uint32_t cg = kObject + (handler ? 0x78u : 0u);
            const uint32_t object = variant == (handler ? 6u : 4u) ? 0u : drawable;
            const uint32_t kind = handler ? (variant == 1 ? 3u : 1u) : variant;
            const uint32_t flags = handler ? (variant == 3 ? 1u : variant == 4 ? 2u : 0u) : 0u;
            const int32_t initialCount = handler && variant == 2 ? 1 : 0;
            std::memcpy(ram + cg, &manager, sizeof(manager));
            std::memcpy(ram + cg + 4u, &object, sizeof(object));
            std::memcpy(ram + cg + 8u, &initialCount, sizeof(initialCount));
            std::memcpy(ram + drawable + 8u, &kind, sizeof(kind));
            std::memcpy(ram + drawable + 0x10u, &flags, sizeof(flags));
            if (handler)
            {
                seedLowLane(6, variant >= 2 ? 0x100000000ull : 0u);
                seedLowLane(8, event);
                std::memcpy(ram + event, &color, sizeof(color));
                std::memcpy(ram + event + 4u, &durationMs, sizeof(durationMs));
                std::memcpy(ram + event + 8u, &count, sizeof(count));
            }
            else
            {
                seedLowLane(5, static_cast<int32_t>(color));
                seedLowLane(6, count);
                initial.f[12] = -1.741f;
            }
        }
        std::memset(ram + kStackScan, 0x6e, out.stack.size());
        std::memcpy(ram + kData_GamePtr_2cca6c_t27, &kObject, sizeof(kObject));

        if (!runtime.replaceFunction(leaf.pc, entry))
            return false;
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        if (releaseWrapper(cluster) || deletingWrapper(cluster) || cluster == "C00235" ||
            cluster == "C00797" || cluster == "C00219" || cluster == "C00662" || cluster == "C03209" ||
            cluster == "C01802" || cluster == "C06407" || cluster == "C06421" ||
            cluster == "C06410" || cluster == "C06423" || cluster == "C06406" || cluster == "C06409" ||
            cluster == "C06404" || cluster == "C01803")
        {
            runtime.memory().write32(kReleaseTimer + 0x10u, 0u);
            runtime.memory().write32(kReleaseTimer, kSeededTimer);
        }
        if (leaf.insertionLabel)
        {
            runtime.memory().write32(kReleaseTimer + 0x10u, 0u);
            runtime.memory().write32(kReleaseTimer, kInsertTimer);
        }
        std::array<uint8_t, 0x430> heapBefore{};
        if (heapSearch)
            std::memcpy(heapBefore.data(), ram + kObject, heapBefore.size());
        g_outcome = &out;
        scheduler.run();
        g_outcome = nullptr;
        if (heapSearch)
        {
            out.objectUnchanged = std::equal(heapBefore.begin(), heapBefore.end(), out.object.begin());
            if (kHeapSearchCases[variant].scratchpad)
                out.objectUnchanged &= std::equal(heapBefore.begin(), heapBefore.begin() + 0x40u,
                                                  runtime.memory().getScratchpad());
        }
        return out.halted;
    }

    bool checkHeapSearch(const StockLeaf &leaf, unsigned variant, const Outcome &out)
    {
        const auto &input = kHeapSearchCases[variant];
        const bool leftSearch = std::string_view(leaf.cluster) == "C00006";
        constexpr std::array<uint32_t, kHeapSearchCases.size()> leftResults{
            0u, kHeapRoot, kHeapLeft, kHeapLeft, 0u, 0u, kHeapRoot, 0u, 0u, 0u,
            kHeapLeft, kHeapRoot, 0u, kHeapLeft
        };
        const uint32_t expectedResult = !leftSearch && variant == 2u ? kHeapRoot : leftResults[variant];
        const uint32_t expectedEpc = input.trapBranch ? leaf.pc + input.trapBranch : 0u;
        const uint32_t expectedCause = input.trapBranch ? 0x80000024u : 0u;
        const uint32_t expectedStatus = kHeapEieClear | (input.trapBranch ? 2u : 0u);
        const auto &r = out.registers;
        const auto result = static_cast<uint32_t>(_mm_cvtsi128_si32(r.r[2]));
        std::printf("%s %s %s returned=%d v0=%08x pc=%08x epc=%08x cause=%08x status=%08x "
                    "hi=%016llx lo=%016llx cycles=%llu\n",
                    GA2_DISC_NAME, leaf.cluster, input.label, out.halted, result, r.pc,
                    r.cop0_epc, r.cop0_cause, r.cop0_status,
                    static_cast<unsigned long long>(r.hi), static_cast<unsigned long long>(r.lo),
                    static_cast<unsigned long long>(out.cycles));
        return out.halted && result == expectedResult && out.objectUnchanged &&
               r.cop0_epc == expectedEpc && r.cop0_cause == expectedCause && r.cop0_status == expectedStatus &&
               r.pc == kHalt && _mm_cvtsi128_si32(r.r[29]) == kStack && !r.in_delay_slot;
    }
}

int runW7LeafStockProof(std::string_view selected)
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize()) return 1;
    auto *ram = runtime.memory().getRDRAM();
    if (!ram || !runtime.registerFunction(kHalt, &halt)) return 1;
    for (const auto &continuation : kStockContinuations)
        if (!runtime.registerFunction(continuation.pc, continuation.body)) return 1;
    for (const auto &leaf : kStockLeaves)
        if (!runtime.registerFunction(leaf.pc, leaf.stock)) return 1;

    unsigned failures = 0;
    unsigned abiFailures = 0;
    unsigned timingFailures = 0;
    unsigned cases = 0;
    for (const auto &leaf : kStockLeaves)
    {
        const auto cluster = std::string_view(leaf.cluster);
        const bool heapSearch = cluster == "C00006" || cluster == "C00007";
        if (!selected.empty() && selected != cluster)
            continue;
        const unsigned variants = cluster == "C05643" ? kFillSizes.size() :
            heapSearch ? kHeapSearchCases.size() :
            cluster == "C00009" ? kHeapInserts.size() :
            cluster == "C00008" ? kHeapRemoves.size() :
            cluster == "C00013" ? kHeapAllocations.size() :
            cluster == "C00011" ? kHeapCoalesceCases :
            cluster == "C00014" ? kHeapFreeCases.size() :
            (cluster == "C00060" || cluster == "C00062") ? kDefaultReleaseCases.size() :
            (cluster == "C06422" || cluster == "C01802" || cluster == "C06418" ||
             cluster == "C06419" || cluster == "C06420") ? 4u :
            cluster == "C06407" ? kAssignCases.size() :
            cluster == "C06410" ? kOuterAssignCases.size() :
            cluster == "C06423" ? 3u :
            (cluster == "C06406" || cluster == "C06404") ? kOwnedInsertCases.size() :
            cluster == "C06409" ? kOwnedInsertCases.size() + 1u :
            cluster == "C05673" ? kStrlenCases.size() :
            cluster == "C00238" ? kNamedKeys.size() :
            cluster == "C00236" ? kSectionQueries.size() :
            cluster == "C00254" ? kCloseFlags.size() :
            (cluster == "C05620" || cluster == "C05624") ? 2u :
            (cluster == "C05726" || cluster == "C05727") ? kDoubleClassCases.size() :
            (cluster == "C05549" || cluster == "C06061" || cluster == "C05605") ? kDoubleWordCases.size() :
            cluster == "C05718" ? kLimbCompareCases.size() :
            cluster == "C05688" ? kExponentCases.size() :
            cluster == "C01803" ? kLoaderCases.size() :
            cluster == "C00241" ? kIndexedLists.size() :
            cluster == "C00263" ? kIndexedScalars.size() :
            cluster == "C05508" ? kMultiplyCases.size() :
            unsignedParse(cluster) ? kParseUnsignedCases.size() :
            parseLong(cluster) ? kParseLongCases.size() :
            cluster == "C06055" ? kQuotientCases.size() :
            cluster == "C06056" ? kQuotientCases.size() + kRemainderZeroFrameCases.size() :
            cluster == "C00262" ? 6u :
            (cluster == "C06405" || cluster == "C06541") ? kIntFindKeys.size() :
            cluster == "C00235" ? kHeapRefCases :
            (cluster == "C00219" || cluster == "C03209") ? 4u :
            (cluster == "C00797" || cluster == "C00662") ? 2u :
            releaseWrapper(cluster) ? kHeapFreeWrapperCases :
            cluster == "C00048" ? 2u :
            cluster == "C00023" ? kHeapBackWrapperCases.size() :
            (cluster == "C00022" || cluster == "C00025" || cluster == "C00063" ||
             cluster == "C00059" || cluster == "C00061") ? kHeapWrapperCases.size() :
            cluster == "C05671" ? kStringCases.size() :
            cluster == "C00021" ? 10u :
            (cluster == "C00044" || cluster == "C04432" || cluster == "C04433") ? 4u :
            cluster == "C04431" ? 8u :
            cluster == "C06078" ? kHeapCopies.size() :
            cluster == "C05642" ? kMoveCases.size() :
            cluster == "C05641" ? kMoveCases.size() + 1u :
            (recordCopy(cluster) || nestedRecordCopy(cluster)) ? kRecordCopyCases :
            leaf.insertionLabel ? kInsertPositions.size() :
            cluster == "C00005" ? kAllocatorFills.size() :
            cluster == "C03984" ? kRecordKinds.size() :
            (cluster == "C01450" || cluster == "C01449" || cluster == "C07225" || cluster == "C00020") ? 7u :
            (cluster == "C03738" || cluster == "C03736") ? 5u : 3u;
        for (unsigned variant = 0; variant < variants; ++variant)
        {
            ++cases;
            Outcome stock{}, native{};
            const bool ran = run(runtime, ram, leaf, variant, leaf.stock, stock) &&
                             run(runtime, ram, leaf, variant, leaf.native, native);
            if (!runtime.replaceFunction(leaf.pc, leaf.stock))
                return 1;
            bool memory = stock.object == native.object && stock.stack == native.stack &&
                          stock.global == native.global && stock.fileSoundMode == native.fileSoundMode &&
                          stock.defaultHeap == native.defaultHeap && stock.releaseRecord == native.releaseRecord &&
                          stock.lowRam == native.lowRam &&
                          stock.allocationCounter == native.allocationCounter;
            if (cluster == "C06787")
            {
                const auto at = stock.object.begin() + kSaveInitOffsets[variant];
                memory &= std::all_of(at, at + 0xb4u, [](uint8_t value) { return value == 0u; });
                for (uint32_t i = 0u; i < 0x40u; i += 2u)
                    memory &= at[0xb4u + i] == 1u && at[0xb5u + i] == 0u &&
                              at[0xf4u + i] == 0u && at[0xf5u + i] == 0u;
            }
            if (cluster == "C01562")
            {
                const auto at = stock.object.begin() + kSaveResetOffsets[variant];
                const uint8_t canary = variant == 0 ? 0x5bu : 0xa6u;
                constexpr uint32_t halves = GA2_DISC_IS(EIGOU_1) ? 0x5c80u : 0x5c40u;
                memory &= std::all_of(stock.object.begin(), at,
                                      [=](uint8_t value) { return value == canary; });
                memory &= at[0] == 1u && at[1] == 0u && at[2] == 0u && at[3] == 0u &&
                          at[halves] == 1u && at[halves + 1u] == 0u &&
                          at[halves + 2u] == 1u && at[halves + 3u] == 0u;
                memory &= std::all_of(at + 0x9368u, stock.object.end(),
                                      [=](uint8_t value) { return value == canary; });
            }
            if (cluster == "C01560")
            {
                const auto at = stock.object.begin() + kSaveResetOffsets[variant];
                constexpr unsigned words = GA2_DISC_IS(EIGOU_1) ? 0x1834u : 0x14fcu;
                constexpr unsigned halves = GA2_DISC_IS(EIGOU_1) ? 0x1a74u : 0x173cu;
                for (unsigned i = 0u; i < 3u; ++i)
                {
                    const auto all = [&](unsigned start, unsigned count, uint8_t byte) {
                        return std::all_of(at + start, at + start + count,
                                           [=](uint8_t value) { return value == byte; });
                    };
                    memory &= all(words + i * 0x80u, 0x80u, 0xffu);
                    memory &= all(words - 0x300u + i * 0x80u, 0x80u, 0u);
                    for (unsigned j = 0u; j < 0x40u; j += 2u)
                    {
                        const unsigned half = halves + i * 0x40u + j;
                        memory &= at[half - 0x3c0u] == 1u && at[half - 0x3bfu] == 0u &&
                                  at[half - 0xc0u] == 1u && at[half - 0xbfu] == 0u;
                    }
                }
            }
            if (cluster == "C01579" || cluster == "C01545")
            {
                const auto start = stock.object.begin() + kSaveResetOffsets[variant];
                constexpr std::array<uint32_t, 5> secondOffsets{0x134u, 0x1804u, 0x13cu, 0x1b3cu, 0x1808u};
                const auto at = start + (cluster == "C01545" ? secondOffsets[GA2_DISC] : 0u);
                const uint8_t canary = variant == 0 ? 0x5bu : 0xa6u;
                constexpr bool compact = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
                constexpr uint32_t defaults = compact ? 0x8a08u : GA2_DISC_IS(EIGOU_1) ? 0x935cu : 0x8581u;
                constexpr uint32_t fill = compact ? 0x8a14u : GA2_DISC_IS(EIGOU_1) ? 0x9368u : 0x858cu;
                constexpr std::array<uint8_t, 11> expected = compact
                    ? std::array<uint8_t, 11>{0, 1, 1, 1, 3, 4, 3, 3, 0, 0, 0}
                    : std::array<uint8_t, 11>{0, 1, 1, 1, 3, 3, 3, 3, 0, 1, 0};
                memory &= std::equal(expected.begin(), expected.end(), at + defaults);
                memory &= std::all_of(stock.object.begin(), start,
                                      [=](uint8_t value) { return value == canary; });
                memory &= std::all_of(at + fill, stock.object.end(),
                                      [=](uint8_t value) { return value == canary; });
            }
            // Compare the entire stock return register, including its preserved high lane.
            const R5900Context &abiExpected = stock.registers;
            const bool registers = std::memcmp(&abiExpected, &native.registers, kGuestBytes) == 0;
            const bool selector = cluster == "C03738" || cluster == "C03736" || cluster == "C07225";
            bool resultExpected = !selector ||
                _mm_cvtsi128_si32(stock.registers.r[2]) == (variant < (cluster == "C07225" ? 5u : 3u));
            if (cluster == "C03984")
            {
                constexpr bool eigou1 = GA2_DISC_IS(EIGOU_1);
                constexpr std::array<uint32_t, kRecordKinds.size()> sizes{
                    eigou1 ? 0x490u : 0x450u, eigou1 ? 0x1e0u : 0x1d0u, 0x10u, 0x10u, 0u,
                    0x20u, 0x50u, 0xd0u, 0x110u, 0x20u, 0x10u, 0x250u, 0x10u, 0u, 0u, 0u, 0u
                };
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == sizes[variant];
            }
            if (cluster == "C03994" || cluster == "C01579" || cluster == "C01545")
            {
                constexpr std::array<uint32_t, 3> totals = GA2_DISC_IS(EIGOU_1)
                    ? std::array{0xa20u, 0xd10u, 0x530u}
                    : std::array{0x9e0u, 0xc80u, 0x4f0u};
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == totals[variant];
            }
            if (cluster == "C00044")
            {
                constexpr std::array<int64_t, 4> argumentsAfter{0, 0, -0x7ffefdfd, 0x01234567};
                resultExpected = _mm_cvtsi128_si64(stock.registers.r[4]) == argumentsAfter[variant];
            }
            if (leaf.insertionLabel)
            {
                const bool empty = variant == 1u;
                const uint32_t buffer = variant < 2u ? kInsertOld : kInsertNew;
                const auto load = [&](uint32_t offset) {
                    uint32_t result{};
                    std::memcpy(&result, stock.object.data() + offset, sizeof(result));
                    return result;
                };
                memory &= load(kInsertDescriptor + 4u) == kObject + buffer &&
                          load(kInsertDescriptor + 8u) == kObject + buffer + (empty ? 4u : 20u) &&
                          load(kInsertDescriptor + 12u) == kObject + buffer + (empty ? 4u : 32u);
                unsigned element = 0u;
                for (unsigned i = 0u; i < (empty ? 1u : 5u); ++i)
                    memory &= load(buffer + i * 4u) ==
                              (i == kInsertPositions[variant] ? kInsertedValue : kInsertElements[element++]);
            }
            if (cluster == "C05641")
            {
                const auto &input = variant == kMoveCases.size() ? kAlignedOverlap : kMoveCases[variant];
                std::array<uint8_t, 0x100> expected;
                for (unsigned i = 0u; i < expected.size(); ++i)
                    expected[i] = moveByte(i);
                const bool chunks = input.bytes >= 32u && ((input.source | input.destination) & 15u) == 0u;
                const uint32_t bulk = chunks ? input.bytes & ~31u : 0u;
                for (uint32_t offset = 0u; offset < input.bytes;)
                {
                    const uint32_t step = offset < bulk ? 16u : chunks && input.bytes - offset >= 8u ? 8u : 1u;
                    std::array<uint8_t, 16> block;
                    std::copy_n(expected.begin() + input.source + offset, step, block.begin());
                    std::copy_n(block.begin(), step, expected.begin() + input.destination + offset);
                    offset += step;
                }
                memory &= std::equal(expected.begin(), expected.end(), stock.object.begin());
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) ==
                                 kObject + input.destination;
            }
            if (cluster == "C05642")
            {
                const auto &input = kMoveCases[variant];
                for (uint32_t i = 0u; i < 0x100u; ++i)
                {
                    const uint32_t offset = i - input.destination;
                    memory &= stock.object[i] == moveByte(offset < input.bytes ? input.source + offset : i);
                }
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) ==
                                 kObject + input.destination;
            }
            if (cluster == "C06078")
            {
                const auto &copy = kHeapCopies[variant];
                std::array<uint8_t, 0x140> expected;
                expected.fill(variant == 0 ? 0x5bu : 0xa6u);
                for (uint32_t i = 0u; i < 0x40u; ++i)
                    expected[i] = static_cast<uint8_t>(i ^ 0xa7u);
                if (copy.destination != 0u && copy.bytes != 0u)
                {
                    const uint32_t destination = static_cast<uint32_t>(copy.destination) - kObject - 0x100u;
                    for (uint32_t i = 0u; i < copy.bytes; i += 8u)
                    {
                        std::array<uint8_t, 8> word;
                        std::copy_n(expected.begin() + copy.first - 0x100u + i, word.size(), word.begin());
                        std::copy(word.begin(), word.end(), expected.begin() + destination + i);
                    }
                }
                memory &= std::equal(expected.begin(), expected.end(), stock.object.begin() + 0x100u);
                resultExpected = static_cast<uint64_t>(_mm_cvtsi128_si64(stock.registers.r[2])) ==
                                 copy.destination + copy.bytes;
            }
            if (cluster == "C00005")
            {
                const auto &fill = kAllocatorFills[variant];
                const uint8_t canary = variant == 0 ? 0x5bu : 0xa6u;
                for (uint32_t i = 0u; i < stock.object.size(); ++i)
                {
                    const uint8_t expected = i >= fill.offset && i < fill.offset + fill.size
                        ? static_cast<uint8_t>(kAllocatorFillWord >> ((i & 3u) * 8u)) : canary;
                    memory &= stock.object[i] == expected;
                }
                const uint32_t status = fill.interrupts ? 0x80010000u : 0x80000000u;
                resultExpected = stock.registers.cop0_status == status;
            }
            if (cluster == "C05810" || cluster == "C05811")
            {
                const uint32_t status = variant == 1 ? 0x80010000u : 0x80000000u;
                resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == 0 && stock.registers.cop0_status == status;
            }
            if (cluster == "C00020")
                resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == (variant >= 2);
            if (cluster == "C00021")
            {
                constexpr std::array<int32_t, 10> errors{0, 1, 0, 0, 0, 0, 2, 1, 1, 1};
                resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == errors[variant];
            }
            if (heapSearch)
                resultExpected = checkHeapSearch(leaf, variant, stock) && native.objectUnchanged;
            if (cluster == "C00009")
            {
                const auto &input = kHeapInserts[variant];
                const auto load = [&](uint32_t offset) {
                    uint32_t value = 0u;
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                memory &= load(input.expectedLink) == kObject + input.item + 0x10u &&
                          load(input.item + 8u) == 0x00012023u &&
                          load(input.item + 0x10u) == (input.parent ? kObject + input.parent : 0u) &&
                          load(input.item + 0x14u) == 0u && load(input.item + 0x18u) == 0u &&
                          load(input.item + 0x1cu) == input.size && load(0x3cu) == 0x2003u + input.size &&
                          load(0x40u) == 0x3017u + input.size && load(0x44u) == std::max(0x60u, input.size) &&
                          load(0x48u) == 3u;
            }
            if (cluster == "C00008")
            {
                const auto &input = kHeapRemoves[variant];
                const auto addr = [](uint32_t offset) { return offset ? kObject + offset : 0u; };
                const auto load = [&](uint32_t offset) {
                    uint32_t value = 0u;
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                const uint32_t replacement = input.right ? input.right : input.left;
                const uint32_t link = input.parentLink ? input.parentLink : 0x28u;
                memory &= load(link) == addr(replacement) &&
                          load(kRemovedNode - 8u) == 0x91c01312u && load(0x3cu) == 0x480u &&
                          load(0x40u) == 0x670u && load(0x44u) == input.largest && load(0x48u) == 4u;
                if (replacement)
                    memory &= load(replacement) == (input.parentLink ? addr(kRemoveParent) : 0u);
                if (input.left && input.right)
                {
                    const uint32_t leftmost = input.deepPaths ? kRemoveInnerLeft : input.right;
                    memory &= load(leftmost + 4u) == addr(input.left) && load(input.left) == addr(leftmost);
                }
            }
            if (cluster == "C00048")
            {
                const uint32_t buffer = variant == 0u ? kObject + 0x210u : 0u;
                const uint32_t end = buffer + 0x40u;
                const auto load = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + kHeapRangeObject + offset, sizeof(value));
                    return value;
                };
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == end;
                memory &= load(0u) == kHeapRangeArgument && load(8u) == UINT32_MAX && load(0x10u) == 1u &&
                          load(0x18u) == buffer && load(0x1cu) == buffer && load(0x20u) == end &&
                          load(0x34u) == kHeapRangeField[GA2_DISC];
                for (uint32_t offset : {4u, 0xcu, 0x24u, 0x28u, 0x2cu, 0x30u})
                    memory &= load(offset) == 0u;
            }
            if (cluster == "C06407" || cluster == "C06421")
            {
                const auto load = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                if (cluster == "C06407")
                {
                    const auto &input = kAssignCases[variant];
                    const uint32_t descriptor = variant == 0u ? kRecordSource : kRecordDestination;
                    const uint32_t buffer = variant == 0u ? kRecordData : variant == 1u ? kAssignNew : kAssignOld;
                    const uint32_t begin = variant == 5u ? 0u : kObject + buffer;
                    const uint32_t cap = variant == 0u || variant == 1u || variant == 5u ? input.count : input.capacity;
                    resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == kObject + descriptor;
                    memory &= load(descriptor + 4u) == begin && load(descriptor + 8u) == begin + input.count * kRecordStride &&
                              load(descriptor + 12u) == begin + cap * kRecordStride;
                    for (uint32_t i = 0; i < input.count * kRecordStride; ++i)
                        memory &= variant == 5u ? stock.lowRam[i] == (i < kRecordStride ? 0x6eu : moveByte(i)) :
                                                 stock.object[buffer + i] == moveByte(i);
                }
                else
                    for (unsigned i = 0; i < variant; ++i)
                    {
                        const uint32_t descriptor = kRecordDestination + 0x18u * i;
                        const uint32_t buffer = i ? kAssignSecond : kAssignOld;
                        memory &= load(descriptor) == 0x1147b83du && load(descriptor + 4u) == 0xa0918723u &&
                                  load(descriptor + 12u) == kObject + buffer &&
                                  load(descriptor + 16u) == kObject + buffer + 3u * kRecordStride &&
                                  load(descriptor + 20u) == kObject + buffer + 4u * kRecordStride;
                        for (uint32_t byte = 0u; byte < 3u * kRecordStride; ++byte)
                            memory &= stock.object[buffer + byte] == moveByte(byte);
                    }
            }
            if (cluster == "C06410" || cluster == "C06423")
            {
                const auto read = [](const auto &bytes, uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, bytes.data() + offset, sizeof(value));
                    return value;
                };
                const auto check = [&](uint32_t descriptor, uint32_t buffer, uint32_t count, uint32_t capacity,
                                       bool exhausted) {
                    const uint32_t begin = exhausted ? 0u : kObject + buffer;
                    bool expected = read(stock.object, descriptor + 4u) == begin &&
                                    read(stock.object, descriptor + 8u) == begin + count * kOuterStride &&
                                    read(stock.object, descriptor + 12u) == begin + capacity * kOuterStride;
                    for (unsigned i = 0u; i < count; ++i)
                    {
                        const uint32_t at = buffer + i * kOuterStride;
                        if (exhausted)
                        {
                            expected &= read(stock.lowRam, i * kOuterStride) == (i == 0u ? 0x6e6e6e6eu : 0x71337a86u + i);
                            continue;
                        }
                        expected &= read(stock.object, at) == 0x71337a86u + i &&
                                    read(stock.object, at + 4u) == 0u;
                    }
                    return expected;
                };
                if (cluster == "C06410")
                {
                    const auto &input = kOuterAssignCases[variant];
                    const uint32_t descriptor = variant == 0u ? kRecordSource : kRecordDestination;
                    const uint32_t buffer = variant == 0u ? kOuterRecords : variant == 1u ? kAssignNew : kAssignOld;
                    const uint32_t capacity = variant == 1u || variant == 5u ? input.count : input.capacity;
                    resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == kObject + descriptor;
                    memory &= check(descriptor, buffer, input.count, capacity, variant == 5u);
                    if (variant == 2u)
                    {
                        const uint32_t at = kAssignOld + 2u * kOuterStride;
                        memory &= read(stock.object, at + 12u) == kObject + kAssignNew &&
                                  read(stock.object, at + 16u) == kObject + kAssignNew + kRecordStride &&
                                  read(stock.object, at + 20u) == kObject + kAssignNew + kRecordStride;
                        for (unsigned i = 0u; i < kRecordStride; ++i)
                            memory &= stock.object[kAssignNew + i] == moveByte(i);
                    }
                }
                else
                    for (unsigned i = 0u; i < variant; ++i)
                    {
                        const uint32_t descriptor = kRecordDestination + 0x14u * i;
                        memory &= read(stock.object, descriptor) == 0x09a8b7c6u &&
                                  check(descriptor + 4u, kOuterBatchOld + i * kOuterBatchSpacing, 2u, 4u, false);
                    }
            }
            if (cluster == "C06406" || cluster == "C06409" || cluster == "C06404")
            {
                const bool nested = cluster == "C06409", plain = cluster == "C06404";
                const bool oldChild = nested && variant == kOwnedInsertCases.size();
                auto input = kOwnedInsertCases[oldChild ? 4u : variant];
                if (plain && input.capacity == 8u)
                    input.capacity = 7u;
                const uint32_t stride = plain ? kRecordStride : nested ? 0x14u : kOuterStride;
                const bool exhausted = variant == 5u;
                const uint32_t count = input.used + input.count;
                const bool grows = count > input.capacity;
                const uint32_t capacity = grows ? input.used + std::max(input.count, input.used) : input.capacity;
                const uint32_t begin = exhausted ? 0u : kObject + (grows ? (oldChild ? 0x3b0u : kAssignNew) : kAssignOld);
                const auto read = [](const auto &bytes, uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, bytes.data() + offset, sizeof(value));
                    return value;
                };
                memory &= read(stock.object, kRecordDestination + 4u) == begin &&
                          read(stock.object, kRecordDestination + 8u) == begin + count * stride &&
                          read(stock.object, kRecordDestination + 12u) == begin + capacity * stride;
                if (!exhausted)
                {
                    const uint32_t source = variant == 2u ? 0x51283042u : 0x87654321u;
                    for (unsigned i = 0u; i < count; ++i)
                    {
                        const uint32_t pos = begin - kObject + i * stride;
                        const bool inserted = i >= input.position && i < input.position + input.count;
                        const uint32_t index = i < input.position ? i : i - input.count;
                        if (plain)
                        {
                            const uint32_t pattern = inserted ? (variant == 2u ? 0x80u : 0xe0u) : index * 0x40u;
                            for (unsigned byte = 0; byte < stride; ++byte)
                                memory &= stock.object[pos + byte] == moveByte(pattern + byte);
                            continue;
                        }
                        memory &= read(stock.object, pos) == (inserted ? source : 0x51283040u + index);
                        uint32_t leaf = pos;
                        const bool checkOldChild = oldChild && i == 3u;
                        if (nested && ((variant == 6u && inserted) || checkOldChild))
                        {
                            const uint32_t child = read(stock.object, pos + 8u);
                            const bool live = child >= kObject && child - kObject <= stock.object.size() - kOuterStride;
                            memory &= live && read(stock.object, pos + 12u) == child + kOuterStride;
                            if (!live)
                                continue;
                            leaf = child - kObject;
                            memory &= read(stock.object, leaf) == 0x6539cf73u;
                            if (checkOldChild)
                                memory &= child != kObject + kAssignNew && read(stock.object, leaf + 12u) == 0u;
                        }
                        if (variant == 6u && inserted)
                        {
                            const uint32_t payload = read(stock.object, leaf + 12u);
                            memory &= payload >= kObject && payload - kObject <= stock.object.size() - kRecordStride &&
                                      read(stock.object, leaf + 16u) == payload + kRecordStride;
                            if (payload >= kObject && payload - kObject <= stock.object.size() - kRecordStride)
                                for (unsigned byte = 0u; byte < kRecordStride; ++byte)
                                    memory &= stock.object[payload - kObject + byte] == moveByte(byte);
                        }
                    }
                }
            }
            if (cluster == "C00238")
            {
                const uint32_t offset = kNamedResults[variant];
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) ==
                                 (offset ? kObject + offset : 0u);
            }
            if (cluster == "C00236" || cluster == "C00254" || cluster == "C05620" || cluster == "C05624")
            {
                const auto read = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                const auto checkStream = [&](uint32_t offset, uint32_t data, uint32_t flags, uint32_t file) {
                    const uint32_t callbacks = kStdioCallbacks[GA2_DISC];
                    memory &= read(offset + 0x54u) == data && read(offset + 0xcu) == (flags | (file << 16u)) &&
                              read(offset + 0x20u) == callbacks &&
                              read(offset + 0x24u) == callbacks + 0x68u &&
                              read(offset + 0x28u) == callbacks + 0xe8u &&
                              read(offset + 0x2cu) == callbacks + 0x150u &&
                              read(offset + 0x1cu) == kObject + offset;
                    for (const uint32_t slot : {0u, 4u, 8u, 0x10u, 0x14u, 0x18u})
                        memory &= read(offset + slot) == 0u;
                };
                if (cluster == "C00236")
                {
                    const int32_t selected = kSelectedSections[variant];
                    resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == (selected >= 0);
                    memory &= read(0u) == 0x39512647u && read(12u) == kObject + 0x100u &&
                              read(4u) == (variant == 0u ? 0u : selected >= 0 ? 3u : 1u) &&
                              read(8u) == (selected >= 0 ? static_cast<uint32_t>(selected) : 0x40u);
                }
                else if (cluster == "C00254")
                    memory &= read(0u) == 0u && read(8u) == 0u && read(12u) == kObject + 0x100u &&
                              read(4u) == (kCloseFlags[variant] & 0xfffffffdu);
                else if (cluster == "C05620")
                    checkStream(variant ? 0x104u : 0x100u, variant ? 0xf2345678u : kStdioData,
                                variant ? 0x5678u : 4u, variant ? 0xffffu : 2u);
                else
                {
                    const uint32_t base = variant * 4u;
                    memory &= read(base + 0x38u) == 1u && read(base + 0x3cu) == kStdioCleanup[GA2_DISC] &&
                              read(base + 0x1d8u) == 0u && read(base + 0x1dcu) == 3u &&
                              read(base + 0x1e0u) == kObject + base + 0x1e4u;
                    checkStream(base + 0x1e4u, kObject + base, 4u, 0u);
                    checkStream(base + 0x23cu, kObject + base, 9u, 1u);
                    checkStream(base + 0x294u, kObject + base, 10u, 2u);
                }
            }
            if (cluster == "C05701" || cluster == "C05703")
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == kFormatLocales[GA2_DISC];
            if (cluster == "C05726" || cluster == "C05727")
            {
                const auto &input = kDoubleClassCases[variant];
                resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) ==
                                 (cluster == "C05726" ? input.infinity : input.nan);
            }
            if (cluster == "C05718")
                resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == kLimbCompareCases[variant].expected;
            if (cluster == "C06062")
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == kReentCases[variant];
            if (cluster == "C05549" || cluster == "C06061")
            {
                const auto &input = kDoubleWordCases[variant];
                const uint32_t result = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2]));
                resultExpected = result == (cluster == "C05549" ? static_cast<uint32_t>(input.signedResult)
                                                               : input.unsignedResult);
            }
            if (cluster == "C05605")
            {
                const auto &input = kDoubleWordCases[variant];
                const auto read = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + kUnpackedResult + offset, sizeof(value));
                    return value;
                };
                uint64_t fraction{};
                std::memcpy(&fraction, stock.object.data() + kUnpackedResult + 0x10u, sizeof(fraction));
                memory &= read(0u) == input.cls && read(4u) == (input.bits >> 63u) &&
                          read(8u) == (input.cls != 2u ? static_cast<uint32_t>(input.exponent) : kUnpackedExponentSeed) &&
                          fraction == (input.cls != 2u ? input.fraction : kUnpackedFractionSeed);
            }
            if (cluster == "C05688")
            {
                const auto expected = kExponentCases[variant].expected;
                const auto start = stock.object.begin() + kExponentOutput;
                const uint8_t canary = variant == 0 ? 0x5bu : 0xa6u;
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == expected.size();
                memory &= std::equal(expected.begin(), expected.end(), start) && start[-1] == canary &&
                          start[expected.size()] == canary;
            }
            if (cluster == "C01803")
            {
                const auto &input = kLoaderCases[variant];
                const auto read = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                constexpr bool extended = GA2_DISC_IS(EIGOU_1);
                const uint32_t begin = variant == 4u ? kAssignNew : kAssignOld;
                const uint32_t buffer = read(kLoaderObject + 4u);
                memory &= read(kLoaderObject) == (input.priority ? 17u : 0u) &&
                          read(kLoaderObject + 12u) == kObject + begin &&
                          read(kLoaderObject + 16u) == kObject + begin + input.count * kRecordStride &&
                          read(kLoaderObject + 20u) == kObject + begin +
                              (variant == 4u ? 3u : input.capacity) * kRecordStride;
                memory &= input.strings ? buffer == kObject + 0x320u : buffer == kLoaderStringSeed;

                constexpr uint32_t firsts[]{1u, 23u, 34u};
                constexpr uint32_t payloads[]{0u, kLoaderFound, kLoaderMissing};
                unsigned usedBytes = 0;
                for (unsigned i = 0; i < input.count; ++i)
                {
                    const uint32_t offset = begin + i * kRecordStride;
                    const bool hasString = input.strings & (1u << i);
                    std::string_view expected = variant == 5u ? "" : kLoaderStrings[i];
                    memory &= read(offset) == firsts[i] + 6u &&
                              read(offset + 4u) == firsts[i] + 2u &&
                              read(offset + 8u) == static_cast<uint32_t>(kLoaderTreeKeys[i]) &&
                              stock.object[offset + (extended ? 0x1fu : 0x0eu)] == firsts[i] &&
                              stock.object[offset + (extended ? 0x20u : 0x0fu)] == firsts[i] + 1u &&
                              stock.object[offset + (extended ? 0x1eu : 0x0cu)] == firsts[i] + 4u &&
                              stock.object[offset + (extended ? 0x1cu : 0x0du)] == (kLoaderTupleWord & 0xffu) &&
                              read(offset + (extended ? 0x10u : 0x14u)) == 0u &&
                              read(offset + (extended ? 0x14u : 0x18u)) == payloads[i] &&
                              read(offset + (extended ? 0x18u : 0x1cu)) == (hasString ? buffer + usedBytes : 0u);
                    if constexpr (extended)
                        memory &= stock.object[offset + 0x1du] == (kLoaderTupleWord >> 8u);
                    if (hasString)
                    {
                        const auto bytes = stock.object.begin() + 0x320u + usedBytes;
                        memory &= std::equal(expected.begin(), expected.end(), bytes) && bytes[expected.size()] == 0u;
                        usedBytes += expected.size() + 1u;
                    }
                }
            }
            if (cluster == "C00241" || cluster == "C00263")
            {
                const auto read = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                bool overflow;
                if (cluster == "C00241")
                {
                    const auto &input = kIndexedLists[variant];
                    resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == input.count;
                    for (uint32_t j = 0; j < input.expected.size(); ++j)
                        memory &= read(kIndexedOutput + j * 4u) ==
                                  (j < input.count ? static_cast<uint32_t>(input.expected[j]) : kIndexedSentinel);
                    overflow = input.overflow;
                }
                else
                {
                    const auto &input = kIndexedScalars[variant];
                    resultExpected = _mm_cvtsi128_si64(stock.registers.r[2]) == input.expected;
                    overflow = input.overflow;
                }
                memory &= read(kParseErrno) == (overflow ? 34u : 0x12u);
            }
            if (parseLong(cluster))
            {
                const auto &input = parseLongCase(cluster, variant);
                const auto read = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                memory &= read(kParseEnd) == (input.saveEnd ? kObject + kParseText + input.used : 0xf0e1d2c3u) &&
                          read(kParseErrno) == (input.overflow ? 34u : 0x12u);
                resultExpected = _mm_cvtsi128_si64(stock.registers.r[2]) == input.expected;
            }

            if (cluster == "C06055" || cluster == "C06056")
            {
                const bool remainder = cluster == "C06056";
                const bool zeroFrame = remainder && variant >= kQuotientCases.size();
                const auto &input = zeroFrame ? kRemainderZeroFrameCases[variant - kQuotientCases.size()] :
                                                 kQuotientCases[variant];
                if (zeroFrame)
                {
                    const bool stores = (input.numerator >> 32u) < (input.divisor >> 32u);
                    const uint64_t expected = stores ? input.numerator : kRemainderFrameSentinel;
                    uint64_t slot{};
                    std::memcpy(&slot, stock.lowRam.data(), sizeof(slot));
                    memory &= slot == expected;
                    resultExpected = static_cast<uint64_t>(_mm_cvtsi128_si64(stock.registers.r[2])) == expected;
                }
                else if (input.divisor)
                {
                    const uint64_t expected = remainder ? input.numerator % input.divisor : input.numerator / input.divisor;
                    resultExpected = static_cast<uint64_t>(_mm_cvtsi128_si64(stock.registers.r[2])) == expected;
                }
                else
                    resultExpected = stock.registers.cop0_epc == leaf.pc + (remainder ? 0xb4u : 0x16cu) &&
                                     stock.registers.cop0_cause == 0x80000024u &&
                                     stock.registers.cop0_status == (kHeapEieClear | 2u);
                if (!zeroFrame && !input.divisor && input.numerator == 7u)
                    resultExpected &= static_cast<uint64_t>(_mm_cvtsi128_si64(stock.registers.r[2])) ==
                                      (remainder ? 8ull : 0x100000001ull);
            }

            if (cluster == "C05508")
            {
                const auto &input = kMultiplyCases[variant];
                resultExpected = static_cast<uint64_t>(_mm_cvtsi128_si64(stock.registers.r[2])) ==
                                 input.left * input.right;
            }

            if (cluster == "C05673")
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) ==
                                 kStrlenCases[variant].length;
            if (cluster == "C00262")
            {
                constexpr std::array<uint32_t, 6> result{0u, kObject + 0x300u, kObject + 0x310u,
                    kObject + 0x320u, kObject + 0x340u, kObject + 0x340u};
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == result[variant];
            }
            if (cluster == "C06405" || cluster == "C06541")
            {
                uint32_t found{};
                std::memcpy(&found, stock.object.data() + 0x104u, sizeof(found));
                memory &= found == kObject + kIntFindOut[variant];
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == kObject + 0x104u;
            }
            if (cluster == "C06418" || cluster == "C06419" || cluster == "C06420" || cluster == "C06422")
            {
                const uint32_t count = variant == 0u ? 0u : variant == 1u ? 1u : 2u;
                const bool null = variant == 3u, overwrite = cluster == "C06418";
                const bool repeat = overwrite || cluster == "C06420";
                if (!overwrite)
                    resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) ==
                                     (null ? 0u : kObject + 0x1c04u) + count * kRecordStride;
                for (uint32_t i = 0u; i < count * kRecordStride; ++i)
                {
                    const uint8_t byte = moveByte(repeat ? i % kRecordStride : i);
                    if (null)
                        memory &= stock.lowRam[i] == (!overwrite && i < kRecordStride ? 0x6eu : byte);
                    else
                        memory &= stock.object[0x1c04u + i] == byte;
                }
            }
            if (cluster == "C01802")
            {
                constexpr std::array<uint32_t, 4> allocated{0x180u, 0x100u, 0x100u, 0u};
                uint32_t count{};
                std::memcpy(&count, stock.defaultHeap.data() + 0x30u, sizeof(count));
                memory &= count == allocated[variant];
                if (variant < 3u)
                {
                    uint32_t separate{};
                    std::memcpy(&separate, stock.object.data() + 0x214u, sizeof(separate));
                    memory &= separate == 0u;
                }
            }
            if (nestedRecordCopy(cluster))
            {
                const unsigned count = variant == 0u ? 0u : variant == 2u || variant == 3u ? 2u : 1u;
                const uint32_t result = (variant == 4u ? 0u : kObject + kRecordDestination) + 0x14u * count;
                const auto load = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == result;
                uint32_t buffer = 0x210u;
                if (variant != 4u)
                    for (unsigned i = 0u; i < count; ++i)
                    {
                        const unsigned source = cluster == "C06416" ? 0u : i;
                        const uint32_t parent = kRecordDestination + 0x14u * i;
                        const uint32_t span = variant == 1u ? 0u : 0x18u;
                        const bool allocated = span && variant != 5u;
                        const uint32_t nested = buffer;
                        const uint32_t begin = allocated ? kObject + nested : 0u;
                        memory &= load(parent) == 0x7739c22bu + source && load(parent + 8u) == begin &&
                                  load(parent + 12u) == begin + span && load(parent + 16u) == begin + span;
                        if (allocated)
                        {
                            buffer += 0x30u;
                            const uint32_t bytes = (source ? 1u : 2u) * kRecordStride;
                            memory &= load(nested) == 0x11345678u + source &&
                                      load(nested + 4u) == 0xf0e6d827u + source &&
                                      load(nested + 0xcu) == kObject + buffer &&
                                      load(nested + 0x10u) == kObject + buffer + bytes &&
                                      load(nested + 0x14u) == kObject + buffer + bytes;
                            for (uint32_t byte = 0u; byte < bytes; ++byte)
                                memory &= stock.object[buffer + byte] == moveByte(byte + 0x40u * source);
                            buffer += ((bytes + 15u) & ~15u) + 16u;
                        }
                    }
            }
            if (recordCopy(cluster))
            {
                const unsigned count = variant == 0u ? 0u : variant == 2u || variant == 3u ? 2u : 1u;
                const uint32_t result = (variant == 4u ? 0u : kObject + kRecordDestination) + 0x18u * count;
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == result;
                uint32_t buffer = 0x210u;
                if (variant != 4u)
                    for (unsigned i = 0u; i < count; ++i)
                    {
                        const unsigned source = cluster == "C06412" ? 0u : i;
                        const uint32_t descriptor = kRecordDestination + 0x18u * i;
                        const uint32_t elements = variant == 1u ? 0u : source ? 1u : 2u;
                        const uint32_t size = elements * kRecordStride;
                        const auto load = [&](uint32_t offset) {
                            uint32_t value{};
                            std::memcpy(&value, stock.object.data() + descriptor + offset, sizeof(value));
                            return value;
                        };
                        const bool allocated = size && variant != 5u;
                        const uint32_t begin = allocated ? kObject + buffer : 0u;
                        memory &= load(0u) == 0x11345678u + source && load(4u) == 0xf0e6d827u + source &&
                                  load(0xcu) == begin && load(0x10u) == begin + size &&
                                  load(0x14u) == begin + size;
                        for (uint32_t byte = 0u; allocated && byte < size; ++byte)
                            memory &= stock.object[buffer + byte] == moveByte(byte + 0x40u * source);
                        if (variant == 5u)
                            for (uint32_t byte = 0u; byte < kRecordStride; ++byte)
                                memory &= stock.lowRam[kRecordStride + byte] == moveByte(kRecordStride + byte);
                        buffer += ((size + 15u) & ~15u) + 16u;
                    }
            }
            if (cluster == "C00422" || cluster == "C03500" || cluster == "C00797" || cluster == "C00219" ||
                cluster == "C00662" || cluster == "C03209")
            {
                const auto load = [](const auto &bytes, uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, bytes.data() + offset, sizeof(value));
                    return value;
                };
                if (cluster == "C00422")
                {
                    const bool allocated = variant != 2u;
                    const uint32_t sentinel = kObject + kListSentinel;
                    const uint32_t next = variant == 0u ? sentinel : kObject + kListNext;
                    const uint32_t node = allocated ? kObject + 0x210u : 0u;
                    memory &= load(stock.object, kListSentinel + 4u) == node &&
                              load(stock.object, next - kObject) == node;
                    if (allocated)
                        memory &= load(stock.object, 0x210u) == sentinel &&
                                  load(stock.object, 0x214u) == next && load(stock.object, 0x218u) == kListPayload;
                    else
                        memory &= load(stock.lowRam, 0u) == sentinel && load(stock.lowRam, 4u) == next &&
                                  load(stock.lowRam, 8u) == kListPayload;
                }
                if (cluster == "C03500")
                {
                    const bool allocated = variant != 2u;
                    const uint32_t count = variant == 0u ? 3u : variant == 1u ? 0u : 7u;
                    const auto field = [&](uint32_t offset) {
                        return allocated ? load(stock.object, 0x210u + offset) : load(stock.lowRam, offset);
                    };
                    memory &= field(0u) == 0u && field(8u) == count && field(0xcu) == UINT32_MAX &&
                              field(0x10u) == 0u;
                    resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) ==
                                     (allocated ? kObject + 0x210u : 0u);
                }
                if (cluster == "C03209")
                {
                    const uint32_t remaining = variant == 0u ? 0x80u : variant == 3u ? 0u : 0x40u;
                    memory &= load(stock.defaultHeap, 0x30u) == remaining;
                }
                if (cluster == "C00797" || cluster == "C00219" || cluster == "C00662")
                {
                    const bool freed = cluster == "C00219" ? variant == 2u : variant == 1u;
                    memory &= load(stock.defaultHeap, 0x30u) == (freed ? 0u : 0x100u);
                    if (cluster == "C00797")
                        memory &= load(stock.object, kListOwner + 8u) == 0u;
                    else if (cluster == "C00662")
                    {
                        resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == 1u;
                        memory &= load(stock.object, kListOwner + 4u) == 0u &&
                                  load(stock.object, kListOwner + 0xa4u) == 0u;
                    }
                    else
                    {
                        resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) ==
                                         (variant == 0u || variant == 3u ? -1 : 0);
                        memory &= load(stock.releaseRecord, 0u) == (variant == 0u || freed ? 0u : 1u) &&
                                  load(stock.releaseRecord, 0x10u) == (freed ? 0u : 1u);
                        if (freed)
                            memory &= load(stock.releaseRecord, 0x18u) == UINT32_MAX &&
                                      load(stock.releaseRecord, 0xcu) == 0u;
                    }
                }
            }
            if (cluster == "C00017")
            {
                const auto load = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                if (variant == 2u)
                    memory &= load(kPoolOwner + 4u) == kEarlierPool && load(kPoolOwner + 8u) == kEarlierEntry &&
                              load(kPoolOwner + 0x18u) == 3u && load(0x38u) == 0u;
                else
                {
                    memory &= load(kPoolOwner + 4u) == kObject + kPoolBlock &&
                              load(kPoolOwner + 8u) == kObject + kPoolBlock + 4u &&
                              load(kPoolOwner + 0x18u) == (variant ? 4u : 1u) &&
                              load(kPoolBlock) == (variant ? kEarlierPool : 0u) && load(0x30u) == 0x810u;
                    for (uint32_t i = 0u; i < 103u; ++i)
                    {
                        const uint32_t item = kPoolBlock + 4u + i * 0x14u;
                        const uint32_t next = i < 102u ? kObject + item + 0x14u : variant ? kEarlierEntry : 0u;
                        memory &= load(item) == 0u && load(item + 4u) == 0u && load(item + 8u) == 0u &&
                                  load(item + 12u) == 0u && load(item + 16u) == next;
                    }
                }
            }
            if (cluster == "C00235")
            {
                const auto load = [](const auto &bytes, uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, bytes.data() + offset, sizeof(value));
                    return value;
                };
                constexpr std::array<uint32_t, kHeapRefCases> sizes{0x100u, 0x100u, 0u, 0xc0u, 0x80u};
                memory &= load(stock.defaultHeap, 0x30u) == sizes[variant] &&
                          load(stock.object, kRefOwner) == (variant ? 0u : 0xfeedc0deu) &&
                          load(stock.object, kRefOwner + 4u) == (variant ? 0x108u : 0x10eu) &&
                          load(stock.object, kRefOwner + 12u) == (variant ? 0u : kObject + kRefData);
                if (variant < 2u)
                    memory &= load(stock.object, kRefData) == 1u;
            }
            if (deletingWrapper(cluster))
            {
                const auto load = [](const auto &bytes, uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, bytes.data() + offset, sizeof(value));
                    return value;
                };
                const bool freed = variant == 1u;
                memory &= load(stock.defaultHeap, 0x30u) == (freed ? 0u : 0x100u) &&
                          (load(stock.object, 0x208u) & 15u) == (freed ? 3u : 2u);
                if (cluster == "C00446")
                {
                    constexpr uint32_t restore[]{0x2d3f98u, 0x2f0598u, 0x2d5a98u, 0x2fe698u, 0x2f1658u};
                    memory &= load(stock.object, 0x2d8u) == restore[GA2_DISC];
                }
                if (cluster == "C06179")
                    memory &= stock.object[0x251u] == 0u;
                if (cluster == "C06529")
                    memory &= (load(stock.object, 0x230u) & 0xffffu) == 0u;
                if (!freed && (cluster == "C06179" || cluster == "C06529"))
                    memory &= stock.object[0x210u] == 0u;
            }
            if (releaseWrapper(cluster))
            {
                const unsigned releaseVariant = releaseCase(cluster, variant);
                const uint64_t actual = static_cast<uint64_t>(_mm_cvtsi128_si64(stock.registers.r[2]));
                const uint64_t expected = releaseVariant == 0u ? kNullReleaseResult :
                                          releaseVariant == 5u ? 1u : kSeededTimer;
                resultExpected = actual == expected;
                const auto count = [](const auto &bytes, uint32_t offset) {
                    uint32_t result{};
                    std::memcpy(&result, bytes.data() + offset + 0x30u, sizeof(result));
                    return result;
                };
                memory &= count(stock.object, 0u) == (releaseVariant == 1u ? 0u : 0x50u);
                if (releaseVariant >= 3u)
                    memory &= count(stock.defaultHeap, 0u) == (releaseVariant == 5u ? 0x50u : 0u);
                if (releaseVariant >= 4u)
                    memory &= count(stock.object, 0x80u) == (releaseVariant == 5u ? 0u : 0x50u);
            }
            if (cluster == "C00014")
            {
                const auto &input = kHeapFreeCases[variant];
                const bool success = input.releasedHeap != kReleaseNone;
                const auto load = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == int(success);
                if (!success || input.releasedHeap)
                    memory &= load(0x30u) == input.requested && load(0x34u) == 0xb0u && load(0x38u) == 2u;
                if (success)
                {
                    const uint32_t owner = input.releasedHeap;
                    const uint32_t size = input.mergeNext ? 0x130u : 0x80u;
                    const uint32_t allocated = input.requested - 0x50u;
                    const uint32_t end = input.mergeNext ? kCoalesceEnd : kCoalesceNext;
                    const float ratio = allocated ? float(input.span - size) / float(allocated) : 0.f;
                    const float peak = variant == 8u ? 50.f : 0.5f;
                    memory &= load(owner + 0x28u) == kObject + kCoalesceCurrent + 0x10u &&
                              load(owner + 0x30u) == allocated && load(owner + 0x34u) == 0x20u &&
                              load(owner + 0x38u) == 1u && load(owner + 0x3cu) == size &&
                              load(owner + 0x40u) == size + 0x10u && load(owner + 0x48u) == 1u &&
                              load(owner + 0x64u) == (variant == 8u ? 8u : 1u) &&
                              load(owner + 0x4cu) == std::bit_cast<uint32_t>(ratio) &&
                              load(owner + 0x68u) == std::bit_cast<uint32_t>(std::max(peak, ratio)) &&
                              load(kCoalesceCurrent + 8u) == 3u && load(kCoalesceCurrent + 0x0cu) == size &&
                              load(end) == size;
                    if (input.fill)
                        memory &= stock.object[kCoalesceCurrent + 0x20u] == 0xddu &&
                                  stock.object[kCoalesceNext + 0x1fu] == 0xddu;
                }
            }
            if (cluster == "C00011")
            {
                const bool left = (variant & 1u) != 0;
                const bool right = (variant & 2u) != 0;
                const bool fill = (variant & 4u) != 0;
                const uint32_t header = left ? kCoalescePrevious : kCoalesceCurrent;
                const uint32_t size = 0x80u + (left ? 0x70u : 0u) + (right ? 0xb0u : 0u);
                const auto load = [&](uint32_t offset) {
                    uint32_t value{};
                    std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                    return value;
                };
                const auto checkFill = [&](uint32_t offset) {
                    const auto start = stock.object.begin() + offset;
                    return std::all_of(start, start + 0x20u, [](uint8_t value) { return value == 0xddu; });
                };
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == kObject + header;
                memory &= load(header + 0x0cu) == size &&
                          load(right ? kCoalesceEnd : kCoalesceNext) == size &&
                          load(0x28u) == 0 && load(0x3cu) == 0 && load(0x40u) == 0 && load(0x48u) == 0;
                if (!fill || !left)
                    memory &= load(kCoalesceCurrent + 8u) == 0x00546593u;
                if (fill && left)
                    memory &= checkFill(kCoalesceCurrent);
                if (fill && right)
                    memory &= checkFill(kCoalesceNext);
            }
            if (cluster == "C05671")
            {
                const auto &input = kStringCases[variant];
                const int32_t lhs = input.differentAt < input.length ? 'a' + input.differentAt % 23u : 0u;
                resultExpected = _mm_cvtsi128_si32(stock.registers.r[2]) == lhs - input.replacement;
            }
            if (cluster == "C00013" || cluster == "C00022" || cluster == "C00023" || cluster == "C00025" ||
                cluster == "C00059" || cluster == "C00061" || cluster == "C04484" || cluster == "C00063")
            {
                const bool direct = cluster == "C00013";
                const bool counted = cluster == "C04484";
                const bool defaultHeap = cluster == "C00059" || cluster == "C00061" || cluster == "C00063" || counted;
                if (counted)
                    memory &= stock.allocationCounter == kAllocationCounterSeeds[variant] + 1u;
                const auto &input = allocationCase(cluster, variant);
                const bool allocated = input.result != 0u && (direct || input.bytes != 0u);
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) ==
                                 (allocated ? kObject + input.result : 0u);
                if (allocated)
                {
                    const auto load = [&](uint32_t offset) {
                        uint32_t value = 0u;
                        std::memcpy(&value, stock.object.data() + offset, sizeof(value));
                        return value;
                    };
                    const uint32_t heap = input.redirect ? 0x80u : 0u;
                    const auto loadCounter = [&](uint32_t offset) {
                        if (!defaultHeap || input.redirect)
                            return load(heap + offset);
                        uint32_t value = 0u;
                        std::memcpy(&value, stock.defaultHeap.data() + offset, sizeof(value));
                        return value;
                    };
                    const uint32_t header = input.result - 16u;
                    memory &= load(header + 4u) == input.bytes && (load(header + 8u) & 15u) == 2u &&
                              load(header + 12u) == input.blockSize && loadCounter(0x30u) == input.bytes &&
                              loadCounter(0x34u) == input.blockSize + 16u && loadCounter(0x38u) == 1u;
                    if (input.redirect)
                        memory &= (load(header + 8u) & 0xff000000u) == 0x01000000u;
                    if (input.fill)
                        memory &= std::all_of(stock.object.begin() + input.result,
                                              stock.object.begin() + input.result + input.bytes,
                                              [](uint8_t byte) { return byte == 0xcdu; });
                }
            }
            if (cluster == "C04431")
            {
                constexpr std::array<uint32_t, 8> first{0u, 1u, 0xffffffu, 0xffffffu, 0xffffffu,
                                                        0x7fffffffu, 0xffffffu, 0xffffffu};
                constexpr std::array<uint32_t, 8> second{0u, 0u, 0u, 1u, 0u, 0u, 0x1ffu, 1u};
                const bool alias = variant == first.size() - 1;
                uint32_t firstWord = 0u, secondWord = 0u;
                std::memcpy(&firstWord, stock.object.data(), sizeof(firstWord));
                std::memcpy(&secondWord, stock.object.data() + (alias ? 0u : 4u), sizeof(secondWord));
                memory &= firstWord == (alias ? second[variant] : first[variant]) && secondWord == second[variant];
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == first[variant];
            }
            if (cluster == "C04432")
            {
                constexpr std::array<uint32_t, 4> sizes{0u, 552u, 0xffffff48u, 184u};
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == sizes[variant];
            }
            if (cluster == "C04433")
            {
                constexpr std::array<uint32_t, 4> modes{kFileSoundSentinel, 3u, 2u, 0x80000000u};
                constexpr std::array<uint32_t, 5> bases{0x7f0000u, 0x510000u, 0x800000u, 0x520000u, 0x510000u};
                memory &= stock.fileSoundMode == modes[variant];
                resultExpected = static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])) == bases[GA2_DISC];
            }
            const bool result = resultExpected && sameDeclaredReturn(stock.registers, native.registers, leaf.width);
            const bool saved = sameCalleeSaved(stock.registers, native.registers);
            const bool returnPc = stock.registers.pc == kHalt && native.registers.pc == kHalt &&
                                  !stock.registers.in_delay_slot && !native.registers.in_delay_slot;
            abiFailures += !(ran && memory && result && saved && returnPc);
            timingFailures += !(ran && stock.cycles == native.cycles);
            if (ran && memory && registers && result && stock.cycles == native.cycles)
                continue;
            unsigned gprDiff = 0;
            for (unsigned reg = 0; reg < 32; ++reg)
                if (std::memcmp(&abiExpected.r[reg], &native.registers.r[reg], sizeof(abiExpected.r[reg])) != 0)
                {
                    gprDiff |= 1u << reg;
                    if (heapSearch || leaf.insertionLabel || cluster == "C06407" || cluster == "C06421" ||
                        cluster == "C06410" || cluster == "C06423" || cluster == "C06406" || cluster == "C06409" || cluster == "C06404" || cluster == "C06418" ||
                        cluster == "C06419" || cluster == "C06420" || cluster == "C00262" ||
                        cluster == "C06405" || cluster == "C06541" || cluster == "C05673" || cluster == "C00238" ||
                        cluster == "C05508" || cluster == "C06055" || cluster == "C06056" ||
                        cluster == "C00236" || cluster == "C00254" || cluster == "C05620" || cluster == "C05624" ||
                        cluster == "C05701" || cluster == "C05703" || cluster == "C05726" || cluster == "C05727" ||
                        cluster == "C05549" || cluster == "C05605" || cluster == "C06061" || cluster == "C06062" ||
                        cluster == "C05688" || cluster == "C05718" ||
                        cluster == "C01803" || cluster == "C00241" || cluster == "C00263" ||
                        parseLong(cluster) || cluster == "C00013" || cluster == "C05671" ||
                        cluster == "C00011" || cluster == "C00014" || cluster == "C00024" || cluster == "C00048")
                        std::fprintf(stderr, "  r%u %016llx:%016llx / %016llx:%016llx\n", reg,
                                     static_cast<unsigned long long>(_mm_cvtsi128_si64(_mm_srli_si128(abiExpected.r[reg], 8))),
                                     static_cast<unsigned long long>(_mm_cvtsi128_si64(abiExpected.r[reg])),
                                     static_cast<unsigned long long>(_mm_cvtsi128_si64(_mm_srli_si128(native.registers.r[reg], 8))),
                                     static_cast<unsigned long long>(_mm_cvtsi128_si64(native.registers.r[reg])));
                }
            std::fprintf(stderr, "%s %s variant=%u ran=%d memory=%d typed-return=%d saved=%d return-pc=%d gpr-mask=%08x branch=%08x/%08x cycles=%llu/%llu\n",
                         GA2_DISC_NAME, leaf.cluster, variant, ran, memory, result, saved, returnPc, gprDiff,
                         stock.registers.branch_pc, native.registers.branch_pc,
                         static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
            ++failures;
        }
    }
    std::printf("%s Wave 7 gaps: %u ABI/memory comparisons, %u failed; %u cycle mismatches\n",
                GA2_DISC_NAME, cases, abiFailures, timingFailures);
    std::printf("%s Wave 7 gaps: %u stock comparisons, %u failed\n", GA2_DISC_NAME, cases, failures);
    return cases == 0 || failures != 0;
}
GA2_END_DISC_NS

int main(int argc, char **argv)
{
    if (argc > 2)
        return 1;
    return GA2_DISC_NS::runW7LeafStockProof(argc == 2 ? argv[1] : "");
}
