// orig mugen-1 0x16bd58, eigou-1 0x16e878, eigou-2 0x16c878; cluster C01647
// Select and initialize a unit object, then attach it to one of the owner's indexed tables.
#include "ga2gen.h"

#include <cstdint>

#include "common/w_t114_frame.h"
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kC01647SecondaryTable = 0x2bcu;
constexpr uint32_t kC01647MaxIndex = 0x2b8u;
constexpr uint32_t kC01647RegisterFlagOffset = 0x180u;
constexpr uint32_t kC01647OwnerUnit = 0x554u;
constexpr uint32_t kC01647PrimaryNeedle = 0x002fd118u;
constexpr uint32_t kC01647SecondaryNeedle = 0x002fc8f8u;
constexpr uint32_t kC01647FirstId = 0x33u;
constexpr uint32_t kC01647SizeCrestSpecial = 0xd10u, kC01647SizeCrest = 0xaa0u;
constexpr uint32_t kC01647SizeEnemy = 0xb80u, kC01647SizeLucky = 0xac0u;
constexpr uint32_t kC01647SizeKungFu = 0xab0u, kC01647SizeTrick = 0xac0u;
constexpr uint32_t kC01647SizeOldCrest = 0xaa0u, kC01647SizeSharp = 0xaf0u;
constexpr uint32_t kC01647SizeFriend = 0xa50u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kC01647SecondaryTable = 0x30cu;
constexpr uint32_t kC01647MaxIndex = 0x308u;
constexpr uint32_t kC01647RegisterFlagOffset = 0x184u;
constexpr uint32_t kC01647OwnerUnit = 0x5fcu;
constexpr uint32_t kC01647PrimaryNeedle = 0x0030b6f8u;
constexpr uint32_t kC01647SecondaryNeedle = 0x0030adb0u;
constexpr uint32_t kC01647FirstId = 0x3du;
constexpr uint32_t kC01647SizeCrestSpecial = 0xe10u, kC01647SizeCrest = 0xba0u;
constexpr uint32_t kC01647SizeEnemy = 0xca0u, kC01647SizeLucky = 0xbc0u;
constexpr uint32_t kC01647SizeKungFu = 0xbb0u, kC01647SizeTrick = 0xbc0u;
constexpr uint32_t kC01647SizeOldCrest = 0xba0u, kC01647SizeSharp = 0xbf0u;
constexpr uint32_t kC01647SizeFriend = 0xb60u;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kC01647SecondaryTable = 0x2bcu;
constexpr uint32_t kC01647MaxIndex = 0x2b8u;
constexpr uint32_t kC01647RegisterFlagOffset = 0x180u;
constexpr uint32_t kC01647OwnerUnit = 0x554u;
constexpr uint32_t kC01647PrimaryNeedle = 0x002fe548u;
constexpr uint32_t kC01647SecondaryNeedle = 0x002fdd08u;
constexpr uint32_t kC01647FirstId = 0x33u;
constexpr uint32_t kC01647SizeCrestSpecial = 0xd10u, kC01647SizeCrest = 0xaa0u;
constexpr uint32_t kC01647SizeEnemy = 0xb80u, kC01647SizeLucky = 0xac0u;
constexpr uint32_t kC01647SizeKungFu = 0xab0u, kC01647SizeTrick = 0xac0u;
constexpr uint32_t kC01647SizeOldCrest = 0xaa0u, kC01647SizeSharp = 0xaf0u;
constexpr uint32_t kC01647SizeFriend = 0xa50u;
#else
#error "C01647 is present only on Mugen-1, Eigou-1, and Eigou-2"
#endif

// Entry ABI: a0=self, a1=index, a2=unitKind, a3=classifierCode,
// a4(path), a5(searchText), a6=usePrimaryTable. The EE listing reads the
// last three values from t0/t1/t2 respectively (N64 a4/a5/a6 registers).
gptr<void> C01647(gptr<void> self, int32_t index, int32_t unitKind, uint64_t classifierCode, gptr<const char> path,
                  gptr<const char> searchText, int32_t usePrimaryTable)
{
    ::ga2::GuestFrame frame(0x60u);
    for (uint32_t reg = 16u; reg <= 23u; ++reg)
        w114::save(frame, 0x10u + (reg - 16u) * 8u, reg);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, 31u);
    ::ga2::store<int32_t>(frame.addr(), usePrimaryTable);
    const uint32_t owner = self.addr;
    const uint32_t indexOffset = static_cast<uint32_t>(index) * 4u;
    const uint32_t primarySlot = owner + 0x178u + indexOffset;
    const uint32_t secondarySlot = owner + kC01647SecondaryTable + indexOffset;

    if (::ga2::load<uint32_t>(primarySlot) != 0u || ::ga2::load<uint32_t>(secondarySlot) != 0u)
        Game_ReleaseTableObjectPair_C01648(self, index);

    gptr<void> object;
    if (Libc_strstr(searchText, gptr<const char>(kC01647PrimaryNeedle)))
    {
        if (::ga2::load<int32_t>(owner + kC01647OwnerUnit) == index)
        {
            object = C00059(kC01647SizeCrestSpecial);
            Game_ConstructCrestUnit_C01972(object);
        }
        else
        {
            object = C00059(kC01647SizeCrest);
            CUnitCrest_CUnitCrest(object);
        }
    }
    else if (Libc_strstr(searchText, gptr<const char>(kC01647SecondaryNeedle)))
    {
        object = C00059(kC01647SizeEnemy);
        CUnitEnemy_CUnitEnemy(object);
    }
    else
    {
        const uint32_t idClass = static_cast<uint32_t>(index) - kC01647FirstId;
        const uint32_t kindClass = static_cast<uint32_t>(unitKind) - 0x0au;
        if (idClass < 6u)
        {
            switch (kindClass < 6u ? static_cast<uint32_t>(unitKind) : 0x0au)
            {
            case 0x0au:
                object = C00059(kC01647SizeLucky);
                CUnitOCLucky_CUnitOCLucky(object);
                break;
            case 0x0bu:
                object = C00059(kC01647SizeKungFu);
                CUnitOCKungFu_CUnitOCKungFu(object);
                break;
            case 0x0cu:
                object = C00059(kC01647SizeKungFu);
                C02050(object);
                break;
            case 0x0du:
                object = C00059(kC01647SizeTrick);
                C02073(object);
                break;
            case 0x0eu:
                object = C00059(kC01647SizeOldCrest);
                CUnitOldCrest_CUnitOldCrest(object);
                break;
            default: // unitKind == 0x0f after the unsigned dispatch bound check
                object = C00059(kC01647SizeSharp);
                CUnitOCSharp_CUnitOCSharp(object);
                break;
            }
        }
        else
        {
            object = C00059(kC01647SizeFriend);
            CUnitFriend_CUnitFriend(object);
        }
    }

    if (path)
    {
        ::ga2::store<uint32_t>(object.addr + 0x168u, static_cast<uint32_t>(index));
        const int32_t rangeStart = Game_MapIdToRangeStart(index);
        ::ga2::store<uint32_t>(object.addr + 0x170u, static_cast<uint32_t>(unitKind));
        ::ga2::store<int32_t>(object.addr + 0x16cu, rangeStart);
        ::ga2::store<uint32_t>(object.addr + 0x174u, static_cast<uint32_t>(classifierCode));
        if (classifierCode == 3u)
        {
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t classified = Game_ClassifyId(rangeStart);
#else
            const uint32_t classified = Game_ClassifyCode(static_cast<uint64_t>(static_cast<int64_t>(rangeStart)));
#endif
            ::ga2::store<uint32_t>(object.addr + 0x174u, classified);
        }
        C02212(object, path);
    }

    const int32_t previousMax = ::ga2::load<int32_t>(owner + kC01647MaxIndex);
    ::ga2::store<int32_t>(owner + kC01647MaxIndex, previousMax < index ? index : previousMax);

    if (::ga2::load<int32_t>(frame.addr()) != 0)
    {
        ::ga2::store<uint32_t>(primarySlot, object.addr);
        ::ga2::store<uint32_t>(object.addr + kC01647RegisterFlagOffset, 1u);
    }
    else
    {
        ::ga2::store<uint32_t>(object.addr + kC01647RegisterFlagOffset, 0u);
        ::ga2::store<uint32_t>(secondarySlot, object.addr);
    }
    return object;
}

GA2_END_DISC_NS
#endif
