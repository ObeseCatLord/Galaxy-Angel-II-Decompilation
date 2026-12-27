#include "ga2/assert_trap.h"
#include <cstring>
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "game/w_t785_map_scale.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kC01644FmtLookup131 = 0x002dee98u;
constexpr uint32_t kC01644FmtLoad131 = 0x002deeb0u;
constexpr uint32_t kC01644LookupSection131 = 0x002deed0u;
constexpr uint32_t kC01644InitialSection131 = 0x002deed8u;
constexpr uint32_t kC01644PathFormat131 = 0x002deee0u;
constexpr uint32_t kC01644FirstStringKey131 = 0x002deef0u;
constexpr uint32_t kC01644SecondStringKey131 = 0x002def00u;
constexpr uint32_t kC01644NextSection131 = 0x002def10u;
constexpr uint32_t kC01644MapSection131 = 0x002def18u;
constexpr uint32_t kC01644MapKeys131[3] = {0x002def20u, 0x002def28u, 0x002def30u};
constexpr uint32_t kC01644MapPathKey131 = 0x002def38u;
constexpr uint32_t kC01644MapEnabledKey131 = 0x002def50u;
constexpr uint32_t kC01644MapScaleKey131 = 0x002def68u;
constexpr uint32_t kC01644MapValueKeys131[2] = {0x002def78u, 0x002def88u};
constexpr uint32_t kC01644TaskSection131 = 0x002def98u;
constexpr uint32_t kC01644ItemsSection131 = 0x002defa0u;
constexpr uint32_t kC01644ItemIntFormats131[4] = {0x002defc8u, 0x002defd8u, 0x002deff0u, 0x002df008u};
constexpr uint32_t kC01644ItemFloatFormats131[6] = {0x002df020u, 0x002df038u, 0x002df050u,
                                                    0x002df068u, 0x002df080u, 0x002df098u};
constexpr uint32_t kC01644ItemLabelFormat131 = 0x002defb0u;
constexpr uint32_t kC01644CameraGlobal131 = 0x002cca70u;
constexpr uint32_t kC01644ListGlobal131 = 0x002cca6cu;
constexpr uint32_t kC01644NameVectorGlobal131 = 0x002b694cu;
constexpr uint32_t kC01644StoreWordsArg131 = 0x00164c90u;
// disc variant
#else
constexpr uint32_t kC01644FmtLookup131 = 0x002e0b38u;
constexpr uint32_t kC01644FmtLoad131 = 0x002e0b50u;
constexpr uint32_t kC01644LookupSection131 = 0x002e0b70u;
constexpr uint32_t kC01644InitialSection131 = 0x002e0b78u;
constexpr uint32_t kC01644PathFormat131 = 0x002e0b80u;
constexpr uint32_t kC01644FirstStringKey131 = 0x002e0b90u;
constexpr uint32_t kC01644SecondStringKey131 = 0x002e0ba0u;
constexpr uint32_t kC01644NextSection131 = 0x002e0bb0u;
constexpr uint32_t kC01644MapSection131 = 0x002e0bb8u;
constexpr uint32_t kC01644MapKeys131[3] = {0x002e0bc0u, 0x002e0bc8u, 0x002e0bd0u};
constexpr uint32_t kC01644MapPathKey131 = 0x002e0bd8u;
constexpr uint32_t kC01644MapEnabledKey131 = 0x002e0bf0u;
constexpr uint32_t kC01644MapScaleKey131 = 0x002e0c08u;
constexpr uint32_t kC01644MapValueKeys131[2] = {0x002e0c18u, 0x002e0c28u};
constexpr uint32_t kC01644TaskSection131 = 0x002e0c38u;
constexpr uint32_t kC01644ItemsSection131 = 0x002e0c40u;
constexpr uint32_t kC01644ItemIntFormats131[4] = {0x002e0c68u, 0x002e0c78u, 0x002e0c90u, 0x002e0ca8u};
constexpr uint32_t kC01644ItemFloatFormats131[6] = {0x002e0cc0u, 0x002e0cd8u, 0x002e0cf0u,
                                                    0x002e0d08u, 0x002e0d20u, 0x002e0d38u};
constexpr uint32_t kC01644ItemLabelFormat131 = 0x002e0c50u;
constexpr uint32_t kC01644CameraGlobal131 = 0x002ce590u;
constexpr uint32_t kC01644ListGlobal131 = 0x002ce58cu;
constexpr uint32_t kC01644NameVectorGlobal131 = 0x002b844cu;
constexpr uint32_t kC01644StoreWordsArg131 = 0x00166730u;
#endif
} // namespace

#endif
// orig zettai 0x15d638, mugen-1 0x164950, mugen-2 0x15f0d8, eigou-1 0x167108, eigou-2 0x1653c8; cluster C01644
// Read the battle configuration and initialize scene objects, weapons, units and effects.
void C01644(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0xaf0u);
    const uint32_t sp = frame.addr(), selfAddr = self.addr;
    uint32_t mainIdx, subIdx;
    // Preserve the exact guest frame saves made before the first call.
    for (uint32_t reg = 16u; reg <= 23u; ++reg)
        w114::save(frame, 0xa40u + 8u * (reg - 16u), reg);
    w114::save(frame, 0xa80u, 30u);
    w114::save(frame, 0xa88u, 31u);
    for (uint32_t reg = 20u; reg <= 31u; ++reg)
        ::ga2::store<float>(sp + 0xa90u + 8u * (reg - 20u), ::ga2::g_env.ctx->f[reg]);

    const uint32_t byte166 = ::ga2::load<uint8_t>(selfAddr + 0x166u);
    const uint32_t byte165 = ::ga2::load<uint8_t>(selfAddr + 0x165u);
    const uint32_t byte164 = ::ga2::load<uint8_t>(selfAddr + 0x164u);
    Common_SetWord0ToMinus1(frame.ptr<void>(0u));
    if (Game_NamedTableHasWord24OfGlobalWord() == 0u)
    {
        (void)Libc_sprintf_C05663(frame.ptr<char>(0x10u), ::ga2::gptr<const char>(kC01644FmtLookup131),
                                  static_cast<uint64_t>(byte166), static_cast<uint64_t>(byte165), 0u, 0u, 0u, 0u, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        (void)Common_SetCachedPath_C00227(frame.ptr<uint32_t>(0u), frame.ptr<const char>(0x10u), ::ga2::gptr<void>(0u),
                                          1u, 0u);
    }
    (void)Libc_sprintf_C05663(frame.ptr<char>(0x110u), ::ga2::gptr<const char>(kC01644FmtLoad131),
                              static_cast<uint64_t>(byte166), static_cast<uint64_t>(byte165), 0u, 0u, 0u, 0u, 0.0f,
                              0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    const auto c01644SignedPath131 = [](uint32_t value) -> uint64_t {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    mainIdx =
        Game_LoadIdxLookupByKey_C06323(::ga2::gptr<void>(selfAddr + 0x3f4u), c01644SignedPath131(sp + 0x110u)).addr;
    subIdx =
        Game_LoadIdxForSection_C01739(self, gptr<CIdxRead>(mainIdx), ::ga2::gptr<const char>(kC01644LookupSection131))
            .addr;
    const auto mainReader = ::ga2::gptr<::ga2::types::CIdxRead>(mainIdx);
    const auto sectionReader = ::ga2::gptr<::ga2::types::CIdxRead>(subIdx);

    if (CIdxRead_OpenSection(sectionReader, ::ga2::gptr<const char>(kC01644InitialSection131)) != 0)
    {
        if (::ga2::load<uint32_t>(kC01644CameraGlobal131) == 0u)
        {
            const uint32_t cacheSlot = sp + 0x210u;
            (void)Common_SetWord0ToMinus1(::ga2::gptr<void>(cacheSlot));
            (void)Libc_sprintf_C05663(frame.ptr<char>(0x220u), ::ga2::gptr<const char>(kC01644PathFormat131),
                                      static_cast<uint64_t>(byte166), static_cast<uint64_t>(byte165), 0u, 0u, 0u, 0u,
                                      0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            (void)Common_SetCachedPath_C00227(::ga2::gptr<uint32_t>(cacheSlot), frame.ptr<const char>(0x220u),
                                              ::ga2::gptr<void>(0u), 1u, 0u);
            const auto bankName = CIdxRead_GetStrPtrFromKey(
                sectionReader, ::ga2::gptr<const char>(kC01644FirstStringKey131), ::ga2::gptr<const char>(0u));
            if (bankName.addr != 0u)
                (void)C00799(::ga2::gptr<void>(::ga2::load<uint32_t>(kC01644NameVectorGlobal131)), 1, bankName, 0u, 0u);
            const auto collisionName = CIdxRead_GetStrPtrFromKey(
                sectionReader, ::ga2::gptr<const char>(kC01644SecondStringKey131), ::ga2::gptr<const char>(0u));
            C01869(collisionName);
            Common_ReleaseIndexAndMaybeFree_C00226(::ga2::gptr<void>(cacheSlot), 2u);
        }
    }
    if (CIdxRead_OpenSection(mainReader, ::ga2::gptr<const char>(kC01644NextSection131)) != 0)
    {
        if (!load<uint32_t>(kC01644CameraGlobal131))
        {
            Common_SetWord0ToMinus1(frame.ptr<void>(0x320u));
            (void)Libc_sprintf_C05663(frame.ptr<char>(0x330u), gptr<const char>(kC01644PathFormat131), byte166, byte165,
                                      0u, 0u, 0u, 0u, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
            (void)Common_SetCachedPath_C00227(frame.ptr<uint32_t>(0x320u), frame.ptr<const char>(0x330u),
                                              gptr<void>(0u), 1u, 0u);
            (void)C01732(CIdxRead_GetStrPtrFromIdx(mainReader, byte164, gptr<const char>(0u)));
            Common_ReleaseIndexAndMaybeFree_C00226(frame.ptr<void>(0x320u), 2u);
        }
        Game_StoreWords144And148_C01817(::ga2::gptr<void>(::ga2::load<uint32_t>(kC01644CameraGlobal131)),
                                        kC01644StoreWordsArg131, 0u);
    }

    if (CIdxRead_OpenSection(mainReader, ::ga2::gptr<const char>(kC01644MapSection131)) != 0)
    {
        const int32_t width = CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapKeys131[0]), 0);
        const int32_t height = CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapKeys131[1]), 0);
        const int32_t depth = CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapKeys131[2]), 0);
        constexpr float kMapScale131 = ::ga2::map_effects::worldUnitsPerGridUnit;
        ::ga2::store<float>(selfAddr + 0x500u, static_cast<float>(width) * kMapScale131);
        ::ga2::store<float>(selfAddr + 0x504u, static_cast<float>(height) * kMapScale131);
        ::ga2::store<float>(selfAddr + 0x508u, static_cast<float>(depth) * kMapScale131);
        const auto mapGrid = C00059(0x28u);
        Game_InitMapDataGrid_C01763(mapGrid, width, depth);
        ::ga2::store<uint32_t>(selfAddr + 0x510u, mapGrid.addr);
        const auto mapPath = CIdxRead_GetStrPtrFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapPathKey131),
                                                       ::ga2::gptr<const char>(0u));
        Game_LoadMapDataSet_C01765(::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x510u)), mapPath);

        const int32_t enabled = CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapEnabledKey131), 0);
        ::ga2::store<int32_t>(selfAddr + 0x5fcu, enabled);
        if (enabled != 0)
        {
            const int32_t scale = CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapScaleKey131), 0);
            const int32_t scaled = static_cast<int32_t>(static_cast<uint32_t>(scale) * 60u);
            ::ga2::store<float>(selfAddr + 0x608u, static_cast<float>(scaled));
        }
        ::ga2::store<int32_t>(
            selfAddr + 0x548u,
            CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapValueKeys131[0]), 0));
        ::ga2::store<int32_t>(
            selfAddr + 0x54cu,
            CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kC01644MapValueKeys131[1]), 0));
    }

    const auto cameraTask = Game_CreateCameraSetTask_C06824();
    (void)Common_MoveHandleNodeToList_C00092(self, ::ga2::load<uint32_t>(cameraTask.addr + 0x30u));
    if (CIdxRead_OpenSection(mainReader, ::ga2::gptr<const char>(kC01644TaskSection131)) != 0)
    {
        const auto task = Game_NewTask89_C02259();
        (void)Common_MoveHandleNodeToList_C00092(::ga2::gptr<void>(::ga2::load<uint32_t>(kC01644ListGlobal131)),
                                                 ::ga2::load<uint32_t>(task.addr + 0x30u));
        uint32_t count = 0u;
        for (;;)
        {
            const auto name =
                CIdxRead_GetStrPtrFromIdx(mainReader, static_cast<int32_t>(count), ::ga2::gptr<const char>(0u));
            ::ga2::store<uint32_t>(sp + 0x430u + count * 4u, name.addr);
            if (name.addr == 0u)
                break;
            ++count;
        }
        C02257(task, frame.ptr<::ga2::gptr<const char>>(0x430u), static_cast<int32_t>(count));
    }

    if (CIdxRead_OpenSection(mainReader, ::ga2::gptr<const char>(kC01644ItemsSection131)) != 0)
    {
        uint32_t itemIndex = 0u;
        const auto labelFor = [&](uint32_t index) {
            (void)Libc_sprintf_C05663(frame.ptr<char>(0x460u), ::ga2::gptr<const char>(kC01644ItemLabelFormat131),
                                      static_cast<uint64_t>(index), 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      0.0f, 0.0f, 0.0f);
            return CIdxRead_GetStrPtrFromKey(mainReader, frame.ptr<const char>(0x460u), ::ga2::gptr<const char>(0u));
        };
        auto label = labelFor(itemIndex);
        ::ga2::store<uint32_t>(sp + 0xa20u, label.addr);
        while (label.addr != 0u)
        {
            int32_t itemValues[4]{};
            for (uint32_t key = 0; key != 4u; ++key)
            {
                (void)Libc_sprintf_C05663(frame.ptr<char>(0x460u),
                                          ::ga2::gptr<const char>(kC01644ItemIntFormats131[key]),
                                          static_cast<uint64_t>(itemIndex), 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 0.0f);
                itemValues[key] = CIdxRead_GetIntFromKey(mainReader, frame.ptr<const char>(0x460u), key == 3u ? 1 : 0);
            }
            const uint32_t flags = static_cast<uint32_t>(itemValues[1]) | 6u;
            const uint32_t enabled = itemValues[2] != 0 ? 1u : 0u;
            const uint32_t visible = itemValues[3] != 0 ? 1u : 0u;

            constexpr uint32_t positions[] = {0x560u, 0x564u, 0x568u, 0x570u, 0x574u, 0x578u};
            for (uint32_t key = 0; key != 6u; ++key)
            {
                (void)Libc_sprintf_C05663(frame.ptr<char>(0x460u),
                                          ::ga2::gptr<const char>(kC01644ItemFloatFormats131[key]),
                                          static_cast<uint64_t>(itemIndex), 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 0.0f);
                store<float>(sp + positions[key],
                             CIdxRead_GetFloatFromKey_C00267(mainReader, frame.ptr<const char>(0x460u), 0.0f));
            }
            ++itemIndex;

            const auto item = Game_NewSlgSlotObject_C02263(static_cast<uint32_t>(itemValues[0]));
            (void)Common_MoveHandleNodeToList_C00092(::ga2::gptr<void>(::ga2::load<uint32_t>(kC01644ListGlobal131)),
                                                     ::ga2::load<uint32_t>(item.addr + 0x30u));
            C02264(load<float>(sp + positions[0]), load<float>(sp + positions[1]), load<float>(sp + positions[2]),
                   load<float>(sp + positions[3]), load<float>(sp + positions[4]), load<float>(sp + positions[5]), item,
                   ::ga2::gptr<const char>(::ga2::load<uint32_t>(sp + 0xa20u)), 0u);
            Game_SetWord_C02268(item, flags);
            Game_StoreWordViaPointer60_C02269(item, enabled);
            ShortB3_C02270(item, visible);

            label = labelFor(itemIndex);
            ::ga2::store<uint32_t>(sp + 0xa20u, label.addr);
        }
    }
    // disc variant

    // Local accessors materialize the exact signed-low key address and call the named IDX natives.
    {
        const auto keyAddr = [](int32_t zLow, int32_t mLow) -> uint32_t {
#if GA2_DISC_IS(ZETTAI)
            return 0x002E0000u + static_cast<uint32_t>(zLow);
#else
            return 0x002E0000u + static_cast<uint32_t>(mLow);
#endif
        };
        const auto readFloat = [&](uint32_t reader, int32_t zLow, int32_t mLow, float def) -> float {
            return CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(reader),
                                                   gptr<const char>(keyAddr(zLow, mLow)), def);
        };
        const auto readInt = [&](uint32_t reader, int32_t zLow, int32_t mLow, int32_t def) -> int32_t {
            return CIdxRead_GetIntFromKey(gptr<::ga2::types::CIdxRead>(reader), gptr<const char>(keyAddr(zLow, mLow)),
                                          def);
        };
        const auto readString = [&](uint32_t reader, int32_t zLow, int32_t mLow,
                                    gptr<const char> def) -> gptr<const char> {
            return CIdxRead_GetStrPtrFromKey(gptr<::ga2::types::CIdxRead>(reader),
                                             gptr<const char>(keyAddr(zLow, mLow)), def);
        };
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kViewListGlobal = 0x002B6640u; // 0x2b0000 + signed 0x6640
        constexpr uint32_t kSceneGlobal = 0x002D3BE8u;    // 0x2d0000 + signed 0x3be8
        constexpr int32_t kSceneVtableLow = -0x74B4;
#else
        constexpr uint32_t kViewListGlobal = 0x002B8140u; // 0x2c0000 + signed -0x7ec0
        constexpr uint32_t kSceneGlobal = 0x002D56E8u;    // 0x2d0000 + signed 0x56e8
        constexpr int32_t kSceneVtableLow = -0x74AC;
#endif

        const uint32_t idxReader = mainIdx;
        const float zero = 0.0f;

        // 0x15dcb8 / 0x15f758: first view section and its three row setups.
        if (CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(idxReader), gptr<const char>(keyAddr(-0x0F50, 0x0D50))) !=
            0)
        {
            const auto rowOwner = [] {
                const uint32_t viewList = ga2::load<uint32_t>(kViewListGlobal);
                return gptr<void>(ga2::load<uint32_t>(viewList + 8u));
            };
            const float f40 = readFloat(idxReader, -0x0F40, 0x0D60, zero);
            ga2::store<float>(sp + 0x580u, f40);
            const float f38 = readFloat(idxReader, -0x0F38, 0x0D68, zero);
            ga2::store<float>(sp + 0x584u, f38);
            const float f30 = readFloat(idxReader, -0x0F30, 0x0D70, zero);
            ga2::store<float>(sp + 0x588u, f30);
            ga2::store<float>(sp + 0x58Cu, zero);
            const float f28 = readFloat(idxReader, -0x0F28, 0x0D78, zero);
            ga2::store<float>(sp + 0x590u, f28);
            const float f20 = readFloat(idxReader, -0x0F20, 0x0D80, zero);
            ga2::store<float>(sp + 0x594u, f20);
            const float f18 = readFloat(idxReader, -0x0F18, 0x0D88, zero);
            ga2::store<float>(sp + 0x598u, f18);
            ga2::store<float>(sp + 0x59Cu, zero);
            const float f10 = readFloat(idxReader, -0x0F10, 0x0D90, zero);
            Common_SetRowPairOfElement(rowOwner(), 0u, 0u, gptr<const void>(sp + 0x580u), gptr<const void>(sp + 0x590u),
                                       f10);

            const float f08 = readFloat(idxReader, -0x0F08, 0x0D98, zero);
            ga2::store<float>(sp + 0x580u, f08);
            const float f00 = readFloat(idxReader, -0x0F00, 0x0DA0, zero);
            ga2::store<float>(sp + 0x584u, f00);
            const float ef8 = readFloat(idxReader, -0x0EF8, 0x0DA8, zero);
            ga2::store<float>(sp + 0x588u, ef8);
            ga2::store<float>(sp + 0x58Cu, zero);
            const float ef0 = readFloat(idxReader, -0x0EF0, 0x0DB0, zero);
            ga2::store<float>(sp + 0x590u, ef0);
            const float ee8 = readFloat(idxReader, -0x0EE8, 0x0DB8, zero);
            ga2::store<float>(sp + 0x594u, ee8);
            const float ee0 = readFloat(idxReader, -0x0EE0, 0x0DC0, zero);
            ga2::store<float>(sp + 0x598u, ee0);
            ga2::store<float>(sp + 0x59Cu, zero);
            const float ed8 = readFloat(idxReader, -0x0ED8, 0x0DC8, zero);
            Common_SetRowPairOfElement(rowOwner(), 0u, 1u, gptr<const void>(sp + 0x580u), gptr<const void>(sp + 0x590u),
                                       ed8);

            for (uint32_t i = 0; i != 8; ++i)
                ga2::store<float>(sp + 0x580u + i * 4u, zero);
            const float ed0 = readFloat(idxReader, -0x0ED0, 0x0DD0, zero);
            Common_SetRowPairOfElement(rowOwner(), 0u, 1u, gptr<const void>(sp + 0x580u), gptr<const void>(sp + 0x590u),
                                       ed0);

            const float ec8 = readFloat(idxReader, -0x0EC8, 0x0DD8, zero);
            ga2::store<float>(sp + 0x590u, ec8);
            const float ec0 = readFloat(idxReader, -0x0EC0, 0x0DE0, zero);
            ga2::store<float>(sp + 0x594u, ec0);
            const float eb8 = readFloat(idxReader, -0x0EB8, 0x0DE8, zero);
            ga2::store<float>(sp + 0x598u, eb8);
            ga2::store<float>(sp + 0x59Cu, 1.0f);
            Common_CopyFloatsToRecord90(rowOwner(), 0, gptr<const void>(sp + 0x590u));
        }

        // 0x15df34 / 0x15f9d4: make and attach the view object regardless of section presence.
        const uint32_t viewObject = Game_NewViewFacingObject_C02275().addr;
        ga2::store<uint32_t>(selfAddr + 0x80Cu, viewObject);
        Common_MoveHandleNodeToList_C00092(self, ga2::load<uint32_t>(viewObject + 0x30u));

        if (CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(idxReader), gptr<const char>(keyAddr(-0x0EB0, 0x0DF0))) !=
            0)
        {
            const int32_t first = readInt(idxReader, -0x0EA0, 0x0E00, 0);
            Game_SetWord_C02278(gptr<void>(ga2::load<uint32_t>(selfAddr + 0x80Cu)), static_cast<uint32_t>(first));
            const int32_t second = readInt(idxReader, -0x0E90, 0x0E10, 0);
            Game_SetWord_C02279(gptr<void>(ga2::load<uint32_t>(selfAddr + 0x80Cu)), static_cast<uint32_t>(second));
            const int32_t third = readInt(idxReader, -0x0E88, 0x0E18, 0);
            const int32_t fourth = readInt(idxReader, -0x0E80, 0x0E20, 0);
            Game_StoreConvertedWords_C02280(gptr<void>(ga2::load<uint32_t>(selfAddr + 0x80Cu)), third, fourth);
        }

        if (CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(idxReader), gptr<const char>(keyAddr(-0x0E78, 0x0E28))) !=
            0)
        {
            const uint32_t screen = Game_NewScreenCentreObject_C02285().addr;
            Common_MoveHandleNodeToList_C00092(gptr<void>(ga2::load<uint32_t>(selfAddr + 0x80Cu)),
                                               ga2::load<uint32_t>(screen + 0x30u));
            const gptr<const char> path = readString(idxReader, -0x1110, 0x0B90, gptr<const char>(0));
            C02290(gptr<void>(screen), path);
        }

        uint32_t scene = ga2::load<uint32_t>(kSceneGlobal);
        if (scene == 0)
        {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            ga2::store<uint32_t>(kSceneGlobal, scene);
        }
        const uint32_t sceneVtable = ga2::load<uint32_t>(scene + 0x1Cu);
        const uint32_t sceneFlag = ga2::load<uint32_t>(sceneVtable + 0x10000u + static_cast<uint32_t>(kSceneVtableLow));
        if (sceneFlag == 0 && CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(idxReader),
                                                   gptr<const char>(keyAddr(-0x0E70, 0x0E30))) != 0)
        {
            const int32_t flag0 = readInt(idxReader, -0x0E60, 0x0E40, 0);
            ga2::store<uint32_t>(selfAddr + 0x7C8u, static_cast<uint32_t>(flag0) == 0u);
            const int32_t flag1 = readInt(idxReader, -0x0E58, 0x0E48, 0);
            ga2::store<uint32_t>(selfAddr + 0x7CCu, static_cast<uint32_t>(flag1) == 0u);
            const int32_t flag2 = readInt(idxReader, -0x0E48, 0x0E58, 0);
            ga2::store<uint32_t>(selfAddr + 0x7D0u, static_cast<uint32_t>(flag2) == 0u);
            const int32_t flag3 = readInt(idxReader, -0x0E38, 0x0E68, 0);
            ga2::store<uint32_t>(selfAddr + 0x7D4u, static_cast<uint32_t>(flag3) == 0u);
        }

        if (CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(idxReader), gptr<const char>(keyAddr(-0x0E28, 0x0E78))) !=
            0)
        {
            const gptr<const char> path = readString(idxReader, -0x0E20, 0x0E80, gptr<const char>(0));
            if (path.addr != 0)
                C02833(gptr<gptr<void>>(ga2::load<uint32_t>(selfAddr + 0x65Cu)), path);
            int32_t pathIndex = 0;
            for (;;)
            {
                const gptr<const char> item =
                    CIdxRead_GetStrPtrFromIdx(gptr<::ga2::types::CIdxRead>(idxReader), pathIndex, gptr<const char>(0));
                if (item.addr == 0)
                    break;
                C07152(gptr<void>(ga2::load<uint32_t>(selfAddr + 0x65Cu)), item, pathIndex);
                ++pathIndex;
            }
        }

        // 0x15e168 / 0x15fc08: load the section table, then visit [0], [1], ... until OpenSection fails.
        const uint32_t tableReader = Game_LoadIdxForSection_C01739(self, gptr<::ga2::types::CIdxRead>(subIdx),
                                                                   gptr<const char>(keyAddr(-0x0E10, 0x0E90)))
                                         .addr;
        int32_t recordIndex = 0;
        const uint32_t tempRecord = sp + 0x6A0u;
        const uint32_t sectionBuffer = sp + 0x5A0u;
        for (;;)
        {
            // Listing call: buffer, format, then the index in a2; remaining declared slots are zero here.
            Libc_sprintf_C05663(gptr<char>(sectionBuffer), gptr<const char>(keyAddr(-0x0E00, 0x0EA0)),
                                static_cast<uint64_t>(static_cast<int64_t>(recordIndex)), 0, 0, 0, 0, 0, 0.0f, 0.0f,
                                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            const int32_t sectionFound =
                CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(tableReader), gptr<const char>(sectionBuffer));
            const uint32_t vectorObject = selfAddr + 0x7ECu;
            if (sectionFound == 0)
                break;

            ga2::store<uint32_t>(tempRecord, static_cast<uint32_t>(recordIndex));
            const uint32_t vectorEnd = ga2::load<uint32_t>(vectorObject + 8u);
            const uint32_t vectorCapacity = ga2::load<uint32_t>(vectorObject + 0xCu);
            if (vectorEnd == vectorCapacity)
            {
                Game_EnemyWeaponInfoVectorInsert_C06324(gptr<void>(vectorObject), gptr<void>(vectorEnd),
                                                        gptr<const void>(tempRecord));
            }
            else
            {
                if (vectorEnd != 0)
                {
                    for (uint32_t i = 0; i != 0x48u; ++i)
                        ga2::store<uint8_t>(vectorEnd + i, ga2::load<uint8_t>(tempRecord + i));
                }
                ga2::store<uint32_t>(vectorObject + 8u, vectorEnd + 0x48u);
            }

            const int32_t kind = readInt(tableReader, -0x0DF0, 0x0EB0, 0);
            const uint32_t recordOffset = static_cast<uint32_t>(recordIndex) * 0x48u;
            const auto fieldAddress = [&](uint32_t offset) {
                return ga2::load<uint32_t>(vectorObject + 4u) + recordOffset + offset;
            };
            ga2::store<uint32_t>(fieldAddress(4u), static_cast<uint32_t>(kind));

            if (kind == 1)
            {
                ga2::store<int32_t>(fieldAddress(8u), readInt(tableReader, -0x0DE8, 0x0EB8, 0));
                ga2::store<float>(fieldAddress(0x0Cu), readFloat(tableReader, -0x0DD8, 0x0EC8, zero));
                ga2::store<float>(fieldAddress(0x10u), readFloat(tableReader, -0x0DC0, 0x0EE0, zero));
                ga2::store<float>(fieldAddress(0x14u), readFloat(tableReader, -0x0DA8, 0x0EF8, zero));
                ga2::store<float>(fieldAddress(0x18u), readFloat(tableReader, -0x0D98, 0x0F08, zero));
                ga2::store<float>(fieldAddress(0x1Cu), readFloat(tableReader, -0x0D80, 0x0F20, zero));
                ga2::store<float>(fieldAddress(0x20u), readFloat(tableReader, -0x0D60, 0x0F40, zero));
                ga2::store<int32_t>(fieldAddress(0x24u), readInt(tableReader, -0x0D40, 0x0F60, 0));
                ga2::store<float>(fieldAddress(0x28u), readFloat(tableReader, -0x0D28, 0x0F78, zero));
                ga2::store<float>(fieldAddress(0x2Cu), readFloat(tableReader, -0x0D08, 0x0F98, zero));
                ga2::store<float>(fieldAddress(0x30u), readFloat(tableReader, -0x0CE8, 0x0FB8, zero));
                ga2::store<float>(fieldAddress(0x34u), readFloat(tableReader, -0x0CD0, 0x0FD0, zero));
                ga2::store<float>(fieldAddress(0x38u), readFloat(tableReader, -0x0CB8, 0x0FE8, zero));
                ga2::store<float>(fieldAddress(0x3Cu), readFloat(tableReader, -0x0C98, 0x1008, zero));
            }
            else if (kind == 3)
            {
                ga2::store<int32_t>(fieldAddress(8u), readInt(tableReader, -0x0DE8, 0x0EB8, 0));
                ga2::store<float>(fieldAddress(0x0Cu), readFloat(tableReader, -0x0DD8, 0x0EC8, zero));
                ga2::store<float>(fieldAddress(0x10u), readFloat(tableReader, -0x0DC0, 0x0EE0, zero));
                ga2::store<int32_t>(fieldAddress(0x14u), readInt(tableReader, -0x0C18, 0x1088, 0));
                ga2::store<float>(fieldAddress(0x18u), readFloat(tableReader, -0x0DA8, 0x0EF8, zero));
                ga2::store<float>(fieldAddress(0x1Cu), readFloat(tableReader, -0x0C60, 0x1040, zero));
                ga2::store<float>(fieldAddress(0x20u), readFloat(tableReader, -0x0C08, 0x1098, zero));
                ga2::store<float>(fieldAddress(0x24u), readFloat(tableReader, -0x0BF0, 0x10B0, zero));
                ga2::store<int32_t>(fieldAddress(0x28u), readInt(tableReader, -0x0D40, 0x0F60, 0));
                ga2::store<float>(fieldAddress(0x2Cu), readFloat(tableReader, -0x0D28, 0x0F78, zero));
                ga2::store<float>(fieldAddress(0x30u), readFloat(tableReader, -0x0D08, 0x0F98, zero));
                ga2::store<int32_t>(fieldAddress(0x34u), readInt(tableReader, -0x0BD8, 0x10C8, 0));
                ga2::store<float>(fieldAddress(0x38u), readFloat(tableReader, -0x0CE8, 0x0FB8, zero));
                ga2::store<float>(fieldAddress(0x3Cu), readFloat(tableReader, -0x0C30, 0x1070, zero));
                ga2::store<float>(fieldAddress(0x40u), readFloat(tableReader, -0x0BC0, 0x10E0, zero));
                ga2::store<float>(fieldAddress(0x44u), readFloat(tableReader, -0x0BA8, 0x10F8, zero));
            }
            else if (kind == 2 || kind == 4)
            {
                ga2::store<int32_t>(fieldAddress(8u), readInt(tableReader, -0x0DE8, 0x0EB8, 0));
                ga2::store<float>(fieldAddress(0x0Cu), readFloat(tableReader, -0x0DD8, 0x0EC8, zero));
                ga2::store<float>(fieldAddress(0x10u), readFloat(tableReader, -0x0DC0, 0x0EE0, zero));
                ga2::store<float>(fieldAddress(0x14u), readFloat(tableReader, -0x0D98, 0x0F08, zero));
                ga2::store<float>(fieldAddress(0x18u), readFloat(tableReader, -0x0C78, 0x1028, zero));
                ga2::store<float>(fieldAddress(0x1Cu), readFloat(tableReader, -0x0C60, 0x1040, zero));
                ga2::store<int32_t>(fieldAddress(0x20u), readInt(tableReader, -0x0D40, 0x0F60, 0));
                ga2::store<float>(fieldAddress(0x24u), readFloat(tableReader, -0x0D28, 0x0F78, zero));
                ga2::store<float>(fieldAddress(0x28u), readFloat(tableReader, -0x0D08, 0x0F98, zero));
                ga2::store<float>(fieldAddress(0x2Cu), readFloat(tableReader, -0x0CD0, 0x0FD0, zero));
                ga2::store<float>(fieldAddress(0x30u), readFloat(tableReader, -0x0C48, 0x1058, zero));
                ga2::store<float>(fieldAddress(0x34u), readFloat(tableReader, -0x0C30, 0x1070, zero));
            }
            // The branches for unrecognized kinds increment the index in their delay slots.
            ++recordIndex;
        }
    }

    {
        constexpr uint32_t kC01644SectionNameAddr = GA2_DISC_IS(ZETTAI) ? 0x2df470u : 0x2e1110u;
        const uint32_t keyBase = kC01644SectionNameAddr - 0x470u;
        const uint32_t sectionReaderAddr =
            Game_LoadIdxForSection_C01739(self, gptr<CIdxRead>(subIdx), gptr<const char>(kC01644SectionNameAddr)).addr;
        const gptr<CIdxRead> sectionReader(sectionReaderAddr);
        const uint32_t vectorStateAddr = selfAddr + 0x7fcu;
        uint32_t sectionOrdinal = 0;
        const uint32_t sectionNameBuffer = sp + 0x6f0u;
        const uint32_t elementTemplate = sp + 0x7f0u;

        const auto key = [keyBase](uint32_t offset) { return gptr<const char>(keyBase + offset); };
        const auto readI = [sectionReader, &key](uint32_t offset, int32_t def = 0) {
            return CIdxRead_GetIntFromKey(sectionReader, key(offset), def);
        };
        const auto readF = [sectionReader, &key](uint32_t offset, float def = 0.0f) {
            return CIdxRead_GetFloatFromKey_C00267(sectionReader, key(offset), def);
        };
        const auto putI = [](uint32_t record, uint32_t field, int32_t value) {
            ::ga2::store<int32_t>(record + field, value);
        };
        const auto putF = [](uint32_t record, uint32_t field, float value) {
            ::ga2::store<float>(record + field, value);
        };
        const float scaleSmall = ::ga2::floatFromBits(0x3c8efa34u);
        const float randomDenominator = ::ga2::floatFromBits(0x4effffffu);

        for (;;)
        {
            Libc_sprintf_C05663(gptr<char>(sectionNameBuffer), gptr<const char>(keyBase + 0x200u), sectionOrdinal, 0u,
                                0u, 0u, 0u, 0u, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
            if (!CIdxRead_OpenSection(sectionReader, gptr<const char>(sectionNameBuffer)))
                break;
            // Append/copy the 0x7c-byte section descriptor exactly as the native
            // vector path does. The fast aligned and unaligned assembly loops have
            // the same byte-copy result.
            ::ga2::store<uint32_t>(elementTemplate, sectionOrdinal);
            const uint32_t oldEnd = ::ga2::load<uint32_t>(vectorStateAddr + 0x8u);
            const uint32_t capacityEnd = ::ga2::load<uint32_t>(vectorStateAddr + 0xcu);
            if (oldEnd == capacityEnd)
            {
                Game_CommonWeaponInfoVectorInsert_C06325(gptr<void>(vectorStateAddr), gptr<void>(oldEnd),
                                                         gptr<const void>(elementTemplate));
            }
            else if (oldEnd == 0)
            {
                ::ga2::store<uint32_t>(vectorStateAddr + 0x8u, oldEnd + 0x7cu);
            }
            else
            {
                for (uint32_t byte = 0; byte < 0x7cu; ++byte)
                {
                    ::ga2::store<uint8_t>(oldEnd + byte, ::ga2::load<uint8_t>(elementTemplate + byte));
                }
                ::ga2::store<uint32_t>(vectorStateAddr + 0x8u, oldEnd + 0x7cu);
            }

            const uint32_t record = ::ga2::load<uint32_t>(vectorStateAddr + 0x4u) + sectionOrdinal * 0x7cu;
            const int32_t selector = readI(0x210u, 0);
            putI(record, 0x4u, selector);

            // Kinds 3 and 7 share the final integer read. Kinds 4 and 5 start with an angle in degrees.
            switch (selector)
            {
            case 1: {
                putI(record, 0x8u, readI(0x480u));
                putF(record, 0xcu, readF(0x488u));
                putF(record, 0x10u, readF(0x498u));
                putF(record, 0x14u, readF(0x4b0u));
                putF(record, 0x18u, readF(0x4b8u));
                putF(record, 0x1cu, readF(0x4c8u));
                putI(record, 0x20u, readI(0x4d0u, -1));
                break;
            }
            case 2: {
                putI(record, 0x8u, readI(0x480u));
                putF(record, 0xcu, readF(0x488u));
                putF(record, 0x10u, readF(0x498u));
                putF(record, 0x14u, readF(0x4b8u));
                putF(record, 0x18u, readF(0x4d8u));
                putI(record, 0x1cu, readI(0x4d0u, -1));
                break;
            }
            case 3: {
                putI(record, 0x8u, readI(0x480u));
                putF(record, 0xcu, readF(0x488u));
                putF(record, 0x10u, readF(0x498u));
                putF(record, 0x14u, readF(0x4b0u));
                putF(record, 0x18u, readF(0x4e8u));
                putF(record, 0x1cu, readF(0x4b8u));
                putF(record, 0x20u, readF(0x4f8u));
                putI(record, 0x24u, readI(0x4d0u, -1));
                break;
            }
            case 4: {
                putF(record, 0x8u, readF(0x510u) * scaleSmall);
                putF(record, 0xcu, readF(0x488u));
                putF(record, 0x10u, readF(0x520u));
                putF(record, 0x14u, readF(0x530u));
                putI(record, 0x18u, readI(0x480u));
                putF(record, 0x1cu, readF(0x4b0u));
                putI(record, 0x20u, readI(0x540u));
                putI(record, 0x24u, readI(0x558u));
                putF(record, 0x28u, static_cast<float>(readI(0x570u)));
                putF(record, 0x2cu, readF(0x580u));
                putI(record, 0x30u, readI(0x590u));
                putI(record, 0x34u, readI(0x5a8u));
                putI(record, 0x38u, readI(0x5c0u));
                putI(record, 0x3cu, readI(0x5d8u));
                putI(record, 0x40u, readI(0x5e8u));
                putI(record, 0x44u, readI(0x5f8u));
                putI(record, 0x48u, readI(0x608u));
                putF(record, 0x4cu, static_cast<float>(readI(0x618u)));
                putI(record, 0x50u, readI(0x628u));
                putI(record, 0x54u, readI(0x638u));
                putF(record, 0x58u, readF(0x648u));
                putF(record, 0x5cu, readF(0x658u));
                putI(record, 0x60u, readI(0x670u));
                putF(record, 0x64u, readF(0x680u));
                putF(record, 0x68u, readF(0x690u));
                putF(record, 0x6cu, readF(0x6a0u));
                putF(record, 0x70u, readF(0x6b0u));
                putF(record, 0x74u, readF(0x6c0u));
                putI(record, 0x78u, readI(0x4d0u, -1));
                break;
            }
            case 5: {
                putF(record, 0x8u, readF(0x510u) * scaleSmall);
                putF(record, 0xcu, readF(0x488u));
                putF(record, 0x10u, readF(0x520u));
                putF(record, 0x14u, readF(0x530u));
                putI(record, 0x18u, readI(0x480u));
                putF(record, 0x1cu, readF(0x4b0u));
                putI(record, 0x20u, readI(0x540u));
                putI(record, 0x24u, readI(0x558u));
                putF(record, 0x28u, static_cast<float>(readI(0x570u)));
                putI(record, 0x2cu, readI(0x670u));
                putF(record, 0x30u, readF(0x680u));
                putF(record, 0x34u, readF(0x690u));
                putF(record, 0x38u, readF(0x6a0u));
                putF(record, 0x3cu, readF(0x6b0u));
                putF(record, 0x40u, readF(0x6c0u));
                putI(record, 0x44u, readI(0x6d0u));
                const auto randomized = [&](uint32_t lowKey) {
                    const float low = readF(lowKey);
                    const float spread = readF(lowKey + 0x10u);
                    const auto random = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
                    return low + ::ga2::fdivS(static_cast<float>(random), randomDenominator) * spread;
                };
                putF(record, 0x48u, randomized(0x6e0u));
                putF(record, 0x4cu, randomized(0x708u));
                putF(record, 0x50u, randomized(0x728u));
                putF(record, 0x54u, randomized(0x748u));
                putI(record, 0x58u, readI(0x4d0u, -1));
                break;
            }
            case 6: {
                putF(record, 0x8u, readF(0x488u));
                putF(record, 0xcu, readF(0x520u));
                putF(record, 0x10u, readF(0x530u));
                putI(record, 0x14u, readI(0x480u));
                putF(record, 0x18u, readF(0x4b0u));
                putF(record, 0x1cu, readF(0x4c8u));
                putI(record, 0x20u, readI(0x540u));
                putI(record, 0x24u, readI(0x558u));
                putI(record, 0x28u, readI(0x768u));
                putF(record, 0x2cu, static_cast<float>(readI(0x570u)));
                putI(record, 0x30u, readI(0x4d0u, -1));
                break;
            }
            case 7: {
                putF(record, 0x8u, readF(0x488u));
                putF(record, 0xcu, readF(0x520u));
                putF(record, 0x10u, readF(0x530u));
                putI(record, 0x14u, readI(0x480u));
                putF(record, 0x18u, readF(0x4d8u));
                putI(record, 0x1cu, readI(0x540u));
                putI(record, 0x20u, readI(0x558u));
                putI(record, 0x24u, readI(0x4d0u, -1));
                break;
            }
            }
            ++sectionOrdinal;
        }
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    {
        using ::ga2::gptr;
        using ::ga2::load;
        using ::ga2::store;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSingleton = 0x002d3be8u;
        constexpr uint32_t kRecordStride = 0x134u;
        constexpr uint32_t kNeedle = 0x002df7d0u;
        constexpr uint32_t kKeyModelIndex = 0x002df780u;
        constexpr uint32_t kKeySlotMode = 0x002df788u;
        constexpr uint32_t kKeyCurrentMode = 0x002df790u;
        constexpr uint32_t kKeyPathMatched = 0x002df7a0u;
        constexpr uint32_t kKeyPathFallback = 0x002df7b8u;
        constexpr uint32_t kKeySearchId = 0x002df7c8u;
        constexpr uint32_t kKeyEnable = 0x002df7d8u;
        constexpr uint32_t kKeyName = 0x002df7e8u;
        constexpr uint32_t kKeyTextMode = 0x002df7f0u;
#else
        constexpr uint32_t kSingleton = 0x002d56e8u;
        constexpr uint32_t kRecordStride = 0x13cu;
        constexpr uint32_t kNeedle = 0x002e1470u;
        constexpr uint32_t kKeyModelIndex = 0x002e1420u;
        constexpr uint32_t kKeySlotMode = 0x002e1428u;
        constexpr uint32_t kKeyCurrentMode = 0x002e1430u;
        constexpr uint32_t kKeyPathMatched = 0x002e1440u;
        constexpr uint32_t kKeyPathFallback = 0x002e1458u;
        constexpr uint32_t kKeySearchId = 0x002e1468u;
        constexpr uint32_t kKeyEnable = 0x002e1478u;
        constexpr uint32_t kKeyName = 0x002e1488u;
        constexpr uint32_t kKeyTextMode = 0x002e1490u;
#endif

        auto getScene = [=]() -> uint32_t {
            uint32_t scene = load<uint32_t>(kSingleton);
            if (scene == 0u)
            {
                scene = C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(gptr<void>(scene));
                store<uint32_t>(kSingleton, scene);
            }
            return scene;
        };

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kKeySceneCount = 0x002df928u;
        constexpr uint32_t kFormatSceneName = 0x002df940u;
        constexpr uint32_t kCgSectionA = 0x002df1a0u;
        constexpr uint32_t kFormatCgName = 0x002df960u;
        constexpr uint32_t kCgSingleKeys[] = {0x002df978u, 0x002df988u, 0x002df9a0u, 0x002df9b0u, 0x002df9c0u,
                                              0x002df9d0u, 0x002df9e0u, 0x002df9f0u, 0x002dfa00u};
        constexpr uint32_t kOptionalSection = 0x002dfa10u;
        constexpr uint32_t kSceneFormat = 0x002cca58u;
        constexpr uint32_t kSection5 = 0x002dfa60u;
        constexpr uint32_t kTaskSection = 0x002df1a8u;
        constexpr uint32_t kTailSection = 0x002def18u;
        constexpr uint32_t kKeyTable[] = {0x002dfa78u, 0x002dfa88u, 0x002dfa98u, 0x002dfab0u, 0x002dfac0u,
                                          0x002dfad0u, 0x002dfae8u, 0x002dfb00u, 0x002dfb18u, 0x002dfb28u,
                                          0x002dfb40u, 0x002dfb58u, 0x002dfb70u, 0x002dfb88u, 0x002dfba8u,
                                          0x002dfbb8u, 0x002dfbc8u, 0x002dfbe0u, 0x002dfbf8u};
        constexpr uint32_t kUnitSection = 0x002dfc18u;
        constexpr uint32_t kUnitKeys[] = {0x002dfc28u, 0x002dfc38u, 0x002dfc58u, 0x002dfc78u, 0x002dfc90u, 0x002dfca8u};
        constexpr uint32_t kPhaseTableFallback = 0x2b4u;
        constexpr uint32_t kPhaseKeys[] = {0x002dfa20u, 0x002dfa30u, 0x002dfa40u, 0x002dfa50u};
        constexpr uint32_t kHandleList = 0x002cca6cu;
        constexpr uint32_t kWorldDataRoot = 0x002b6640u;
        constexpr uint32_t kSceneHandleOffset = 0x52cu;
        constexpr uint32_t kCacheOffset = 0x570u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kKeySceneCount = 0x002e15c8u;
        constexpr uint32_t kFormatSceneName = 0x002e15e0u;
        constexpr uint32_t kCgSectionA = 0x002e0e40u;
        constexpr uint32_t kFormatCgName = 0x002e1600u;
        constexpr uint32_t kCgSingleKeys[] = {0x002e1618u, 0x002e1628u, 0x002e1640u, 0x002e1650u, 0x002e1660u,
                                              0x002e1670u, 0x002e1680u, 0x002e1690u, 0x002e16a0u};
        constexpr uint32_t kOptionalSection = 0x002e16b0u;
        constexpr uint32_t kSceneFormat = 0x002ce578u;
        constexpr uint32_t kSection5 = 0x002e1700u;
        constexpr uint32_t kTaskSection = 0x002e0e48u;
        constexpr uint32_t kTailSection = 0x002e0bb8u;
        constexpr uint32_t kKeyTable[] = {0x002e1718u, 0x002e1728u, 0x002e1738u, 0x002e1750u, 0x002e1760u,
                                          0x002e1770u, 0x002e1788u, 0x002e17a0u, 0x002e17b8u, 0x002e17c8u,
                                          0x002e17e0u, 0x002e17f8u, 0x002e1810u, 0x002e1828u, 0x002e1848u,
                                          0x002e1858u, 0x002e1868u, 0x002e1880u, 0x002e1898u};
        constexpr uint32_t kUnitSection = 0x002e18b8u;
        constexpr uint32_t kUnitKeys[] = {0x002e18c8u, 0x002e18d8u, 0x002e18f8u, 0x002e1918u, 0x002e1930u, 0x002e1948u};
        constexpr uint32_t kPhaseTableFallback = 0x2b4u;
        constexpr uint32_t kPhaseKeys[] = {0x002e16c0u, 0x002e16d0u, 0x002e16e0u, 0x002e16f0u};
        constexpr uint32_t kHandleList = 0x002ce58cu;
        constexpr uint32_t kWorldDataRoot = 0x002b8140u;
        constexpr uint32_t kSceneHandleOffset = 0x52cu;
        constexpr uint32_t kCacheOffset = 0x570u;
#else
#error "This weapon table is for Zettai and Mugen-2 only"
#endif

        const auto numberedScene = [](uint32_t dest, uint32_t format, uint32_t n) {
            return Libc_sprintf_C05663(gptr<char>(dest), gptr<const char>(format), n, 0u, 0u, 0u, 0u, 0u, 0.f, 0.f, 0.f,
                                       0.f, 0.f, 0.f, 0.f, 0.f);
        };
        // Entry 15f6f8 / 161198; the unit loop and subsequent phase setup end at 160990 / 162430.
        {
            const uint32_t scene = getScene();
            const uint32_t subobject = load<uint32_t>(scene + 0x1cu);
            // C01546's delay slot clears the stack counter before entering the callee.
            store<uint32_t>(sp + 0xa28u, 0u);
            const uint32_t indexed = Game_AddressOf5C54(gptr<void>(subobject)).addr;
            Game_SetWord_C06818(self, Game_GetIndexedWord(gptr<void>(indexed), 0x15));
        }
        const gptr<::ga2::types::CIdxRead> mainReader(mainIdx);
        const uint32_t scratchPath = sp + 0x870u;
        const gptr<::ga2::types::CIdxRead> nestedReader(subIdx);
        for (uint32_t group = 0; group < 5u; ++group)
        {
            store<uint32_t>(sp + 0xa24u, 1u);
            store<uint32_t>(sp + 0xa38u, group * 4u);
            for (;;)
            {
                const uint32_t format = load<uint32_t>(kSceneFormat + group * 4u);
                (void)numberedScene(scratchPath, format, load<uint32_t>(sp + 0xa24u));
                if (!CIdxRead_OpenSection(mainReader, gptr<const char>(scratchPath)))
                    break;

                {
                    const auto reader = gptr<::ga2::types::CIdxRead>(mainIdx);
                    const auto getInt = [reader](uint32_t key, int32_t def = 0) {
                        return CIdxRead_GetIntFromKey(reader, gptr<const char>(key), def);
                    };
                    const auto getStr = [reader](uint32_t key) {
                        return CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(key), gptr<const char>(0u));
                    };
                    const int32_t modelIndex = getInt(kKeyModelIndex);
                    const uint32_t modelBuffer = sp + 0x870u;
                    store<uint32_t>(sp + 0x970u, static_cast<uint32_t>(modelIndex)); // C01657 call delay slot
                    Game_IntMapSetValue_C01657(self, modelIndex, modelBuffer);

                    // The first post-C01657 key is the comparison value; the second is
                    // inverted with sltiu(value, 1) for C06803's slotKind argument.
                    const int32_t matchMode = getInt(kKeySlotMode);
                    const int32_t inverseMode = getInt(kKeyCurrentMode);
                    const uint32_t slotKind = inverseMode == 0 ? 1u : 0u;
                    const uint32_t pathKey = static_cast<int32_t>(load<uint32_t>(selfAddr + 0x544u)) == matchMode
                                                 ? kKeyPathMatched
                                                 : kKeyPathFallback;
                    const uint32_t selectedPath = getStr(pathKey).addr;
                    // C06803's v0 is the unit pointer; the following GetInt's delay slot
                    // captures that return in s2 before the GetInt itself returns.
                    const uint32_t unit = C06803(self, modelIndex, gptr<const char>(selectedPath),
                                                 gptr<const char>(modelBuffer), slotKind)
                                              .addr;

                    const int32_t pathSelector = getInt(kKeySearchId);
                    const uint32_t indexedSlot = load<uint32_t>(sp + 0x970u);
                    const int64_t indexedSlotSigned = static_cast<int64_t>(static_cast<int32_t>(indexedSlot));
                    const bool pathContainsNeedle =
                        Libc_strstr(gptr<const char>(modelBuffer), gptr<const char>(kNeedle)).addr != 0u;
                    auto appendWord = [&](uint32_t vector) {
                        const uint32_t begin = load<uint32_t>(vector + 8u);
                        const uint32_t end = load<uint32_t>(vector + 0xcu);
                        if (begin == end)
                        {
                            C06326(gptr<void>(vector), gptr<void>(begin), gptr<const uint32_t>(sp + 0x970u));
                        }
                        else
                        {
                            if (begin != 0u)
                                store<uint32_t>(begin, indexedSlot);
                            store<uint32_t>(vector + 8u, begin + 4u);
                        }
                    };
                    if (pathContainsNeedle)
                    {
                        if (pathSelector != 0)
                        {
                            appendWord(selfAddr + 0x62cu);
                            store<uint32_t>(unit + 0x170u, 2u);
                        }
                        if (getInt(kKeyEnable) != 0)
                            appendWord(selfAddr + 0x64cu);
                    }
                    else
                    {
                        if (static_cast<int32_t>(load<uint32_t>(selfAddr + 0x544u)) == matchMode || pathSelector != 0)
                            appendWord(selfAddr + 0x61cu);
                        if (getInt(kKeyEnable) != 0)
                            appendWord(selfAddr + 0x63cu);
                    }

                    // Shared field initializer at 0x15f970 / 0x1613f8.
                    store<uint32_t>(unit + 0x16cu, static_cast<uint32_t>(matchMode));
                    store<uint32_t>(sp + 0xa2cu, unit + 0x16cu);
                    const uint32_t unitName = getStr(kKeyName).addr;
                    store<uint32_t>(sp + 0xa30u, unit + 0x168u);
                    store<uint32_t>(unit + 0x168u, indexedSlot);
                    store<uint32_t>(unit + 0x164u, unitName);
                    store<uint32_t>(unit + 0x620u, static_cast<uint32_t>(getInt(kKeyTextMode)));
                    if (Libc_strstr(gptr<const char>(modelBuffer), gptr<const char>(kNeedle)).addr == 0u)
                    {
                        const uint32_t key808 = GA2_DISC_IS(ZETTAI) ? 0x002df7f8u : 0x002e1498u;
                        store<uint32_t>(unit + 0x1d0u, static_cast<uint32_t>(getInt(key808)));
                    }

                    // Ordered keyed values and guest destinations from 0x15f9f8 through 0x15fa74.
                    constexpr uint32_t scalarKeys[6] = {
#if GA2_DISC_IS(ZETTAI)
                        0x002df808u, 0x002df818u, 0x002df828u, 0x002df838u,
                        0x002df848u, 0x002df858u
#else
                        0x002e14a8u, 0x002e14b8u, 0x002e14c8u, 0x002e14d8u,
                        0x002e14e8u, 0x002e14f8u
#endif
                    };
                    constexpr uint32_t scalarOffsets[6] = {0x1dcu, 0x1e8u, 0x1d4u, 0x1e0u, 0x1ecu, 0x200u};
                    for (uint32_t i = 0; i < 6u; ++i)
                        store<uint32_t>(unit + scalarOffsets[i], static_cast<uint32_t>(getInt(scalarKeys[i])));

                    const int32_t range0 = Game_RangeBaseOfWord168(gptr<void>(unit));
                    // The first range call delay slot re-stores the last keyed scalar (already at +0x200).
                    const uint32_t ownerMode = load<uint32_t>(selfAddr + 0x54cu);
                    bool useIndexedSceneData = false;
                    if (range0 == 0 || range0 == 1)
                    {
                        useIndexedSceneData = true;
                    }
                    else
                    {
                        const int32_t range1 = Game_RangeBaseOfWord168(gptr<void>(unit));
                        if (range1 == 1)
                        {
                            useIndexedSceneData = true;
                        }
                        else
                        {
                            const int32_t range2 = Game_RangeBaseOfWord168(gptr<void>(unit));
                            if (range2 == 0x32)
                            {
                                useIndexedSceneData = ownerMode == 0u;
                            }
                            else
                            {
                                const int32_t range3 = Game_RangeBaseOfWord168(gptr<void>(unit));
                                useIndexedSceneData = range3 == 0x33 && ownerMode == 0u;
                            }
                        }
                    }

                    bool goToFloatSection = false;
                    if (useIndexedSceneData)
                    {
                        const uint32_t scene = getScene();
                        const uint32_t sceneData = load<uint32_t>(scene + 0x1cu) + kRecordStride;
                        if (Game_GetRecordFlag1(gptr<void>(sceneData), indexedSlotSigned) != 0u)
                        {
                            store<uint32_t>(unit + 0x1f4u, Game_C06797(gptr<void>(sceneData), indexedSlotSigned));
                            store<uint32_t>(unit + 0x1f8u,
                                            ShortB3_C06798(sceneData, static_cast<int32_t>(indexedSlot)));
                            store<uint32_t>(unit + 0x1f0u,
                                            ShortB3_C06799(sceneData, static_cast<int32_t>(indexedSlot)));
                            const int32_t rangeAfterFlags = Game_RangeBaseOfWord168(gptr<void>(unit));
                            const int32_t rangeForSelection =
                                rangeAfterFlags == 1 ? rangeAfterFlags : Game_RangeBaseOfWord168(gptr<void>(unit));
                            if (rangeForSelection == 1 || rangeForSelection == 0x33)
                            {
                                store<uint32_t>(unit + 0x998u,
                                                static_cast<uint32_t>(Game_GetSelectedByte_C06801(
                                                    gptr<void>(sceneData), static_cast<int32_t>(indexedSlot))));
                                if (load<uint32_t>(unit + 0x16cu) == 3u)
                                {
                                    Game_StoreGlobalWord_C01969(
                                        unit, ShortB3_C06800(sceneData, static_cast<int32_t>(indexedSlot)));
                                }
                                else
                                {
                                    store<uint32_t>(unit + 0x990u,
                                                    static_cast<uint32_t>(Game_GetSelectedByteNext_C06802(
                                                        gptr<void>(sceneData), static_cast<int32_t>(indexedSlot))));
                                }
                                goToFloatSection = true;
                            }
                            else
                            {
                                goToFloatSection = true;
                            }
                        }
                    }

                    if (!goToFloatSection)
                    {
                        // General scalar path beginning at 0x15fcb8 / 0x16175c.
                        const uint32_t key790 = GA2_DISC_IS(ZETTAI) ? 0x002df870u : 0x002e1510u;
                        const uint32_t key778 = GA2_DISC_IS(ZETTAI) ? 0x002df888u : 0x002e1528u;
                        const uint32_t key760 = GA2_DISC_IS(ZETTAI) ? 0x002df8a0u : 0x002e1540u;
                        const int32_t scalar194 = getInt(key790);
                        const int32_t scalar198 = getInt(key778);
                        const int32_t scalar190 = getInt(key760);
                        store<uint32_t>(unit + 0x1f4u, static_cast<uint32_t>(scalar194));
                        store<uint32_t>(unit + 0x1f8u, static_cast<uint32_t>(scalar198));
                        store<uint32_t>(unit + 0x1f0u, static_cast<uint32_t>(scalar190));

                        // Exact owner/range gate for the four scene record flag setters.
                        bool setFourRecordFlags = ownerMode == 0u;
                        if (!setFourRecordFlags)
                        {
                            const int32_t firstGate = Game_RangeBaseOfWord168(gptr<void>(unit));
                            if (firstGate == 1)
                                setFourRecordFlags = true;
                            else
                                setFourRecordFlags = Game_RangeBaseOfWord168(gptr<void>(unit)) == 0;
                        }
                        if (setFourRecordFlags)
                        {
                            const uint32_t scene = getScene();
                            const uint32_t sceneData = load<uint32_t>(scene + 0x1cu) + kRecordStride;
                            Game_SetRecordFlag1(gptr<void>(sceneData), indexedSlotSigned, 1);
                            Game_SetRecordFlag2(
                                gptr<void>(sceneData), indexedSlotSigned,
                                static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(unit + 0x1f4u))));
                            Game_SetRecordFlag4(
                                gptr<void>(sceneData), indexedSlotSigned,
                                static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(unit + 0x1f8u))));
                            Game_SetRecordFlag8(
                                gptr<void>(sceneData), indexedSlotSigned,
                                static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(unit + 0x1f0u))));
                        }

                        bool passExtendedRange = false;
                        const int32_t rangeForExtended = Game_RangeBaseOfWord168(gptr<void>(unit));
                        if (rangeForExtended == 1)
                            passExtendedRange = true;
                        else
                            passExtendedRange = Game_RangeBaseOfWord168(gptr<void>(unit)) == 0x33;
                        if (!passExtendedRange)
                        {
                            goToFloatSection = true;
                        }
                        else
                        {
                            const uint32_t key748 = GA2_DISC_IS(ZETTAI) ? 0x002df8b8u : 0x002e1558u;
                            const uint32_t key730 = GA2_DISC_IS(ZETTAI) ? 0x002df8d0u : 0x002e1570u;
                            const int32_t scalar990 = getInt(key748);
                            const int32_t scalar998 = getInt(key730);
                            store<uint32_t>(unit + 0x990u, static_cast<uint32_t>(scalar990));
                            store<uint32_t>(unit + 0x998u, static_cast<uint32_t>(scalar998));

                            bool runByteUpdates = ownerMode == 0u;
                            if (!runByteUpdates)
                                runByteUpdates = Game_RangeBaseOfWord168(gptr<void>(unit)) == 1;
                            if (!runByteUpdates)
                            {
                                goToFloatSection = true;
                            }
                            else
                            {
                                const uint32_t scene = getScene();
                                const uint32_t sceneData = load<uint32_t>(scene + 0x1cu) + kRecordStride;
                                Game_SetByteStride3Mapped(gptr<void>(sceneData), indexedSlotSigned,
                                                          static_cast<uint8_t>(load<uint32_t>(unit + 0x998u)));
                                if (load<uint32_t>(unit + 0x16cu) == 3u)
                                {
                                    Game_SetSceneByteFlagForSlot(gptr<void>(sceneData), indexedSlotSigned,
                                                                 Game_GetSceneSaveLoadGlobalWord());
                                }
                                else
                                {
                                    Game_StoreByteInTripleTable_C06795(
                                        gptr<void>(sceneData), indexedSlotSigned,
                                        static_cast<uint8_t>(load<uint32_t>(unit + 0x990u)));
                                }
                            }
                        }
                    }

                    // Common six float reads; order and +0x180/+0x320 destination pairs are listing order.
                    constexpr uint32_t angleKeys[3] = {
#if GA2_DISC_IS(ZETTAI)
                        0x002df8e8u, 0x002df8f8u, 0x002df908u
#else
                        0x002e1588u, 0x002e1598u, 0x002e15a8u
#endif
                    };
                    for (uint32_t i = 0; i < 3u; ++i)
                        store<float>(unit + 0x180u + i * 4u,
                                     CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(angleKeys[i]), 0.0f));
                    for (uint32_t i = 0; i < 3u; ++i)
                        store<float>(unit + 0x320u + i * 4u,
                                     CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(angleKeys[i]), 0.0f));

                    store<uint32_t>(unit + 0x364u, 1u);
                    const uint32_t angleKey = GA2_DISC_IS(ZETTAI) ? 0x002df918u : 0x002e15b8u;
                    const float angleInput = CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(angleKey), 0.0f);
                    constexpr float kTwoPi = 0x1.921fb4p+2f;
                    constexpr float kPi = 0x1.921fb4p+1f;
                    const float turns = ::ga2::fdivS(angleInput * kTwoPi, 360.f);
                    const float modArgument = ::ga2::fdivS(turns, kTwoPi);
                    const float fractionalTurn = Libc_modff(modArgument, gptr<float>(sp + 0x974u));
                    float angle = fractionalTurn * kTwoPi;
                    if (angle > kPi)
                        angle -= kTwoPi;
                    else if (angle <= -kPi)
                        angle += kTwoPi;
                    const float sine = Libc_sinf(angle);
                    const float cosine = Libc_cosf(angle);
                    const uint32_t trigRecord = unit + 0x190u;
                    store<uint32_t>(trigRecord + 4u, 0u);
                    store<float>(trigRecord, sine);
                    store<float>(trigRecord + 8u, cosine);
                    sceVu0RotMatrixY(gptr<float>(unit + 0x710u), gptr<float>(unit + 0x710u), angle);
                    store<uint32_t>(unit + 0x2f0u, 1u);
                    Game_AddRangeCellPanel_C06908(gptr<void>(unit));
                    const uint32_t sceneObject = unit;
                    const int32_t sceneCount =
                        CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kKeySceneCount), 0);
                    const uint32_t keyArray = ::ga2::load<uint32_t>(sp + 0xa30u);
                    const uint32_t keyWord = ::ga2::load<uint32_t>(keyArray);
                    const uint32_t cgIndex = static_cast<uint32_t>(sceneCount) * 1000u + keyWord * 6u;
                    (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(scratchPath));

                    for (int32_t i = 0; i < 10; ++i)
                    {
                        (void)numberedScene(scratchPath, kFormatSceneName, i);
                        const auto path = CIdxRead_GetStrPtrFromKey(mainReader, ::ga2::gptr<const char>(scratchPath),
                                                                    ::ga2::gptr<const char>());
                        if (!path)
                            break;
                        C06911(::ga2::gptr<void>(sceneObject), path, cgIndex);
                    }

                    (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kCgSectionA));
                    for (int32_t i = 0; i < 9; ++i)
                    {
                        (void)numberedScene(scratchPath, kFormatCgName, i);
                        const auto path = CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(scratchPath),
                                                                    ::ga2::gptr<const char>());
                        if (!path)
                            break;
                        Game_OpenCgSetScaledRect_C06903(::ga2::gptr<void>(sceneObject), path, cgIndex);
                    }
                    (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kCgSectionA));
                    const auto rectPairPath = CIdxRead_GetStrPtrFromKey(
                        nestedReader, ::ga2::gptr<const char>(kCgSingleKeys[0]), ::ga2::gptr<const char>());
                    if (rectPairPath)
                        Game_OpenCgSetRectPair_C06904(::ga2::gptr<void>(sceneObject), rectPairPath, cgIndex);

                    for (uint32_t n = 1u; n <= 2u; ++n)
                    {
                        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kCgSectionA));
                        const auto path = CIdxRead_GetStrPtrFromKey(
                            nestedReader, ::ga2::gptr<const char>(kCgSingleKeys[n]), ::ga2::gptr<const char>());
                        if (!path)
                            continue;
                        if (n == 1u)
                            C06912(::ga2::gptr<void>(sceneObject), path, cgIndex);
                        else
                            C06913(::ga2::gptr<void>(sceneObject), path, cgIndex);
                    }
                    (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kCgSectionA));
                    for (uint32_t n = 3u; n <= 5u; ++n)
                    {
                        const auto path = CIdxRead_GetStrPtrFromKey(
                            nestedReader, ::ga2::gptr<const char>(kCgSingleKeys[n]), ::ga2::gptr<const char>());
                        if (path)
                            C06905(::ga2::gptr<void>(sceneObject), path, cgIndex);
                    }
                    (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kCgSectionA));
                    const auto extraPath = CIdxRead_GetStrPtrFromKey(
                        nestedReader, ::ga2::gptr<const char>(kCgSingleKeys[6]), ::ga2::gptr<const char>());
                    if (extraPath)
                        C06914(::ga2::gptr<void>(sceneObject), extraPath, cgIndex);
                    (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kCgSectionA));
                    const auto selectedPathA = CIdxRead_GetStrPtrFromKey(
                        nestedReader, ::ga2::gptr<const char>(kCgSingleKeys[7]), ::ga2::gptr<const char>());
                    if (selectedPathA)
                        Game_OpenCgSetSelectedTransform_C06906(::ga2::gptr<void>(sceneObject), selectedPathA, cgIndex);
                    (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kCgSectionA));
                    const auto selectedPathB = CIdxRead_GetStrPtrFromKey(
                        nestedReader, ::ga2::gptr<const char>(kCgSingleKeys[8]), ::ga2::gptr<const char>());
                    if (selectedPathB)
                        Game_OpenCgSetSelectedTransform_C06907(::ga2::gptr<void>(sceneObject), selectedPathB, cgIndex);

                    const uint32_t activeIndex = ::ga2::load<uint32_t>(sp + 0xa30u);
                    if (::ga2::load<uint32_t>(activeIndex) == ::ga2::load<uint32_t>(selfAddr + 0x544u))
                    {
                        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kOptionalSection));
                        const auto slotPath = CIdxRead_GetStrPtrFromIdx(nestedReader, 0, ::ga2::gptr<const char>());
                        if (slotPath)
                            C06866(::ga2::gptr<void>(sceneObject), slotPath);
                        const auto selected = CIdxRead_GetStrPtrFromIdx(
                            nestedReader, ::ga2::load<int32_t>(selfAddr + 0x544u), ::ga2::gptr<const char>());
                        if (selected)
                            C06865(::ga2::gptr<void>(sceneObject), selected);
                    }

                    uint32_t sceneTick = ::ga2::load<uint32_t>(sp + 0xa24u) + 1u;
                    ::ga2::store<uint32_t>(sp + 0xa24u, sceneTick);
                    Game_UpdateSceneStatus_C01922(::ga2::gptr<void>(sceneObject), 0.0f);

                } // current unit
            } // next numbered section in this group
            store<uint32_t>(sp + 0xa28u, group + 1u);
        }
        // For each of five format slots, consume matching sections until OpenSection
        // reports the next section is absent; only then advance to the next slot.
        uint32_t sceneFormatCursor = kSceneFormat;
        for (uint32_t phaseSlot = 0u; phaseSlot < 5u; ++phaseSlot)
        {
            uint32_t phaseTick = 1u;
            store<uint32_t>(sp + 0xa24u, phaseTick);
            for (;;)
            {
                const uint32_t format = ::ga2::load<uint32_t>(sceneFormatCursor);
                (void)numberedScene(scratchPath, format, phaseTick);
                if (CIdxRead_OpenSection(mainReader, ::ga2::gptr<const char>(scratchPath)) == 0)
                    break;

                const int32_t settingIndex = CIdxRead_GetIntFromKey(
                    mainReader, gptr<const char>(GA2_DISC_IS(ZETTAI) ? 0x2df780u : 0x2e1420u), 0);
                store<int32_t>(sp + 0x970u, settingIndex);
                uint32_t phaseObject = Game_GetTableWord174(self, settingIndex);
                if (phaseObject == 0u)
                {
                    phaseObject = ::ga2::load<uint32_t>(selfAddr + static_cast<uint32_t>(settingIndex) * 4u +
                                                        kPhaseTableFallback);
                }
                if (phaseObject != 0u)
                {
                    const int32_t phaseMode =
                        CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kPhaseKeys[0]), 0);
                    store<int32_t>(sp + 0x978u, phaseMode);
                    if (phaseMode == 1)
                    {
                        const float x =
                            CIdxRead_GetFloatFromKey_C00267(mainReader, ::ga2::gptr<const char>(kPhaseKeys[1]), 0.0f);
                        const float y =
                            CIdxRead_GetFloatFromKey_C00267(mainReader, ::ga2::gptr<const char>(kPhaseKeys[2]), 0.0f);
                        const float z =
                            CIdxRead_GetFloatFromKey_C00267(mainReader, ::ga2::gptr<const char>(kPhaseKeys[3]), 0.0f);
                        Game_SetPhaseAndVector_C06900(::ga2::gptr<void>(phaseObject), 1u, x, y, z);
                    }
                    else if (phaseMode != 0)
                    {
                        const int32_t targetIndex =
                            CIdxRead_GetIntFromKey(mainReader, ::ga2::gptr<const char>(kPhaseKeys[1]), 0);
                        const uint32_t target = Game_GetTableWord174(self, targetIndex);
                        if (target != 0u)
                            Game_SetSelectionLink_C06890(::ga2::gptr<void>(phaseObject), phaseMode,
                                                         static_cast<uint64_t>(target));
                    }
                }

                ++phaseTick;
                ::ga2::store<uint32_t>(sp + 0xa24u, phaseTick);
            }
            sceneFormatCursor += 4u;
        }

        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kSection5));
        const ::ga2::gptr<void> phaseTask = Game_NewTask8C_C02312();
        ::ga2::store<uint32_t>(selfAddr + kSceneHandleOffset, phaseTask.addr);
        const uint32_t phaseTaskHandle = ::ga2::load<uint32_t>(phaseTask.addr + 0x30u);
        (void)Common_MoveHandleNodeToList_C00092(::ga2::gptr<void>(::ga2::load<uint32_t>(kHandleList)),
                                                 phaseTaskHandle);
        C02313(phaseTask, CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kKeyTable[0]),
                                                    ::ga2::gptr<const char>()));
        C02313(phaseTask, CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kKeyTable[1]),
                                                    ::ga2::gptr<const char>()));

        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kKeyTable[2]));
        ::ga2::store<float>(selfAddr + 0x550u,
                            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[3]), 0.0f));
        ::ga2::store<float>(selfAddr + 0x554u,
                            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[4]), 0.0f));
        ::ga2::store<float>(selfAddr + 0x558u,
                            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[5]), 0.0f));
        ::ga2::store<float>(selfAddr + 0x55cu,
                            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[6]), 0.0f));
        ::ga2::store<int32_t>(selfAddr + 0x560u,
                              CIdxRead_GetIntFromKey(nestedReader, ::ga2::gptr<const char>(kKeyTable[7]), 0));
        ::ga2::store<int32_t>(selfAddr + 0x564u,
                              CIdxRead_GetIntFromKey(nestedReader, ::ga2::gptr<const char>(kKeyTable[8]), 0));
        ::ga2::store<float>(selfAddr + 0x568u,
                            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[9]), 0.0f));
        ::ga2::store<int32_t>(selfAddr + 0x56cu,
                              CIdxRead_GetIntFromKey(nestedReader, ::ga2::gptr<const char>(kKeyTable[10]), 0));

        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kKeyTable[11]));
        const int32_t selectedIndex = ::ga2::load<int32_t>(selfAddr + 0x544u);
        const uint32_t selectedRecord = Game_GetTableWord174(self, selectedIndex);
        const float firstScale =
            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[12]), 0x1.e66666p-1f);
        ::ga2::store<float>(selectedRecord + 0xa98u, firstScale);
        const uint32_t worldRoot = ::ga2::load<uint32_t>(kWorldDataRoot);
        const uint32_t worldList = ::ga2::load<uint32_t>(worldRoot + 0x0cu);
        const uint32_t worldNode = ::ga2::load<uint32_t>(worldList + 4u);
        const float secondScale =
            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[13]), 0.25f);
        ::ga2::store<float>(worldNode + 0x15cu, secondScale);

        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kKeyTable[14]));
        const uint32_t detailedRecord = Game_GetTableWord174(self, ::ga2::load<int32_t>(selfAddr + 0x544u));
        const float recordScale0 =
            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[15]), 5.0f);
        ::ga2::store<float>(detailedRecord + 0xaa4u, recordScale0);
        const float recordScale1 =
            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[16]), 1.0f);
        ::ga2::store<float>(detailedRecord + 0xaa8u, recordScale1);
        const float recordScale2 =
            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[17]), 1.0f);
        ::ga2::store<float>(detailedRecord + 0xa90u, recordScale2);
        const float recordScale3 =
            CIdxRead_GetFloatFromKey_C00267(nestedReader, ::ga2::gptr<const char>(kKeyTable[18]), 45.0f);
        ::ga2::store<float>(detailedRecord + 0xa94u, recordScale3);

        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kUnitSection));
        const auto resourcePath =
            CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kUnitSection), ::ga2::gptr<const char>());
        if (resourcePath)
        {
            const uint32_t resourceTask = C02766().addr;
            ::ga2::store<uint32_t>(selfAddr + 0x57cu, resourceTask);
            (void)Common_MoveHandleNodeToList_C00092(::ga2::gptr<void>(::ga2::load<uint32_t>(kHandleList)),
                                                     ::ga2::load<uint32_t>(resourceTask + 0x30u));
            C02767(::ga2::gptr<void>(resourceTask), resourcePath);
        }

        (void)CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kTaskSection));
        const auto modelPath =
            CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kUnitKeys[0]), ::ga2::gptr<const char>());
        const auto texturePath0 =
            CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kUnitKeys[1]), ::ga2::gptr<const char>());
        const auto texturePath1 =
            CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kUnitKeys[2]), ::ga2::gptr<const char>());
        const auto texturePath2 =
            CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kUnitKeys[3]), ::ga2::gptr<const char>());
        if (modelPath)
        {
            const uint32_t colorTask = Game_NewTask8C_C02646().addr;
            ::ga2::store<uint32_t>(selfAddr + kCacheOffset, colorTask);
            (void)Common_MoveHandleNodeToList_C00092(::ga2::gptr<void>(::ga2::load<uint32_t>(kHandleList)),
                                                     ::ga2::load<uint32_t>(colorTask + 0x30u));
            Game_ApplySysModelColorToResourceCache_C02647(::ga2::gptr<void>(colorTask), modelPath,
                                                          ::ga2::gptr<const char>());
            if (texturePath0)
                Game_ApplySysModelColorToResourceCache_C02647(::ga2::gptr<void>(colorTask), texturePath0,
                                                              ::ga2::gptr<const char>());
            if (texturePath1)
                Game_ApplySysModelColorToResourceCache_C02647(::ga2::gptr<void>(colorTask), texturePath1,
                                                              ::ga2::gptr<const char>());
            if (texturePath2)
                Game_ApplySysModelColorToResourceCache_C02647(::ga2::gptr<void>(colorTask), texturePath2,
                                                              ::ga2::gptr<const char>());

            const auto tailPath = CIdxRead_GetStrPtrFromKey(nestedReader, ::ga2::gptr<const char>(kUnitKeys[4]),
                                                            ::ga2::gptr<const char>());
            (void)CIdxRead_OpenSection(mainReader, ::ga2::gptr<const char>(kTailSection));
            const auto tailTexture =
                CIdxRead_GetStrPtrFromKey(mainReader, ::ga2::gptr<const char>(kUnitKeys[5]), ::ga2::gptr<const char>());
            if (tailPath)
                Game_ApplySysModelColorToResourceCache_C02647(::ga2::gptr<void>(colorTask), tailPath, tailTexture);
        }
    }

#endif

    {
        constexpr auto mipsAddr = [](uint32_t hi, int32_t lo) constexpr {
            return (hi << 16u) + static_cast<uint32_t>(lo);
        };
        struct C01644Layout
        {
            uint32_t frameworkSlot, sceneSlot, handleListGlobal, sceneBase, groupWord;
            uint32_t cacheSection, cacheKeys[6], plainSection, plainKey, seed;
            uint32_t cameraSection, cameraKey, mapSection, indexedSection, pairSection;
            uint32_t effectSection, effectCountKey, effectWidthKey, effectBSection, finalSection;
            uint32_t effectBCountKey, finalKeys[6], sceneWordA, sceneWordB;
            int32_t sceneSelectOffset;
        };
        constexpr C01644Layout kC01644 = [=] {
#if GA2_DISC_IS(ZETTAI)
            return C01644Layout{mipsAddr(0x2d, 0x3be4),
                                mipsAddr(0x2d, 0x3be8),
                                mipsAddr(0x2d, -0x3594),
                                mipsAddr(0x2d, 0x4dc8),
                                mipsAddr(0x16, 0x5488),
                                mipsAddr(0x2e, -0xe48),
                                {mipsAddr(0x2e, -0x338), mipsAddr(0x2e, -0x320), mipsAddr(0x2e, -0x308),
                                 mipsAddr(0x2e, -0x2f0), mipsAddr(0x2e, -0x2d8), mipsAddr(0x2e, -0x2c0)},
                                mipsAddr(0x2e, -0xe38),
                                mipsAddr(0x2e, -0x2a8),
                                mipsAddr(0x2e, -0x290),
                                mipsAddr(0x2e, -0x278),
                                mipsAddr(0x2e, -0x1110),
                                mipsAddr(0x2e, -0x270),
                                mipsAddr(0x2e, -0x258),
                                mipsAddr(0x2e, -0x248),
                                mipsAddr(0x2e, -0x238),
                                mipsAddr(0x2e, -0x228),
                                mipsAddr(0x2e, -0x218),
                                mipsAddr(0x2e, -0x200),
                                mipsAddr(0x2e, -0x1f0),
                                mipsAddr(0x2e, -0x1f8),
                                {mipsAddr(0x2e, -0x1e0), mipsAddr(0x2e, -0x1d8), mipsAddr(0x2e, -0x1d0),
                                 mipsAddr(0x2e, -0x1c8), mipsAddr(0x2e, -0x1b8), mipsAddr(0x2e, -0x1a8)},
                                mipsAddr(0x16, 0x3580),
                                mipsAddr(0x16, 0x36c8),
                                -0x74b4};
#else
            return C01644Layout{mipsAddr(0x2d, 0x56e4),
                                mipsAddr(0x2d, 0x56e8),
                                mipsAddr(0x2d, -0x1a74),
                                mipsAddr(0x2d, 0x6910),
                                mipsAddr(0x16, 0x6f28),
                                mipsAddr(0x2e, 0xe58),
                                {mipsAddr(0x2e, 0x1968), mipsAddr(0x2e, 0x1980), mipsAddr(0x2e, 0x1998),
                                 mipsAddr(0x2e, 0x19b0), mipsAddr(0x2e, 0x19c8), mipsAddr(0x2e, 0x19e0)},
                                mipsAddr(0x2e, 0xe68),
                                mipsAddr(0x2e, 0x19f8),
                                mipsAddr(0x2e, 0x1a10),
                                mipsAddr(0x2e, 0x1a28),
                                mipsAddr(0x2e, 0x0b90),
                                mipsAddr(0x2e, 0x1a30),
                                mipsAddr(0x2e, 0x1a48),
                                mipsAddr(0x2e, 0x1a58),
                                mipsAddr(0x2e, 0x1a68),
                                mipsAddr(0x2e, 0x1a78),
                                mipsAddr(0x2e, 0x1a88),
                                mipsAddr(0x2e, 0x1aa0),
                                mipsAddr(0x2e, 0x1ab0),
                                mipsAddr(0x2e, 0x1aa8),
                                {mipsAddr(0x2e, 0x1ac0), mipsAddr(0x2e, 0x1ac8), mipsAddr(0x2e, 0x1ad0),
                                 mipsAddr(0x2e, 0x1ad8), mipsAddr(0x2e, 0x1ae8), mipsAddr(0x2e, 0x1af8)},
                                mipsAddr(0x16, 0x5020),
                                mipsAddr(0x16, 0x5168),
                                -0x74ac};
#endif
        }();
        const auto key = [](uint32_t p) { return ::ga2::gptr<const char>(p); };
        const auto reader = ::ga2::gptr<::ga2::types::CIdxRead>(subIdx);
        const auto mainReader = ::ga2::gptr<::ga2::types::CIdxRead>(mainIdx);

        (void)CIdxRead_OpenSection(reader, key(kC01644.cacheSection));
        ::ga2::gptr<const char> cachePath[6]{};
        for (uint32_t i = 0; i < 6u; ++i)
            cachePath[i] = CIdxRead_GetStrPtrFromKey(reader, key(kC01644.cacheKeys[i]), ::ga2::gptr<const char>(0u));
        if (cachePath[0])
        {
            const auto cache = C07026(reader);
            ::ga2::store<uint32_t>(selfAddr + 0x574u, cache.addr);
            Common_MoveHandleNodeToList_C00092(::ga2::gptr<void>(::ga2::load<uint32_t>(kC01644.handleListGlobal)),
                                               ::ga2::load<uint32_t>(cache.addr + 0x30u));
            Game_ApplySysModelColorToResourceCache_C02686(cache, cachePath[0]);
        }
        for (uint32_t i = 1; i < 6u; ++i)
            if (cachePath[i])
                Game_ApplySysModelColorToResourceCache_C02686(
                    ::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x574u)), cachePath[i]);

        (void)CIdxRead_OpenSection(reader, key(kC01644.plainSection));
        const auto plainPath = CIdxRead_GetStrPtrFromKey(reader, key(kC01644.plainKey), ::ga2::gptr<const char>(0u));
        if (plainPath)
        {
            const auto task = Game_CreatePlainTask_C02737();
            ::ga2::store<uint32_t>(selfAddr + 0x578u, task.addr);
            Common_MoveHandleNodeToList_C00092(::ga2::gptr<void>(::ga2::load<uint32_t>(kC01644.handleListGlobal)),
                                               ::ga2::load<uint32_t>(task.addr + 0x30u));
            C02738(task, plainPath);
        }

        for (uint32_t i = 0; i < 20u; ++i)
            ::ga2::store<uint8_t>(sp + 0x980u + i, ::ga2::load<uint8_t>(kC01644.seed + i));
        uint32_t foundCount = 0;
        for (uint32_t i = 0; i < 5u; ++i)
        {
            const uint32_t word = ::ga2::load<uint32_t>(sp + 0x980u + 4u * i);
            if (Game_FindObjectByWord16C(self, word))
            {
                ::ga2::store<uint32_t>(sp + 0x9a0u + 4u * foundCount, word);
                ::ga2::store<uint32_t>(sp + 0x9c0u + 4u * foundCount,
                                       word == 2u ? static_cast<uint32_t>(::ga2::load<uint32_t>(selfAddr + 0x548u) < 1u)
                                                  : 0u);
                ++foundCount;
            }
        }

        uint32_t framework = ::ga2::load<uint32_t>(kC01644.frameworkSlot);
        if (!framework)
        {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(::ga2::gptr<void>(framework));
            ::ga2::store<uint32_t>(kC01644.frameworkSlot, framework);
        }
        const auto groupElement = Common_ElementAddr50(::ga2::gptr<void>(framework), 0);
        const auto group = C00059(0x150u);
        C01479(group, 0x8bu);
        ::ga2::store<uint32_t>(selfAddr + 0x530u, group.addr);
        Game_LoadGroupReferences_C06774(group, ::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x458u)),
                                        groupElement.addr, ::ga2::gptr<const int32_t>(sp + 0x9a0u),
                                        ::ga2::gptr<const int32_t>(sp + 0x9c0u), static_cast<int32_t>(foundCount), 0u);
        Game_SetWordPair_C01501(group, kC01644.groupWord, 0u);
        Common_MoveHandleNodeToList_C00092(self, ::ga2::load<uint32_t>(group.addr + 0x30u));
        Game_SetFlagBit1(group, 0);

        // Scene singleton and system-menu object.
        framework = ::ga2::load<uint32_t>(kC01644.frameworkSlot);
        if (!framework)
        {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(::ga2::gptr<void>(framework));
            ::ga2::store<uint32_t>(kC01644.frameworkSlot, framework);
        }
        const auto sceneElement = Common_ElementAddr50(::ga2::gptr<void>(framework), 0);
        uint32_t scene = ::ga2::load<uint32_t>(kC01644.sceneSlot);
        if (!scene)
        {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(::ga2::gptr<void>(scene));
            ::ga2::store<uint32_t>(kC01644.sceneSlot, scene);
        }
        const uint32_t sceneVtable = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(scene + 0x1cu) + 0x10000u +
                                                           static_cast<uint32_t>(kC01644.sceneSelectOffset));
        const auto menu = C00059(0x80u);
        const uint32_t menuMode = sceneVtable ? 2u : 1u;
        Game_ConstructSystemMenu_C01513(menu, menuMode, 0x9au, ::ga2::load<uint32_t>(selfAddr + 0x458u),
                                        sceneElement.addr);
        ::ga2::store<uint32_t>(selfAddr + 0x538u, menu.addr);
        Game_SetWords78And7C(menu, kC01644.sceneWordA, 0u);
        Common_MoveHandleNodeToList_C00092(self, ::ga2::load<uint32_t>(menu.addr + 0x30u));
        framework = load<uint32_t>(kC01644.frameworkSlot);
        if (!framework)
        {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(kC01644.frameworkSlot, framework);
        }
        const auto partsElement = Common_ElementAddr50(gptr<void>(framework), 0);
        const auto sceneParts = C00059(0x204u);
        Game_ConstructSceneParts_C01533(sceneParts, 0x9bu, ::ga2::load<uint32_t>(selfAddr + 0x458u), partsElement.addr);
        ::ga2::store<uint32_t>(selfAddr + 0x53cu, sceneParts.addr);
        Game_SetWordPair1FC(sceneParts, kC01644.sceneWordB, 0u);
        C01527(sceneParts, 1u);
        Common_MoveHandleNodeToList_C00092(self, ::ga2::load<uint32_t>(sceneParts.addr + 0x30u));

        if (CIdxRead_OpenSection(reader, key(kC01644.cameraSection)))
        {
            const auto path = CIdxRead_GetStrPtrFromKey(reader, key(kC01644.cameraKey), ::ga2::gptr<const char>(0u));
            if (path)
                C01883(::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x828u)), path);
        }
        if (CIdxRead_OpenSection(reader, key(kC01644.mapSection)))
        {
            const auto first = CIdxRead_GetStrPtrFromIdx(reader, 0, ::ga2::gptr<const char>(0u));
            C02533(::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x660u)), first);
            uint32_t count = 0;
            for (int32_t index = 1;; ++index)
            {
                const auto path = CIdxRead_GetStrPtrFromIdx(reader, index, ::ga2::gptr<const char>(0u));
                if (!path)
                    break;
                ::ga2::store<uint32_t>(sp + 0x9e0u + 4u * count, path.addr);
                ++count;
            }
            if (count > 0u)
                C02535(::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x660u)), ::ga2::gptr<uint32_t>(sp + 0x9e0u),
                       static_cast<int64_t>(count));
        }
        if (CIdxRead_OpenSection(reader, key(kC01644.indexedSection)))
            for (int32_t i = 0;; ++i)
            {
                const auto path = CIdxRead_GetStrPtrFromIdx(reader, i, ::ga2::gptr<const char>(0u));
                if (!path)
                    break;
                C01706(self, path);
            }
        if (CIdxRead_OpenSection(reader, key(kC01644.pairSection)))
            for (int32_t i = 0;;)
            {
                const auto axo = CIdxRead_GetStrPtrFromIdx(reader, i, ::ga2::gptr<const char>(0u));
                if (!axo)
                    break;
                const auto motion = CIdxRead_GetStrPtrFromIdx(reader, i + 1, ::ga2::gptr<const char>(0u));
                C01663(self, axo.addr, motion.addr);
                i += 2;
            }

        if (CIdxRead_OpenSection(mainReader, key(kC01644.effectSection)))
        {
            const uint32_t grid = ::ga2::load<uint32_t>(selfAddr + 0x510u);
            const int32_t cellCount = ::ga2::load<int32_t>(grid + 0x1cu);
            uint32_t pathCount = 0;
            for (int32_t i = 0; i < 3; ++i)
            {
                const auto path = CIdxRead_GetStrPtrFromIdx(mainReader, i, ::ga2::gptr<const char>(0u));
                ::ga2::store<uint32_t>(sp + 0x9f0u + 4u * pathCount, path.addr);
                if (!path)
                    break;
                ++pathCount;
            }
            const int32_t total = CIdxRead_GetIntFromKey(mainReader, key(kC01644.effectCountKey), 0);
            const int32_t groups = CIdxRead_GetIntFromKey(mainReader, key(kC01644.effectWidthKey), 0);
            if (pathCount != 0u && total > 0 && groups > 0)
            {
                const int32_t perGroup = total / groups;
                ::ga2::store<int32_t>(sp + 0xa34u, perGroup);
                const float width = ::ga2::load<float>(selfAddr + 0x500u);
                const float height = ::ga2::load<float>(selfAddr + 0x508u);
                const float extentX = ::ga2::map_effects::gridExtent(width);
                const float extentY = ::ga2::map_effects::gridExtent(height);
                uint32_t pathTry = 0u;
                for (int32_t group = groups; group > 0; --group)
                {
                    const float randomOffset =
                        ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())) * 4000.0f,
                                     ::ga2::floatFromBits(0x4effffffu)) -
                        2000.0f;
                    if (perGroup <= 0)
                        continue;
                    const float negHalfX = -extentX * 0.5f, negHalfY = -extentY * 0.5f;
                    int32_t remaining = perGroup;
                    while (remaining > 0)
                    {
                        const float scale =
                            (::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),
                                          ::ga2::floatFromBits(0x4effffffu)) *
                             1.5f) +
                            1.5f;
                        const float collisionRadius = scale * 0.5f;
                        bool accepted = false;
                        while (!accepted)
                        {
                            auto remChecked = [&](int32_t dividend, uint32_t branchPc) -> int32_t {
                                if (cellCount == 0)
                                {
                                    auto *ctx = ::ga2::g_env.ctx;
                                    if (ctx && ::ga2::g_env.runtime)
                                    {
                                        ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
                                        ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
                                        const uint32_t savedPc = ctx->pc;
                                        ctx->branch_pc = branchPc;
                                        ctx->pc = branchPc + 4u;
                                        ctx->in_delay_slot = true;
                                        ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                                        ctx->in_delay_slot = false;
                                        ctx->pc = savedPc;
                                    }
                                    return dividend; // EE HI for signed divide-by-zero; never
                                                     // execute host `% 0`.
                                }
                                if (cellCount == -1)
                                    return 0;
                                return dividend % cellCount;
                            };
                            const int32_t cellRem =
                                remChecked(static_cast<int32_t>(pathTry), GA2_DISC_IS(ZETTAI) ? 0x1610d0u : 0x162b70u);
                            const uint32_t currentGrid = ::ga2::load<uint32_t>(selfAddr + 0x510u);
                            const uint32_t cell =
                                ::ga2::load<uint32_t>(currentGrid + 0x18u) + static_cast<uint32_t>(cellRem) * 0x20u;
                            const int32_t randomX = static_cast<int32_t>(Common_RandomNext31());
                            const float cellX = ::ga2::load<float>(cell);
                            const float x = (cellX + ::ga2::fdivS(static_cast<float>(randomX) * 15.0f,
                                                                  ::ga2::floatFromBits(0x4effffffu))) -
                                            7.5f;
                            const int32_t randomY = static_cast<int32_t>(Common_RandomNext31());
                            ::ga2::store<float>(sp + 0xa00u, x);
                            const float cellY = ::ga2::load<float>(cell + 4u);
                            const float y = (cellY + ::ga2::fdivS(static_cast<float>(randomY) * 15.0f,
                                                                  ::ga2::floatFromBits(0x4effffffu))) -
                                            7.5f;
                            ::ga2::store<float>(sp + 0xa08u, y);
                            if (x - collisionRadius < negHalfX)
                            {
                                ++pathTry;
                                continue;
                            }
                            if (extentX * 0.5f < x + collisionRadius)
                            {
                                ++pathTry;
                                continue;
                            }
                            if (y - collisionRadius < negHalfY)
                            {
                                ++pathTry;
                                continue;
                            }
                            if (extentY * 0.5f < y + collisionRadius)
                            {
                                ++pathTry;
                                continue;
                            }
                            auto hit = [&](float px, float py) {
                                return Game_HitTestGridCell(::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x510u)),
                                                            px, py) != 0u;
                            };
                            const auto corner = [&](float dx, float dy) {
                                return hit(::ga2::load<float>(sp + 0xa00u) + dx, ::ga2::load<float>(sp + 0xa08u) + dy);
                            };
                            if (corner(-collisionRadius, -collisionRadius) ||
                                corner(collisionRadius, -collisionRadius) ||
                                corner(-collisionRadius, collisionRadius) || corner(collisionRadius, collisionRadius))
                            {
                                ++pathTry;
                                continue;
                            }
                            const float outScale = scale + scale;
                            --remaining;
                            ++pathTry;
                            const float outX = ::ga2::load<float>(sp + 0xa00u) * ::ga2::map_effects::worldUnitsPerGridUnit;
                            ::ga2::store<float>(sp + 0xa00u, outX);
                            const int32_t randomZ = static_cast<int32_t>(Common_RandomNext31());
                            const float outY = ::ga2::load<float>(sp + 0xa08u) * ::ga2::map_effects::worldUnitsPerGridUnit;
                            ::ga2::store<float>(sp + 0xa08u, outY);
                            const float outZ = (::ga2::fdivS(static_cast<float>(randomZ) * 20000.0f,
                                                             ::ga2::floatFromBits(0x4effffffu)) -
                                                10000.0f) +
                                               randomOffset;
                            ::ga2::store<float>(sp + 0xa04u, outZ);
                            const auto effect = Game_NewEffectObjectA_C02299();
                            Common_MoveHandleNodeToList_C00092(self, ::ga2::load<uint32_t>(effect.addr + 0x30u));
                            const int32_t selector = static_cast<int32_t>(Common_RandomNext31());
                            const int32_t pathRem = selector % static_cast<int32_t>(pathCount);
                            C02297(effect,
                                   ::ga2::gptr<const char>(
                                       ::ga2::load<uint32_t>(sp + 0x9f0u + 4u * static_cast<uint32_t>(pathRem))),
                                   ::ga2::load<float>(sp + 0xa00u), ::ga2::load<float>(sp + 0xa04u),
                                   ::ga2::load<float>(sp + 0xa08u), outScale);
                            accepted = true;
                        }
                    }
                }
            }
        }
        if (CIdxRead_OpenSection(mainReader, key(kC01644.effectBSection)))
        {
            uint32_t pathCount = 0;
            for (int32_t i = 0; i < 3; ++i)
            {
                const auto path = CIdxRead_GetStrPtrFromIdx(mainReader, i, ::ga2::gptr<const char>(0u));
                ::ga2::store<uint32_t>(sp + 0xa10u + 4u * pathCount, path.addr);
                if (!path)
                    break;
                ++pathCount;
            }
            const int32_t count = CIdxRead_GetIntFromKey(mainReader, key(kC01644.effectBCountKey), 0);
            if (pathCount != 0u && count > 0)
            {
                for (int32_t i = count; i > 0; --i)
                {
                    const auto effect = Game_NewEffectObjectB_C02305();
                    Common_MoveHandleNodeToList_C00092(self, ::ga2::load<uint32_t>(effect.addr + 0x30u));
                    const int32_t random = static_cast<int32_t>(Common_RandomNext31());
                    const int32_t pathRem = random % static_cast<int32_t>(pathCount);
                    C02303(effect, ::ga2::gptr<const char>(
                                       ::ga2::load<uint32_t>(sp + 0xa10u + 4u * static_cast<uint32_t>(pathRem))));
                }
            }
        }
        if (CIdxRead_OpenSection(reader, key(kC01644.finalSection)))
        {
            for (uint32_t i = 0; i < 3u; ++i)
                ::ga2::store<uint8_t>(selfAddr + 0x818u + i, static_cast<uint8_t>(CIdxRead_GetIntFromKey(
                                                                 reader, key(kC01644.finalKeys[i]), 0)));
            for (uint32_t i = 0; i < 3u; ++i)
                ::ga2::store<float>(selfAddr + 0x81cu + 4u * i,
                                    CIdxRead_GetFloatFromKey_C00267(reader, key(kC01644.finalKeys[i + 3u]), 0.0f));
        }

        // Five inherited virtual calls: each slot stores a signed this adjustment and
        // a callable target.
        const auto callSlot = [&](uint32_t object) {
            const uint32_t vtable = ::ga2::load<uint32_t>(object);
            const int32_t adjust = ::ga2::load<int16_t>(vtable + 0x10u);
            const uint32_t target = ::ga2::load<uint32_t>(vtable + 0x14u);
            (void)::ga2::call<uint64_t(::ga2::gptr<void>, ::ga2::gptr<void>)>(
                target, ::ga2::gptr<void>(object + static_cast<uint32_t>(adjust)), ::ga2::gptr<void>(sp + 0x110u));
        };
        callSlot(::ga2::load<uint32_t>(selfAddr + 0x514u));
        callSlot(::ga2::load<uint32_t>(selfAddr + 0x518u));
        callSlot(::ga2::load<uint32_t>(selfAddr + 0x51cu));
        callSlot(::ga2::load<uint32_t>(selfAddr + 0x520u));
        callSlot(::ga2::load<uint32_t>(selfAddr + 0x520u));
        Game_LoadCameraVibrateDefines_C01838(reader);
        Game_LoadPadVibration_C01839(reader);
        Game_SetFlagWordCIfWord4_C02834(::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + 0x65cu)));
        ::ga2::store<uint32_t>(selfAddr + 0x5f8u, 1u);
        ::ga2::store<uint32_t>(selfAddr + 0x16cu, 2u);
        ::ga2::store<uint32_t>(selfAddr + 0x604u, 0u);
        if (Game_NamedTableHasWord24OfGlobalWord())
            Game_ReleaseScenePathIndex_C01244();
        for (uint32_t i = 0; i < 10u; ++i)
        {
            const auto node = C06983(i);
            Common_MoveHandleNodeToList_C00092(self, ::ga2::load<uint32_t>(node.addr + 0x30u));
        }

        framework = ::ga2::load<uint32_t>(kC01644.frameworkSlot);
        if (!framework)
        {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(::ga2::gptr<void>(framework));
            ::ga2::store<uint32_t>(kC01644.frameworkSlot, framework);
        }
        Common_CreateModelPools_C00644(::ga2::gptr<void>(selfAddr + 0x5c0u), ::ga2::gptr<void>(framework + 0x2cu),
                                       0x19000, 0xe1000);
        const auto table = C00061(0x20010u);
        const uint32_t nodes = table.addr + 0x10u;
        ::ga2::store<uint32_t>(table.addr, 0x400u);
        for (uint32_t i = 0; i < 0x400u; ++i)
        {
            const uint32_t n = nodes + i * 0x80u;
            ::ga2::store<uint32_t>(n + 0x78u, kC01644.sceneBase);
            for (uint32_t q = 0; q < 12u; ++q)
                ::ga2::store<float>(n + 4u * q, q % 4u == 3u ? 1.f : 0.f);
            ::ga2::store<float>(n + 0x30u, 0.0f);
            ::ga2::store<float>(n + 0x34u, 1.0f);
            ::ga2::store<float>(n + 0x38u, 0.0f);
            ::ga2::store<float>(n + 0x3cu, 1.0f);
            ::ga2::store<float>(n + 0x40u, 0.0f);
            ::ga2::store<float>(n + 0x44u, 1.0f);
            ::ga2::store<float>(n + 0x48u, 1.0f);
        }
        ::ga2::store<uint32_t>(selfAddr + 0x810u, nodes);
        for (uint32_t i = 0; i < 0x3ffu; ++i)
            ::ga2::store<uint32_t>(nodes + i * 0x80u + 0x74u, nodes + (i + 1u) * 0x80u);
        ::ga2::store<uint32_t>(nodes + 0x1fff4u, 0u);
        ::ga2::store<uint32_t>(selfAddr + 0x814u, ::ga2::load<uint32_t>(selfAddr + 0x810u));
        Common_ReleaseIndexAndMaybeFree_C00226(::ga2::gptr<void>(sp), 2u);
        // The guest epilogue reloads the low 64 bits of each saved GPR.
        // GuestFrame releases the stack allocation on leaving the enclosing scope.
        auto *ctx = ::ga2::g_env.ctx;
        for (uint32_t i = 0; i < 10u; ++i)
        {
            const uint32_t reg = i < 8u ? 16u + i : (i == 8u ? 30u : 31u);
            const uint64_t value = ::ga2::load<uint64_t>(sp + 0xa40u + 8u * i);
            ctx->r[reg] =
                _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(value)), _mm_srli_si128(ctx->r[reg], 8));
        }
        for (uint32_t i = 0; i < 12u; ++i)
            ctx->f[20u + i] = ::ga2::load<float>(sp + 0xa90u + 8u * i);
    }

#else
    // other family
    // C01644 second family. Initialize the cached path, open map and settings readers,
    // then read the scalar settings that precede the numbered sections.
    constexpr bool e1 = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t frameSize = e1 ? 0x1640u : 0x15e0u;
    constexpr uint32_t save = frameSize - 0xb0u;
    constexpr uint32_t slots = frameSize - 0x120u;
    constexpr uint32_t pathBase = e1 ? 0x30a010u : (GA2_DISC_IS(MUGEN_1) ? 0x2fbc08u : 0x2fd018u);
    ::ga2::GuestFrame frame(frameSize);
    const uint32_t sp = frame.addr(), selfAddr = self.addr;
    for (uint32_t r = 16u; r <= 23u; ++r)
        w114::save(frame, save + (r - 16u) * 8u, r);
    w114::save(frame, save + 0x40u, 30u);
    w114::save(frame, save + 0x48u, 31u);
    for (uint32_t r = 20; r <= 30; ++r)
        store<float>(sp + save + 0x50u + 8u * (r - 20), ::ga2::g_env.ctx->f[r]);
    for (uint32_t i = 0; i < 3u; ++i)
        store<uint32_t>(sp + slots + i * 4u, load<uint8_t>(selfAddr + 0x16au - i));
    Common_SetWord0ToMinus1(gptr<void>(sp));
    const auto formatPath = [&](uint32_t out, uint32_t format) {
        (void)Libc_sprintf_C05663(gptr<char>(out), gptr<const char>(format), load<uint32_t>(sp + slots),
                                  load<uint32_t>(sp + slots + 4u), 0u, 0u, 0u, 0u, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
                                  0.f);
    };
    if (!Game_NamedTableHasWord24OfGlobalWord())
    {
        formatPath(sp + 0x10u, pathBase);
        (void)Common_SetCachedPath_C00227(gptr<uint32_t>(sp), gptr<const char>(sp + 0x10u), gptr<void>(0u), 1u, 0u);
    }
    formatPath(sp + 0x110u, pathBase + 0x18u);
    const auto mainIdx =
        Game_LoadIdxLookupByKey_C06323(gptr<void>(selfAddr + (e1 ? 0x49cu : 0x3fcu)), sp + 0x110u).addr;
    const auto subIdx =
        Game_LoadIdxForSection_C01739(self, gptr<CIdxRead>(mainIdx), gptr<const char>(pathBase + 0x38u)).addr;
    store<uint32_t>(sp + slots + 12u, subIdx);
    const gptr<CIdxRead> settings(subIdx);
    (void)CIdxRead_OpenSection(settings, gptr<const char>(pathBase + 0x40u));
    constexpr uint32_t keys = e1 ? 0x30a068u : (GA2_DISC_IS(MUGEN_1) ? 0x2fbc60u : 0x2fd070u);
    const auto settingFloat = [&](uint32_t field, uint32_t key, float def = 0.f) {
        store<float>(selfAddr + field, CIdxRead_GetFloatFromKey_C00267(settings, gptr<const char>(keys + key), def));
    };
    const auto settingInt = [&](uint32_t field, uint32_t key) {
        store<int32_t>(selfAddr + field, CIdxRead_GetIntFromKey(settings, gptr<const char>(keys + key), 0));
    };
    constexpr uint32_t first = e1 ? 0x608u : 0x560u;
    settingFloat(first, 0u);
    settingFloat(first + 4u, 0x10u);
    settingFloat(first + 8u, 0x20u);
    settingFloat(first + 12u, 0x38u);
    settingInt(first + 0x10u, 0x50u);
    settingInt(first + 0x14u, 0x68u);
    if constexpr (e1)
        settingInt(first + 0x18u, 0x80u);
    constexpr uint32_t mid = e1 ? 0x624u : 0x578u;
    constexpr uint32_t keyMid = e1 ? 0x98u : 0x78u;
    settingFloat(mid, keyMid);
    settingInt(mid + 4u, keyMid + 0x18u);
    settingFloat(mid + 8u, keyMid + 0x30u, 1.f);
    settingFloat(mid + 12u, keyMid + 0x48u, 0.5f);
    settingFloat(mid + 16u, keyMid + 0x58u, 1.f);
    for (uint32_t i = 0; i < 7u; ++i)
        settingFloat(mid + 0x14u + 4u * i, keyMid + 0x78u + 0x20u * i);
    settingFloat(mid + 0x34u, keyMid + 0x158u, 1.f);
    constexpr uint32_t last = e1 ? 0xd70u : 0xb84u;
    const float scaleDefault = 0x1.333332p-1f;
    settingFloat(last, keyMid + 0x170u, scaleDefault);
    settingFloat(last + 4u, keyMid + 0x180u, scaleDefault);
    settingFloat(last + 8u, keyMid + 0x190u, 5.f);
    settingFloat(last + 12u, keyMid + 0x1a8u, 5.f);
    if constexpr (e1)
    {
        store<uint32_t>(sp + 0x1530u, 0u);
        store<uint32_t>(sp + 0x1570u, selfAddr + 12u);
    }
    else
    {
        store<uint32_t>(sp + 0x1514u, selfAddr + 12u);
        store<uint32_t>(sp + 0x1510u, selfAddr + 8u);
    }
    store<uint32_t>(sp + slots + 0x60u, 0u);

    // The main file overrides values populated from the settings file.
    constexpr uint32_t groupFmt = e1 ? 0x30a2c0u : (GA2_DISC_IS(MUGEN_1) ? 0x2fbe98u : 0x2fd2a8u);
    const auto numbered = [&](uint32_t out, uint32_t fmt, uint32_t n) {
        (void)Libc_sprintf_C05663(gptr<char>(out), gptr<const char>(fmt), n, 0u, 0u, 0u, 0u, 0u, 0.f, 0.f, 0.f, 0.f,
                                  0.f, 0.f, 0.f, 0.f);
        return gptr<const char>(out);
    };
    for (uint32_t pass = 0; pass < 2u; ++pass)
    {
        const gptr<CIdxRead> idx(pass ? mainIdx : subIdx);
        const uint32_t buf = sp + 0x210u + pass * 0x200u;
        constexpr uint32_t stride = e1 ? 0x2cu : 0x24u;
        if (pass)
        {
            if constexpr (e1)
            {
                store<uint32_t>(sp + 0x1534u, 0u);
                store<uint32_t>(sp + 0x1538u, selfAddr + 0x14u);
            }
            store<uint32_t>(sp + slots + 0x58u, 0u);
            store<uint32_t>(sp + slots + 0x5cu, 0u);
        }
        for (uint32_t n = 0; n < 3u; ++n)
        {
            if (CIdxRead_OpenSection(idx, numbered(buf, groupFmt, n)))
            {
                const uint32_t row = selfAddr + (e1 ? 0x65cu : 0x5b0u) + n * stride;
                auto readFloat = [&](uint32_t off, gptr<const char> key) {
                    store<float>(row + off,
                                 CIdxRead_GetFloatFromKey_C00267(idx, key, pass ? load<float>(row + off) : 1.f));
                };
                for (uint32_t axis = 0; axis < 3u; ++axis)
                {
                    readFloat(4u * axis, numbered(buf + 0x100u, groupFmt + 0x18u, axis));
                    readFloat(12u + 4u * axis, numbered(buf + 0x100u, groupFmt + 0x30u, axis));
                }
                for (uint32_t j = 0; j < 3u; ++j)
                    readFloat(24u + j * 4u, gptr<const char>(groupFmt + 0x48u + j * 0x18u));
                if constexpr (e1)
                {
                    for (uint32_t j = 0; j < 2u; ++j)
                    {
                        const uint32_t at = row + 36u + j * 4u;
                        store<int32_t>(at, CIdxRead_GetIntFromKey(idx, gptr<const char>(groupFmt + 0x90u + j * 0x10u),
                                                                  pass ? load<int32_t>(at) : 1));
                    }
                }
            }
            if (!pass)
            {
                if constexpr (e1)
                    store<uint32_t>(sp + 0x1530u, n + 1u);
                store<uint32_t>(sp + slots + 0x60u, (n + 1u) * (e1 ? 11u : 36u));
            }
            else
            {
                if constexpr (e1)
                    store<uint32_t>(sp + 0x1534u, n + 1u);
                store<uint32_t>(sp + slots + 0x58u, (n + 1u) * stride);
                store<uint32_t>(sp + slots + 0x5cu, (n + 1u) * (e1 ? 11u : 8u));
            }
        }
    }

    {
        constexpr bool m1 = GA2_DISC_IS(MUGEN_1);
        constexpr uint32_t section = e1 ? 0x30a370u : (m1 ? 0x2fbf28u : 0x2fd338u);
        constexpr uint32_t mapSlot = e1 ? 0x2f7074u : (m1 ? 0x2e8fc0u : 0x2ea070u);
        constexpr uint32_t names = e1 ? 0x2e0eccu : (m1 ? 0x2d2e4cu : 0x2d3eccu);
        constexpr uint32_t sceneSlot = e1 ? 0x2fe2e8u : (m1 ? 0x2f01e8u : 0x2f12a8u);
        constexpr uint32_t limit = e1 ? 0x2f75f4u : (m1 ? 0x2e9544u : 0x2ea5f4u);
        constexpr uint32_t callback = e1 ? 0x171fa0u : (m1 ? 0x16ef40u : 0x16fa60u);
        const gptr<CIdxRead> map(mainIdx);
        const auto key = [](uint32_t off) { return gptr<const char>(section + off); };
        const auto cache = [&](uint32_t dest) {
            Common_SetWord0ToMinus1(gptr<void>(dest));
            formatPath(dest + 16u, section + 8u);
            (void)Common_SetCachedPath_C00227(gptr<uint32_t>(dest), gptr<const char>(dest + 16u), gptr<void>(0u), 1u,
                                              0u);
        };
        if (CIdxRead_OpenSection(settings, key(0)) && !load<uint32_t>(mapSlot))
        {
            cache(sp + 0x610u);
            const auto path = CIdxRead_GetStrPtrFromKey(settings, key(0x18u), gptr<const char>(0u));
            if (path.addr)
                (void)C00799(gptr<void>(load<uint32_t>(names)), 1, path, 0, 0);
            C01869(CIdxRead_GetStrPtrFromKey(settings, key(0x28u), gptr<const char>(0u)));
            Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp + 0x610u), 2u);
        }
        constexpr uint32_t first = slots + (e1 ? 0x1cu : 0x10u);
        if constexpr (e1)
            store<int32_t>(selfAddr + 0x5f4u, -1);
        store<int32_t>(sp + first, 1);
        store<int32_t>(sp + first + 4u, -1);
        if (CIdxRead_OpenSection(map, key(0x38u)))
        {
            if (!load<uint32_t>(mapSlot))
            {
                cache(sp + 0x720u);
                (void)C01732(CIdxRead_GetStrPtrFromIdx(map, load<int32_t>(sp + slots + 8u), gptr<const char>(0u)));
                Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp + 0x720u), 2u);
            }
            Game_StoreWords144And148_C01817(gptr<void>(load<uint32_t>(mapSlot)), callback, 0u);
        }
        if (CIdxRead_OpenSection(map, key(0x40u)))
        {
            const auto read = [&](uint32_t off, int32_t fallback = 0) {
                return CIdxRead_GetIntFromKey(map, key(off), fallback);
            };
            const int32_t width = read(0x48u), height = read(0x50u), depth = read(0x58u);
            const uint32_t size = selfAddr + (e1 ? 0x5b0u : 0x510u);
            store<float>(size, static_cast<float>(width) * 1000.f);
            store<float>(size + 4u, static_cast<float>(height) * 1000.f);
            store<float>(size + 8u, static_cast<float>(depth) * 1000.f);
            auto grid = C00059(0x30u);
            Game_InitMapDataGrid_C01763(grid, width, depth);
            store<uint32_t>(size + 16u, grid.addr);
            const auto set = CIdxRead_GetStrPtrFromKey(map, key(0x60u), gptr<const char>(0u));
            Game_LoadMapDataSet_C01765(gptr<void>(load<uint32_t>(size + 16u)), set);
            const uint32_t time = selfAddr + (e1 ? 0xb94u : 0xa88u);
            store<int32_t>(time, read(0x78u));
            const uint32_t ticks = static_cast<uint32_t>(read(0x90u)) * 60u;
            auto scene = gptr<void>(load<uint32_t>(sceneSlot));
            store<float>(time + 12u, static_cast<float>(static_cast<int32_t>(ticks)));
            if (!scene.addr)
            {
                scene = C00059(0x20u);
                Game_InitGalaxyScene_C00986(scene);
                store<uint32_t>(sceneSlot, scene.addr);
            }
            const auto state = Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene.addr + 0x1cu)));
            const uint32_t flag = selfAddr + (e1 ? 0x600u : 0x558u);
            if (!Game_GetIndexedWord(state, 0x25))
                store<int32_t>(flag, 1);
            if constexpr (e1)
            {
                const int32_t low = read(0xa0u, -1), high = read(0xb8u, -1);
                if (low >= 0)
                {
                    store<int32_t>(selfAddr + 0x5f4u, low);
                    if (low < high)
                    {
                        const auto random = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
                        store<int32_t>(selfAddr + 0x5f4u, low + random % (high - low));
                    }
                }
            }
            constexpr uint32_t base = e1 ? 0xd0u : 0xa0u;
            store<int32_t>(flag, read(base, load<int32_t>(flag)));
            store<int32_t>(flag + 4u, read(base + 0x10u));
            store<int32_t>(sp + first, read(base + 0x20u, 1));
            store<int32_t>(sp + first + 4u, read(base + 0x38u, -1));
            store<int32_t>(limit, read(base + 0x50u, 10000));
        }
    }

    {
        // C01644 camera-list and tabular settings continuation. `mainIdx`, `subIdx`,
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t namesSection135 = 0x002fc030u;
        constexpr uint32_t itemSection135 = 0x002fc038u;
        constexpr uint32_t itemLabelFormat135 = 0x002fc048u;
        constexpr uint32_t itemIntFormats135[4] = {0x002fc060u, 0x002fc070u, 0x002fc088u, 0x002fc0a0u};
        constexpr uint32_t itemFloatFormats135[6] = {0x002fc0b8u, 0x002fc0d0u, 0x002fc0e8u,
                                                     0x002fc100u, 0x002fc118u, 0x002fc130u};
        constexpr uint32_t itemObjectValueFormat135 = 0x002fc148u;
        constexpr uint32_t nextItemLabelFormat135 = 0x002fc048u;
        constexpr uint32_t settingsSection135 = 0x002fc158u;
        constexpr uint32_t row0Keys135[7] = {0x002fc168u, 0x002fc170u, 0x002fc178u, 0x002fc180u,
                                             0x002fc188u, 0x002fc190u, 0x002fc198u};
        constexpr uint32_t row1Keys135[7] = {0x002fc1a0u, 0x002fc1a8u, 0x002fc1b0u, 0x002fc1b8u,
                                             0x002fc1c0u, 0x002fc1c8u, 0x002fc1d0u};
        constexpr uint32_t row1ExtraKey135 = 0x002fc1d8u;
        constexpr uint32_t finalKeys135[3] = {0x002fc1e0u, 0x002fc1e8u, 0x002fc1f0u};
        constexpr uint32_t taskListGlobal135 = 0x002e8fbcu;
        constexpr uint32_t rowTableGlobal135 = 0x002d2b40u;
        constexpr uint32_t viewSlotOffset135 = 0x0cc4u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t namesSection135 = 0x002fd440u;
        constexpr uint32_t itemSection135 = 0x002fd448u;
        constexpr uint32_t itemLabelFormat135 = 0x002fd458u;
        constexpr uint32_t itemIntFormats135[4] = {0x002fd470u, 0x002fd480u, 0x002fd498u, 0x002fd4b0u};
        constexpr uint32_t itemFloatFormats135[6] = {0x002fd4c8u, 0x002fd4e0u, 0x002fd4f8u,
                                                     0x002fd510u, 0x002fd528u, 0x002fd540u};
        constexpr uint32_t itemObjectValueFormat135 = 0x002fd558u;
        constexpr uint32_t nextItemLabelFormat135 = 0x002fd458u;
        constexpr uint32_t settingsSection135 = 0x002fd568u;
        constexpr uint32_t row0Keys135[7] = {0x002fd578u, 0x002fd580u, 0x002fd588u, 0x002fd590u,
                                             0x002fd598u, 0x002fd5a0u, 0x002fd5a8u};
        constexpr uint32_t row1Keys135[7] = {0x002fd5b0u, 0x002fd5b8u, 0x002fd5c0u, 0x002fd5c8u,
                                             0x002fd5d0u, 0x002fd5d8u, 0x002fd5e0u};
        constexpr uint32_t row1ExtraKey135 = 0x002fd5e8u;
        constexpr uint32_t finalKeys135[3] = {0x002fd5f0u, 0x002fd5f8u, 0x002fd600u};
        constexpr uint32_t taskListGlobal135 = 0x002ea06cu;
        constexpr uint32_t rowTableGlobal135 = 0x002d3bc0u;
        constexpr uint32_t viewSlotOffset135 = 0x0cc4u;
#else // Eigou-1
        constexpr uint32_t namesSection135 = 0x0030a4a8u;
        constexpr uint32_t itemSection135 = 0x0030a4b0u;
        constexpr uint32_t itemLabelFormat135 = 0x0030a4c0u;
        constexpr uint32_t itemIntFormats135[4] = {0x0030a4d8u, 0x0030a4e8u, 0x0030a500u, 0x0030a518u};
        constexpr uint32_t itemFloatFormats135[6] = {0x0030a530u, 0x0030a548u, 0x0030a560u,
                                                     0x0030a578u, 0x0030a590u, 0x0030a5a8u};
        constexpr uint32_t itemObjectValueFormat135 = 0x0030a5c0u;
        constexpr uint32_t nextItemLabelFormat135 = 0x0030a4c0u;
        constexpr uint32_t settingsSection135 = 0x0030a5d0u;
        constexpr uint32_t row0Keys135[7] = {0x0030a5e0u, 0x0030a5e8u, 0x0030a5f0u, 0x0030a5f8u,
                                             0x0030a600u, 0x0030a608u, 0x0030a610u};
        constexpr uint32_t row1Keys135[7] = {0x0030a618u, 0x0030a620u, 0x0030a628u, 0x0030a630u,
                                             0x0030a638u, 0x0030a640u, 0x0030a648u};
        constexpr uint32_t row1ExtraKey135 = 0x0030a650u;
        constexpr uint32_t finalKeys135[3] = {0x0030a658u, 0x0030a660u, 0x0030a668u};
        constexpr uint32_t taskListGlobal135 = 0x002f7070u;
        constexpr uint32_t rowTableGlobal135 = 0x002e0bc0u;
        constexpr uint32_t viewSlotOffset135 = 0x0eb0u;
#endif

        const auto reader135 = gptr<::ga2::types::CIdxRead>(mainIdx);
        const auto battleCameras135 = Game_CreateBattleCameras_C01759(gptr<::ga2::types::CIdxRead>(subIdx));
        (void)Common_MoveHandleNodeToList_C00092(gptr<void>(selfAddr), load<uint32_t>(battleCameras135.addr + 0x30u));

        if (CIdxRead_OpenSection(reader135, gptr<const char>(namesSection135)) != 0)
        {
            const auto task = Game_NewTask89_C02259();
            (void)Common_MoveHandleNodeToList_C00092(gptr<void>(load<uint32_t>(taskListGlobal135)),
                                                     load<uint32_t>(task.addr + 0x30u));

            uint32_t nameCount = 0u;
            for (;;)
            {
                const auto name =
                    CIdxRead_GetStrPtrFromIdx(reader135, static_cast<int32_t>(nameCount), gptr<const char>(0u));
                store<uint32_t>(sp + 0x830u + nameCount * 4u, name.addr);
                if (name.addr == 0u)
                    break;
                ++nameCount;
            }
            C02257(task, gptr<gptr<const char>>(sp + 0x830u), static_cast<int32_t>(nameCount));
        }

        if (CIdxRead_OpenSection(reader135, gptr<const char>(itemSection135)) != 0)
        {
            const uint32_t labelOffset = slots + (e1 ? 0x24u : 0x18u);
            const auto formatIndex135 = [&](uint32_t formatAddress, uint32_t index) {
                (void)Libc_sprintf_C05663(gptr<char>(sp + 0x860u), gptr<const char>(formatAddress),
                                          static_cast<uint64_t>(index), 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 0.0f);
                return gptr<const char>(sp + 0x860u);
            };

            uint32_t itemIndex = 0u;
            auto label = CIdxRead_GetStrPtrFromKey(reader135, formatIndex135(itemLabelFormat135, itemIndex),
                                                   gptr<const char>(0u));
            store<uint32_t>(sp + labelOffset, label.addr);
            while (label.addr != 0u)
            {
                int32_t itemIntegers[4]{};
                for (uint32_t key = 0u; key != 4u; ++key)
                {
                    const auto textKey = formatIndex135(itemIntFormats135[key], itemIndex);
                    itemIntegers[key] = CIdxRead_GetIntFromKey(reader135, textKey, key == 3u ? 1 : 0);
                }
                const uint32_t flags = static_cast<uint32_t>(itemIntegers[1]) | 6u;
                const uint32_t itemEnabled = itemIntegers[2] != 0 ? 1u : 0u;
                const uint32_t itemVisible = itemIntegers[3] != 0 ? 1u : 0u;

                constexpr float kRadiansPerDegree135 = 0x1.1df468p-6f; // EE bits 0x3c8efa34
                float itemFloats[6]{};
                for (uint32_t key = 0u; key != 6u; ++key)
                {
                    const auto textKey = formatIndex135(itemFloatFormats135[key], itemIndex);
                    float value = CIdxRead_GetFloatFromKey_C00267(reader135, textKey, 0.0f);
                    if (key >= 3u)
                        value = value * kRadiansPerDegree135;
                    itemFloats[key] = value;
                }
                (void)CIdxRead_GetIntFromKey(reader135, formatIndex135(itemObjectValueFormat135, itemIndex), -1);

                const auto item = Game_NewSlgSlotObject_C02263(static_cast<uint32_t>(itemIntegers[0]));
                (void)Common_MoveHandleNodeToList_C00092(gptr<void>(load<uint32_t>(taskListGlobal135)),
                                                         load<uint32_t>(item.addr + 0x30u));
                C02264(itemFloats[0], itemFloats[1], itemFloats[2], itemFloats[3], itemFloats[4], itemFloats[5], item,
                       gptr<const char>(load<uint32_t>(sp + labelOffset)), item.addr);
                Game_SetWord_C02268(item, flags);
                Game_StoreWordViaPointer60_C02269(item, itemEnabled);
                ShortB3_C02270(item, itemVisible);

                ++itemIndex;
                (void)Libc_sprintf_C05663(gptr<char>(sp + 0x860u), gptr<const char>(nextItemLabelFormat135),
                                          static_cast<uint64_t>(itemIndex), 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 0.0f);
                label = CIdxRead_GetStrPtrFromKey(reader135, gptr<const char>(sp + 0x860u), gptr<const char>(0u));
                store<uint32_t>(sp + labelOffset, label.addr);
            }
        }

        if (CIdxRead_OpenSection(reader135, gptr<const char>(settingsSection135)) != 0)
        {
            const auto currentRowObject135 = [&]() {
                const uint32_t table = load<uint32_t>(rowTableGlobal135);
                return gptr<void>(load<uint32_t>(table + 8u));
            };
            const auto readFloatRow135 = [&](const uint32_t *keys, uint32_t rowIndex) {
                float values[8]{};
                for (uint32_t i = 0u; i != 7u; ++i)
                    values[i] = CIdxRead_GetFloatFromKey_C00267(reader135, gptr<const char>(keys[i]), 0.0f);
                for (uint32_t i = 0u; i != 8u; ++i)
                    store<float>(sp + 0x980u + i * 4u, values[i]);
                Common_SetRowPairOfElement(currentRowObject135(), 0u, rowIndex, gptr<const void>(sp + 0x980u),
                                           gptr<const void>(sp + 0x990u), values[6]);
            };

            readFloatRow135(row0Keys135, 0u);
            readFloatRow135(row1Keys135, 1u);

            for (uint32_t i = 0u; i != 8u; ++i)
                store<float>(sp + 0x980u + i * 4u, 0.0f);
            const float row1Extra = CIdxRead_GetFloatFromKey_C00267(reader135, gptr<const char>(row1ExtraKey135), 0.0f);
            Common_SetRowPairOfElement(currentRowObject135(), 0u, 1u, gptr<const void>(sp + 0x980u),
                                       gptr<const void>(sp + 0x990u), row1Extra);

            const float final0 = CIdxRead_GetFloatFromKey_C00267(reader135, gptr<const char>(finalKeys135[0]), 0.0f);
            const float final1 = CIdxRead_GetFloatFromKey_C00267(reader135, gptr<const char>(finalKeys135[1]), 0.0f);
            const float final2 = CIdxRead_GetFloatFromKey_C00267(reader135, gptr<const char>(finalKeys135[2]), 0.0f);
            store<float>(sp + 0x990u, final0);
            store<float>(sp + 0x994u, final1);
            store<float>(sp + 0x998u, final2);
            store<float>(sp + 0x99cu, 1.0f);
            Common_CopyFloatsToRecord90(currentRowObject135(), int64_t{0}, gptr<const void>(sp + 0x990u));
        }

        const auto viewFacing = Game_NewViewFacingObject_C02275();
        store<uint32_t>(selfAddr + viewSlotOffset135, viewFacing.addr);
        (void)Common_MoveHandleNodeToList_C00092(gptr<void>(selfAddr), load<uint32_t>(viewFacing.addr + 0x30u));
    }

    {
        constexpr bool m1 = GA2_DISC_IS(MUGEN_1);
        constexpr uint32_t section = e1 ? 0x30a670u : (m1 ? 0x2fc1f8u : 0x2fd608u);
        constexpr uint32_t path = e1 ? 0x30a388u : (m1 ? 0x2fbf40u : 0x2fd350u);
        constexpr uint32_t sceneSlot = e1 ? 0x2fe2e8u : (m1 ? 0x2f01e8u : 0x2f12a8u);
        constexpr uint32_t modeOffset = e1 ? 0xaeb0u : (m1 ? 0x9d9cu : 0x9da0u);
        const gptr<CIdxRead> map(mainIdx);
        const auto open = [&](uint32_t offset) {
            return CIdxRead_OpenSection(map, gptr<const char>(section + offset));
        };
        const auto read = [&](uint32_t offset) {
            return CIdxRead_GetIntFromKey(map, gptr<const char>(section + offset), 0);
        };
        const auto view = [&]() { return gptr<void>(load<uint32_t>(selfAddr + (e1 ? 0xeb0u : 0xcc4u))); };
        if (open(0))
        {
            const int32_t a = read(0x10u);
            Game_SetWord_C02278(view(), static_cast<uint32_t>(a));
            const int32_t b = read(0x20u);
            Game_SetWord_C02279(view(), static_cast<uint32_t>(b));
            const int32_t x = read(0x28u), y = read(0x30u);
            Game_StoreConvertedWords_C02280(view(), x, y);
        }
        if (open(0x38u))
        {
            const auto screen = Game_NewScreenCentreObject_C02285();
            (void)Common_MoveHandleNodeToList_C00092(view(), load<uint32_t>(screen.addr + 0x30u));
            C02290(screen, CIdxRead_GetStrPtrFromKey(map, gptr<const char>(path), gptr<const char>(0u)));
        }
        const auto flags = [&](uint32_t key) {
            if (!open(key))
                return;
            constexpr uint32_t offsets[] = {0x50u, 0x58u, 0x68u, 0x78u};
            for (uint32_t i = 0; i < 4u; ++i)
                store<uint32_t>(selfAddr + (e1 ? 0xe6cu : 0xc80u) + i * 4u, read(offsets[i]) == 0 ? 1u : 0u);
        };
        flags(0x40u);
        auto scene = gptr<void>(load<uint32_t>(sceneSlot));
        const auto mode = [&]() {
            if (!scene.addr)
            {
                scene = C00059(0x20u);
                Game_InitGalaxyScene_C00986(scene);
                store<uint32_t>(sceneSlot, scene.addr);
            }
            return load<uint32_t>(load<uint32_t>(scene.addr + 0x1cu) + modeOffset);
        };
        if (mode() == 1u || mode() == 2u)
            flags(0x88u);
    }

    uint32_t weaponReader = 0u, weaponName = 0u;
    float weaponScale = 1.f;
    {
        constexpr bool m1 = GA2_DISC_IS(MUGEN_1);
        constexpr uint32_t firstSection = e1 ? 0x0030a708u : (m1 ? 0x002fc290u : 0x002fd6a0u);
        constexpr uint32_t firstPathKey = e1 ? 0x0030a710u : (m1 ? 0x002fc298u : 0x002fd6a8u);
        constexpr uint32_t weaponSectionName = e1 ? 0x0030a720u : (m1 ? 0x002fc2a8u : 0x002fd6b8u);
        constexpr uint32_t sectionFormat = e1 ? 0x0030a730u : (m1 ? 0x002fc2b8u : 0x002fd6c8u);
        constexpr uint32_t cacheSlotOffset = e1 ? 0x0c68u : 0x0afcu;

        if (CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(mainIdx), ::ga2::gptr<const char>(firstSection)) !=
            0)
        {
            const auto selectedPath =
                CIdxRead_GetStrPtrFromKey(::ga2::gptr<::ga2::types::CIdxRead>(mainIdx),
                                          ::ga2::gptr<const char>(firstPathKey), ::ga2::gptr<const char>(0u));
            if (selectedPath.addr != 0u)
                C02833(::ga2::gptr<::ga2::gptr<void>>(load<uint32_t>(selfAddr + cacheSlotOffset)), selectedPath);

            uint32_t pathIndex = 0u;
            for (;;)
            {
                const auto indexedPath =
                    CIdxRead_GetStrPtrFromIdx(::ga2::gptr<::ga2::types::CIdxRead>(mainIdx),
                                              static_cast<int32_t>(pathIndex), ::ga2::gptr<const char>(0u));
                if (indexedPath.addr == 0u)
                    break;
                C02781(::ga2::gptr<void>(::ga2::load<uint32_t>(selfAddr + cacheSlotOffset)), indexedPath, pathIndex);
                pathIndex += 1u;
            }
        }

        weaponReader = Game_LoadIdxForSection_C01739(self, ::ga2::gptr<::ga2::types::CIdxRead>(subIdx),
                                                     ::ga2::gptr<const char>(weaponSectionName))
                           .addr;
        weaponName = sp + 0x9a0u;
        ::ga2::store<uint32_t>(sp + 0x0aa4u, 0u);
        ::ga2::store<uint32_t>(sp + 0x0aa8u, 0u);
        ::ga2::store<uint32_t>(sp + 0x0aacu, 0u);

        constexpr uint32_t stride = e1 ? 0x94u : 0x8cu;
        const gptr<CIdxRead> idx(weaponReader);
        const auto integer = [&](uint32_t addr) { return CIdxRead_GetIntFromKey(idx, gptr<const char>(addr), 0); };
        const auto number = [&](uint32_t addr, float initial = 0.f) {
            return CIdxRead_GetFloatFromKey_C00267(idx, gptr<const char>(addr), initial);
        };
        for (uint32_t category = 0;; ++category)
        {
            (void)numbered(weaponName, sectionFormat, category);
            if (!CIdxRead_OpenSection(idx, gptr<const char>(weaponName)))
                break;
            const uint32_t dest = load<uint32_t>(sp + 0xaa8u), source = sp + 0xac0u;
            store<uint32_t>(source, category);
            if (dest == load<uint32_t>(sp + 0xaacu))
            {
                Game_EnemyWeaponInfoVectorInsert_C06324(gptr<void>(sp + 0xaa0u), gptr<void>(dest),
                                                        gptr<const void>(source));
            }
            else
            {
                if (dest)
                    std::memmove(::ga2::hostAddress(dest), ::ga2::hostAddress(source), stride);
                store<uint32_t>(sp + 0xaa8u, dest + stride);
            }
            const uint32_t base = load<uint32_t>(sp + 0xaa4u);
#if GA2_DISC_IS(EIGOU_1)
            switch (category)
            {
            case 1u:
                weaponScale = number(0x30a740u, weaponScale);
                store<int32_t>(base + 0x9cu, integer(0x30a750u));
                store<int32_t>(base + 0xa0u, integer(0x30a758u));
                store<float>(base + 0xa4u, number(0x30a768u));
                store<float>(base + 0xa8u, number(0x30a780u));
                store<float>(base + 0xacu, number(0x30a798u));
                store<float>(base + 0xb0u, number(0x30a7a8u));
                store<float>(base + 0xb4u, number(0x30a7c0u));
                store<float>(base + 0xb8u, number(0x30a7e0u));
                store<int32_t>(base + 0xbcu, integer(0x30a800u));
                store<int32_t>(base + 0xc0u, integer(0x30a820u));
                store<float>(base + 0xc4u, number(0x30a838u));
                store<float>(base + 0xc8u, number(0x30a858u));
                store<float>(base + 0xccu, number(0x30a878u));
                store<float>(base + 0xd0u, number(0x30a890u));
                store<float>(base + 0xd4u, number(0x30a8a8u));
                store<float>(base + 0xd8u, number(0x30a8c8u));
                store<int32_t>(base + 0xdcu, integer(0x30a8e8u));
                break;
            case 2u:
                store<int32_t>(base + 0x130u, integer(0x30a758u));
                store<float>(base + 0x134u, number(0x30a768u));
                store<float>(base + 0x138u, number(0x30a780u));
                store<float>(base + 0x13cu, number(0x30a7a8u));
                store<float>(base + 0x140u, number(0x30a908u));
                store<float>(base + 0x144u, number(0x30a920u));
                store<int32_t>(base + 0x148u, integer(0x30a800u));
                store<int32_t>(base + 0x14cu, integer(0x30a820u));
                store<float>(base + 0x150u, number(0x30a838u));
                store<float>(base + 0x154u, number(0x30a858u));
                store<float>(base + 0x158u, number(0x30a890u));
                store<float>(base + 0x15cu, number(0x30a938u));
                store<float>(base + 0x160u, number(0x30a950u));
                store<int32_t>(base + 0x164u, integer(0x30a8e8u));
                break;
            case 3u:
                store<int32_t>(base + 0x1c4u, integer(0x30a750u));
                store<int32_t>(base + 0x1c8u, integer(0x30a758u));
                store<float>(base + 0x1ccu, number(0x30a768u));
                store<float>(base + 0x1d0u, number(0x30a780u));
                store<int32_t>(base + 0x1d4u, integer(0x30a968u));
                store<float>(base + 0x1d8u, number(0x30a798u));
                store<float>(base + 0x1dcu, number(0x30a920u));
                store<float>(base + 0x1e0u, number(0x30a978u));
                store<float>(base + 0x1e4u, number(0x30a990u));
                store<float>(base + 0x1e8u, number(0x30a9a8u, 1.f));
                store<int32_t>(base + 0x1ecu, integer(0x30a800u));
                store<int32_t>(base + 0x1f0u, integer(0x30a820u));
                store<float>(base + 0x1f4u, number(0x30a838u));
                store<float>(base + 0x1f8u, number(0x30a858u));
                store<int32_t>(base + 0x1fcu, integer(0x30a9c0u));
                store<float>(base + 0x200u, number(0x30a878u));
                store<float>(base + 0x204u, number(0x30a950u));
                store<float>(base + 0x208u, number(0x30a9d8u));
                store<float>(base + 0x20cu, number(0x30a9f0u));
                store<float>(base + 0x210u, number(0x30aa08u, 1.f));
                store<int32_t>(base + 0x214u, integer(0x30a8e8u));
                store<float>(base + 0x218u, number(0x30aa20u));
                store<int32_t>(base + 0x21cu, integer(0x30aa30u));
                store<int32_t>(base + 0x220u, integer(0x30aa48u));
                store<int32_t>(base + 0x224u, integer(0x30aa60u));
                store<int32_t>(base + 0x228u, integer(0x30aa78u));
                store<int32_t>(base + 0x22cu, integer(0x30aa88u));
                store<int32_t>(base + 0x230u, integer(0x30aa98u));
                store<int32_t>(base + 0x234u, integer(0x30aaa8u));
                store<float>(base + 0x238u, static_cast<float>(integer(0x30aab8u)));
                store<int32_t>(base + 0x23cu, integer(0x30aac8u));
                store<int32_t>(base + 0x240u, integer(0x30aad8u));
                store<float>(base + 0x244u, number(0x30aae8u));
                store<float>(base + 0x248u, number(0x30aaf8u));
                store<int32_t>(base + 0x24cu, integer(0x30a6c0u));
                break;
            case 4u:
                store<int32_t>(base + 0x258u, integer(0x30a750u));
                store<int32_t>(base + 0x25cu, integer(0x30a758u));
                store<float>(base + 0x260u, number(0x30a768u));
                store<float>(base + 0x264u, number(0x30a780u));
                store<float>(base + 0x268u, number(0x30a7a8u));
                store<float>(base + 0x26cu, number(0x30a908u));
                store<float>(base + 0x270u, number(0x30a920u));
                store<int32_t>(base + 0x274u, integer(0x30a800u));
                store<int32_t>(base + 0x278u, integer(0x30a820u));
                store<float>(base + 0x27cu, number(0x30a838u));
                store<float>(base + 0x280u, number(0x30a858u));
                store<float>(base + 0x284u, number(0x30a890u));
                store<float>(base + 0x288u, number(0x30a938u));
                store<float>(base + 0x28cu, number(0x30a950u));
                store<int32_t>(base + 0x290u, integer(0x30a8e8u));
                break;
            }
#else
            constexpr uint32_t delta = m1 ? 0u : 0x1410u;
            switch (category)
            {
            case 1u:
                weaponScale = number(0x2fc2c8u + delta, weaponScale);
                store<int32_t>(base + 0x94u, integer(0x2fc2d8u + delta));
                store<int32_t>(base + 0x98u, integer(0x2fc2e0u + delta));
                store<float>(base + 0x9cu, number(0x2fc2f0u + delta));
                store<float>(base + 0xa0u, number(0x2fc308u + delta));
                store<float>(base + 0xa4u, number(0x2fc320u + delta));
                store<float>(base + 0xa8u, number(0x2fc330u + delta));
                store<float>(base + 0xacu, number(0x2fc348u + delta));
                store<float>(base + 0xb0u, number(0x2fc368u + delta));
                store<int32_t>(base + 0xb4u, integer(0x2fc388u + delta));
                store<float>(base + 0xb8u, number(0x2fc3a0u + delta));
                store<float>(base + 0xbcu, number(0x2fc3c0u + delta));
                store<float>(base + 0xc0u, number(0x2fc3e0u + delta));
                store<float>(base + 0xc4u, number(0x2fc3f8u + delta));
                store<float>(base + 0xc8u, number(0x2fc410u + delta));
                store<float>(base + 0xccu, number(0x2fc430u + delta));
                break;
            case 2u:
                store<int32_t>(base + 0x120u, integer(0x2fc2e0u + delta));
                store<float>(base + 0x124u, number(0x2fc2f0u + delta));
                store<float>(base + 0x128u, number(0x2fc308u + delta));
                store<float>(base + 0x12cu, number(0x2fc330u + delta));
                store<float>(base + 0x130u, number(0x2fc450u + delta));
                store<float>(base + 0x134u, number(0x2fc468u + delta));
                store<int32_t>(base + 0x138u, integer(0x2fc388u + delta));
                store<float>(base + 0x13cu, number(0x2fc3a0u + delta));
                store<float>(base + 0x140u, number(0x2fc3c0u + delta));
                store<float>(base + 0x144u, number(0x2fc3f8u + delta));
                store<float>(base + 0x148u, number(0x2fc480u + delta));
                store<float>(base + 0x14cu, number(0x2fc498u + delta));
                break;
            case 3u:
                store<int32_t>(base + 0x1acu, integer(0x2fc2d8u + delta));
                store<int32_t>(base + 0x1b0u, integer(0x2fc2e0u + delta));
                store<float>(base + 0x1b4u, number(0x2fc2f0u + delta));
                store<float>(base + 0x1b8u, number(0x2fc308u + delta));
                store<int32_t>(base + 0x1bcu, integer(0x2fc4b0u + delta));
                store<float>(base + 0x1c0u, number(0x2fc320u + delta));
                store<float>(base + 0x1c4u, number(0x2fc468u + delta));
                store<float>(base + 0x1c8u, number(0x2fc4c0u + delta));
                store<float>(base + 0x1ccu, number(0x2fc4d8u + delta));
                store<float>(base + 0x1d0u, number(0x2fc4f0u + delta, 1.f));
                store<int32_t>(base + 0x1d4u, integer(0x2fc388u + delta));
                store<float>(base + 0x1d8u, number(0x2fc3a0u + delta));
                store<float>(base + 0x1dcu, number(0x2fc3c0u + delta));
                store<int32_t>(base + 0x1e0u, integer(0x2fc508u + delta));
                store<float>(base + 0x1e4u, number(0x2fc3e0u + delta));
                store<float>(base + 0x1e8u, number(0x2fc498u + delta));
                store<float>(base + 0x1ecu, number(0x2fc520u + delta));
                store<float>(base + 0x1f0u, number(0x2fc538u + delta));
                store<float>(base + 0x1f4u, number(0x2fc550u + delta, 1.f));
                store<float>(base + 0x1f8u, number(0x2fc568u + delta));
                store<int32_t>(base + 0x1fcu, integer(0x2fc578u + delta));
                store<int32_t>(base + 0x200u, integer(0x2fc590u + delta));
                store<int32_t>(base + 0x204u, integer(0x2fc5a8u + delta));
                store<int32_t>(base + 0x208u, integer(0x2fc5c0u + delta));
                store<int32_t>(base + 0x20cu, integer(0x2fc5d0u + delta));
                store<int32_t>(base + 0x210u, integer(0x2fc5e0u + delta));
                store<int32_t>(base + 0x214u, integer(0x2fc5f0u + delta));
                store<float>(base + 0x218u, static_cast<float>(integer(0x2fc600u + delta)));
                store<int32_t>(base + 0x21cu, integer(0x2fc610u + delta));
                store<int32_t>(base + 0x220u, integer(0x2fc620u + delta));
                store<float>(base + 0x224u, number(0x2fc630u + delta));
                store<float>(base + 0x228u, number(0x2fc640u + delta));
                store<int32_t>(base + 0x22cu, integer(0x2fc248u + delta));
                break;
            case 4u:
                store<int32_t>(base + 0x238u, integer(0x2fc2d8u + delta));
                store<int32_t>(base + 0x23cu, integer(0x2fc2e0u + delta));
                store<float>(base + 0x240u, number(0x2fc2f0u + delta));
                store<float>(base + 0x244u, number(0x2fc308u + delta));
                store<float>(base + 0x248u, number(0x2fc330u + delta));
                store<float>(base + 0x24cu, number(0x2fc450u + delta));
                store<float>(base + 0x250u, number(0x2fc468u + delta));
                store<int32_t>(base + 0x254u, integer(0x2fc388u + delta));
                store<float>(base + 0x258u, number(0x2fc3a0u + delta));
                store<float>(base + 0x25cu, number(0x2fc3c0u + delta));
                store<float>(base + 0x260u, number(0x2fc3f8u + delta));
                store<float>(base + 0x264u, number(0x2fc480u + delta));
                store<float>(base + 0x268u, number(0x2fc498u + delta));
                break;
            }
#endif
        }
    }

    // weaponName ($s5), weaponScale ($f22), mainIdx ($s7), and subIdx.
    {
        enum class FieldKind : uint8_t
        {
            Int,
            Float
        };
        struct WeaponField
        {
            uint32_t key;
            uint8_t dst;
            uint16_t defaultOffset;
            FieldKind kind;
        };
        constexpr WeaponField mugen_1Kind1[] = {
            {0x002fc2d8u, 0x08u, 0x094u, FieldKind::Int},   {0x002fc2e0u, 0x0cu, 0x098u, FieldKind::Int},
            {0x002fc2f0u, 0x10u, 0x09cu, FieldKind::Float}, {0x002fc308u, 0x14u, 0x0a0u, FieldKind::Float},
            {0x002fc320u, 0x18u, 0x0a4u, FieldKind::Float}, {0x002fc330u, 0x1cu, 0x0a8u, FieldKind::Float},
            {0x002fc348u, 0x20u, 0x0acu, FieldKind::Float}, {0x002fc368u, 0x24u, 0x0b0u, FieldKind::Float},
            {0x002fc388u, 0x28u, 0x0b4u, FieldKind::Int},   {0x002fc3a0u, 0x2cu, 0x0b8u, FieldKind::Float},
            {0x002fc3c0u, 0x30u, 0x0bcu, FieldKind::Float}, {0x002fc3e0u, 0x34u, 0x0c0u, FieldKind::Float},
            {0x002fc3f8u, 0x38u, 0x0c4u, FieldKind::Float}, {0x002fc410u, 0x3cu, 0x0c8u, FieldKind::Float},
            {0x002fc430u, 0x40u, 0x0ccu, FieldKind::Float},
        };
        constexpr WeaponField mugen_1Kind2[] = {
            {0x002fc2e0u, 0x08u, 0x120u, FieldKind::Int},   {0x002fc2f0u, 0x0cu, 0x124u, FieldKind::Float},
            {0x002fc308u, 0x10u, 0x128u, FieldKind::Float}, {0x002fc330u, 0x14u, 0x12cu, FieldKind::Float},
            {0x002fc450u, 0x18u, 0x130u, FieldKind::Float}, {0x002fc468u, 0x1cu, 0x134u, FieldKind::Float},
            {0x002fc388u, 0x20u, 0x138u, FieldKind::Int},   {0x002fc3a0u, 0x24u, 0x13cu, FieldKind::Float},
            {0x002fc3c0u, 0x28u, 0x140u, FieldKind::Float}, {0x002fc3f8u, 0x2cu, 0x144u, FieldKind::Float},
            {0x002fc480u, 0x30u, 0x148u, FieldKind::Float}, {0x002fc498u, 0x34u, 0x14cu, FieldKind::Float},
        };
        constexpr WeaponField mugen_1Kind3[] = {
            {0x002fc2d8u, 0x08u, 0x1acu, FieldKind::Int},   {0x002fc2e0u, 0x0cu, 0x1b0u, FieldKind::Int},
            {0x002fc2f0u, 0x10u, 0x1b4u, FieldKind::Float}, {0x002fc308u, 0x14u, 0x1b8u, FieldKind::Float},
            {0x002fc4b0u, 0x18u, 0x1bcu, FieldKind::Int},   {0x002fc320u, 0x1cu, 0x1c0u, FieldKind::Float},
            {0x002fc468u, 0x20u, 0x1c4u, FieldKind::Float}, {0x002fc4c0u, 0x24u, 0x1c8u, FieldKind::Float},
            {0x002fc4d8u, 0x28u, 0x1ccu, FieldKind::Float}, {0x002fc4f0u, 0x2cu, 0x1d0u, FieldKind::Float},
            {0x002fc388u, 0x30u, 0x1d4u, FieldKind::Int},   {0x002fc3a0u, 0x34u, 0x1d8u, FieldKind::Float},
            {0x002fc3c0u, 0x38u, 0x1dcu, FieldKind::Float}, {0x002fc508u, 0x3cu, 0x1e0u, FieldKind::Int},
            {0x002fc3e0u, 0x40u, 0x1e4u, FieldKind::Float}, {0x002fc498u, 0x44u, 0x1e8u, FieldKind::Float},
            {0x002fc520u, 0x48u, 0x1ecu, FieldKind::Float}, {0x002fc538u, 0x4cu, 0x1f0u, FieldKind::Float},
            {0x002fc550u, 0x50u, 0x1d0u, FieldKind::Float}, {0x002fc568u, 0x54u, 0x1f8u, FieldKind::Float},
            {0x002fc578u, 0x58u, 0x1fcu, FieldKind::Int},   {0x002fc590u, 0x5cu, 0x200u, FieldKind::Int},
            {0x002fc5a8u, 0x60u, 0x204u, FieldKind::Int},   {0x002fc5c0u, 0x64u, 0x208u, FieldKind::Int},
            {0x002fc5d0u, 0x68u, 0x20cu, FieldKind::Int},   {0x002fc5e0u, 0x6cu, 0x210u, FieldKind::Int},
            {0x002fc5f0u, 0x70u, 0x214u, FieldKind::Int},   {0x002fc600u, 0x74u, 0x218u, FieldKind::Float},
            {0x002fc610u, 0x78u, 0x21cu, FieldKind::Int},   {0x002fc620u, 0x7cu, 0x220u, FieldKind::Int},
            {0x002fc630u, 0x80u, 0x224u, FieldKind::Float}, {0x002fc640u, 0x84u, 0x228u, FieldKind::Float},
            {0x002fc248u, 0x88u, 0x22cu, FieldKind::Int},
        };
        constexpr WeaponField mugen_1Kind4[] = {
            {0x002fc2d8u, 0x08u, 0x238u, FieldKind::Int},   {0x002fc2e0u, 0x0cu, 0x23cu, FieldKind::Int},
            {0x002fc2f0u, 0x10u, 0x240u, FieldKind::Float}, {0x002fc308u, 0x14u, 0x244u, FieldKind::Float},
            {0x002fc330u, 0x18u, 0x248u, FieldKind::Float}, {0x002fc450u, 0x1cu, 0x24cu, FieldKind::Float},
            {0x002fc468u, 0x20u, 0x250u, FieldKind::Float}, {0x002fc388u, 0x24u, 0x254u, FieldKind::Int},
            {0x002fc3a0u, 0x28u, 0x258u, FieldKind::Float}, {0x002fc3c0u, 0x2cu, 0x25cu, FieldKind::Float},
            {0x002fc3f8u, 0x30u, 0x260u, FieldKind::Float}, {0x002fc480u, 0x34u, 0x264u, FieldKind::Float},
            {0x002fc498u, 0x38u, 0x268u, FieldKind::Float},
        };
        constexpr WeaponField eigou_2Kind1[] = {
            {0x002fd6e8u, 0x08u, 0x094u, FieldKind::Int},   {0x002fd6f0u, 0x0cu, 0x098u, FieldKind::Int},
            {0x002fd700u, 0x10u, 0x09cu, FieldKind::Float}, {0x002fd718u, 0x14u, 0x0a0u, FieldKind::Float},
            {0x002fd730u, 0x18u, 0x0a4u, FieldKind::Float}, {0x002fd740u, 0x1cu, 0x0a8u, FieldKind::Float},
            {0x002fd758u, 0x20u, 0x0acu, FieldKind::Float}, {0x002fd778u, 0x24u, 0x0b0u, FieldKind::Float},
            {0x002fd798u, 0x28u, 0x0b4u, FieldKind::Int},   {0x002fd7b0u, 0x2cu, 0x0b8u, FieldKind::Float},
            {0x002fd7d0u, 0x30u, 0x0bcu, FieldKind::Float}, {0x002fd7f0u, 0x34u, 0x0c0u, FieldKind::Float},
            {0x002fd808u, 0x38u, 0x0c4u, FieldKind::Float}, {0x002fd820u, 0x3cu, 0x0c8u, FieldKind::Float},
            {0x002fd840u, 0x40u, 0x0ccu, FieldKind::Float},
        };
        constexpr WeaponField eigou_2Kind2[] = {
            {0x002fd6f0u, 0x08u, 0x120u, FieldKind::Int},   {0x002fd700u, 0x0cu, 0x124u, FieldKind::Float},
            {0x002fd718u, 0x10u, 0x128u, FieldKind::Float}, {0x002fd740u, 0x14u, 0x12cu, FieldKind::Float},
            {0x002fd860u, 0x18u, 0x130u, FieldKind::Float}, {0x002fd878u, 0x1cu, 0x134u, FieldKind::Float},
            {0x002fd798u, 0x20u, 0x138u, FieldKind::Int},   {0x002fd7b0u, 0x24u, 0x13cu, FieldKind::Float},
            {0x002fd7d0u, 0x28u, 0x140u, FieldKind::Float}, {0x002fd808u, 0x2cu, 0x144u, FieldKind::Float},
            {0x002fd890u, 0x30u, 0x148u, FieldKind::Float}, {0x002fd8a8u, 0x34u, 0x14cu, FieldKind::Float},
        };
        constexpr WeaponField eigou_2Kind3[] = {
            {0x002fd6e8u, 0x08u, 0x1acu, FieldKind::Int},   {0x002fd6f0u, 0x0cu, 0x1b0u, FieldKind::Int},
            {0x002fd700u, 0x10u, 0x1b4u, FieldKind::Float}, {0x002fd718u, 0x14u, 0x1b8u, FieldKind::Float},
            {0x002fd8c0u, 0x18u, 0x1bcu, FieldKind::Int},   {0x002fd730u, 0x1cu, 0x1c0u, FieldKind::Float},
            {0x002fd878u, 0x20u, 0x1c4u, FieldKind::Float}, {0x002fd8d0u, 0x24u, 0x1c8u, FieldKind::Float},
            {0x002fd8e8u, 0x28u, 0x1ccu, FieldKind::Float}, {0x002fd900u, 0x2cu, 0x1d0u, FieldKind::Float},
            {0x002fd798u, 0x30u, 0x1d4u, FieldKind::Int},   {0x002fd7b0u, 0x34u, 0x1d8u, FieldKind::Float},
            {0x002fd7d0u, 0x38u, 0x1dcu, FieldKind::Float}, {0x002fd918u, 0x3cu, 0x1e0u, FieldKind::Int},
            {0x002fd7f0u, 0x40u, 0x1e4u, FieldKind::Float}, {0x002fd8a8u, 0x44u, 0x1e8u, FieldKind::Float},
            {0x002fd930u, 0x48u, 0x1ecu, FieldKind::Float}, {0x002fd948u, 0x4cu, 0x1f0u, FieldKind::Float},
            {0x002fd960u, 0x50u, 0x1d0u, FieldKind::Float}, {0x002fd978u, 0x54u, 0x1f8u, FieldKind::Float},
            {0x002fd988u, 0x58u, 0x1fcu, FieldKind::Int},   {0x002fd9a0u, 0x5cu, 0x200u, FieldKind::Int},
            {0x002fd9b8u, 0x60u, 0x204u, FieldKind::Int},   {0x002fd9d0u, 0x64u, 0x208u, FieldKind::Int},
            {0x002fd9e0u, 0x68u, 0x20cu, FieldKind::Int},   {0x002fd9f0u, 0x6cu, 0x210u, FieldKind::Int},
            {0x002fda00u, 0x70u, 0x214u, FieldKind::Int},   {0x002fda10u, 0x74u, 0x218u, FieldKind::Float},
            {0x002fda20u, 0x78u, 0x21cu, FieldKind::Int},   {0x002fda30u, 0x7cu, 0x220u, FieldKind::Int},
            {0x002fda40u, 0x80u, 0x224u, FieldKind::Float}, {0x002fda50u, 0x84u, 0x228u, FieldKind::Float},
            {0x002fd658u, 0x88u, 0x22cu, FieldKind::Int},
        };
        constexpr WeaponField eigou_2Kind4[] = {
            {0x002fd6e8u, 0x08u, 0x238u, FieldKind::Int},   {0x002fd6f0u, 0x0cu, 0x23cu, FieldKind::Int},
            {0x002fd700u, 0x10u, 0x240u, FieldKind::Float}, {0x002fd718u, 0x14u, 0x244u, FieldKind::Float},
            {0x002fd740u, 0x18u, 0x248u, FieldKind::Float}, {0x002fd860u, 0x1cu, 0x24cu, FieldKind::Float},
            {0x002fd878u, 0x20u, 0x250u, FieldKind::Float}, {0x002fd798u, 0x24u, 0x254u, FieldKind::Int},
            {0x002fd7b0u, 0x28u, 0x258u, FieldKind::Float}, {0x002fd7d0u, 0x2cu, 0x25cu, FieldKind::Float},
            {0x002fd808u, 0x30u, 0x260u, FieldKind::Float}, {0x002fd890u, 0x34u, 0x264u, FieldKind::Float},
            {0x002fd8a8u, 0x38u, 0x268u, FieldKind::Float},
        };
        constexpr WeaponField eigou_1Kind1[] = {
            {0x0030a750u, 0x08u, 0x09cu, FieldKind::Int},   {0x0030a758u, 0x0cu, 0x0a0u, FieldKind::Int},
            {0x0030a768u, 0x10u, 0x0a4u, FieldKind::Float}, {0x0030a780u, 0x14u, 0x0a8u, FieldKind::Float},
            {0x0030a798u, 0x18u, 0x0acu, FieldKind::Float}, {0x0030a7a8u, 0x1cu, 0x0b0u, FieldKind::Float},
            {0x0030a7c0u, 0x20u, 0x0b4u, FieldKind::Float}, {0x0030a7e0u, 0x24u, 0x0b8u, FieldKind::Float},
            {0x0030a800u, 0x28u, 0x0bcu, FieldKind::Int},   {0x0030a820u, 0x2cu, 0x0c0u, FieldKind::Int},
            {0x0030a838u, 0x30u, 0x0c4u, FieldKind::Float}, {0x0030a858u, 0x34u, 0x0c8u, FieldKind::Float},
            {0x0030a878u, 0x38u, 0x0ccu, FieldKind::Float}, {0x0030a890u, 0x3cu, 0x0d0u, FieldKind::Float},
            {0x0030a8a8u, 0x40u, 0x0d4u, FieldKind::Float}, {0x0030a8c8u, 0x44u, 0x0d8u, FieldKind::Float},
            {0x0030a8e8u, 0x48u, 0x0dcu, FieldKind::Int},
        };
        constexpr WeaponField eigou_1Kind2[] = {
            {0x0030a758u, 0x08u, 0x130u, FieldKind::Int},   {0x0030a768u, 0x0cu, 0x134u, FieldKind::Float},
            {0x0030a780u, 0x10u, 0x138u, FieldKind::Float}, {0x0030a7a8u, 0x14u, 0x13cu, FieldKind::Float},
            {0x0030a908u, 0x18u, 0x140u, FieldKind::Float}, {0x0030a920u, 0x1cu, 0x144u, FieldKind::Float},
            {0x0030a800u, 0x20u, 0x148u, FieldKind::Int},   {0x0030a820u, 0x24u, 0x14cu, FieldKind::Int},
            {0x0030a838u, 0x28u, 0x150u, FieldKind::Float}, {0x0030a858u, 0x2cu, 0x154u, FieldKind::Float},
            {0x0030a890u, 0x30u, 0x158u, FieldKind::Float}, {0x0030a938u, 0x34u, 0x15cu, FieldKind::Float},
            {0x0030a950u, 0x38u, 0x160u, FieldKind::Float}, {0x0030a8e8u, 0x3cu, 0x164u, FieldKind::Int},
        };
        constexpr WeaponField eigou_1Kind3[] = {
            {0x0030a750u, 0x08u, 0x1c4u, FieldKind::Int},   {0x0030a758u, 0x0cu, 0x1c8u, FieldKind::Int},
            {0x0030a768u, 0x10u, 0x1ccu, FieldKind::Float}, {0x0030a780u, 0x14u, 0x1d0u, FieldKind::Float},
            {0x0030a968u, 0x18u, 0x1d4u, FieldKind::Int},   {0x0030a798u, 0x1cu, 0x1d8u, FieldKind::Float},
            {0x0030a920u, 0x20u, 0x1dcu, FieldKind::Float}, {0x0030a978u, 0x24u, 0x1e0u, FieldKind::Float},
            {0x0030a990u, 0x28u, 0x1e4u, FieldKind::Float}, {0x0030a9a8u, 0x2cu, 0x1e8u, FieldKind::Float},
            {0x0030a800u, 0x30u, 0x1ecu, FieldKind::Int},   {0x0030a820u, 0x34u, 0x1f0u, FieldKind::Int},
            {0x0030a838u, 0x38u, 0x1f4u, FieldKind::Float}, {0x0030a858u, 0x3cu, 0x1f8u, FieldKind::Float},
            {0x0030a9c0u, 0x40u, 0x1fcu, FieldKind::Int},   {0x0030a878u, 0x44u, 0x200u, FieldKind::Float},
            {0x0030a950u, 0x48u, 0x204u, FieldKind::Float}, {0x0030a9d8u, 0x4cu, 0x208u, FieldKind::Float},
            {0x0030a9f0u, 0x50u, 0x20cu, FieldKind::Float}, {0x0030aa08u, 0x54u, 0x1e8u, FieldKind::Float},
            {0x0030a8e8u, 0x58u, 0x214u, FieldKind::Int},   {0x0030aa20u, 0x5cu, 0x218u, FieldKind::Float},
            {0x0030aa30u, 0x60u, 0x21cu, FieldKind::Int},   {0x0030aa48u, 0x64u, 0x220u, FieldKind::Int},
            {0x0030aa60u, 0x68u, 0x224u, FieldKind::Int},   {0x0030aa78u, 0x6cu, 0x228u, FieldKind::Int},
            {0x0030aa88u, 0x70u, 0x22cu, FieldKind::Int},   {0x0030aa98u, 0x74u, 0x230u, FieldKind::Int},
            {0x0030aaa8u, 0x78u, 0x234u, FieldKind::Int},   {0x0030aab8u, 0x7cu, 0x238u, FieldKind::Float},
            {0x0030aac8u, 0x80u, 0x23cu, FieldKind::Int},   {0x0030aad8u, 0x84u, 0x240u, FieldKind::Int},
            {0x0030aae8u, 0x88u, 0x244u, FieldKind::Float}, {0x0030aaf8u, 0x8cu, 0x248u, FieldKind::Float},
            {0x0030a6c0u, 0x90u, 0x24cu, FieldKind::Int},
        };
        constexpr WeaponField eigou_1Kind4[] = {
            {0x0030a750u, 0x08u, 0x258u, FieldKind::Int},   {0x0030a758u, 0x0cu, 0x25cu, FieldKind::Int},
            {0x0030a768u, 0x10u, 0x260u, FieldKind::Float}, {0x0030a780u, 0x14u, 0x264u, FieldKind::Float},
            {0x0030a7a8u, 0x18u, 0x268u, FieldKind::Float}, {0x0030a908u, 0x1cu, 0x26cu, FieldKind::Float},
            {0x0030a920u, 0x20u, 0x270u, FieldKind::Float}, {0x0030a800u, 0x24u, 0x274u, FieldKind::Int},
            {0x0030a820u, 0x28u, 0x278u, FieldKind::Int},   {0x0030a838u, 0x2cu, 0x27cu, FieldKind::Float},
            {0x0030a858u, 0x30u, 0x280u, FieldKind::Float}, {0x0030a890u, 0x34u, 0x284u, FieldKind::Float},
            {0x0030a938u, 0x38u, 0x288u, FieldKind::Float}, {0x0030a950u, 0x3cu, 0x28cu, FieldKind::Float},
            {0x0030a8e8u, 0x40u, 0x290u, FieldKind::Int},
        };

#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t recordSize = 0x8cu;
        const uint32_t tempRecord = sp + 0xb50u, vectorObject = selfAddr + 0xca4u;
        constexpr uint32_t kindKey = 0x002fc668u, sectionFormat = 0x002fc658u;
        constexpr uint32_t scaleIndexOffset = 0x5a8u, scaleStride = 0x24u, floatScaleOffset = 0x5ccu,
                           intScaleOffset = 0x5d0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t recordSize = 0x94u;
        const uint32_t tempRecord = sp + 0xb60u, vectorObject = selfAddr + 0xe90u;
        constexpr uint32_t kindKey = 0x0030ab20u, sectionFormat = 0x0030ab10u;
        constexpr uint32_t scaleIndexOffset = 0x654u, scaleStride = 0x2cu, floatScaleOffset = 0x678u,
                           intScaleOffset = 0x67cu;
#else
        constexpr uint32_t recordSize = 0x8cu;
        const uint32_t tempRecord = sp + 0xb50u, vectorObject = selfAddr + 0xca4u;
        constexpr uint32_t kindKey = 0x002fda78u, sectionFormat = 0x002fda68u;
        constexpr uint32_t scaleIndexOffset = 0x5a8u, scaleStride = 0x24u, floatScaleOffset = 0x5ccu,
                           intScaleOffset = 0x5d0u;
#endif
        uint32_t s2 = vectorObject; // delay-slot value is established before the first append.
        uint32_t weaponIndex = 0;
        auto scaleAt = [&](uint32_t off) -> float {
            const uint32_t n = load<uint32_t>(selfAddr + scaleIndexOffset);
            return load<float>(selfAddr + n * scaleStride + off);
        };
        auto scaledInt = [&](uint32_t record, uint32_t off) {
            const float v = static_cast<float>(load<int32_t>(record + off)) * scaleAt(intScaleOffset);
            const float h = 0.5f;
            store<int32_t>(record + off, ::ga2::cvtWS(0.0f <= v ? v + h : v - h));
        };
        auto scaledFloat = [&](uint32_t record, uint32_t off) {
            store<float>(record + off, load<float>(record + off) * scaleAt(floatScaleOffset));
        };
        auto readFields = [&](uint32_t record, const WeaponField *fields, size_t count, int32_t kind) {
            for (size_t i = 0; i < count; ++i)
            {
                const auto &f = fields[i];
                const uint32_t defaults = load<uint32_t>(sp + 0xaa4u);
                if (f.kind == FieldKind::Int)
                {
                    const int32_t d = load<int32_t>(defaults + f.defaultOffset);
                    store<int32_t>(record + f.dst, CIdxRead_GetIntFromKey(gptr<::ga2::types::CIdxRead>(weaponReader),
                                                                          gptr<const char>(f.key), d));
                }
                else
                {
                    const float d = load<float>(defaults + f.defaultOffset);
                    store<float>(record + f.dst,
                                 CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(weaponReader),
                                                                 gptr<const char>(f.key), d));
                }
                // Kind 1 scales +0x18 after storing +0x24, before reading +0x28.
                if (kind == 1 && f.dst == 0x24u)
                    store<float>(record + 0x18u, load<float>(record + 0x18u) * weaponScale);
            }
        };
        for (;;)
        {
            // The entry branch skips the increment and arrives here with $s3 already zero.
            (void)Libc_sprintf_C05663(gptr<char>(weaponName), gptr<const char>(sectionFormat),
                                      static_cast<uint64_t>(weaponIndex), 0u, 0u, 0u, 0u, 0u, 0.f, 0.f, 0.f, 0.f, 0.f,
                                      0.f, 0.f, 0.f);
            const int32_t hasNext =
                CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(weaponReader), gptr<const char>(weaponName));
            s2 = vectorObject; // this is OpenSection's branch delay slot, on both outcomes.
            if (hasNext == 0)
                break;
            store<uint32_t>(tempRecord, weaponIndex);
            const uint32_t end = load<uint32_t>(s2 + 8u), capacity = load<uint32_t>(s2 + 12u);
            if (end == capacity)
                Game_EnemyWeaponInfoVectorInsert_C06324(gptr<void>(s2), gptr<void>(end), gptr<const void>(tempRecord));
            else
            {
                if (end)
                    for (uint32_t off = 0; off < recordSize; off += 4u)
                        store<uint32_t>(end + off, load<uint32_t>(tempRecord + off));
                store<uint32_t>(s2 + 8u, end + recordSize);
            }
            const uint32_t record = load<uint32_t>(s2 + 4u) + weaponIndex * recordSize;
            const int32_t kind =
                CIdxRead_GetIntFromKey(gptr<::ga2::types::CIdxRead>(weaponReader), gptr<const char>(kindKey), 0);
            store<int32_t>(record + 4u, kind);
            if (kind >= 1 && kind <= 4)
            {
                const WeaponField *fields = nullptr;
                size_t count = 0;
#if GA2_DISC_IS(MUGEN_1)
                if (kind == 1)
                {
                    fields = mugen_1Kind1;
                    count = sizeof(mugen_1Kind1) / sizeof(mugen_1Kind1[0]);
                }
                else if (kind == 2)
                {
                    fields = mugen_1Kind2;
                    count = sizeof(mugen_1Kind2) / sizeof(mugen_1Kind2[0]);
                }
                else if (kind == 3)
                {
                    fields = mugen_1Kind3;
                    count = sizeof(mugen_1Kind3) / sizeof(mugen_1Kind3[0]);
                }
                else
                {
                    fields = mugen_1Kind4;
                    count = sizeof(mugen_1Kind4) / sizeof(mugen_1Kind4[0]);
                }
#elif GA2_DISC_IS(EIGOU_1)
                if (kind == 1)
                {
                    fields = eigou_1Kind1;
                    count = sizeof(eigou_1Kind1) / sizeof(eigou_1Kind1[0]);
                }
                else if (kind == 2)
                {
                    fields = eigou_1Kind2;
                    count = sizeof(eigou_1Kind2) / sizeof(eigou_1Kind2[0]);
                }
                else if (kind == 3)
                {
                    fields = eigou_1Kind3;
                    count = sizeof(eigou_1Kind3) / sizeof(eigou_1Kind3[0]);
                }
                else
                {
                    fields = eigou_1Kind4;
                    count = sizeof(eigou_1Kind4) / sizeof(eigou_1Kind4[0]);
                }
#else
                if (kind == 1)
                {
                    fields = eigou_2Kind1;
                    count = sizeof(eigou_2Kind1) / sizeof(eigou_2Kind1[0]);
                }
                else if (kind == 2)
                {
                    fields = eigou_2Kind2;
                    count = sizeof(eigou_2Kind2) / sizeof(eigou_2Kind2[0]);
                }
                else if (kind == 3)
                {
                    fields = eigou_2Kind3;
                    count = sizeof(eigou_2Kind3) / sizeof(eigou_2Kind3[0]);
                }
                else
                {
                    fields = eigou_2Kind4;
                    count = sizeof(eigou_2Kind4) / sizeof(eigou_2Kind4[0]);
                }
#endif
                readFields(record, fields, count, kind);
                if (kind == 1)
                {
#if GA2_DISC_IS(EIGOU_1)
                    store<float>(record + 0x38u, load<float>(record + 0x38u) * weaponScale);
                    scaledInt(record, 0x0cu);
                    scaledFloat(record, 0x10u);
                    scaledFloat(record, 0x1cu);
                    scaledInt(record, 0x2cu);
                    scaledFloat(record, 0x30u);
                    scaledFloat(record, 0x3cu);
#else
                    store<float>(record + 0x34u, load<float>(record + 0x34u) * weaponScale);
                    scaledInt(record, 0x0cu);
                    scaledFloat(record, 0x10u);
                    scaledFloat(record, 0x1cu);
                    scaledInt(record, 0x28u);
                    scaledFloat(record, 0x2cu);
                    scaledFloat(record, 0x38u);
#endif
                }
                else if (kind == 2)
                {
#if GA2_DISC_IS(EIGOU_1)
                    scaledInt(record, 0x08u);
                    scaledFloat(record, 0x0cu);
                    scaledFloat(record, 0x14u);
                    scaledInt(record, 0x24u);
                    scaledFloat(record, 0x28u);
                    scaledFloat(record, 0x30u);
#else
                    scaledInt(record, 0x08u);
                    scaledFloat(record, 0x0cu);
                    scaledFloat(record, 0x14u);
                    scaledInt(record, 0x20u);
                    scaledFloat(record, 0x24u);
                    scaledFloat(record, 0x2cu);
#endif
                }
                else if (kind == 3)
                {
#if GA2_DISC_IS(EIGOU_1)
                    scaledInt(record, 0x0cu);
                    scaledFloat(record, 0x10u);
                    scaledFloat(record, 0x20u);
                    scaledInt(record, 0x34u);
                    scaledFloat(record, 0x38u);
                    scaledFloat(record, 0x48u);
#else
                    scaledInt(record, 0x0cu);
                    scaledFloat(record, 0x10u);
                    scaledFloat(record, 0x20u);
                    scaledInt(record, 0x30u);
                    scaledFloat(record, 0x34u);
                    scaledFloat(record, 0x44u);
#endif
                }
                else
                {
#if GA2_DISC_IS(EIGOU_1)
                    scaledInt(record, 0x0cu);
                    scaledFloat(record, 0x10u);
                    scaledFloat(record, 0x18u);
                    scaledInt(record, 0x28u);
                    scaledFloat(record, 0x2cu);
                    scaledFloat(record, 0x34u);
#else
                    scaledInt(record, 0x0cu);
                    scaledFloat(record, 0x10u);
                    scaledFloat(record, 0x18u);
                    scaledInt(record, 0x24u);
                    scaledFloat(record, 0x28u);
                    scaledFloat(record, 0x30u);
#endif
                }
            }
            ++weaponIndex; // common tail increments before formatting the next section.
        }
    }

    {
        constexpr uint32_t keyBase = e1 ? 0x0030AB20u : (GA2_DISC_IS(MUGEN_1) ? 0x002FC668u : 0x002FDA78u);
        constexpr uint32_t sectionName = keyBase + 8u;
        constexpr uint32_t sectionFormat = keyBase - 0x10u;
        const uint32_t sectionScratch = sp + (e1 ? 0xC10u : 0xBF0u);
        const uint32_t descriptorScratch = sp + (e1 ? 0xD10u : 0xCF0u);

        // The preceding parse pass leaves a temporary vector payload at the vector on the stack.
        ::ga2::store<uint32_t>(sp + (e1 ? 0xC00u : 0xBE0u), ::ga2::load<uint32_t>(sp + 0xAA4u));
        const uint32_t oldTemporaryPayload = ::ga2::load<uint32_t>(sp + 0xaa4u);
        if (oldTemporaryPayload != 0u)
        {
            const uint32_t heapAddr = e1 ? 0x002E09A0u : (GA2_DISC_IS(MUGEN_1) ? 0x002D2920u : 0x002D39A0u);
            const uint32_t allocatorTag = e1 ? 0x00309FE0u : (GA2_DISC_IS(MUGEN_1) ? 0x002FBBD8u : 0x002FCFE8u);
            C00024(gptr<void>(heapAddr), gptr<void>(oldTemporaryPayload), allocatorTag, 0x86u);
        }

        const uint32_t sectionReaderAddr =
            Game_LoadIdxForSection_C01739(self, gptr<CIdxRead>(subIdx), gptr<const char>(sectionName)).addr;
        const gptr<CIdxRead> sectionReader(sectionReaderAddr);
        const auto key = [keyBase](int32_t delta) {
            return gptr<const char>(static_cast<uint32_t>(static_cast<int64_t>(keyBase) + static_cast<int64_t>(delta)));
        };
        const auto getI = [sectionReader, &key](int32_t delta, int32_t def = 0) {
            return CIdxRead_GetIntFromKey(sectionReader, key(delta), def);
        };
        const auto getF = [sectionReader, &key](int32_t delta, float def = 0.0f) {
            return CIdxRead_GetFloatFromKey_C00267(sectionReader, key(delta), def);
        };
        const auto putI = [](uint32_t record, uint32_t offset, int32_t value) {
            ::ga2::store<int32_t>(record + offset, value);
        };
        const auto putF = [](uint32_t record, uint32_t offset, float value) {
            ::ga2::store<float>(record + offset, value);
        };
        const float scaledParameter = ::ga2::floatFromBits(0x3C8EFA34u);
        const float randomScale = ::ga2::floatFromBits(0x4EFFFFFFu);

        uint32_t sectionOrdinal = 0;
        const uint32_t vectorState = selfAddr + (e1 ? 0xea0u : 0xcb4u);
        for (;; ++sectionOrdinal)
        {
            Libc_sprintf_C05663(gptr<char>(sectionScratch), gptr<const char>(sectionFormat), sectionOrdinal, 0, 0, 0, 0,
                                0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            const int32_t hasNext = CIdxRead_OpenSection(sectionReader, gptr<const char>(sectionScratch));
            if (!hasNext)
                break;
            // Append the 0x80-byte record template. The null-end branch intentionally
            // advances the vector end without copying, matching the native sequence.
            ::ga2::store<uint32_t>(descriptorScratch, sectionOrdinal);
            const uint32_t oldEnd = ::ga2::load<uint32_t>(vectorState + 8u);
            const uint32_t capacityEnd = ::ga2::load<uint32_t>(vectorState + 0xCu);
            if (oldEnd == capacityEnd)
            {
                Game_CommonWeaponInfoVectorInsert_C06325(gptr<void>(vectorState), gptr<void>(oldEnd),
                                                         gptr<const void>(descriptorScratch));
            }
            else if (oldEnd == 0u)
            {
                ::ga2::store<uint32_t>(vectorState + 8u, oldEnd + 0x80u);
            }
            else
            {
                for (uint32_t byte = 0; byte < 0x80u; ++byte)
                {
                    ::ga2::store<uint8_t>(oldEnd + byte, ::ga2::load<uint8_t>(descriptorScratch + byte));
                }
                ::ga2::store<uint32_t>(vectorState + 8u, oldEnd + 0x80u);
            }

            const uint32_t record = ::ga2::load<uint32_t>(vectorState + 4u) + sectionOrdinal * 0x80u;
            const int32_t selector = getI(0);
            putI(record, 4u, selector);
            // sltiu(selector-1, 7): unsigned wrap is significant for selector zero.
            const uint32_t caseIndex = static_cast<uint32_t>(selector) - 1u;
            if (caseIndex < 7u)
            {
                switch (caseIndex)
                {
                case 0: // selector 1
                    putI(record, 0x08u, getI(0x18));
                    putF(record, 0x0Cu, getF(0x20));
                    putF(record, 0x10u, getF(0x30));
                    putF(record, 0x14u, getF(0x48));
                    putF(record, 0x18u, getF(0x50));
                    putF(record, 0x1Cu, getF(0x60));
                    putI(record, 0x20u, getI(0x68, -1));
                    if (e1)
                        putI(record, 0x24u, getI(0x70));
                    break;
                case 1: // selector 2
                    putI(record, 0x08u, getI(0x18));
                    putF(record, 0x0Cu, getF(0x20));
                    putF(record, 0x10u, getF(0x30));
                    putF(record, 0x14u, getF(0x50));
                    putF(record, 0x18u, getF(e1 ? 0x88 : 0x70));
                    putI(record, 0x1Cu, getI(0x68, -1));
                    if (e1)
                        putI(record, 0x20u, getI(0x70));
                    break;
                case 2: // selector 3
                    putI(record, 0x08u, getI(0x18));
                    putF(record, 0x0Cu, getF(0x20));
                    putF(record, 0x10u, getF(0x30));
                    putF(record, 0x14u, getF(0x48));
                    putF(record, 0x18u, getF(e1 ? 0x98 : 0x80));
                    putF(record, 0x1Cu, getF(0x50));
                    putF(record, 0x20u, getF(e1 ? 0xA8 : 0x90));
                    putI(record, 0x24u, getI(0x68, -1));
                    if (e1)
                        putI(record, 0x28u, getI(0x70));
                    break;
                case 3: { // selector 4: extended weapon parameters
                    putF(record, 0x08u, getF(e1 ? 0xC0 : 0xA8) * scaledParameter);
                    putF(record, 0x0Cu, getF(0x20));
                    putF(record, 0x10u, getF(e1 ? 0xD0 : 0xB8));
                    putF(record, 0x14u, getF(e1 ? 0xE0 : 0xC8));
                    putI(record, 0x18u, getI(0x18));
                    putF(record, 0x1Cu, getF(0x48));
                    putI(record, 0x20u, getI(e1 ? 0xF0 : 0xD8));
                    putI(record, 0x24u, getI(e1 ? 0x70 : 0xF0));
                    putF(record, 0x28u, static_cast<float>(getI(0x108)));
                    putF(record, 0x2Cu, getF(-0x100));
                    putI(record, 0x30u, getI(-0xF0));
                    putI(record, 0x34u, getI(-0xD8));
                    putI(record, 0x38u, getI(-0xC0));
                    putI(record, 0x3Cu, getI(-0xA8));
                    putI(record, 0x40u, getI(-0x98));
                    putI(record, 0x44u, getI(-0x88));
                    putI(record, 0x48u, getI(-0x78));
                    putF(record, 0x4Cu, static_cast<float>(getI(-0x68)));
                    putI(record, 0x50u, getI(-0x58));
                    putI(record, 0x54u, getI(-0x48));
                    putF(record, 0x58u, getF(-0x38));
                    putF(record, 0x5Cu, getF(-0x28));
                    putI(record, 0x60u, getI(e1 ? -0x460 : -0x420));
                    putI(record, 0x64u, getI(0x118));
                    putF(record, 0x68u, getF(0x128));
                    putF(record, 0x6Cu, getF(0x138));
                    putF(record, 0x70u, getF(0x148));
                    putF(record, 0x74u, getF(0x158));
                    putF(record, 0x78u, getF(0x168));
                    putI(record, 0x7Cu, getI(0x68, -1));
                    break;
                }
                case 4: { // selector 5: ranged weapon values consume four RNG draws
                    putF(record, 0x08u, getF(e1 ? 0xC0 : 0xA8) * scaledParameter);
                    putF(record, 0x0Cu, getF(0x20));
                    putF(record, 0x10u, getF(e1 ? 0xD0 : 0xB8));
                    putF(record, 0x14u, getF(e1 ? 0xE0 : 0xC8));
                    putI(record, 0x18u, getI(0x18));
                    putF(record, 0x1Cu, getF(0x48));
                    putI(record, 0x20u, getI(e1 ? 0xF0 : 0xD8));
                    putI(record, 0x24u, getI(e1 ? 0x70 : 0xF0));
                    putF(record, 0x28u, static_cast<float>(getI(0x108)));
                    putI(record, 0x2Cu, getI(0x118));
                    putF(record, 0x30u, getF(0x128));
                    putF(record, 0x34u, getF(0x138));
                    putF(record, 0x38u, getF(0x148));
                    putF(record, 0x3Cu, getF(0x158));
                    putF(record, 0x40u, getF(0x168));
                    putI(record, 0x44u, getI(0x178));
                    const auto randomRange = [&getF, randomScale](int32_t lowKey, int32_t highKey) {
                        const float low = getF(lowKey);
                        const float spread = getF(highKey);
                        const uint32_t randomBits = Axl_NextRandomFromGlobalState();
                        const int32_t randomWord = randomBits <= 0x7FFFFFFFu
                                                       ? static_cast<int32_t>(randomBits)
                                                       : static_cast<int32_t>(-1 - static_cast<int32_t>(~randomBits));
                        return low + ::ga2::fdivS(static_cast<float>(randomWord), randomScale) * spread;
                    };
                    putF(record, 0x48u, randomRange(0x188, 0x198));
                    putF(record, 0x4Cu, randomRange(0x1B0, 0x1C0));
                    putF(record, 0x50u, randomRange(0x1D0, 0x1E0));
                    putF(record, 0x54u, randomRange(0x1F0, 0x200));
                    putI(record, 0x58u, getI(0x68, -1));
                    break;
                }
                case 5: // selector 6
                    putF(record, 0x08u, getF(0x20));
                    putF(record, 0x0Cu, getF(e1 ? 0xD0 : 0xB8));
                    putF(record, 0x10u, getF(e1 ? 0xE0 : 0xC8));
                    putI(record, 0x14u, getI(0x18));
                    putF(record, 0x18u, getF(0x48));
                    putF(record, 0x1Cu, getF(0x60));
                    putI(record, 0x20u, getI(e1 ? 0xF0 : 0xD8));
                    putI(record, 0x24u, getI(e1 ? 0x70 : 0xF0));
                    putI(record, 0x28u, getI(0x210));
                    putF(record, 0x2Cu, static_cast<float>(getI(0x108)));
                    putI(record, 0x30u, getI(0x68, -1));
                    break;
                case 6: // selector 7
                    putF(record, 0x08u, getF(0x20));
                    putF(record, 0x0Cu, getF(e1 ? 0xD0 : 0xB8));
                    putF(record, 0x10u, getF(e1 ? 0xE0 : 0xC8));
                    putI(record, 0x14u, getI(0x18));
                    putF(record, 0x18u, getF(e1 ? 0x88 : 0x70));
                    putI(record, 0x1Cu, getI(e1 ? 0xF0 : 0xD8));
                    putI(record, 0x20u, getI(e1 ? 0x70 : 0xF0));
                    putF(record, 0x24u, getF(0x228, 10.0f));
                    putI(record, 0x28u, getI(0x68, -1));
                    break;
                }
            }
        }
    }


#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(EIGOU_1)
    {
        constexpr uint32_t kKeyBase = e1 ? 0x00310000u : 0x00300000u;
        constexpr uint32_t kSceneStride = GA2_DISC_IS(EIGOU_1) ? 0x1b3cu : (GA2_DISC_IS(EIGOU_2) ? 0x1808u : 0x1804u);
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSceneSingleton = 0x002f01e8u;
        constexpr uint32_t kModelBufferOff = 0x0eb0u;
        constexpr uint32_t kLoopIndexOff = 0x14e4u;
        constexpr uint32_t kLoopOneOff = 0x14dcu;
        constexpr uint32_t kSceneRecordBaseOff = 0x1804u;
        constexpr uint32_t kSceneObjectMatrix = 0x780u;
        constexpr uint32_t kSceneFlagWord = 0x330u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kSceneSingleton = 0x002f12a8u;
        constexpr uint32_t kModelBufferOff = 0x0eb0u;
        constexpr uint32_t kLoopIndexOff = 0x14e4u;
        constexpr uint32_t kLoopOneOff = 0x14dcu;
        constexpr uint32_t kSceneRecordBaseOff = 0x1808u;
        constexpr uint32_t kSceneObjectMatrix = 0x780u;
        constexpr uint32_t kSceneFlagWord = 0x330u;
#else
        constexpr uint32_t kSceneSingleton = 0x002fe2e8u;
        constexpr uint32_t kModelBufferOff = 0x0f20u;
        constexpr uint32_t kLoopIndexOff = 0x1550u;
        constexpr uint32_t kLoopOneOff = 0x1548u;
        constexpr uint32_t kSceneRecordBaseOff = 0x1b3cu;
        constexpr uint32_t kSceneObjectMatrix = 0x870u;
        constexpr uint32_t kSceneFlagWord = 0x350u;
#endif
        const auto reader = ::ga2::gptr<::ga2::types::CIdxRead>(mainIdx);
        const auto getInt = [reader](uint32_t key, int32_t def = 0) {
            return CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(key), def);
        };
        const auto getStr = [reader](uint32_t key) {
            return CIdxRead_GetStrPtrFromKey(reader, ::ga2::gptr<const char>(key), ::ga2::gptr<const char>(0u));
        };
        auto getScene = [=]() -> uint32_t {
            uint32_t scene = ::ga2::load<uint32_t>(kSceneSingleton);
            if (scene == 0u)
            {
                scene = C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(::ga2::gptr<void>(scene));
                ::ga2::store<uint32_t>(kSceneSingleton, scene);
            }
            return scene;
        };

        // Entry: clear the scratch words in descending order, then initialize matrices.
        constexpr uint32_t clearBase = e1 ? 0x0d90u : 0x0d70u;
        constexpr uint32_t clearWords = e1 ? 100u : 80u;
        for (uint32_t i = clearWords; i != 0u; --i)
            ::ga2::store<uint32_t>(sp + clearBase + 4u * (i - 1u), 0u);
        // Entry A: matrix/default initialization before the outer unit loop.
        if constexpr (!e1)
        {
            const auto initializeMatrix = [](uint32_t base, uint32_t fill) {
                for (uint32_t row = 0; row != 3u; ++row)
                {
                    for (uint32_t col = 0; col != 3u; ++col)
                        store<uint32_t>(base + 4u * (3u * row + col), fill);
                    store<uint32_t>(base + 0x10u * row, 1u - fill);
                }
                for (uint32_t i = 0; i != 3u; ++i)
                    store<uint32_t>(base + 0x8u + 0xcu * i, 0u);
            };
            initializeMatrix(load<uint32_t>(sp + 0x1510u) + 0x6a0u, 1u);
            store<uint32_t>(selfAddr + 0x6c4u, 0u);
            initializeMatrix(load<uint32_t>(sp + 0x1514u) + 0x6c0u, 0u);
            initializeMatrix(selfAddr + 0x6f0u, 1u);
        }
        else
        {
            const uint32_t a = ::ga2::load<uint32_t>(sp + 0x1570u);
            const auto initMatrix = [](uint32_t base, uint32_t fill) {
                for (uint32_t row = 0; row != 3u; ++row)
                {
                    for (uint32_t col = 0; col != 3u; ++col)
                        ::ga2::store<uint32_t>(base + 4u * (3u * row + col), fill);
                    ::ga2::store<uint32_t>(base + 0x10u * row, 1u - fill);
                }
            };
            initMatrix(a + 0x760u, 1u);
            ::ga2::store<uint32_t>(selfAddr + 0x774u, 0u);
            ::ga2::store<uint32_t>(selfAddr + 0x784u, 0u);
            initMatrix(selfAddr + 0x790u, 0u);
            ::ga2::store<uint32_t>(selfAddr + 0x7a8u, 1u);
            ::ga2::store<uint32_t>(selfAddr + 0x798u, 1u);
            initMatrix(selfAddr + 0x7b4u, 1u);
            ::ga2::store<uint32_t>(selfAddr + 0x7bcu, 0u);
            ::ga2::store<uint32_t>(selfAddr + 0x7ccu, 0u);
        }

        // Scene defaults and first indexed word.
        {
            const uint32_t scene = getScene();
            const uint32_t indexed = Game_AddressOf5C54(::ga2::gptr<void>(::ga2::load<uint32_t>(scene + 0x1cu))).addr;
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t initial = Game_GetIndexedWord(::ga2::gptr<void>(indexed), 0x19);
            if (static_cast<int32_t>(initial) > 0)
                Game_SetWord_C01692(self, initial);
            const uint32_t secondScene = getScene();
            ::ga2::store<uint32_t>(sp + kLoopIndexOff, 0u);
            const uint32_t secondIndexed =
                Game_AddressOf5C54(::ga2::gptr<void>(::ga2::load<uint32_t>(secondScene + 0x1cu))).addr;
            ::ga2::store<uint32_t>(selfAddr + 0x5f8u, Game_GetIndexedWord(::ga2::gptr<void>(secondIndexed), 0x18));
#else
            const uint32_t initial = Game_GetIndexedWord(::ga2::gptr<void>(indexed), 0x19);
            if (static_cast<int32_t>(initial) > 0)
                Game_SetWord_C01692(self, initial);
#endif
        }

        // The body is entered only after OpenSection succeeds. Each group starts
        // with section ordinal 1; the group counter advances only when the next
        // section is absent (or the final unit in the group has been processed).
        constexpr uint32_t groupTable = e1 ? 0x002f7058u : (GA2_DISC_IS(MUGEN_1) ? 0x002e8fa8u : 0x002ea058u);
        constexpr uint32_t groupOff = e1 ? 0x1550u : 0x14e4u;
        constexpr uint32_t ordinalOff = e1 ? 0x1548u : 0x14dcu;
        constexpr uint32_t groupByteOff = e1 ? 0x1574u : 0x1508u;
        constexpr uint32_t specialOff = e1 ? 0x154cu : 0x14e0u;
        constexpr uint32_t bufferOff = e1 ? 0x0f20u : 0x0eb0u;
        const auto formatSection = [&](uint32_t fmt, uint32_t index) {
            (void)Libc_sprintf_C05663(::ga2::gptr<char>(sp + bufferOff), ::ga2::gptr<const char>(fmt), index, 0u, 0u,
                                      0u, 0u, 0u, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
        };
        uint32_t sceneObject = 0u;
        for (uint32_t group = 0u; group < (e1 ? 6u : 5u); ++group)
        {
            if constexpr (!e1)
                ::ga2::store<uint32_t>(sp + groupOff, group);
            ::ga2::store<uint32_t>(sp + groupByteOff, group * 4u);
            uint32_t ordinal = 1u;
            ::ga2::store<uint32_t>(sp + ordinalOff, ordinal);
            const uint32_t fmt = ::ga2::load<uint32_t>(groupTable + group * 4u);
            formatSection(fmt, ordinal);
            while (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(sp + bufferOff)) != 0)
            {

                // Entry B: one unit. The surrounding translation owns the indexed loop and
                // carries C01647's result through sceneObject into the following interval.
#if GA2_DISC_IS(EIGOU_1)
                // Eigou-1 C01644 [16b468,16ba1c). Include in the unit loop's scope.
                // Parent: self, selfAddr, sp, reader, getInt, getStr, sceneObject.
                // Exposes modelIndex, unitKind, unit and selector (the live s3).
                const int32_t modelIndex = getInt(0x0030ad50u);
                ::ga2::store<int32_t>(sp + 0x1020u, modelIndex);
                Game_IntMapSetValue_C01657(self, modelIndex, sp + 0x0f20u);

                const int32_t unitKind = getInt(0x0030ad58u);
                const bool specialOwner = unitKind == 2 && ::ga2::load<uint32_t>(selfAddr + 0x600u) == 1u;
                ::ga2::store<uint32_t>(sp + 0x154cu, specialOwner ? 1u : 0u);
                const int32_t classifier = getInt(0x0030ad60u, 3);
                const bool usePrimaryTable = getInt(0x0030ad70u) == 0;
                const auto path0 = getStr(0x0030ad80u);
                const auto chosenPath =
                    ::ga2::load<uint32_t>(selfAddr + 0x5fcu) == static_cast<uint32_t>(modelIndex)
                        ? path0
                        : CIdxRead_GetStrPtrFromKey(reader, ::ga2::gptr<const char>(0x0030ad98u), path0);
                sceneObject =
                    C01647(self, modelIndex, unitKind, static_cast<uint64_t>(static_cast<int64_t>(classifier)),
                           chosenPath, ::ga2::gptr<const char>(sp + 0x0f20u), usePrimaryTable ? 1 : 0)
                        .addr;
                const uint32_t unit = sceneObject;
                int32_t selector = getInt(0x0030ada8u);
                const uint32_t indexWord = static_cast<uint32_t>(modelIndex);
                if ((::ga2::load<uint32_t>(selfAddr + 0x5fcu) == indexWord &&
                     ::ga2::load<uint32_t>(selfAddr + 0x604u) == 0u) ||
                    ::ga2::load<uint32_t>(selfAddr + 0x5f4u) == indexWord)
                    selector = 1;

                ::ga2::store<uint32_t>(sp + 0x1554u, 1u);
                const bool needle =
                    Libc_strstr(::ga2::gptr<const char>(sp + 0x0f20u), ::ga2::gptr<const char>(0x0030adb0u)).addr != 0u;
                const uint32_t needleDefault = needle && selector != 0 ? 1u : 0u;
                if (needle)
                {
                    ::ga2::store<uint32_t>(sp + 0x1554u, 0u);
                    if (selector != 0)
                        ::ga2::store<uint32_t>(unit + 0x17cu, 2u);
                }
                if (getInt(0x0030adb8u, static_cast<int32_t>(needleDefault)) != 0)
                    ::ga2::store<uint32_t>(unit + 0x17cu, ::ga2::load<uint32_t>(unit + 0x17cu) | 0x10u);
                const int32_t flagMode = getInt(0x0030adc8u);
                if (flagMode >= 1 && flagMode <= 3)
                    ::ga2::store<uint32_t>(unit + 0x17cu, ::ga2::load<uint32_t>(unit + 0x17cu) | (0x10u << flagMode));

                ::ga2::store<uint32_t>(sp + 0x1558u, unit + 0x170u);
                const uint32_t stateBefore = Game_GetWordByState16C(::ga2::gptr<void>(unit));
                ::ga2::store<uint32_t>(sp + 0x155cu, unit + 0x168u);
                const int32_t stateOption = getInt(0x0030add8u, stateBefore == 0u ? 1 : 0);
                Game_SetWordByState16C(::ga2::gptr<void>(unit), stateOption == 0 ? 1u : 0u);
                ::ga2::store<uint32_t>(unit + 0x170u, static_cast<uint32_t>(unitKind));
                ::ga2::store<uint32_t>(unit + 0x164u, getStr(0x0030ade8u).addr);
                ::ga2::store<uint32_t>(unit + 0x168u, indexWord);
                const int32_t mapped = Game_MapIdToRangeStart(modelIndex);
                ::ga2::store<int32_t>(unit + 0x16cu, mapped);
                const uint32_t classification = Game_ClassifyId(mapped);
                const int32_t category = getInt(0x0030ad60u, static_cast<int32_t>(classification));
                ::ga2::store<int32_t>(unit + 0x174u, category);
                const uint32_t code = Game_StateCode2184(static_cast<uint64_t>(static_cast<int64_t>(mapped)), category);
                ::ga2::store<int32_t>(unit + 0x178u, getInt(0x30adf0u, static_cast<int32_t>(code)));
                int32_t extra = getInt(0x0030adf8u);
                ::ga2::store<int32_t>(unit + 0x760u, extra);
                if (specialOwner)
                {
                    extra = getInt(0x0030ae00u, extra);
                    ::ga2::store<int32_t>(unit + 0x760u, extra);
                }
                ::ga2::store<int32_t>(unit + 0x948u, getInt(0x0030ae10u, -1));

                // This is a second strstr in the listing, after the preceding field writes.
                const bool limitNeedle =
                    Libc_strstr(::ga2::gptr<const char>(sp + 0x0f20u), ::ga2::gptr<const char>(0x0030adb0u)).addr != 0u;
                const auto loadWord = [unit](uint32_t off) { return ::ga2::load<int32_t>(unit + off); };
                const auto storeWord = [unit](uint32_t off, int32_t value) {
                    ::ga2::store<int32_t>(unit + off, value);
                };
                const auto limit = [&](uint32_t dst, uint32_t current, uint32_t key) {
                    const int32_t first = getInt(key, loadWord(dst));
                    const int32_t value = loadWord(current);
                    storeWord(dst, value < first ? value : getInt(key, loadWord(dst)));
                };
                if (!limitNeedle)
                {
                    limit(0x208u, 0x200u, 0x0030ae20u);
                    const int32_t percent = getInt(0x0030ae30u, 100);
                    const uint32_t product = static_cast<uint32_t>(loadWord(0x208u)) * static_cast<uint32_t>(percent);
                    storeWord(0x208u, static_cast<int32_t>(product) / 100);
                }
                const int32_t percent = getInt(0x0030ae40u);
                const uint32_t product = static_cast<uint32_t>(loadWord(0x200u)) * static_cast<uint32_t>(percent);
                storeWord(0x204u, static_cast<int32_t>(product) / 100);

                const auto getFloat = [&](uint32_t key, float def) {
                    return CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key), def);
                };
                const float scale = getFloat(0x0030ae50u, 0.f);
                const float scaled =
                    ::ga2::fdivS(scale * static_cast<float>(loadWord(0x200u)), ::ga2::floatFromBits(0x42c80000u));
                storeWord(0x20cu, ::ga2::cvtWS(scaled));
                limit(0x21cu, 0x218u, 0x0030ae60u);
                limit(0x228u, 0x224u, 0x0030ae70u);
                storeWord(0x214u, getInt(0x0030ae80u));
                storeWord(0x220u, getInt(0x0030ae90u));
                storeWord(0x22cu, getInt(0x0030aea0u));
                if (loadWord(0x178u) == 0)
                    ::ga2::store<uint32_t>(sp + 0x0d90u + 4u * indexWord, 1u);
                const int32_t scratchDefault = getInt(0x0030aeb0u, ::ga2::load<int32_t>(sp + 0x0d90u + 4u * indexWord));
                ::ga2::store<int32_t>(sp + 0x0d90u + 4u * indexWord, scratchDefault);
                storeWord(0x244u, getInt(0x30aec0u));
                storeWord(0x180u, getInt(0x0030aed8u, 1));
                storeWord(0x248u, getInt(0x0030aee0u, static_cast<int32_t>(::ga2::load<uint32_t>(sp + 0x1554u))));
                ::ga2::store<float>(unit + 0x3e8u, getFloat(0x0030aef8u, ::ga2::load<float>(unit + 0x3e8u)));
                // 16ba1c: next block loads category from unit+0x174, not modelIndex.

                bool recordDefault = false;
                // Eigou-1 C01644: 16ba1c through 16bcfc (exclusive 16bd00).
                {
                    const uint32_t indexWord = ::ga2::load<uint32_t>(sp + 0x1020u);
                    const int32_t index = static_cast<int32_t>(indexWord);
                    const auto appendIndex = [&](uint32_t offset) {
                        const uint32_t vec = selfAddr + offset;
                        const uint32_t end = ::ga2::load<uint32_t>(vec + 8u);
                        const uint32_t limit = ::ga2::load<uint32_t>(vec + 12u);
                        if (end == limit)
                        {
                            C06326(::ga2::gptr<void>(vec), ::ga2::gptr<void>(end),
                                   ::ga2::gptr<const uint32_t>(sp + 0x1020u));
                        }
                        else
                        {
                            if (end != 0u)
                                ::ga2::store<uint32_t>(end, indexWord);
                            ::ga2::store<uint32_t>(vec + 8u, end + 4u);
                        }
                    };
                    const uint32_t table = ::ga2::load<uint32_t>(sp + 0x1570u);
                    const uint32_t enabled = ::ga2::load<uint32_t>(table + 0x760u + 4u * load<uint32_t>(unit + 0x174u));
                    if (enabled != 0u)
                    {
                        if (selector != 0)
                        {
                            appendIndex(0xbc8u);
                        }
                        else if (getInt(0x0030af08u) != 0)
                        {                                                 // 310000 - 50f8
                            const int32_t category = getInt(0x0030af18u); // 310000 - 50e8
                            (void)Libc_printf(::ga2::gptr<const char>(0x0030af28u), indexWord,
                                              static_cast<uint64_t>(static_cast<int64_t>(category)), 0u, 0u, 0u, 0u, 0u,
                                              0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
                            // The jump table at 30b6a0 maps category-1 to these vectors.
                            // Out-of-range values take the c08 default path.
                            const uint32_t which = static_cast<uint32_t>(category) - 1u;
                            constexpr uint32_t vectors[] = {0xc18u, 0xc28u, 0xc38u, 0xc48u, 0xc58u};
                            appendIndex(which < 5u ? vectors[which] : 0xc08u);
                        }
                        if (getInt(0x0030af40u) != 0) // 310000 - 50c0
                            appendIndex(0xbe8u);
                    }
                    else
                    {
                        if (selector != 0)
                        {
                            appendIndex(0xbb8u);
                        }
                        else if (getInt(0x0030af08u) != 0)
                        {
                            (void)Libc_printf(::ga2::gptr<const char>(0x0030af50u), indexWord, 0u, 0u, 0u, 0u, 0u, 0u,
                                              0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
                            appendIndex(0xbf8u);
                        }
                        if (getInt(0x0030af40u) != 0)
                            appendIndex(0xbd8u);
                    }
                    recordDefault = !enabled && Game_IsRecordIndexValid8(static_cast<int64_t>(modelIndex)) != 0u;
                }
                const int32_t recordEnabled = getInt(0x0030af60u, recordDefault ? 1 : 0);
                ::ga2::store<uint32_t>(unit + 0x234u, static_cast<uint32_t>(recordEnabled));

                // C01644 Eigou-1 [0x16bd00,0x16c2a0).
                // unit is the guest address in s5; sp is the already allocated guest frame.
                {
                    const auto record = [&]() {
                        return ::ga2::gptr<void>(::ga2::load<uint32_t>(getScene() + 0x1cu) + 0x1b3cu);
                    };
                    const auto index64 = [&]() -> int64_t {
                        return static_cast<int64_t>(::ga2::load<int32_t>(sp + 0x1020u));
                    };
                    const auto index32 = [&]() -> int32_t { return ::ga2::load<int32_t>(sp + 0x1020u); };
                    const auto slotIsThree = [&]() {
                        const uint32_t slot = ::ga2::load<uint32_t>(sp + 0x1558u);
                        return ::ga2::load<uint32_t>(slot) == 3u;
                    };

                    // The first flag test can bypass the ordinary key/default path entirely.
                    bool fromRecord = false;
                    if (recordEnabled != 0)
                    {
                        const auto rec = record();
                        fromRecord = Game_GetRecordFlag1_C01593(rec, index64()) != 0u;
                    }
                    if (fromRecord)
                    {
                        {
                            const auto rec = record();
                            ::ga2::store<uint32_t>(unit + 0x238u, C01594(rec, index32()));
                        }
                        {
                            const auto rec = record();
                            ::ga2::store<uint32_t>(unit + 0x23cu, C01595(rec, index32()));
                        }
                        const auto flagRecord = record();
                        const uint32_t flag = C01596(flagRecord, index32());
                        ::ga2::store<uint32_t>(unit + 0x230u, flag);
                        if (Game_IsWord16COneOrConst(::ga2::gptr<void>(unit)) != 0u)
                        {
                            const auto rec = record();
                            const int32_t value = ShortB3_C01598(rec, index32());
                            ::ga2::store<uint32_t>(unit + 0xb78u, static_cast<uint32_t>(value));
                            if (slotIsThree())
                            {
                                const auto rec3 = record();
                                const uint32_t slot = C01597(rec3, index32());
                                Game_StoreGlobalWord_C01969(slot, 0u);
                            }
                            else
                            {
                                const auto recOther = record();
                                const int32_t next = ShortB3_C01599(recOther, index32());
                                ::ga2::store<uint32_t>(unit + 0xb70u, static_cast<uint32_t>(next));
                            }
                        }
                    }
                    else
                    {
                        ::ga2::store<int32_t>(unit + 0x238u, getInt(0x0030af78u, 0));
                        ::ga2::store<int32_t>(unit + 0x23cu, getInt(0x0030af90u, 0));
                        ::ga2::store<int32_t>(unit + 0x230u, getInt(0x0030afa8u, 0));
                        // The listing reloads unit+0x234 after the three key reads.
                        if (::ga2::load<int32_t>(unit + 0x234u) != 0)
                        {
                            {
                                const auto rec = record();
                                Game_SetRecordFlag1_C01586(rec, index64(), 1);
                            }
                            {
                                const auto rec = record();
                                const int32_t value = ::ga2::load<int32_t>(unit + 0x238u);
                                Game_SetRecordFlag2_C01587(rec, index64(), static_cast<int64_t>(value));
                            }
                            {
                                const auto rec = record();
                                const int32_t value = ::ga2::load<int32_t>(unit + 0x23cu);
                                Game_SetRecordFlag4_C01588(rec, index64(), static_cast<int64_t>(value));
                            }
                            {
                                const auto rec = record();
                                const int32_t value = ::ga2::load<int32_t>(unit + 0x230u);
                                Game_SetRecordFlag8_C01589(rec, index64(), static_cast<int64_t>(value));
                            }
                        }
                        if (Game_IsWord16COneOrConst(::ga2::gptr<void>(unit)) != 0u)
                        {
                            ::ga2::store<int32_t>(unit + 0xb70u, getInt(0x0030afc0u, 0));
                            ::ga2::store<int32_t>(unit + 0xb78u, getInt(0x0030afd8u, 0));
                            if (::ga2::load<int32_t>(unit + 0x234u) != 0)
                            {
                                const auto rec = record();
                                const uint8_t value = static_cast<uint8_t>(::ga2::load<uint32_t>(unit + 0xb78u));
                                Game_SetByteStride3At9345(rec, index64(), value);
                                if (slotIsThree())
                                {
                                    const auto rec = record();
                                    const uint32_t enabled = Game_GetSceneSaveLoadGlobalWord();
                                    Game_SetSceneByteFlagByIndex(rec, index64(), static_cast<int64_t>(enabled));
                                }
                                else
                                {
                                    const auto recOther = record();
                                    const uint8_t next = static_cast<uint8_t>(::ga2::load<uint32_t>(unit + 0xb70u));
                                    Game_StoreByteInTripleTable_C01592(recOther, index64(), next);
                                }
                            }
                        }
                    }

                    ::ga2::store<float>(unit + 0x190u, CIdxRead_GetFloatFromKey_C00267(
                                                           reader, ::ga2::gptr<const char>(0x0030aff0u), 0.0f));
                    ::ga2::store<float>(unit + 0x194u, CIdxRead_GetFloatFromKey_C00267(
                                                           reader, ::ga2::gptr<const char>(0x0030b000u), 0.0f));
                    ::ga2::store<float>(unit + 0x198u, CIdxRead_GetFloatFromKey_C00267(
                                                           reader, ::ga2::gptr<const char>(0x0030b010u), 0.0f));
                    ::ga2::store<float>(unit + 0x380u, CIdxRead_GetFloatFromKey_C00267(
                                                           reader, ::ga2::gptr<const char>(0x0030aff0u), 0.0f));
                    ::ga2::store<float>(unit + 0x384u, CIdxRead_GetFloatFromKey_C00267(
                                                           reader, ::ga2::gptr<const char>(0x0030b000u), 0.0f));
                    ::ga2::store<uint32_t>(unit + 0x3ecu, 1u);
                    ::ga2::store<float>(unit + 0x388u, CIdxRead_GetFloatFromKey_C00267(
                                                           reader, ::ga2::gptr<const char>(0x0030b010u), 0.0f));

                    const float twoPi = ::ga2::floatFromBits(0x40c90fdau);
                    const float degrees =
                        CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(0x0030b020u), 0.0f);
                    const float radians = ::ga2::fdivS(degrees * twoPi, ::ga2::floatFromBits(0x43b40000u));
                    const float fraction = Libc_modff(::ga2::fdivS(radians, twoPi), ::ga2::gptr<float>(sp + 0x1024u));
                    float angle = fraction * twoPi;
                    const float pi = ::ga2::floatFromBits(0x40490fdau);
                    if (pi < angle)
                        angle -= twoPi;
                    else if (angle <= ::ga2::floatFromBits(0xc0490fdau))
                        angle += twoPi;
                    const float sine = Libc_sinf(angle);
                    ::ga2::store<uint32_t>(unit + 0x1a4u, 0u);
                    ::ga2::store<float>(unit + 0x1a0u, sine);
                    const float cosine = Libc_cosf(angle);
                    ::ga2::store<float>(unit + 0x1a8u, cosine);
                    sceVu0RotMatrixY(::ga2::gptr<float>(unit + 0x870u), ::ga2::gptr<float>(unit + 0x870u), angle);
                    ::ga2::store<uint32_t>(unit + 0x350u, 1u);
                    ::ga2::store<int32_t>(unit + 0x3b4u, getInt(0x0030b030u, 0));
                    Game_AddFrameQuad_C02199(::ga2::gptr<void>(unit));
                }

#else
#if GA2_DISC_IS(MUGEN_1)
                constexpr uint32_t kModelKey = 0x002fc898u;
                constexpr uint32_t kKindKey = 0x002fc8a0u;
                constexpr uint32_t kClassifierKey = 0x002fc8a8u;
                constexpr uint32_t kPrimarySelectKey = 0x002fc8b8u;
                constexpr uint32_t kPathKey = 0x002fc8c8u;
                constexpr uint32_t kFallbackPathKey = 0x002fc8e0u;
                constexpr uint32_t kNeedle = 0x002fc8f8u;
                const int32_t modelIndex = getInt(kModelKey);
                store<int32_t>(sp + 0xfb0u, modelIndex);
                Game_IntMapSetValue_C01657(self, modelIndex, sp + kModelBufferOff);
                const int32_t unitKind = getInt(kKindKey);
                const bool specialOwner = unitKind == 2 && (::ga2::load<uint32_t>(selfAddr + 0x558u) == 1u);
                store<uint32_t>(sp + specialOff, specialOwner ? 1u : 0u);
                const int32_t classifier = getInt(kClassifierKey, 3);
                const bool usePrimaryTable = getInt(kPrimarySelectKey) == 0;
                const uint32_t path0 = getStr(kPathKey).addr;
                const uint32_t chosenPath =
                    ::ga2::load<uint32_t>(selfAddr + 0x554u) == static_cast<uint32_t>(modelIndex)
                        ? path0
                        : CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kFallbackPathKey), gptr<const char>(path0))
                              .addr;
                sceneObject =
                    C01647(self, modelIndex, unitKind, static_cast<uint64_t>(static_cast<int64_t>(classifier)),
                           ::ga2::gptr<const char>(chosenPath), ::ga2::gptr<const char>(sp + kModelBufferOff),
                           usePrimaryTable ? 1 : 0)
                        .addr;
                const uint32_t unit = sceneObject;
                const int32_t pathSelector = getInt(0x002fc8f0u);
#else
                constexpr uint32_t kModelKey = 0x002fdca8u;
                constexpr uint32_t kKindKey = 0x002fdcb0u;
                constexpr uint32_t kClassifierKey = 0x002fdcb8u;
                constexpr uint32_t kPrimarySelectKey = 0x002fdcc8u;
                constexpr uint32_t kPathKey = 0x002fdcd8u;
                constexpr uint32_t kFallbackPathKey = 0x002fdcf0u;
                constexpr uint32_t kNeedle = 0x002fdd08u;
                const int32_t modelIndex = getInt(kModelKey);
                store<int32_t>(sp + 0xfb0u, modelIndex);
                Game_IntMapSetValue_C01657(self, modelIndex, sp + kModelBufferOff);
                const int32_t unitKind = getInt(kKindKey);
                const bool specialOwner = unitKind == 2 && (::ga2::load<uint32_t>(selfAddr + 0x558u) == 1u);
                store<uint32_t>(sp + specialOff, specialOwner ? 1u : 0u);
                const int32_t classifier = getInt(kClassifierKey, 3);
                const bool usePrimaryTable = getInt(kPrimarySelectKey) == 0;
                const uint32_t path0 = getStr(kPathKey).addr;
                const uint32_t chosenPath =
                    ::ga2::load<uint32_t>(selfAddr + 0x554u) == static_cast<uint32_t>(modelIndex)
                        ? path0
                        : CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kFallbackPathKey), gptr<const char>(path0))
                              .addr;
                sceneObject =
                    C01647(self, modelIndex, unitKind, static_cast<uint64_t>(static_cast<int64_t>(classifier)),
                           ::ga2::gptr<const char>(chosenPath), ::ga2::gptr<const char>(sp + kModelBufferOff),
                           usePrimaryTable ? 1 : 0)
                        .addr;
                const uint32_t unit = sceneObject;
                const int32_t pathSelector = getInt(0x002fdd00u);
#endif

                const uint32_t modelBuffer = sp + kModelBufferOff;
                const bool selected = load<uint32_t>(selfAddr + 0x554u) == static_cast<uint32_t>(modelIndex);
                const bool enabled = selected || pathSelector != 0;
                store<uint32_t>(sp + 0x14e8u, 1u);
                if (Libc_strstr(gptr<const char>(modelBuffer), gptr<const char>(kNeedle)).addr != 0u)
                {
                    if (enabled)
                        store<uint32_t>(unit + 0x178u, 2u);
                    store<uint32_t>(sp + 0x14e8u, 0u);
                }
#if GA2_DISC_IS(EIGOU_2)
                if (getInt(0x2fdd10u))
                    store<uint32_t>(unit + 0x178u, load<uint32_t>(unit + 0x178u) | 0x10u);
                const int32_t option = getInt(0x2fdd20u);
                if (option == 1 || option == 2)
                    store<uint32_t>(unit + 0x178u, load<uint32_t>(unit + 0x178u) | (option == 1 ? 0x20u : 0x40u));
#endif
                constexpr uint32_t kStateKey = GA2_DISC_IS(MUGEN_1) ? 0x002fc900u : 0x002fdd30u;
                constexpr uint32_t kNameKey = GA2_DISC_IS(MUGEN_1) ? 0x002fc910u : 0x002fdd40u;
                store<uint32_t>(sp + 0x14ecu, unit + 0x170u);
                const uint32_t stateWord = Game_GetWordByState16C(::ga2::gptr<void>(unit));
                store<uint32_t>(sp + 0x14f0u, unit + 0x168u);
                const int32_t stateValue = getInt(kStateKey, stateWord == 0u ? 1 : 0);
                Game_SetWordByState16C(::ga2::gptr<void>(unit), stateValue == 0 ? 1u : 0u);
                ::ga2::store<uint32_t>(unit + 0x170u, static_cast<uint32_t>(unitKind));
                ::ga2::store<uint32_t>(unit + 0x164u, getStr(kNameKey).addr);
                ::ga2::store<uint32_t>(unit + 0x168u, static_cast<uint32_t>(modelIndex));
                const int32_t mapped = Game_MapIdToRangeStart(modelIndex);
                ::ga2::store<uint32_t>(unit + 0x16cu, static_cast<uint32_t>(mapped));
                const int32_t classified =
                    static_cast<int32_t>(Game_ClassifyCode(static_cast<uint64_t>(static_cast<int64_t>(mapped))));
                constexpr uint32_t kClassKey = GA2_DISC_IS(MUGEN_1) ? 0x002fc8a8u : 0x002fdcb8u;
                ::ga2::store<uint32_t>(unit + 0x174u, static_cast<uint32_t>(getInt(kClassKey, classified)));
                constexpr uint32_t kExtraKey = GA2_DISC_IS(MUGEN_1) ? 0x002fc918u : 0x002fdd48u;
                constexpr uint32_t kExtraOverrideKey = GA2_DISC_IS(MUGEN_1) ? 0x002fc920u : 0x002fdd50u;
                int32_t extra = getInt(kExtraKey);
                ::ga2::store<uint32_t>(unit + 0x680u, static_cast<uint32_t>(extra));
                if (specialOwner)
                {
                    extra = getInt(kExtraOverrideKey, extra);
                    ::ga2::store<uint32_t>(unit + 0x680u, static_cast<uint32_t>(extra));
                }

                constexpr uint32_t kCaps[] = {
#if GA2_DISC_IS(MUGEN_1)
                    0x002fc930u, 0x002fc940u, 0x002fc950u
#else
                    0x002fdd60u, 0x002fdd70u, 0x002fdd80u
#endif
                };
                constexpr uint32_t capOffsets[] = {0x200u, 0x20cu, 0x218u};
                constexpr uint32_t maxOffsets[] = {0x204u, 0x210u, 0x21cu};
                const bool skipFirstCap =
                    Libc_strstr(gptr<const char>(modelBuffer), gptr<const char>(kNeedle)).addr != 0u;
                for (uint32_t i = skipFirstCap ? 1u : 0u; i < 3u; ++i)
                {
                    const uint32_t maximum = unit + maxOffsets[i];
                    const int32_t configured = getInt(kCaps[i], load<int32_t>(maximum));
                    const int32_t current = load<int32_t>(unit + capOffsets[i]);
                    store<int32_t>(maximum, current < configured ? current : getInt(kCaps[i], load<int32_t>(maximum)));
                }
                constexpr uint32_t kFixedKeys[] = {
#if GA2_DISC_IS(MUGEN_1)
                    0x002fc960u, 0x002fc970u, 0x002fc980u
#else
                    0x002fdd90u, 0x002fdda0u, 0x002fddb0u
#endif
                };
                constexpr uint32_t fixedOffsets[] = {0x208u, 0x214u, 0x220u};
                for (uint32_t i = 0; i < 3u; ++i)
                    ::ga2::store<uint32_t>(unit + fixedOffsets[i], static_cast<uint32_t>(getInt(kFixedKeys[i])));

                constexpr uint32_t delta = GA2_DISC_IS(MUGEN_1) ? 0u : 0x1430u;
                const uint32_t modelSlot = sp + 0xd70u + 4u * static_cast<uint32_t>(modelIndex);
                const uint32_t category = load<uint32_t>(unit + 0x174u);
                if ((mapped == 0 || mapped == 1) && !category)
                    store<uint32_t>(modelSlot, 1u);
                store<int32_t>(modelSlot, getInt(0x2fc990u + delta, load<int32_t>(modelSlot)));
                store<int32_t>(unit + 0x238u, getInt(0x2fc9a0u + delta));
                store<int32_t>(unit + 0x17cu, getInt(0x2fc9b8u + delta, 1));
                store<int32_t>(unit + 0x23cu, getInt(0x2fc9c0u + delta, load<int32_t>(sp + 0x14e8u)));
                store<float>(unit + 0x3b8u, CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(0x2fc9d8u + delta),
                                                                            load<float>(unit + 0x3b8u)));
                const auto appendModel = [&](uint32_t off) {
                    const uint32_t v = selfAddr + off, end = load<uint32_t>(v + 8u);
                    if (end == load<uint32_t>(v + 12u))
                        C06326(gptr<void>(v), gptr<void>(end), gptr<const uint32_t>(sp + 0xfb0u));
                    else
                    {
                        if (end)
                            store<int32_t>(end, modelIndex);
                        store<uint32_t>(v + 8u, end + 4u);
                    }
                };
                const bool alternateCategory =
                    load<uint32_t>(load<uint32_t>(sp + 0x1510u) + 0x6a0u + 4u * category) != 0;
                if (enabled)
                    appendModel(alternateCategory ? 0xabcu : 0xaacu);
                else if (alternateCategory && getInt(0x2fc9e8u + delta))
                    appendModel(0xaecu);
                if (getInt(0x2fc9f8u + delta))
                    appendModel(alternateCategory ? 0xadcu : 0xaccu);
                const int32_t useRecord = getInt(0x2fca08u + delta, alternateCategory ? 0 : 1);
                store<int32_t>(unit + 0x228u, useRecord);
                const auto record = [&]() {
                    return gptr<void>(load<uint32_t>(getScene() + 0x1cu) + kSceneRecordBaseOff);
                };
                if (useRecord && Game_GetRecordFlag1(record(), modelIndex))
                {
                    store<uint32_t>(unit + 0x22cu, Game_C06797(record(), modelIndex));
                    store<uint32_t>(unit + 0x230u, ShortB3_C06798(record().addr, modelIndex));
                    store<uint32_t>(unit + 0x224u, ShortB3_C06799(record().addr, modelIndex));
                    if (Game_IsWord16COneOrConst(gptr<void>(unit)))
                    {
                        store<int32_t>(unit + 0xa78u, Game_GetSelectedByte_C06801(record(), modelIndex));
                        if (unitKind == 3)
                            Game_StoreGlobalWord_C01969(ShortB3_C06800(record().addr, modelIndex), 0u);
                        else
                            store<int32_t>(unit + 0xa70u, Game_GetSelectedByteNext_C06802(record(), modelIndex));
                    }
                }
                else
                {
                    store<int32_t>(unit + 0x22cu, getInt(0x2fca20u + delta));
                    store<int32_t>(unit + 0x230u, getInt(0x2fca38u + delta));
                    store<int32_t>(unit + 0x224u, getInt(0x2fca50u + delta));
                    if (useRecord)
                    {
                        Game_SetRecordFlag1(record(), modelIndex, 1);
                        Game_SetRecordFlag2(record(), modelIndex, load<int32_t>(unit + 0x22cu));
                        Game_SetRecordFlag4(record(), modelIndex, load<int32_t>(unit + 0x230u));
                        Game_SetRecordFlag8(record(), modelIndex, load<int32_t>(unit + 0x224u));
                    }
                    if (Game_IsWord16COneOrConst(gptr<void>(unit)))
                    {
                        store<int32_t>(unit + 0xa70u, getInt(0x2fca68u + delta));
                        store<int32_t>(unit + 0xa78u, getInt(0x2fca80u + delta));
                        if (useRecord)
                        {
                            Game_SetByteStride3Mapped(record(), modelIndex, load<uint8_t>(unit + 0xa78u));
                            if (unitKind == 3)
                            {
                                const auto table = record();
                                Game_SetSceneByteFlagForSlot(table, modelIndex, Game_GetSceneSaveLoadGlobalWord());
                            }
                            else
                                Game_StoreByteInTripleTable_C06795(record(), modelIndex, load<uint8_t>(unit + 0xa70u));
                        }
                    }
                }
                constexpr uint32_t kVectorKey = GA2_DISC_IS(MUGEN_1) ? 0x2fca98u : 0x2fdec8u;
                constexpr uint32_t kAngleKey = kVectorKey + 0x30u;
                const auto key = [](uint32_t p) { return gptr<const char>(p); };
                // The two passes each perform three independent lookups.
                for (uint32_t i = 0; i < 3u; ++i)
                    store<float>(unit + 0x190u + 4u * i,
                                 CIdxRead_GetFloatFromKey_C00267(reader, key(kVectorKey + 0x10u * i), 0.f));
                for (uint32_t i = 0; i < 3u; ++i)
                    store<float>(unit + 0x360u + 4u * i,
                                 CIdxRead_GetFloatFromKey_C00267(reader, key(kVectorKey + 0x10u * i), 0.f));
                store<uint32_t>(unit + 0x3bcu, 1u);
                const float input = CIdxRead_GetFloatFromKey_C00267(reader, key(kAngleKey), 0.f);
                const float twoPi = ::ga2::floatFromBits(0x40c90fdau);
                const float pi = ::ga2::floatFromBits(0x40490fdau);
                const float turns = ::ga2::fdivS(input * twoPi, ::ga2::floatFromBits(0x43b40000u));
                float angle = Libc_modff(::ga2::fdivS(turns, twoPi), gptr<float>(sp + 0xfb4u)) * twoPi;
                if (angle > pi)
                    angle -= twoPi;
                else if (angle <= -pi)
                    angle += twoPi;
                const float sine = Libc_sinf(angle);
                store<uint32_t>(unit + 0x1a4u, 0u);
                store<float>(unit + 0x1a0u, sine);
                const float cosine = Libc_cosf(angle);
                store<float>(unit + 0x1a8u, cosine);
                sceVu0RotMatrixY(gptr<float>(unit + 0x780u), gptr<float>(unit + 0x780u), angle);
                store<uint32_t>(unit + 0x330u, 1u);
                Game_AddFrameQuad_C02199(gptr<void>(unit));

#endif
                {
                    constexpr uint32_t kCountKey = e1 ? 0x30b048u : (GA2_DISC_IS(MUGEN_1) ? 0x2fcad8u : 0x2fdf08u);
                    constexpr uint32_t kIndexedFmt = kCountKey + 0x18u, kFallbackFmt = kCountKey + 0x38u;
                    constexpr uint32_t kSection = e1 ? 0x30a6c0u : (GA2_DISC_IS(MUGEN_1) ? 0x2fc248u : 0x2fd658u);
                    constexpr uint32_t kScaledFmt = kCountKey + 0x50u, kAlternate = kCountKey + 0x90u,
                                       kOptional = kCountKey + 0x110u;
                    constexpr uint32_t activePtrOff = e1 ? 0x155cu : 0x14f0u;
                    constexpr uint32_t selectedOff = e1 ? 0x5fcu : 0x554u;
                    const gptr<CIdxRead> sectionReader(subIdx);
                    const auto sectionStr = [&](uint32_t p) {
                        return CIdxRead_GetStrPtrFromKey(sectionReader, gptr<const char>(p), gptr<const char>(0u));
                    };
                    const auto open = [&](uint32_t p) {
                        (void)CIdxRead_OpenSection(sectionReader, gptr<const char>(p));
                    };
                    const auto &format = formatSection;
                    const uint32_t count = static_cast<uint32_t>(getInt(kCountKey));
                    const uint32_t index = load<uint32_t>(load<uint32_t>(sp + activePtrOff));
                    const uint32_t cgKey = count * 1000u + index * 6u;
                    open(sp + bufferOff);
                    const uint32_t selection = load<uint32_t>(sp + specialOff);
                    const uint32_t first = 10u * selection;
                    for (uint32_t n = 0; n < 10u; ++n)
                    {
                        format(kIndexedFmt, first + n);
                        const auto path = getStr(sp + bufferOff);
                        if (!path)
                            break;
                        Game_OpenCgListSetHalfRect_C02191(gptr<void>(unit), path, cgKey);
                    }
                    uint32_t activeFormat = kFallbackFmt;
                    for (uint32_t n = 0; n < 10u; ++n)
                    {
                        format(activeFormat, first + n);
                        auto path = getStr(sp + bufferOff);
                        if (!path && n == 0)
                        {
                            activeFormat = kIndexedFmt;
                            format(activeFormat, first);
                            path = getStr(sp + bufferOff);
                        }
                        if (!path)
                            break;
                        Game_AddOpenGObjToCgList_C02203(gptr<void>(unit), path, 0u);
                    }
                    open(kSection);
                    for (uint32_t n = 0u; n < 9u; ++n)
                    {
                        format(kScaledFmt, n);
                        const auto path = sectionStr(sp + bufferOff);
                        if (!path)
                            break;
                        Game_OpenCgListSetScaledRect_C02192(gptr<void>(unit), path, cgKey);
                    }

                    // These lookups use the section reader. C02204 and C02205 receive
                    // the lookup result even when it is null.
                    constexpr uint32_t keys[11] = {kScaledFmt + 0x18u, kScaledFmt + 0x28u, kScaledFmt + 0x28u,
                                                   kScaledFmt + 0x50u, kScaledFmt + 0x50u, kScaledFmt + 0x60u,
                                                   kScaledFmt + 0x70u, kScaledFmt + 0x80u, kScaledFmt + 0x90u,
                                                   kScaledFmt + 0xa0u, kScaledFmt + 0xb0u};
                    for (uint32_t n = 0u; n < 11u; ++n)
                    {
                        if (n != 6u && n != 7u)
                            open(n == 2u || n == 4u ? kAlternate : kSection);
                        const auto path = sectionStr(keys[n]);
                        const auto obj = gptr<void>(unit);
                        switch (n)
                        {
                        case 0:
                            if (path)
                                Game_OpenCgListSetPair_C02193(obj, path, cgKey);
                            break;
                        case 1:
                            if (path)
                                Game_OpenCgListSetHalfRect_C02194(obj, path, cgKey);
                            break;
                        case 2:
                            Game_AddOpenGObjToCgList_C02204(obj, path, 0u);
                            break;
                        case 3:
                            if (path)
                                C02195(obj, path, cgKey);
                            break;
                        case 4:
                            Game_AddOpenGObjToCgList_C02205(obj, path, 0u);
                            break;
                        case 5:
                        case 6:
                        case 7:
                            if (path)
                                C02196(obj, path, cgKey);
                            break;
                        case 8:
                            if (path)
                                Game_AddOpenGObjToCgList_C02208(obj, path, cgKey);
                            break;
                        case 9:
                            if (path)
                                C02197(obj, path, cgKey);
                            break;
                        case 10:
                            if (path)
                                C02198(obj, path, cgKey);
                            break;
                        }
                    }
                    if (load<uint32_t>(load<uint32_t>(sp + activePtrOff)) == load<uint32_t>(selfAddr + selectedOff))
                    {
                        open(kOptional);
                        const auto firstPath = CIdxRead_GetStrPtrFromIdx(sectionReader, 0, gptr<const char>(0u));
                        if (firstPath)
                            C01982(gptr<void>(unit), firstPath);
                        const auto selected = CIdxRead_GetStrPtrFromIdx(
                            sectionReader, static_cast<int32_t>(load<uint32_t>(selfAddr + selectedOff)),
                            gptr<const char>(0u));
                        if (selected)
                            C01981(gptr<void>(unit), selected);
                    }
                    ordinal = load<uint32_t>(sp + ordinalOff) + 1u;
                    store<uint32_t>(sp + ordinalOff, ordinal);
                    Game_UpdateSceneStatus_C01922(gptr<void>(unit), 0.f);
                }
                formatSection(e1 ? fmt : load<uint32_t>(groupTable + load<uint32_t>(sp + groupByteOff)), ordinal);
            }
            if constexpr (e1)
                ::ga2::store<uint32_t>(sp + groupOff, group + 1u);
        }
        if constexpr (!e1)
            store<uint32_t>(sp + groupOff, 5u);
        // Second pass: the same section formats, with an independent group and
        // ordinal. A missing section advances the group; every opened section
        // advances the ordinal, including sections with no selected object.
        constexpr uint32_t modelKey2 = e1 ? 0x0030ad50u : (GA2_DISC_IS(MUGEN_1) ? 0x002fc898u : 0x002fdca8u);
        constexpr uint32_t phaseKey = e1 ? 0x0030b168u : (GA2_DISC_IS(MUGEN_1) ? 0x002fcbf8u : 0x002fe028u);
        constexpr uint32_t targetKey = e1 ? 0x0030b178u : (GA2_DISC_IS(MUGEN_1) ? 0x002fcc08u : 0x002fe038u);
        constexpr uint32_t floatYKey = e1 ? 0x0030b188u : (GA2_DISC_IS(MUGEN_1) ? 0x002fcc18u : 0x002fe048u);
        constexpr uint32_t floatZKey = e1 ? 0x0030b198u : (GA2_DISC_IS(MUGEN_1) ? 0x002fcc28u : 0x002fe058u);
        constexpr uint32_t indexSlot = e1 ? 0x1020u : 0x0fb0u;
        constexpr uint32_t phaseSlot = e1 ? 0x1028u : 0x0fb8u;
        constexpr uint32_t fallbackTableSlot = e1 ? 0x1570u : 0x1514u;
        for (uint32_t group = 0u; group < (e1 ? 6u : 5u); ++group)
        {
            uint32_t ordinal = 1u;
            ::ga2::store<uint32_t>(sp + ordinalOff, ordinal);
            const uint32_t fmt = ::ga2::load<uint32_t>(groupTable + group * 4u);
            formatSection(fmt, ordinal);
            while (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(sp + bufferOff)) != 0)
            {
                const int32_t index = getInt(modelKey2);
                ::ga2::store<uint32_t>(sp + indexSlot, static_cast<uint32_t>(index));
#if GA2_DISC_IS(EIGOU_1)
                uint32_t object = Game_GetTableWord174(self, index);
#else
                uint32_t object = Game_GetTableWord178(self, index);
#endif
                if (object == 0u)
                {
                    const uint32_t table = ::ga2::load<uint32_t>(sp + fallbackTableSlot);
                    object = ::ga2::load<uint32_t>(table + 4u * static_cast<uint32_t>(index) + (e1 ? 0x300u : 0x2b0u));
                }
                if (object != 0u)
                {
                    const int32_t phase = getInt(phaseKey);
                    ::ga2::store<uint32_t>(sp + phaseSlot, static_cast<uint32_t>(phase));
                    if (phase == 1)
                    {
                        const float x =
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(targetKey), 0.f);
                        const float y =
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(floatYKey), 0.f);
                        const float z =
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(floatZKey), 0.f);
#if GA2_DISC_IS(EIGOU_1)
                        Game_ResetSceneObject_C02172(x, y, z, ::ga2::gptr<void>(object), 1u);
#else
                        Game_ResetSceneStateWithVector_C07300(::ga2::gptr<void>(object), 1u, x, y, z);
#endif
                    }
                    else if (phase != 0)
                    {
                        const int32_t targetIndex = getInt(targetKey);
#if GA2_DISC_IS(EIGOU_1)
                        const uint32_t target = Game_GetTableWord174(self, targetIndex);
                        if (target != 0u)
                            Game_SetSelectionLink_C02147(::ga2::gptr<void>(object), phase, static_cast<int64_t>(target),
                                                         1, 1);
#else
                        const uint32_t target = Game_GetTableWord178(self, targetIndex);
                        if (target != 0u)
                            Game_SetSelectionLink_C07299(::ga2::gptr<void>(object), phase,
                                                         static_cast<int64_t>(target));
#endif
                    }
                }
                ++ordinal;
                ::ga2::store<uint32_t>(sp + ordinalOff, ordinal);
                formatSection(e1 ? fmt : load<uint32_t>(groupTable + group * 4u), ordinal);
            }
        }
        (void)sceneObject;
    }
#endif

    uint32_t selectedUnit = 0u;
    {
        const gptr<CIdxRead> idx(mainIdx);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t group = selfAddr + 0x65cu + 44u * load<uint32_t>(selfAddr + 0x654u);
        if (load<uint32_t>(group + 0x24u))
        {
            constexpr uint32_t sections[] = {0x30b1a8u, 0x30b1b0u, 0x30b1c0u, 0x30b1d0u, 0x30b1e0u, 0x30b1f0u};
            for (uint32_t i = 0; i < 6u; ++i)
                Game_LoadRevivalEntry_C01682(self, gptr<void>(selfAddr + 0xa30u + i * 0x30u), idx,
                                             gptr<const char>(sections[i]));
        }
        if (load<uint32_t>(group + 0x28u))
            Game_LoadRevivalEntry_C01682(self, gptr<void>(selfAddr + 0xb50u), idx, gptr<const char>(0x30b200u));
        Game_BuildSlotIndexLists7D8(self);
        Game_BuildSlotIndexLists904(self);
        const int32_t index = load<int32_t>(selfAddr + 0x5fcu);
        if (index >= 0)
        {
            store<uint32_t>(sp + 0xd90u + 4u * static_cast<uint32_t>(index), load<uint32_t>(sp + 0x153cu));
            if (index > 0)
                selectedUnit = Game_GetTableWord174(self, index);
        }
#else
        constexpr uint32_t shift = GA2_DISC_IS(EIGOU_2) ? 0x1430u : 0u;
        const auto key = [](uint32_t address) { return gptr<const char>(address + shift); };
        const auto integer = [&](uint32_t address) { return CIdxRead_GetIntFromKey(idx, key(address), 0); };
        const auto number = [&](uint32_t address) { return CIdxRead_GetFloatFromKey_C00267(idx, key(address), 0.f); };
        if (CIdxRead_OpenSection(idx, key(0x2fcc38u)))
        {
            store<float>(selfAddr + 0xa6cu, CIdxRead_GetFloatFromKey_C00267(idx, key(0x2fcc40u), 10.f));
            store<int32_t>(selfAddr + 0xa80u, integer(0x2fc918u));
        }
        store<uint32_t>(sp + 0x14f4u, 0u);
        for (uint32_t group = 0; group < 3u; ++group)
        {
            store<uint32_t>(sp + 0x150cu, group + 1u);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                (void)Libc_sprintf_C05663(gptr<char>(sp + 0xfc0u), key(0x2fcc50u), group, i, 0u, 0u, 0u, 0u, 0.f, 0.f,
                                          0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
                if (!CIdxRead_OpenSection(idx, gptr<const char>(sp + 0xfc0u)))
                    break;
                const uint32_t row = selfAddr + 0x908u + group * 120u + i * 40u;
                for (uint32_t axis = 0; axis < 3u; ++axis)
                    store<float>(row + 4u * axis, number(0x2fca98u + axis * 16u));
                constexpr float tau = 0x1.921fb4p+2f, pi = 0x1.921fb4p+1f;
                const float radians = ::ga2::fdivS(number(0x2fcac8u) * tau, 360.f);
                float angle = Libc_modff(::ga2::fdivS(radians, tau), gptr<float>(sp + 0xfb4u)) * tau;
                if (angle > pi)
                    angle -= tau;
                else if (angle <= -pi)
                    angle += tau;
                store<float>(row + 12u, angle);
                const auto mode = integer(0x2fcbf8u);
                store<int32_t>(row + 16u, mode);
                if (mode == 1)
                {
                    for (uint32_t axis = 0; axis < 3u; ++axis)
                        store<float>(row + 24u + axis * 4u, number(0x2fcc08u + axis * 16u));
                }
                else if (mode)
                {
                    store<uint32_t>(row + 20u, Game_GetTableWord178(self, integer(0x2fcc08u)));
                }
                const auto raiseCount = [](uint32_t dest, uint32_t value) {
                    auto old = load<int32_t>(dest);
                    store<int32_t>(dest, old < static_cast<int32_t>(value) ? static_cast<int32_t>(value) : old);
                };
                raiseCount(selfAddr + 0x8f8u + group * 4u, i + 1u);
                raiseCount(selfAddr + 0x8f4u, group + 1u);
            }
            store<uint32_t>(sp + 0x14f4u, group + 1u);
        }
        if (load<int32_t>(selfAddr + 0x8f4u) > 0)
        {
            const uint32_t random = Rng_NextGlobal();
            const uint32_t count = load<uint32_t>(selfAddr + 0x8f4u);
            if (!count)
            {
                constexpr uint32_t pc = GA2_DISC_IS(EIGOU_2) ? 0x16a810u : 0x169d28u;
                trap::breakAt(pc, pc - 4u);
            }
            store<uint32_t>(selfAddr + 0xa74u, random % count);
        }
        Game_BuildSlotIndexLists714(self);
        Game_BuildSlotIndexLists804(self);
        const int32_t index = load<int32_t>(selfAddr + 0x554u);
        if (index >= 0)
        {
            store<uint32_t>(sp + 0xd70u + 4u * static_cast<uint32_t>(index), load<uint32_t>(sp + 0x14d0u));
            if (index > 0)
                selectedUnit = Game_GetTableWord178(self, index);
        }
#endif
    }

    {
        constexpr bool m1 = GA2_DISC_IS(MUGEN_1);
        constexpr uint32_t keys = e1 ? 0x30b210u : (m1 ? 0x2fcc68u : 0x2fe098u);
        constexpr uint32_t listSlot = e1 ? 0x2f7070u : (m1 ? 0x2e8fbcu : 0x2ea06cu);
        constexpr uint32_t worldSlot = e1 ? 0x2e0bc0u : (m1 ? 0x2d2b40u : 0x2d3bc0u);
        const gptr<CIdxRead> idx(subIdx);
        const auto open = [&](uint32_t off) { return CIdxRead_OpenSection(idx, gptr<const char>(keys + off)); };
        const auto path = [&](uint32_t off) {
            return CIdxRead_GetStrPtrFromKey(idx, gptr<const char>(keys + off), gptr<const char>(0u));
        };
        const auto number = [&](uint32_t off, float initial) {
            return CIdxRead_GetFloatFromKey_C00267(idx, gptr<const char>(keys + off), initial);
        };
        const auto attach = [&](uint32_t offset, gptr<void> task) {
            store<uint32_t>(selfAddr + offset, task.addr);
            (void)Common_MoveHandleNodeToList_C00092(gptr<void>(load<uint32_t>(listSlot)),
                                                     load<uint32_t>(task.addr + 0x30u));
        };
        const auto object = [&](uint32_t off) { return gptr<void>(load<uint32_t>(selfAddr + off)); };
        (void)open(0);
        constexpr uint32_t phase = e1 ? 0x5dcu : 0x53cu;
        attach(phase, Game_NewTask8C_C02312());
        for (auto key : {0x18u, 0x28u})
        {
            auto p = path(key);
            C02313(object(phase), p);
        }
        (void)open(0x38u);
        const uint32_t base = selectedUnit + (e1 ? 0xd40u : 0xc40u);
        if (selectedUnit)
            store<float>(base + 8u, number(0x50u, 0x1.e66666p-1f));
        const uint32_t camera = load<uint32_t>(load<uint32_t>(load<uint32_t>(worldSlot) + 12u) + 4u);
        store<float>(camera + 0x15cu, number(0x68u, 0.25f));
        if (selectedUnit)
        {
            (void)open(0x88u);
            constexpr float unit = 0x1.1df468p-6f;
            store<float>(base + 0x18u, number(0x98u, 3.f) * unit);
            store<float>(base + 0x1cu, number(0xb0u, 6.f) * unit);
            store<float>(base + 0x20u, number(0xc0u, 1.f) * unit);
            store<float>(base + 0x30u, number(0xd8u, 180.f) * unit);
            store<float>(base, number(0xf0u, 1.f));
            store<float>(base + 4u, number(0x108u, 45.f));
        }
        constexpr uint32_t resource = e1 ? 0x6ecu : 0x628u;
        (void)open(0x128u);
        if (const auto p = path(0x128u); p.addr)
        {
            attach(resource, C02766());
            C02767(object(resource), p);
        }
        const auto list = [&](uint32_t off, uint32_t dest, int32_t count) {
            if (!open(off))
                return;
            for (int32_t i = 0; i < count; ++i)
            {
                const auto p = CIdxRead_GetStrPtrFromIdx(idx, i, gptr<const char>(0u));
                store<uint32_t>(dest + 4u * static_cast<uint32_t>(i), p.addr);
                if (!p.addr)
                    break;
            }
        };
        const uint32_t paths = selfAddr + (e1 ? 0xed0u : 0xce4u);
        list(0x138u, paths, 12);
        list(0x150u, paths + 0x30u, 2);
        list(0x160u, paths + 0x38u, 2);
        list(0x170u, paths + 0x40u, 2);
        (void)open(0x188u);
        const auto sprite = path(0x188u), spriteSection = path(0x198u);
        if (sprite.addr && spriteSection.addr)
        {
            attach(resource + 4u, Game_CreateSpriteTask8C_C02775());
            C02776(object(resource + 4u), sprite, spriteSection);
        }
        constexpr uint32_t modelSection = e1 ? 0x30a6c8u : (m1 ? 0x2fc250u : 0x2fd660u);
        (void)CIdxRead_OpenSection(idx, gptr<const char>(modelSection));
        const gptr<const char> models[] = {path(0x1a0u), path(0x1b0u), path(0x1d0u), path(0x1f0u)};
        if (models[0].addr)
        {
            attach(resource - 12u, Game_NewTask8C_C02646());
            for (auto p : models)
                if (p.addr)
                    Game_ApplySysModelColorToResourceCache_C02647(object(resource - 12u), p, gptr<const char>(0u));
            const auto model = path(0x208u);
            const gptr<CIdxRead> map(mainIdx);
            (void)CIdxRead_OpenSection(map, gptr<const char>(e1 ? 0x30a3b0u : (m1 ? 0x2fbf68u : 0x2fd378u)));
            const auto texture = CIdxRead_GetStrPtrFromKey(map, gptr<const char>(keys + 0x220u), gptr<const char>(0u));
            if (model.addr)
                Game_ApplySysModelColorToResourceCache_C02647(object(resource - 12u), model, texture);
        }
        if (selectedUnit)
        {
            (void)CIdxRead_OpenSection(idx, gptr<const char>(modelSection + 0x10u));
            constexpr uint32_t names[] = {0x240u, 0x258u, 0x270u, 0x288u, 0x2a0u,
                                          0x2b8u, 0x2d0u, 0x2f0u, 0x310u, 0x330u};
            gptr<const char> files[10]{};
            for (unsigned i = 0; i < 10u; ++i)
            {
                files[i] = path(names[i]);
                if (i >= 7u)
                    store<uint32_t>(sp + (e1 ? 0x1560u : 0x14f8u) + 4u * (i - 7u), files[i].addr);
            }
            if (files[0].addr)
            {
                attach(resource - 8u, C02685(idx));
                for (unsigned i = 0; i < 10u; ++i)
                {
                    if (i < 6u && !files[i].addr)
                        continue;
                    if (i == 6u && !files[i].addr)
                        break;
                    Game_ApplySysModelColorToResourceCache_C02686(object(resource - 8u), files[i]);
                }
            }
        }
    }

    {
        using ::ga2::types::CIdxRead;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t menuSection = 0x002fc270u, menuKey = 0x002fcfb8u;
        constexpr uint32_t treeSection = 0x002fcfd0u, taskListSlot = 0x002e8fbcu;
        constexpr uint32_t treeFramework = 0x002f01e4u, sceneFramework = 0x002f01e8u;
        constexpr uint32_t treeWords = 0x0016f730u, menuWords = 0x0016d948u, sceneWords = 0x0016da90u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t menuSection = 0x0030a6e8u, menuKey = 0x0030b560u;
        constexpr uint32_t treeSection = 0x0030b578u, taskListSlot = 0x002f7070u;
        constexpr uint32_t treeFramework = 0x002fe2e4u, sceneFramework = 0x002fe2e8u;
        constexpr uint32_t treeWords = 0x001733f8u, menuWords = 0x00170758u, sceneWords = 0x001708a0u;
#else
        constexpr uint32_t menuSection = 0x002fd680u, menuKey = 0x002fe3e8u;
        constexpr uint32_t treeSection = 0x002fe400u, taskListSlot = 0x002ea06cu;
        constexpr uint32_t treeFramework = 0x002f12a4u, sceneFramework = 0x002f12a8u;
        constexpr uint32_t treeWords = 0x00170250u, menuWords = 0x0016e468u, sceneWords = 0x0016e5b0u;
#endif
        constexpr uint32_t managerOffset = e1 ? 0x500u : 0x460u;
        constexpr uint32_t countOffset = e1 ? 0x308u : 0x2b8u;
        constexpr uint32_t sceneFlagOffset = e1 ? 0xaeb0u : GA2_DISC_IS(MUGEN_1) ? 0x9d9cu : 0x9da0u;
        const auto reader = gptr<CIdxRead>(subIdx);
        const auto ptr = [](uint32_t a) { return gptr<void>(a); };
        const auto moveTask = [self](uint32_t task) {
            (void)Common_MoveHandleNodeToList_C00092(self, load<uint32_t>(task + 0x30u));
        };
        const auto ensureFramework = [&](uint32_t slot) {
            uint32_t framework = load<uint32_t>(slot);
            if (framework == 0u)
            {
                framework = C00059(0xc8u).addr;
                CFramework_Init_C00296(ptr(framework));
                store<uint32_t>(slot, framework);
            }
            return Common_ElementAddr50(ptr(framework), 0).addr;
        };

        (void)CIdxRead_OpenSection(reader, gptr<const char>(menuSection));
        const auto path = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(menuKey), gptr<const char>(0u));
        if (path.addr != 0u)
        {
            const uint32_t task = Game_CreatePlainTask_C02737().addr;
            const uint32_t taskSlot = selfAddr + (e1 ? 0x6e8u : 0x624u);
            store<uint32_t>(taskSlot, task);
            (void)Common_MoveHandleNodeToList_C00092(ptr(load<uint32_t>(taskListSlot)), load<uint32_t>(task + 0x30u));
            C02738(ptr(load<uint32_t>(taskSlot)), path);
        }

        // The signed count is checked for negativity before the do/while scan.
        // Both paths set $fp to the variants array and $s5 to the overrides array.
        const uint32_t ids = sp + (e1 ? 0x1030u : 0x10c0u);
        const uint32_t variants = sp + (e1 ? 0x1350u : 0x1340u);
        const uint32_t overrides = sp + (e1 ? 0x11c0u : 0x1200u);
        uint32_t n = 0u;
        int32_t count = load<int32_t>(selfAddr + countOffset);
        if (count >= 0)
        {
            for (int32_t id = 0;; ++id)
            {
                const int32_t idx = Game_LookupWordTable1To7(id);
#if GA2_DISC_IS(EIGOU_1)
                const uint32_t word = Game_GetTableWord174(self, idx);
#else
                const uint32_t word = Game_GetTableWord178(self, idx);
#endif
                if (word != 0u && load<uint32_t>(sp + (e1 ? 0xd90u : 0xd70u) + static_cast<uint32_t>(idx) * 4u) != 0u)
                {
                    store<int32_t>(overrides + n * 4u, idx);
                    store<int32_t>(ids + n * 4u, idx);
                    store<uint32_t>(variants + n * 4u, 0u);
                    if (load<uint32_t>(word + 0x16cu) == 1u)
                        store<uint32_t>(overrides + n * 4u, load<uint32_t>(word + 0x170u));
                    if (load<uint32_t>(word + 0x170u) == 2u)
                        store<uint32_t>(variants + n * 4u,
                                        load<uint32_t>(selfAddr + (e1 ? 0x600u : 0x558u)) == 0u ? 1u : 0u);
                    const int32_t chosen = load<int32_t>(sp + (e1 ? 0x1540u : 0x14d4u));
                    ++n;
                    if (chosen >= 0)
                    {
                        store<int32_t>(overrides + (n - 1u) * 4u, chosen);
                        store<uint32_t>(variants + (n - 1u) * 4u, 0u);
                    }
                }
                count = load<int32_t>(selfAddr + countOffset);
                if (count < id + 1)
                    break;
            }
        }
        if (n == 0u)
        {
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t fallback = Game_GetTableWord174(self, 1);
#else
            const uint32_t fallback = Game_GetTableWord178(self, 1);
#endif
            if (fallback != 0u)
            {
                n = 1u;
                store<uint32_t>(overrides, 1u);
                store<uint32_t>(ids, 1u);
                store<uint32_t>(variants, 0u);
            }
        }
        (void)CIdxRead_OpenSection(reader, gptr<const char>(treeSection));
        const auto treePath = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(treeSection), gptr<const char>(0u));
        const uint32_t groupElement = ensureFramework(treeFramework);
        const uint32_t group = C00059(0x46cu).addr;
        C01479(ptr(group), 0x8bu);
        const uint32_t groupSlot = selfAddr + (e1 ? 0x5e0u : 0x540u);
        store<uint32_t>(groupSlot, group);
        Game_LoadGroupReferences_C01472(ptr(group), ptr(load<uint32_t>(selfAddr + managerOffset)), groupElement,
                                        gptr<const int32_t>(ids), gptr<const int32_t>(variants),
                                        static_cast<int32_t>(n), treePath, gptr<const int32_t>(overrides));
        Game_SetWordPair_C01501(ptr(load<uint32_t>(groupSlot)), treeWords, 0u);
        moveTask(load<uint32_t>(groupSlot));
        Game_SetFlagBit1(ptr(load<uint32_t>(groupSlot)), 0);

        const uint32_t treeElement = ensureFramework(treeFramework);
        const uint32_t tree = C00059(0x16b8u).addr;
        (void)Game_ConstructTreeChild_C03195(ptr(tree));
        store<uint32_t>(selfAddr + 0x160u, tree);
        C03187(ptr(tree), load<uint32_t>(selfAddr + managerOffset), treeElement);
        if (load<int32_t>(selfAddr + countOffset) >= 0)
        {
            for (uint32_t i = 0u;; ++i)
            {
                const int32_t idx = Game_LookupWordTable1To7(static_cast<int32_t>(i));
#if GA2_DISC_IS(EIGOU_1)
                const uint32_t word = Game_GetTableWord174(self, idx);
#else
                const uint32_t word = Game_GetTableWord178(self, idx);
#endif
                uint32_t source = word;
                if (source == 0u)
                {
                    const uint32_t list = load<uint32_t>(sp + (e1 ? 0x1570u : 0x1514u));
                    source = load<uint32_t>(list + static_cast<uint32_t>(idx) * 4u + (e1 ? 0x300u : 0x2b0u));
                }
                if (source != 0u && Game_GetListEntryCount(ptr(source + (e1 ? 0x998u : 0x890u))) > 0)
                {
                    const uint32_t index = e1 ? 0u : load<uint32_t>(source + 0x174u);
                    C03189(ptr(load<uint32_t>(selfAddr + 0x160u)), ptr(source), static_cast<int32_t>(index));
                }
                if (load<int32_t>(selfAddr + countOffset) < static_cast<int32_t>(i + 1u))
                    break;
            }
        }
        moveTask(load<uint32_t>(selfAddr + 0x160u));
        const uint32_t sceneElement = ensureFramework(treeFramework);
        uint32_t scene = load<uint32_t>(sceneFramework);
        if (scene == 0u)
        {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(ptr(scene));
            store<uint32_t>(sceneFramework, scene);
        }
        const uint32_t sceneData = load<uint32_t>(scene + 0x1cu);
        uint32_t menuMode = load<uint32_t>(sceneData + sceneFlagOffset) != 0u ? 2u : 1u;
#if GA2_DISC_IS(EIGOU_2)
        if (menuMode == 1u)
        {
            const uint32_t selectedMode = load<uint32_t>(sp + 0x14c0u);
            if (selectedMode == 3u)
            {
                // The second check uses the scene already held in $s0.
                if (scene == 0u)
                {
                    scene = C00059(0x20u).addr;
                    Game_InitGalaxyScene_C00986(ptr(scene));
                    store<uint32_t>(sceneFramework, scene);
                }
                menuMode = load<uint32_t>(load<uint32_t>(scene + 0x1cu) + 8u) != 0u ? 4u : selectedMode;
            }
        }
#endif
        const uint32_t menu = C00059(0x80u).addr;
        Game_ConstructSystemMenu_C01513(ptr(menu), menuMode, 0x9au, load<uint32_t>(selfAddr + managerOffset),
                                        sceneElement);
        store<uint32_t>(selfAddr + (e1 ? 0x5e8u : 0x548u), menu);
        Game_SetWords78And7C(ptr(load<uint32_t>(selfAddr + (e1 ? 0x5e8u : 0x548u))), menuWords, 0u);
        moveTask(load<uint32_t>(selfAddr + (e1 ? 0x5e8u : 0x548u)));

        const uint32_t partsElement = ensureFramework(treeFramework);
        const uint32_t parts = C00059(e1 ? 0x278u : 0x208u).addr;
        Game_ConstructSceneParts_C01533(ptr(parts), 0x9bu, load<uint32_t>(selfAddr + managerOffset), partsElement);
        store<uint32_t>(selfAddr + (e1 ? 0x5ecu : 0x54cu), parts);
        Game_SetWordPair1FC(ptr(parts), sceneWords, 0u);
        C01527(ptr(load<uint32_t>(selfAddr + (e1 ? 0x5ecu : 0x54cu))), 1u);
        moveTask(load<uint32_t>(selfAddr + (e1 ? 0x5ecu : 0x54cu)));
    }


    {
        constexpr bool m1 = GA2_DISC_IS(MUGEN_1);
        const auto reader = gptr<::ga2::types::CIdxRead>(subIdx);
        const auto mainReader = gptr<::ga2::types::CIdxRead>(mainIdx);
        const auto key = [](uint32_t p) { return gptr<const char>(p); };
        const auto section = [&](gptr<::ga2::types::CIdxRead> r, uint32_t p) {
            return CIdxRead_OpenSection(r, key(p));
        };
        const auto indexed = [&](gptr<::ga2::types::CIdxRead> r, int32_t i) {
            return CIdxRead_GetStrPtrFromIdx(r, i, gptr<const char>(0u));
        };

        // The two final ordinary IDX loaders. The scene path and map object fields
        // differ on Eigou-1; all loaded pointer lists retain their original stack
        // scratch locations and are passed in guest memory.
        const uint32_t cameraSection = e1 ? 0x0030b588u : m1 ? 0x002fcfe0u : 0x002fe410u;
        const uint32_t cameraKey = e1 ? 0x0030a388u : m1 ? 0x002fbf40u : 0x002fd350u;
        if (section(reader, cameraSection))
        {
            auto path = CIdxRead_GetStrPtrFromKey(reader, key(cameraKey), gptr<const char>(0u));
            if (e1)
            {
                const uint32_t sceneSlot = 0x002fe2e8u;
                uint32_t scene = load<uint32_t>(sceneSlot);
                if (!scene)
                {
                    scene = C00059(0x20u).addr;
                    Game_InitGalaxyScene_C00986(gptr<void>(scene));
                    store<uint32_t>(sceneSlot, scene);
                }
                if (load<uint32_t>(load<uint32_t>(scene + 0x1cu) + 0xaeb0u) == 3u)
                    path = CIdxRead_GetStrPtrFromKey(reader, key(0x0030b590u), path);
            }
            if (path)
            {
                const uint32_t scene = load<uint32_t>(selfAddr + (e1 ? 0xeccu : 0xce0u));
                C01883(gptr<void>(scene), path);
            }
        }

        const uint32_t mapSection = e1 ? 0x0030b5a0u : m1 ? 0x002fcfe8u : 0x002fe418u;
        const uint32_t mapObjectOffset = e1 ? 0xc6cu : 0xb00u;
        const uint32_t mapScratch = sp + (e1 ? 0x14e0u : 0x1480u);
        if (section(reader, mapSection))
        {
            const auto first = indexed(reader, 0);
            C02533(gptr<void>(load<uint32_t>(selfAddr + mapObjectOffset)), first);
            uint32_t count = 0u;
            while (true)
            {
                const auto path = indexed(reader, static_cast<int32_t>(count + 1u));
                if (!path)
                    break;
                store<uint32_t>(mapScratch + 4u * count, path.addr);
                ++count;
            }
            if (count)
                C02535(gptr<void>(load<uint32_t>(selfAddr + mapObjectOffset)), gptr<uint32_t>(mapScratch),
                       static_cast<int64_t>(count));
        }

#if GA2_DISC_IS(EIGOU_1)
        {
            const auto child = Game_LoadIdxForSection_C01739(self, mainReader, key(0x0030b5b8u));
            if (child)
            {
                const auto r = gptr<::ga2::types::CIdxRead>(child.addr);
                if (section(r, 0x0030b5c0u))
                {
                    for (int32_t i = 0; i <= CIdxRead_GetMaxId(r); ++i)
                        C01706(self, indexed(r, i));
                }
                if (section(r, 0x0030b5d0u))
                {
                    for (int32_t i = 0; i <= CIdxRead_GetMaxId(r); i += 2)
                    {
                        const auto axo = indexed(r, i);
                        const auto motion = indexed(r, i + 1);
                        C01663(self, axo.addr, motion.addr);
                    }
                }
            }
        }
#else
        {
            const uint32_t attrSection = m1 ? 0x002fd000u : 0x002fe430u;
            const uint32_t pairSection = m1 ? 0x002fd010u : 0x002fe440u;
            if (section(reader, attrSection))
            {
                for (int32_t i = 0;; ++i)
                {
                    const auto path = indexed(reader, i);
                    if (!path)
                        break;
                    C01706(self, path);
                }
            }
            if (section(reader, pairSection))
            {
                for (int32_t i = 0;; i += 2)
                {
                    const auto axo = indexed(reader, i);
                    if (!axo)
                        break;
                    const auto motion = indexed(reader, i + 1);
                    C01663(self, axo.addr, motion.addr);
                }
            }
        }
#endif

        // Main effect A settings. The three signed divisions below correspond to
        // DIV/MFLO or DIV/MFHI. The nonzero cases preserve signed quotient/remainder.
        const uint32_t effectSection = e1 ? 0x0030b5e0u : m1 ? 0x002fd020u : 0x002fe450u;
        const uint32_t aPathScratch = sp + (e1 ? 0x14f0u : 0x1490u);
        const uint32_t aDivKey = e1 ? 0x0030b5f0u : m1 ? 0x002fd030u : 0x002fe460u;
        const uint32_t aCountKey = e1 ? 0x0030b600u : m1 ? 0x002fd040u : 0x002fe470u;
        const uint32_t gridOffset = e1 ? 0x5c0u : 0x520u;
        const uint32_t aCountStack = sp + (e1 ? 0x156cu : 0x1504u);
        const uint32_t xStack = sp + (e1 ? 0x1500u : 0x14a0u);
        const uint32_t yStack = sp + (e1 ? 0x1504u : 0x14a4u);
        const uint32_t zStack = sp + (e1 ? 0x1508u : 0x14a8u);
        uint32_t pathCount = 0u;
        int32_t cells = 0;
        int32_t divisions = 0;
        int32_t requested = 0;
        if (section(mainReader, effectSection))
        {
            cells = load<int32_t>(load<uint32_t>(selfAddr + gridOffset) + 0x24u);
            for (; pathCount < 3u; ++pathCount)
            {
                const auto path = indexed(mainReader, static_cast<int32_t>(pathCount));
                store<uint32_t>(aPathScratch + pathCount * 4u, path.addr);
                if (!path)
                    break;
            }
            divisions = CIdxRead_GetIntFromKey(mainReader, key(aDivKey), 0);
            requested = CIdxRead_GetIntFromKey(mainReader, key(aCountKey), 0);
        }

        const auto trapBreak = [&](uint32_t branchPc, int32_t dividend) {
            if (auto *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
                ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
                const uint32_t savedPc = ctx->pc;
                ctx->branch_pc = branchPc;
                ctx->pc = branchPc + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = savedPc;
            }
        };
        const auto signedRemainder = [&](int32_t n, int32_t d, uint32_t pc) {
            if (d == 0)
            {
                trapBreak(pc, n);
                return n;
            }
            if (d == -1)
                return 0;
            return n % d;
        };
        const auto signedQuotient = [&](int32_t n, int32_t d, uint32_t pc) {
            if (d == 0)
            {
                trapBreak(pc, n);
                return n;
            }
            if (n == INT32_MIN && d == -1)
                return INT32_MIN;
            return n / d;
        };

        // The first integer is the total; the second is the number of groups.
        // The signed quotient is the number of placements per group.
        if (pathCount > 0u && divisions > 0 && requested > 0)
        {
            const int32_t quotient = signedQuotient(divisions, requested, e1 ? 0x16d7b4u : m1 ? 0x16aad4u : 0x16b5f4u);
            const float halfW = ::ga2::fdivS(load<float>(selfAddr + (e1 ? 0x5b0u : 0x510u)), 1000.0f);
            const float halfH = ::ga2::fdivS(load<float>(selfAddr + (e1 ? 0x5b8u : 0x518u)), 1000.0f);
            store<int32_t>(aCountStack, quotient);
            uint32_t cellCursor = 0u;
            const auto randomFloat = []() { return static_cast<float>(static_cast<int32_t>(Common_RandomNext31())); };
            const float randomMax = ::ga2::floatFromBits(0x4effffffu);
            for (int32_t group = 0; group < requested; ++group)
            {
                const float offset = ::ga2::fdivS(randomFloat() * 4000.0f, randomMax) - 2000.0f;
                const int32_t perGroup = load<int32_t>(aCountStack);
                for (int32_t n = 0; n < perGroup; ++n)
                {
                    const float density = ::ga2::fdivS(randomFloat(), randomMax) * 1.5f + 1.5f;
                    const float radius = density * 0.5f;
                    for (uint32_t attempt = 0u;; ++attempt)
                    {
                        const int32_t cell = signedRemainder(static_cast<int32_t>(cellCursor), cells,
                                                             e1   ? 0x16d8a8u
                                                             : m1 ? 0x16abc8u
                                                                  : 0x16b6e8u);
                        const uint32_t base = load<uint32_t>(load<uint32_t>(selfAddr + gridOffset) + 0x20u) +
                                              static_cast<uint32_t>(cell) * 0x20u;
                        const float randomX = randomFloat();
                        store<float>(xStack, load<float>(base) + ::ga2::fdivS(randomX * 15.0f, randomMax) - 7.5f);
                        const float randomZ = randomFloat();
                        const float px = load<float>(xStack);
                        const float py = load<float>(base + 4u) + ::ga2::fdivS(randomZ * 15.0f, randomMax) - 7.5f;
                        store<float>(zStack, py);
                        bool rejected = px - radius < -halfW * 0.5f || halfW * 0.5f < px + radius ||
                                        py - radius < -halfH * 0.5f || halfH * 0.5f < py + radius;
                        const auto hit = [&](float x, float y) {
                            return Game_HitTestGridCell(gptr<void>(load<uint32_t>(selfAddr + gridOffset)), x, y) != 0u;
                        };
                        if (!rejected)
                            rejected = hit(px - radius, py - radius);
                        if (!rejected)
                            rejected = hit(load<float>(xStack) + radius, load<float>(zStack) - radius);
                        if (!rejected)
                            rejected = hit(load<float>(xStack) - radius, load<float>(zStack) + radius);
                        if (!rejected)
                            rejected = hit(load<float>(xStack) + radius, load<float>(zStack) + radius);
                        ++cellCursor;
                        if (!rejected)
                            break;
                        if (attempt + 1u >= 0x1feu)
                        {
                            // The retry branch increments the cursor in its delay slot;
                            // the placement fallthrough increments it once more.
                            ++cellCursor;
                            break;
                        }
                    }
                    store<float>(xStack, load<float>(xStack) * 1000.0f);
                    const float randomY = randomFloat();
                    store<float>(zStack, load<float>(zStack) * 1000.0f);
                    store<float>(yStack, (::ga2::fdivS(randomY * 20000.0f, randomMax) - 10000.0f) + offset);
                    const auto effect = Game_NewEffectObjectA_C02299();
                    Common_MoveHandleNodeToList_C00092(self, load<uint32_t>(effect.addr + 0x30u));
                    const int32_t pathIndex =
                        signedRemainder(static_cast<int32_t>(Common_RandomNext31()), static_cast<int32_t>(pathCount),
                                        e1   ? 0x16da74u
                                        : m1 ? 0x16ad94u
                                             : 0x16b8b4u);
                    C02297(effect,
                           gptr<const char>(load<uint32_t>(aPathScratch + static_cast<uint32_t>(pathIndex) * 4u)),
                           load<float>(xStack), load<float>(yStack), load<float>(zStack), density + density);
                }
            }
        }

        // Effect B: up to three paths, creating the configured number of objects
        // and selecting each path with the exact signed remainder of the RNG word.
        const uint32_t bSection = e1 ? 0x0030b618u : m1 ? 0x002fd058u : 0x002fe488u;
        const uint32_t bPathScratch = sp + (e1 ? 0x1510u : 0x14b0u);
        const uint32_t bCountKey = e1 ? 0x0030b620u : m1 ? 0x002fd060u : 0x002fe490u;
        uint32_t bPathCount = 0;
        int32_t bCount = 0;
        if (section(mainReader, bSection))
        {
            for (; bPathCount < 3u; ++bPathCount)
            {
                const auto path = indexed(mainReader, static_cast<int32_t>(bPathCount));
                store<uint32_t>(bPathScratch + bPathCount * 4u, path.addr);
                if (!path)
                    break;
            }
            bCount = CIdxRead_GetIntFromKey(mainReader, key(bCountKey), 0);
        }
        for (int32_t i = 0; i < bCount && bPathCount != 0u; ++i)
        {
            const auto effect = Game_NewEffectObjectB_C02305();
            Common_MoveHandleNodeToList_C00092(self, load<uint32_t>(effect.addr + 0x30u));
            const int32_t pathIndex =
                signedRemainder(static_cast<int32_t>(Common_RandomNext31()), static_cast<int32_t>(bPathCount),
                                e1   ? 0x16db5cu
                                : m1 ? 0x16ae7cu
                                     : 0x16b99cu);
            C02303(effect, gptr<const char>(load<uint32_t>(bPathScratch + static_cast<uint32_t>(pathIndex) * 4u)));
        }

        // Final display/vibration settings are loaded only when their section exists.
        const uint32_t displaySection = e1 ? 0x0030b628u : m1 ? 0x002fd068u : 0x002fe498u;
        if (section(reader, displaySection))
        {
            const uint32_t byteKeys[3] = {e1   ? 0x0030b638u
                                          : m1 ? 0x002fd078u
                                               : 0x002fe4a8u,
                                          e1   ? 0x0030b640u
                                          : m1 ? 0x002fd080u
                                               : 0x002fe4b0u,
                                          e1   ? 0x0030b648u
                                          : m1 ? 0x002fd088u
                                               : 0x002fe4b8u};
            const uint32_t floatKeys[3] = {e1   ? 0x0030b650u
                                           : m1 ? 0x002fd090u
                                                : 0x002fe4c0u,
                                           e1   ? 0x0030b660u
                                           : m1 ? 0x002fd0a0u
                                                : 0x002fe4d0u,
                                           e1   ? 0x0030b670u
                                           : m1 ? 0x002fd0b0u
                                                : 0x002fe4e0u};
            for (uint32_t i = 0; i < 3u; ++i)
                store<uint8_t>(selfAddr + (e1 ? 0xebcu : 0xcd0u) + i,
                               static_cast<uint8_t>(CIdxRead_GetIntFromKey(reader, key(byteKeys[i]), 0)));
            for (uint32_t i = 0; i < 3u; ++i)
                store<float>(selfAddr + (e1 ? 0xec0u : 0xcd4u) + 4u * i,
                             CIdxRead_GetFloatFromKey_C00267(reader, key(floatKeys[i]), 0.0f));
        }

        // Each object uses the same virtual member record at vtable+0x10.
        // Its signed halfword adjusts this; the function pointer is at +0x14.
        const uint32_t callbackFields[5] = {e1 ? 0x5c4u : 0x524u, e1 ? 0x5c8u : 0x528u, e1 ? 0x5ccu : 0x52cu,
                                            e1 ? 0x5d0u : 0x530u, e1 ? 0x5d0u : 0x530u};
        for (uint32_t field : callbackFields)
        {
            const uint32_t object = load<uint32_t>(selfAddr + field);
            const uint32_t member = load<uint32_t>(object) + 0x10u;
            const int32_t adjustment = static_cast<int32_t>(load<int16_t>(member));
            const uint32_t target = load<uint32_t>(member + 4u);
            ::ga2::call<void(gptr<void>, gptr<void>)>(target, gptr<void>(object + static_cast<uint32_t>(adjustment)),
                                                      gptr<void>(sp + 0x110u));
        }
        Game_LoadCameraVibrateDefines_C01838(reader);
        Game_LoadPadVibration_C01839(reader);
        Game_SetFlagWordCIfWord4_C02834(gptr<void>(load<uint32_t>(selfAddr + (e1 ? 0xc68u : 0xafcu))));
        ::ga2::store<uint32_t>(selfAddr + (e1 ? 0xb90u : 0xa84u), 1u);
        ::ga2::store<uint32_t>(selfAddr + 0x170u, 2u);
        ::ga2::store<uint32_t>(selfAddr + (e1 ? 0xb9cu : 0xa90u), 0u);
        ::ga2::store<uint32_t>(selfAddr + (e1 ? 0xba4u : 0xa98u), 0u);
        if (Game_NamedTableHasWord24OfGlobalWord())
            Game_ReleaseScenePathIndex_C01244();
        for (uint32_t i = 0; i < 10u; ++i)
        {
            const auto object = C02408(i);
            Common_MoveHandleNodeToList_C00092(self, load<uint32_t>(object.addr + 0x30u));
        }

        // Framework/model pool tail. The E1 branch additionally initializes the
        // scene singleton and applies sound settings after constructing the pool.
        const uint32_t frameworkGlobal = e1 ? 0x002fe2e4u : m1 ? 0x002f01e4u : 0x002f12a4u;
        uint32_t framework = load<uint32_t>(frameworkGlobal);
        if (!framework)
        {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(frameworkGlobal, framework);
        }
        Common_CreateModelPools_C00644(gptr<void>(selfAddr + (e1 ? 0x734u : 0x670u)), gptr<void>(framework + 0x2cu),
                                       0x40000, 0x180000);
        const auto backing = C00061(0x20010u);
        const uint32_t poolData = backing.addr + 0x10u;
        store<uint32_t>(backing.addr, 0x400u);
        for (uint32_t i = 0; i < 0x400u; ++i)
        {
            const uint32_t item = poolData + i * 0x80u;
            store<uint32_t>(item + 0x78u, e1 ? 0x002ff650u : m1 ? 0x002f14c0u : 0x002f2580u);
            for (uint32_t j = 0; j < 3u; ++j)
            {
                const uint32_t v = item + j * 0x10u;
                store<uint64_t>(v, 0);
                store<float>(v + 8u, 0.f);
                store<float>(v + 12u, 1.f);
            }
            store<float>(item + 0x30u, 0.0f);
            store<float>(item + 0x34u, 1.0f);
            store<float>(item + 0x38u, 0.0f);
            store<float>(item + 0x3cu, 1.0f);
            store<float>(item + 0x40u, 0.0f);
            store<float>(item + 0x44u, 1.0f);
            store<float>(item + 0x48u, 1.0f);
            store<float>(item + 0x4cu, 1.0f);
        }
        store<uint32_t>(selfAddr + (e1 ? 0xeb4u : 0xcc8u), poolData);
        for (uint32_t i = 0; i < 0x3ffu; ++i)
            store<uint32_t>(poolData + i * 0x80u + 0x74u, poolData + (i + 1u) * 0x80u);

        store<uint32_t>(poolData + 0x1fff4u, 0u);
        store<uint32_t>(selfAddr + (e1 ? 0xeb8u : 0xcccu), poolData);
#if GA2_DISC_IS(EIGOU_1)
        {
            store<uint32_t>(0x002e759cu, 1u);
            const uint32_t sceneGlobal = 0x002fe2e8u;
            uint32_t scene = load<uint32_t>(sceneGlobal);
            if (!scene)
            {
                scene = C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(gptr<void>(scene));
                store<uint32_t>(sceneGlobal, scene);
            }
            const uint32_t soundSettings = load<uint32_t>(scene + 0x1cu) + 0xae98u;
            Game_ApplySoundSettings_C01559(gptr<const uint8_t>(soundSettings));
        }
#endif
        Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp), 2u);

        // LD restores the ten saved 64-bit registers; LWC1 restores f30..f20.
        // GuestFrame owns the stack adjustment corresponding to the jr delay slot.
        if (auto *ctx = ::ga2::g_env.ctx)
        {
            const uint32_t gprSave = sp + (e1 ? 0x1590u : 0x1530u);
            const uint32_t fprSave = sp + (e1 ? 0x15e0u : 0x1580u);
            constexpr unsigned savedRegs[10] = {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u, 31u};
            for (uint32_t i = 0u; i < 10u; ++i)
                ::ga2::abi::setScalarReg(ctx->r[savedRegs[i]], load<uint64_t>(gprSave + 8u * i));
            for (int32_t i = 30; i >= 20; --i)
                ctx->f[i] = load<float>(fprSave + static_cast<uint32_t>(i - 20) * 8u);
        }
    }

#endif
}
GA2_END_DISC_NS
