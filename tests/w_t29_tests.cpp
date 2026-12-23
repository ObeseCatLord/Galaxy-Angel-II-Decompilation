// Art-free checks for the t29 small leaf group. Expected addresses and offsets are calculated from the raw listings.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t15.h"

#include "ga2/data_addr_wave_t29.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00810000u;
        constexpr uint32_t kObj = 0x00820000u;
        constexpr uint32_t kNested = 0x00830000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t eGlobalClear = 0x002cd3a8u, eGameObject = 0x002cca6cu;
        constexpr uint32_t eRear = 0x002d5970u, eCockpit = 0x002d59e0u, eCamera = 0x002d5a50u, eHyper = 0x002d5ae8u;
        constexpr uint32_t eReturnLui = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t eGlobalClear = 0x002e98c4u, eGameObject = 0x002e8fbcu;
        constexpr uint32_t eRear = 0x002f2148u, eCockpit = 0x002f21b8u, eCamera = 0x002f2228u, eHyper = 0x002f22c0u;
        constexpr uint32_t eReturnLui = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t eGlobalClear = 0x002ceec8u, eGameObject = 0x002ce58cu;
        constexpr uint32_t eRear = 0x002d74b8u, eCockpit = 0x002d7528u, eCamera = 0x002d7598u, eHyper = 0x002d7630u;
        constexpr uint32_t eReturnLui = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t eGlobalClear = 0x002f7974u, eGameObject = 0x002f7070u;
        constexpr uint32_t eRear = 0x00300388u, eCockpit = 0x003003f8u, eCamera = 0x00300468u, eHyper = 0x00300500u;
        constexpr uint32_t eReturnLui = 0x002f0000u;
#else
        constexpr uint32_t eGlobalClear = 0x002ea974u, eGameObject = 0x002ea06cu;
        constexpr uint32_t eRear = 0x002f3208u, eCockpit = 0x002f3278u, eCamera = 0x002f32e8u, eHyper = 0x002f3380u;
        constexpr uint32_t eReturnLui = 0x002f0000u;
#endif
    }

    int runW29SimpleLeaves()
    {
        installArena();
        GA2T_CHECK(kData_GlobalWord_C02463_2cd3a8 == eGlobalClear);
        GA2T_CHECK(kData_GameObjectPtr_C02874_2cca6c == eGameObject);
        GA2T_CHECK(kData_Vtbl_CSLGRearViewManager == eRear && kData_Vtbl_CSLGCockpitViewManager == eCockpit);
        GA2T_CHECK(kData_Vtbl_CSLGCameraViewManager == eCamera && kData_Vtbl_CSLGHyperWeaponCameraManager == eHyper);

        W32(kSelf + 0x144, 0xaaaaaaaa); W32(kSelf + 0x148, 0xbbbbbbbb); W32(kSelf + 0x14c, 0xcccccccc);
        Game_StoreWords144And148_C01817(gptr<void>(kSelf), 0x12345678u, 0x87654321u);
        GA2T_CHECK(R32(kSelf + 0x144) == 0x12345678u && R32(kSelf + 0x148) == 0x87654321u);
        GA2T_CHECK(R32(kSelf + 0x14c) == 0xccccccccu);

        W32(eGlobalClear, 0xfeedfaceu);
        GA2T_CHECK(Game_ClearGlobalWord_C02463() == eReturnLui);
        GA2T_CHECK(R32(eGlobalClear) == 0u);

        W32(kSelf + 0x60, kObj);
        const float value = -17.25f;
        GA2T_CHECK(Game_StoreFloatToObjectD4_C02576(gptr<void>(kSelf), value) == kObj);
        GA2T_CHECK(RF(kObj + 0xD4) == value);

        W32(kSelf + 0x90, 0xaaaaaaaa);
        Game_StoreWord90_C02593(gptr<void>(kSelf), 0x87654321u);
        GA2T_CHECK(R32(kSelf + 0x90) == 0x87654321u);

        Game_InitRearViewManager_C02625(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSelf) == eRear && R32(kSelf + 4) == 0u);
        W32(kSelf + 4, 0xaaaaaaaa); W32(kSelf + 8, 0xbbbbbbbb); W32(kSelf + 0xc, 0xcccccccc);
        GA2T_CHECK(Game_InitCockpitViewManager_C02659(gptr<void>(kSelf)) == eCockpit);
        GA2T_CHECK(R32(kSelf) == eCockpit && R32(kSelf + 4) == 0u && R32(kSelf + 8) == 0u && R32(kSelf + 0xc) == 1u);
        Game_InitCameraViewManager_C02700(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSelf) == eCamera && R32(kSelf + 8) == 0u);
        Game_InitHyperWeaponCameraManager_C02756(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSelf) == eHyper && R32(kSelf + 4) == 0u);

        W32(kSelf, kObj); W32(kObj + 4, 3u); W32(kObj + 0xc, 0u);
        Game_SetFlagWordCIfWord4_C02834(gptr<void>(kSelf));
        GA2T_CHECK(R32(kObj + 0xc) == 1u);
        W32(kObj + 4, 0u); W32(kObj + 0xc, 0xabcdef01u);
        Game_SetFlagWordCIfWord4_C02834(gptr<void>(kSelf));
        GA2T_CHECK(R32(kObj + 0xc) == 0xabcdef01u);

        W32(eGameObject, kObj);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t off74 = 0x6f0u, off10 = 0x660u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t off74 = 0xd80u, off10 = 0xc6cu;
#else
        constexpr uint32_t off74 = 0xb94u, off10 = 0xb00u;
#endif
        W32(kObj + off74, 0xaaaaaaaa); W32(kObj + 0x6f0, 0xaaaaaaaa); W32(kObj + 0xb94, 0xaaaaaaaa); W32(kObj + 0xd80, 0xaaaaaaaa);
        GA2T_CHECK(Game_ClearGlobalObjectWord6F0_C02874() == 0u);
        GA2T_CHECK(R32(kObj + off74) == 0u);

        W32(kObj + off10, kNested); W32(kObj + 0x660, kNested); W32(kObj + 0xb00, kNested); W32(kObj + 0xc6c, kNested);
        W32(kNested + 0x188, 0xdeadbeefu);
        GA2T_CHECK(Game_ClearNestedObjectWord188_C02910() == 0u);
        GA2T_CHECK(R32(kNested + 0x188) == 0u);

        W32(kSelf, 0xaaaaaaaa); W32(kSelf + 4, 0xbbbbbbbb);
        Game_ClearWords0And4_C02961(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSelf) == 0u && R32(kSelf + 4) == 0u);
        Game_StoreWord5C_C03334(gptr<void>(kSelf), 0x1234abcd);
        GA2T_CHECK(R32(kSelf + 0x5c) == 0x1234abcdu);

        W32(kSelf + 0x74, 0x7fffffffu);
        GA2T_CHECK(Game_IsWord74NonNegative_C03955(gptr<void>(kSelf)) == 1u);
        W32(kSelf + 0x74, 0x80000000u);
        GA2T_CHECK(Game_IsWord74NonNegative_C03955(gptr<void>(kSelf)) == 0u);
        return 0;
    }
    GA2T_REGISTER(runW29SimpleLeaves);

    int runW29PostEffectRecordCopy()
    {
        installArena();
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t count = 0x30u, srcOff = 0x5B60u, destOff = 0x5C84u, keyOff = 0x5DA0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t count = 0x24u, srcOff = 0x5B20u, destOff = 0x5C44u, keyOff = 0x5D60u;
#else
        constexpr uint32_t count = 0x28u, srcOff = 0x5B20u, destOff = 0x5C44u, keyOff = 0x5D60u;
#endif
        constexpr uint32_t bytes = keyOff + count * 0x124u + 16u;
        for (uint32_t i = 0; i < bytes; ++i)
            mem(kSelf)[i] = static_cast<uint8_t>(i * 37u + (i >> 3) + 0x29u);

        auto verifyCopy = [&](uint32_t idx, uint32_t a1, uint32_t a2)
        {
            std::array<uint8_t, bytes> expected{};
            std::memcpy(expected.data(), mem(kSelf), bytes);
            const uint32_t dstOff = destOff + idx * 0x124u;
            for (uint32_t off = 0; off < 0x120u; off += 0x20u)
            {
                uint8_t chunk[0x20];
                std::memcpy(chunk, expected.data() + srcOff + off, sizeof(chunk));
                std::memcpy(expected.data() + dstOff + off, chunk, sizeof(chunk));
            }
            std::memcpy(expected.data() + dstOff + 0x120u, expected.data() + srcOff + 0x120u, 4);
            const uint16_t key1 = static_cast<uint16_t>(a1), key2 = static_cast<uint16_t>(a2);
            std::memcpy(expected.data() + keyOff + idx * 0x124u + 4u, &key1, 2);
            std::memcpy(expected.data() + keyOff + idx * 0x124u + 6u, &key2, 2);
            GA2T_CHECK(Game_CopyPostEffectRecord_C01583(gptr<void>(kSelf), a1, a2) == kSelf + keyOff + idx * 0x124u);
            GA2T_CHECK(std::memcmp(mem(kSelf), expected.data(), bytes) == 0);
        };

        verifyCopy(0u, 1u, 2u); // Unaligned destination exercises the LDL/LDR path.
        verifyCopy(1u, 1u, 3u); // 8-byte alignment: LD/SD path
        verifyCopy(count - 1u, 0u, count + 5u);

        std::array<uint8_t, bytes> before{};
        std::memcpy(before.data(), mem(kSelf), bytes);
        const uint32_t sum = count + 6u;
        GA2T_CHECK(Game_CopyPostEffectRecord_C01583(gptr<void>(kSelf), 0u, sum) == sum);
        GA2T_CHECK(std::memcmp(mem(kSelf), before.data(), bytes) == 0);
        GA2T_CHECK(Game_CopyPostEffectRecord_C01583(gptr<void>(kSelf), 0x40000000u, 0u) == 0u);
        GA2T_CHECK(std::memcmp(mem(kSelf), before.data(), bytes) == 0);
        return 0;
    }
    GA2T_REGISTER(runW29PostEffectRecordCopy);

    int runW29PostEffectEntryRange()
    {
#if GA2_DISC_IS(EIGOU_1)
        installArena();
        constexpr uint32_t object = 0x00840000u, entries = 0x00850000u;
        constexpr uint32_t outFirst = 0x00860000u, outEnd = outFirst + 4u, outSum = outFirst + 8u;
        constexpr uint32_t ring = 0x00900000u;
        constexpr uint32_t entryStride = 0x24u;
        GA2T_CHECK(kData_Thresholds_C01799 == 0x0030bb80u);
        W32(kData_Thresholds_C01799 + 4u, 4u); // table[1] threshold
        W32(kData_Thresholds_C01799 + 8u, 0xFFFFFFFFu); // table[2] rejects every unsigned byte score
        W32(object + 0xC, entries); W32(object + 0x10, entries + 3u * entryStride);
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const uint32_t entry = entries + i * entryStride;
            W32(entry, 0x100u + i); W32(entry + 4u, 0x200u + i);
            W32(entry + 0x1Cu, 7u + i * 2u);
            *mem(entry + 0x1Fu) = static_cast<uint8_t>(i == 0u ? 1u : i + 3u);
            *mem(entry + 0x20u) = 0;
        }
        *mem(entries + entryStride + 0x20u) = 3u;
        *mem(entries + 2u * entryStride + 0x20u) = 2u;
        W32(outFirst, 0xaaaaaaaa); W32(outEnd, 0xbbbbbbbb); W32(outSum, 0xcccccccc);
        const int64_t bit1Result = Game_SelectPostEffectEntryRange_C01799(
            gptr<void>(object), 1u, gptr<uint32_t>(outFirst), gptr<uint32_t>(outEnd), gptr<int32_t>(outSum), 0u);
        GA2T_CHECK(bit1Result == -1);
        // the third score (5) is above the threshold: the range ends there
        GA2T_CHECK(R32(outFirst) == 1u && R32(outEnd) == 2u && R32(outSum) == 9u);
        *mem(entries + 2u * entryStride + 0x1Fu) = 4u; // none above it: the range goes to the last entry
        GA2T_CHECK(Game_SelectPostEffectEntryRange_C01799(gptr<void>(object), 1u, gptr<uint32_t>(outFirst),
                                                         gptr<uint32_t>(outEnd), gptr<int32_t>(outSum), 0u) == -1);
        GA2T_CHECK(R32(outFirst) == 1u && R32(outEnd) == 3u && R32(outSum) == 20u);

        // A nonzero high 32-bit ring argument must take the ring path even though its low pointer bits are zero.
        W32(object + 0xC, entries); W32(object + 0x10, entries + 3u * entryStride);
        *mem(entries + entryStride + 0x20u) = 1u;
        *mem(entries + 2u * entryStride + 0x20u) = 5u;
        W32(0x84u, 0xFFFFFFFFu); W32(0x78u, 0x201u); W32(0x7Cu, 0x101u);
        W32(outFirst, 0xaaaaaaaa); W32(outEnd, 0xbbbbbbbb); W32(outSum, 0xcccccccc);
        const int64_t ringResult = Game_SelectPostEffectEntryRange_C01799(
            gptr<void>(object), 1u, gptr<uint32_t>(outFirst), gptr<uint32_t>(outEnd), gptr<int32_t>(outSum), 0x100000000ull);
        GA2T_CHECK(ringResult == 0);
        GA2T_CHECK(R32(outFirst) == 1u && R32(outEnd) == 3u && R32(outSum) == 20u);
        GA2T_CHECK(*mem(entries + entryStride + 0x20u) == 9u && *mem(entries + 2u * entryStride + 0x20u) == 5u);

        W32(outFirst, 0xaaaaaaaa); W32(outEnd, 0xbbbbbbbb); W32(outSum, 0xcccccccc);
        GA2T_CHECK(Game_SelectPostEffectEntryRange_C01799(gptr<void>(object), 0x100000000ull,
                                                         gptr<uint32_t>(outFirst), gptr<uint32_t>(outEnd),
                                                         gptr<int32_t>(outSum), 0u) == 0);
        GA2T_CHECK(R32(outFirst) == 0xaaaaaaaau && R32(outEnd) == 0xbbbbbbbbu && R32(outSum) == 0xccccccccu);
        W32(object + 0x10, entries);
        GA2T_CHECK(Game_SelectPostEffectEntryRange_C01799(gptr<void>(object), 1u, gptr<uint32_t>(outFirst),
                                                         gptr<uint32_t>(outEnd), gptr<int32_t>(outSum), 0u) == 0);
        W32(object + 0x10, entries + 3u * entryStride);
        GA2T_CHECK(Game_SelectPostEffectEntryRange_C01799(gptr<void>(object), 2u, gptr<uint32_t>(outFirst),
                                                         gptr<uint32_t>(outEnd), gptr<int32_t>(outSum), 0u) == 0);
#endif
        return 0;
    }
    GA2T_REGISTER(runW29PostEffectEntryRange);

    int runW29FlagBit()
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        installArena();
        constexpr uint32_t self = 0x00840000u;
        W32(self + 0x48, 0u); GA2T_CHECK(Game_GetWord48Bit1_C03606(gptr<void>(self)) == 0u);
        W32(self + 0x48, 2u); GA2T_CHECK(Game_GetWord48Bit1_C03606(gptr<void>(self)) == 1u);
        W32(self + 0x48, 1u); GA2T_CHECK(Game_GetWord48Bit1_C03606(gptr<void>(self)) == 0u);
        W32(self + 0x48, 0xFFFFFFFFu); GA2T_CHECK(Game_GetWord48Bit1_C03606(gptr<void>(self)) == 1u);
#endif
        return 0;
    }
    GA2T_REGISTER(runW29FlagBit);

    int runW29SaveRecordInit()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        installArena();
        constexpr uint32_t self = 0x00840000u;
        for (uint32_t i = 0; i < 0x134u; ++i) *mem(self + i) = 0xA5u;
        Game_InitPostEffectSaveRecord_C06787(gptr<void>(self));
        for (uint32_t i = 0; i < 8u; ++i) GA2T_CHECK(*mem(self + i) == 0u);
        for (uint32_t i = 8u; i < 0xB4u; ++i) GA2T_CHECK(*mem(self + i) == 0u);
        for (uint32_t i = 0; i < 0x20u; ++i)
        {
            GA2T_CHECK(R32(self + 0xB4u + i * 2u) % 0x10000u == 1u);
            GA2T_CHECK(R32(self + 0xF4u + i * 2u) % 0x10000u == 0u);
        }
    #endif
        return 0;
    }
    GA2T_REGISTER(runW29SaveRecordInit);

    int runW29HideSavedCgEntry()
    {
        installArena();
        constexpr uint32_t self = 0x00840000u, root = 0x00850000u;
        constexpr uint32_t manager = 0x00860000u, obj = 0x00870000u;
        W32(kData_GameObjectPtr_C02874_2cca6c, root);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        W32(root + 0x458, manager);
#elif GA2_DISC_IS(EIGOU_1)
        W32(root + 0x500, manager);
#else
        W32(root + 0x460, manager);
#endif
        W32(self + 0x160, obj); W32(self + 0x168, 0x12345678u);
        W32(obj + 8, 0u); W32(obj + 0x10, 0xA1234567u);
        GA2T_CHECK(Game_HideSavedCgEntry_C01893(gptr<void>(self)) == 1u);
        GA2T_CHECK(R32(obj + 0x10) == (0xA1234567u & 0xDFFFFFFFu));
        GA2T_CHECK(R32(self + 0x168) == 0u);
        return 0;
    }
    GA2T_REGISTER(runW29HideSavedCgEntry);

    int runW29CgPairUpdate()
    {
        installArena();
        constexpr uint32_t self = 0x00840000u;
        constexpr uint32_t record = self + 8u + 2u * 8u;
        W32(self + 0x9C, 2u);
        const float x = 12.5f, y = -3.25f;
        W32(record + 0x50, 0x41200000u); W32(record + 0x54, 0xC0400000u);
        Game_UpdateCgPairAndStep_C03387(gptr<void>(self), x, y, 5.0f);
        GA2T_CHECK(RF(self + 0x80) == 5.0f && RF(self + 0x84) == 0.0f);
        GA2T_CHECK(RF(self + 0x70) == x && RF(self + 0x74) == y);
        GA2T_CHECK(RF(self + 0x78) == 10.0f && RF(self + 0x7C) == -3.0f);
        Game_UpdateCgPairAndStep_C03387(gptr<void>(self), x, y, 0.0f);
        GA2T_CHECK(RF(self + 0x80) == 0.0f && RF(self + 0x84) == 0.0f);
        GA2T_CHECK(RF(self + 0x70) == x && RF(self + 0x74) == y);
        GA2T_CHECK(RF(self + 0x78) == x && RF(self + 0x7C) == y);
        GA2T_CHECK(RF(record + 0x50) == x && RF(record + 0x54) == y);
        return 0;
    }
    GA2T_REGISTER(runW29CgPairUpdate);

    int runW29SelectedRangeCount()
    {
#if !GA2_DISC_IS(EIGOU_1)
        installArena();
        R5900Context &ctx = installContext();
        // The selector receives three pointers into the caller's guest stack frame.
        ::ga2::abi::setScalarReg(ctx.r[29], 0x01f00000u);
        constexpr uint32_t self = 0x00840000u, entries = 0x00850000u;
        constexpr uint32_t stride = 0x20u;
        W32(self + 0xC, entries); W32(self + 0x10, entries + 3u * stride);
        for (uint32_t i = 0; i < 6u; ++i) W32(kData_Table6_2e0260 + i * 4u, i == 1u ? 1u : 0u);
        for (uint32_t i = 0; i < 3u; ++i)
        {
            W32(entries + i * stride, i + 1u);
            *mem(entries + i * stride + 0xDu) = 4u + i;
            *mem(entries + i * stride + 0xEu) = 1u;
        }
        *mem(entries + 0xFu) = 1u;
        *mem(entries + stride + 0xFu) = 5u;
        *mem(entries + 2u * stride + 0xFu) = 9u;
        GA2T_CHECK(Game_CountSelectedRangeEntries_C06827(gptr<void>(self), 1u, 0u) == 2);
        GA2T_CHECK(*mem(entries + 0xFu) == 1u);
        GA2T_CHECK(*mem(entries + stride + 0xFu) == 5u);
        GA2T_CHECK(*mem(entries + 2u * stride + 0xFu) == 1u);
        GA2T_CHECK(Game_CountSelectedRangeEntries_C06827(gptr<void>(self), 0x100000000ull, 0u) == 0);
#endif
        return 0;
    }
    GA2T_REGISTER(runW29SelectedRangeCount);

    int runW29BlendRecordInit()
    {
        installArena();
        constexpr uint32_t self = 0x00840000u, input = 0x00850000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t durationOff = 0x4Cu, targetOff = 0x54u, progressOff = 0x48u;
        constexpr uint32_t firstOff = 0x5Cu, secondOff = 0x60u;
#else
        constexpr uint32_t durationOff = 0x48u, targetOff = 0x50u, progressOff = 0x44u;
        constexpr uint32_t firstOff = 0x58u, secondOff = 0x5Cu;
#endif
        for (uint32_t i = 0; i < 5u; ++i) W32(input + i * 4u, static_cast<uint32_t>(i == 0u ? -10 : i == 1u ? 20 : i == 2u ? 10 : i == 3u ? -500 : 750));
        W32(self + targetOff, 0x41200000u);
        GA2T_CHECK(Game_InitBlendRecord_C03795(gptr<void>(self), 0u, 0u, 3, gptr<int32_t>(input)) == 4);
        GA2T_CHECK(R32(self + targetOff) == 0x41200000u);
        GA2T_CHECK(Game_InitBlendRecord_C03795(gptr<void>(self), 0x1122334455667788ull,
                                               0x8877665544332211ull, 4, gptr<int32_t>(input)) == 0);
        GA2T_CHECK(RF(self + firstOff) == -10.0f && RF(self + secondOff) == 20.0f);
        GA2T_CHECK(RF(self + durationOff) == ::ga2::floatFromBits(0x3C888888u));
        GA2T_CHECK(RF(self + progressOff) == -0.5f && RF(self + targetOff) == 0.0f);
        W32(input + 8u, 1000u); W32(input + 12u, 250u); W32(input + 16u, 750u);
        GA2T_CHECK(Game_InitBlendRecord_C03795(gptr<void>(self), 0u, 0u, 0x100000000ll, gptr<int32_t>(input)) == 0);
        GA2T_CHECK(RF(self + durationOff) == 1.0f && RF(self + progressOff) == 0.25f && RF(self + targetOff) == 0.75f);
        return 0;
    }
    GA2T_REGISTER(runW29BlendRecordInit);

    int runW29RamblingCopy()
    {
        installArena();
        constexpr uint32_t self = 0x00840000u, source = 0x00850001u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t length = 0x3Cu;
#else
        constexpr uint32_t length = 0x18u;
#endif
        for (uint32_t i = 0; i < length + 4u; ++i) *mem(source + i) = static_cast<uint8_t>(i * 13u + 7u);
        for (uint32_t i = 0; i < 0x100u; ++i) *mem(self + i) = 0xA5u;
        Game_CopyRamblingRenderData_C03727(gptr<void>(self), gptr<const uint8_t>(source));
        for (uint32_t i = 0; i < 0xB0u; ++i) GA2T_CHECK(*mem(self + i) == 0xA5u);
        for (uint32_t i = 0; i < length; ++i) GA2T_CHECK(*mem(self + 0xB0u + i) == static_cast<uint8_t>(i * 13u + 7u));
        for (uint32_t i = 0xB0u + length; i < 0x100u; ++i) GA2T_CHECK(*mem(self + i) == 0xA5u);
        return 0;
    }
    GA2T_REGISTER(runW29RamblingCopy);

    int runW29RamblingCgEntry()
    {
        installArena();
        constexpr uint32_t self = 0x00840000u, state = 0x00850000u, pair = self +
#if GA2_DISC_IS(EIGOU_1)
            0x8Cu;
#else
            0x88u;
#endif
        W32(pair, 0x00860000u); W32(pair + 4u, 0u); W32(pair + 0xCu, 7u);
        *mem(state + 0xBu) = 0u;
        GA2T_CHECK(Game_UpdateRamblingCgEntry_C03714(gptr<void>(self), gptr<void>(state)) == 0u);
        GA2T_CHECK(R32(pair + 0xCu) == 0u);

        W32(pair + 0xCu, 0u); *mem(state + 0xBu) = 2u;
        W32(state + 0xCu, 0x12AB34CDu);
        GA2T_CHECK(Game_UpdateRamblingCgEntry_C03714(gptr<void>(self), gptr<void>(state)) == 0u);
        GA2T_CHECK(R32(pair + 8u) == 0x12AB34CDu && R32(pair + 0xCu) == 2u);
        GA2T_CHECK(R32(pair + 0x10u) == 4000u && RF(pair + 0x14u) == 1.0f && RF(pair + 0x18u) == 1.0f);

        W32(pair + 0xCu, 1u); *mem(state + 0xBu) = 1u;
        GA2T_CHECK(Game_UpdateRamblingCgEntry_C03714(gptr<void>(self), gptr<void>(state)) == 0u);
        GA2T_CHECK(R32(pair + 0x10u) == 4000u && R32(pair + 0xCu) == 0u); // hidden, not started
        GA2T_CHECK(Game_UpdateRamblingCgEntry_C03714(gptr<void>(self), gptr<void>(state)) == 0u);
        GA2T_CHECK(R32(pair + 0x10u) == 1900u && R32(pair + 0xCu) == 2u);
        return 0;
    }
    GA2T_REGISTER(runW29RamblingCgEntry);

    int runW29SelectedBlendFloats()
    {
        installArena();
        constexpr uint32_t self = 0x00840000u, game = 0x00850000u, selected = 0x00860000u;
        constexpr uint32_t global = 0x00870000u, outer = 0x00880000u, out = 0x00890000u;
        constexpr uint32_t table = 0x008A0000u, stream = 0x008B0000u;
        W32(kData_GameObjectPtr_C02874_2cca6c, game);
        W32(kData_BlendResultBufferGlobal_C02795, global);
        W32(global + 0xC, outer); W32(outer, out);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        W32(game + 0x544, 1u); W32(game + 0x174 + 4u, selected);
        constexpr uint32_t recordOffset = 0x180u;
#else
#if GA2_DISC_IS(EIGOU_1)
        W32(game + 0x5FC, 1u);
#else
        W32(game + 0x554, 1u);
#endif
        W32(game + 0x178, 0u); W32(game + 0x178 + 4u, selected);
        constexpr uint32_t recordOffset = 0x190u;
#endif
        WF(selected + recordOffset, 2500.0f);
        WF(selected + recordOffset + 8u, 4500.0f);
        W32(self, stream); W32(stream + 8u, table);
        WF(table + 4u, 33.5f);
        W32(out, 0xaaaaaaaa); W32(out + 4u, 0xbbbbbbbb); W32(out + 8u, 0xcccccccc);
        GA2T_CHECK(Game_LoadSelectedBlendFloats_C02795(gptr<void>(self)) == 0);
        const float scale = ::ga2::floatFromBits(0x3A83126Eu);
        GA2T_CHECK(RF(out) == 2500.0f * scale);
        GA2T_CHECK(RF(out + 4u) == 33.5f);
        GA2T_CHECK(RF(out + 8u) == 4500.0f * scale);
        W32(out, 0xaaaaaaaa); W32(out + 4u, 0xbbbbbbbb); W32(out + 8u, 0xcccccccc);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        W32(game + 0x174 + 4u, 0u);
#else
        W32(game + 0x178 + 4u, 0u);
#endif
        GA2T_CHECK(Game_LoadSelectedBlendFloats_C02795(gptr<void>(self)) == 0);
        GA2T_CHECK(R32(out) == 0xaaaaaaaau && R32(out + 4u) == 0xbbbbbbbbu && R32(out + 8u) == 0xccccccccu);
        return 0;
    }
    GA2T_REGISTER(runW29SelectedBlendFloats);
}
GA2_END_DISC_NS
