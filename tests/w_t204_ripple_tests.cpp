// t204 tests: the rippled model (C01275). The expected callee sequence is written out from the listing and run from the
// same state; all memory below the stack must agree, and the atomics rendered are recorded by stubs.
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace ripple204
    {
        using namespace t183test;

        constexpr uint32_t kDrawBuffer = 0x00a80000u, kScratch = 0x01fd0000u, kSelf = 0x00600000u, kModel = 0x00601000u,
                           kHolder = 0x00602000u, kView = 0x00603000u, kLights = 0x00604000u, kViewObject = 0x00605000u,
                           kVtable = 0x00606000u, kClump = 0x00607000u, kNode = 0x00608000u, kAtomics = 0x00609000u,
                           kRender = 0x0060a000u, kHeads = 0x0060b000u;
        constexpr uint32_t kSnap = 0x01f00000u;

        void seed()
        {
            t172test::openPacketState(kDrawBuffer);
            openPacket(kDrawBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, 0x100u);
            put16(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x2 * 0x60, 0x60);

            std::memset(mem(kSelf), 0, 0x80u);
            std::memset(mem(kModel), 0, 0xb000u);
            put32(kSelf, kModel);
            putFloat(kSelf + 0x10u, 3.0f);
            putFloat(kSelf + 0x14u, -5.0f);
            putFloat(kSelf + 0x18u, 40.0f);
            putFloat(kSelf + 0x1cu, 1.0f);
            putFloat(kSelf + 0x34u, 0.5f);
            putFloat(kSelf + 0x38u, 2.0f);
            putFloat(kSelf + 0x3cu, -3.0f);
            putFloat(kSelf + 0x40u, 0.75f);
            put32(kModel + 4u, kClump);
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kHolder + 4u, 0x00abcd00u);
            put32(kHolder + 8u, kLights);
            put32(kHolder + 0xcu, kView);
            put32(kView, kViewObject);
            put32(kView + 0x18u, 0u); // already applied
            put32(kLights + 0x90u, 0u);
            // one root node (identity) and two atomics: an opaque one and a blended one
            put32(kClump + 0xcu, kNode);
            for (uint32_t i = 0; i < 4u; ++i)
                putFloat(kNode + 0x30u + 0x14u * i, 1.0f);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, 2u);
            put32(kData_Word_AtomicStride_t159, 0x30u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t atomic = kAtomics + 0x30u * i;
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRender);
                put32(atomic + 0x1cu, kHeads + 0x10u * i);
                put32(kHeads + 0x10u * i + 8u, i);
            }
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(0));
            put32(kData_Obj_C04725 + 0x4cu, 1u);
        }

        std::vector<uint32_t> rendered()
        {
            std::vector<uint32_t> got;
            for (const auto &s : stubs().seen)
                if (s.stub == 0u)
                    got.push_back(static_cast<uint32_t>(s.a0));
            return got;
        }

        void model()
        {
            const gptr<float> m(kScratch);
            std::memset(mem(kScratch), 0, 0x40u);
            for (uint32_t i = 0; i < 4u; ++i)
                putFloat(kScratch + 0x14u * i, 1.0f);
            sceVu0TransMatrix(m, m, gptr<float>(kSelf + 0x10u));
            sceVu0RotMatrixY(m, m, 0.75f);
            sceVu0RotMatrixX(m, m, floatOf(0x3f060a91u));
            (void)AxlClumpUpdateFrame(gptr<void>(kClump), m);
            Common_SelectViewObject_C00463(gptr<void>(kView), 0);
            Common_SelectLightSet_C00457(gptr<void>(kLights), 0);
            (void)Gs_SetZState(5u, 1u);
            (void)Gs_SetZState(4u, 1u);
            const uint32_t state = kScratch + 0x40u;
            std::memcpy(mem(state), mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
            const auto target = [] {
                const uint32_t texture = Game_CreateClearedTarget_C01272(320u, 320u).addr;
                (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                (void)Gs_SetAlphaPreset(0u, 0u);
                return texture;
            };
            const auto opaque = [] {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                Common_DrawClumpOpaqueAtomics_C00433(0x00abcd00u, kClump, 1u);
#else
                Common_DrawClumpOpaqueAtomics_C00433(kClump, 1u, 0u);
#endif
            };
            const auto draw = [](uint32_t texture) {
                (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                (void)Gs_SetAlphaPreset(0u, 0u);
                Common_DrawRippleTexture_C01273(texture, 432.0f, 240.0f, 0.5f, -3.0f, 2.0f);
                (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
            };
            uint32_t texture = target();
            opaque();
            Gs_LoadRegisterBlock(gptr<void>(state));
            (void)Gs_SetFrameMask(0u, 0xff000000u);
            draw(texture);
            texture = target();
            (void)Gs_SetFrameMask(0u, 0xffffffffu);
            opaque();
            (void)Gs_SetFrameMask(0u, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Common_DrawClumpBlendedAtomics_C00434(0x00abcd00u, kClump);
#else
            Common_DrawClumpBlendedAtomics_C00434(kClump, 1u);
#endif
            Gs_LoadRegisterBlock(gptr<void>(state));
            (void)Gs_SetFrameMask(0u, 0u);
            draw(texture);
            Gs_LoadRegisterBlock(gptr<void>(state));
        }
    }

    int runW204Ripple()
    {
        using namespace ripple204;
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            std::vector<uint8_t> first;
            std::vector<uint32_t> order;
            {
                World w;
                if (!w.env.ok)
                    break;
                seed();
                (void)invoke<&Common_DrawRippleModel_C01275>(w.env, guest, kAddr_Common_DrawRippleModel_C01275,
                                                             gptr<void>(kSelf));
                order = rendered();
                first.assign(mem(0u), mem(0u) + kSnap);
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(packetBase() != kDrawBuffer);
            }
            GA2T_CHECK(order == (std::vector<uint32_t>{kAtomics, kAtomics, kAtomics + 0x30u}));
            World w;
            if (!w.env.ok)
                break;
            seed();
            model();
            GA2T_CHECK(rendered() == order);
            if (std::memcmp(first.data(), mem(0u), kSnap) != 0)
            {
                size_t i = 0;
                while (first[i] == mem(0u)[i])
                    ++i;
                std::fprintf(stderr, "t204 ripple: first difference at %zx: got %02x want %02x\n", i, first[i], mem(0u)[i]);
                GA2T_CHECK(false);
            }
        }
        { // no model: nothing happens
            World w;
            if (w.env.ok)
            {
                seed();
                put32(kSelf, 0u);
                const std::vector<uint8_t> start(mem(0u), mem(0u) + kSnap);
                (void)invoke<&Common_DrawRippleModel_C01275>(w.env, true, kAddr_Common_DrawRippleModel_C01275,
                                                             gptr<void>(kSelf));
                GA2T_CHECK(std::memcmp(start.data(), mem(0u), kSnap) == 0 && rendered().empty() && w.env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW204Ripple);
}
GA2_END_DISC_NS
