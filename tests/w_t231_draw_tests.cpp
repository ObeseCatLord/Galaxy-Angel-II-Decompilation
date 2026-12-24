// t231: Axl_DrawSkinnedObject_C04993 and (zettai, mugen-2) Game_DrawEffectClump_C07121, each compared with the callee
// sequence of its listing written out here, on the t213 clump fixture.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t178.h"
#include "ga2/data_addr_wave_t231.h"
#include "w_t213_support.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace draw231
    {
        using namespace t213test;

        constexpr uint32_t kMaterial = 0x0060e000u, kNode = 0x00610000u, kElement = 0x00611000u,
                           kGeometry = 0x00612000u, kSlot = 0x200u;
        constexpr uint32_t kSkinSlotWord =
            std::array<uint32_t, 5>{0x2cf910u, 0x2ebf10u, 0x2d1410u, 0x2fa010u, 0x2ecfd0u}[GA2_DISC];

        struct Skin
        {
            bool geometry = true, material = true, element = true, pipeline = true;
            uint32_t nodes = 2u;
        };

        void seedSkin(const Skin &k)
        {
            std::memset(mem(kMaterial), 0, 0x5000u);
            put32(kSkinSlotWord, kSlot);
            put32(kSelf + 8u, 0x12345678u);
            put32(kSelf + 0x14u, k.material ? kMaterial : 0u);
            put32(kSelf + 0x1cu, k.geometry ? kGeometry : 0u);
            put32(kSelf + kSlot, k.nodes != 0u ? kNode : 0u);
            for (uint32_t i = 0; i < k.nodes; ++i)
            {
                const uint32_t node = kNode + 0x100u * i;
                put32(node + 8u, i + 1u < k.nodes ? node + 0x100u : 0u);
                put32(node + 0xcu, 3u + i); // the bone count comes from the first
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(node + 0x50u + o, 0x3f000000u + 0x1000u * i + o);
            }
            // the material's element list (head at +0x50): one element whose first word decides about the texture
            put32(kMaterial + 0x50u, kElement + 0x10u);
            put32(kElement + 0x10u, kMaterial + 0x50u);
            put32(kElement, k.element ? 1u : 0u);
            put32(kMaterial + 0x58u, 2u);
            put32(kMaterial + 0x5cu, kTexA);
            put32(kMaterial + 0x60u, 0xfffffff5u);
            // the geometry: a pipeline (or none) and two call words
            put32(kGeometry + 4u, k.pipeline ? kPlugIn : 0u);
            put32(kGeometry + 8u, 0x55555555u);
            put32(kGeometry + 0xcu, 2u);
            put32(kPlugIn + 0x2cu, 0u);
        }

        void skinModel(const Skin &k)
        {
            if (!k.geometry)
                return;
            (void)AxlPlgSkinBoneMatrixBegin(k.nodes != 0u ? 3u : get32(0xcu));
            for (uint32_t i = 0; i < k.nodes; ++i)
                Common_C04978(gptr<const uint64_t>(kNode + 0x100u * i + 0x50u));
            Axl_SetStoredPacketBase_C04977();
            put32(kScratch + 0x40u, 0x12345678u);
            identity(kScratch);
            AxlAddMatrix(1u, gptr<float>(kScratch));
            if (k.material)
            {
                (void)Axl_SetRenderParam7_C04746(uint64_t{kMaterial + 0x10u});
                if (k.element)
                    (void)Axl_SetRasterTextureStateModified_C04712(uint64_t{kTexA}, 0, 8u, 0u, 0u, 0u, 5u);
            }
            Axl_RunObjectCallbacks_C04840(uint64_t{kGeometry}, uint64_t{kScratch + 0x40u});
        }

        void skinCases()
        {
            const Skin cases[]{{},
                               {false, true, true, true, 2u},
                               {true, false, true, true, 2u},
                               {true, true, false, true, 2u},
                               {true, true, true, false, 2u},
                               {true, true, true, true, 1u},
                               {true, true, true, true, 0u}};
            for (const Skin &k : cases)
            {
                same([&] { seedSkin(k); },
                     [&](Env &env) {
                         GA2T_CHECK(invoke<&Axl_DrawSkinnedObject_C04993>(env, true, kAddr_Axl_DrawSkinnedObject_C04993,
                                                                          gptr<void>(kSelf)) == 1u);
                         // the callbacks get the word of the object, not the geometry's own
                         bool passed = false;
                         for (const auto &s : stubs().seen)
                             passed = passed || static_cast<uint32_t>(s.a0) == 0x12345678u;
                         GA2T_CHECK(passed == (k.geometry && k.pipeline));
                     },
                     [&] { skinModel(k); });
            }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGamePtr = GA2_DISC == 0 ? 0x2cca6cu : 0x2ce58cu,
                           kDrawParamWord = GA2_DISC == 0 ? 0x2cef80u : 0x2d0a80u;

        struct Clump
        {
            uint32_t state, count;
        };

        void seedClump(const Clump &k)
        {
            put32(kGamePtr, kGame);
            put32(kGame + 0x448u, k.state);
            put32(kDrawParamWord, kParam);
            put32(kSelf + 0x64u, kModel); // +0 the clump, +8 the atomic list, +0x10 the parent matrix
            diagonal(kModel + 0x10u, 2.0f, 3.0f, 4.0f);
            put32(kClump + 0x1cu, k.count);
        }

        void clumpModel(const Clump &k)
        {
            if (k.state == 0u)
                return;
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel + 0x10u));
            for (int32_t i = 0; i < static_cast<int32_t>(k.count); ++i)
                (void)AxlAtomicRender(uint64_t{kAtomics + 0x40u * static_cast<uint32_t>(i)});
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        void clumpCases()
        {
            const Clump cases[]{{1u, 2u}, {1u, 1u}, {0x80000000u, 0u}, {1u, 0xffffffffu}, {0u, 2u}};
            for (const Clump &k : cases)
                same([&] { seedClump(k); }, draws<&Game_DrawEffectClump_C07121>(kAddr_Game_DrawEffectClump_C07121),
                     [&] { clumpModel(k); });
        }
#endif
    }

    int runW231Draw()
    {
        draw231::skinCases();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        draw231::clumpCases();
#endif
        return 0;
    }
    GA2T_REGISTER(runW231Draw);
}
GA2_END_DISC_NS
