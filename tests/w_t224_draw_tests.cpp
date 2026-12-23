// t224: C03124 (mugen-1 and eigou), the draw of a task's clump and atomics. The native is compared (all memory below the
// stacks and every callback) with the listing's callee sequence written out here; the scene follows t189's.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t224.h"
#include "w_t197_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
#if !GA2_FAMILY_IS(A)
    using ::ga2::gptr;

    namespace draw224
    {
        using namespace t197test;

        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20, kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf0 = 0x00c00000u, kBuf1 = 0x00c20000u;
        constexpr uint32_t kSelf = 0x00600000u, kOwner = 0x00602000u, kState = 0x00603000u, kClump = 0x00607000u,
                           kRoot = 0x00607100u, kModel = 0x00606000u, kList = 0x00608000u, kAtomics = 0x0060b000u,
                           kRender = 0x0060c000u, kParam = 0x0060f000u, kPlugIn = 0x0060f100u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWordAt = 0x4f0u;
#else
        constexpr uint32_t kWordAt = 0x450u;
#endif

        struct Scene
        {
            uint32_t word = 2u, skip = 0u;
            int32_t count = 3;
        };

        void seedScene(const Scene &s)
        {
            std::memset(mem(kBlk20), 0, 0x70u);
            put32(kBlk20 + 0x10u, kBuf0);
            put32(kBlk20 + 0x20u, kBuf1);
            put32(kBlk20 + 0x44u, 0x1234u);
            put32(kBlk80 + 4u, kBuf0);
            put32(kBlk80 + 8u, kBuf0);
            put32(kBlk80 + 0xcu, kBuf0 + 0x10u);

            put32(kData_Ptr_EffectOwner_t224, kOwner);
            put32(kOwner + 0x448u, 9u);
            put32(kOwner + 0x450u, 9u);
            put32(kOwner + 0x4f0u, 9u);
            put32(kOwner + kWordAt, s.word);
            put32(kSelf + 0x64u, kModel);
            put32(kSelf + 0xbcu, kState);
            put32(kState + 0x50u, s.skip);

            put32(kModel, kClump);
            put32(kModel + 8u, kList);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                putF(kModel + 0x10u + 4u * i, i % 5u == 0u ? 2.0f : 0.0f);
                putF(kRoot + 0x30u + 4u * i, static_cast<float>(i + 1u));
            }
            put32(kClump + 0xcu, kRoot);
            put32(kClump + 0x1cu, static_cast<uint32_t>(s.count));
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t node = kList + 0x20u * i, atomic = kAtomics + 0x20u * i;
                put32(node, atomic);
                put32(node + 0x18u, i < 2u ? node + 0x20u : 0u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRender);
            }
            put32(kRender, 0x11u);
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(2));
            put32(kData_Obj_C04725, kRender);
            put32(kData_Obj_C04725 + 0x4cu, 1u);

            put32(kData_Word_DrawParam_t224, kParam);
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(kParam + i, 0x51000000u + i);
            put32(kData_PlugInTable_t159, 0u);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kPlugIn);
            put32(kData_PlugInTable_t159 + 0x4cu, 1u);
            put32(kPlugIn, 1u);
            put32(kPlugIn + 0x18u, stubAddress(3));
        }

        void model(const Scene &s)
        {
            if (s.word == 0u || s.skip != 0u)
                return;
            (void)Gs_SetAlphaPreset(0u, 1u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kScratch + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
            AxlAddMatrix(1u, gptr<float>(kScratch));
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            Axl_SetFlag(1);
            Axl_ClearFlag(3);
            Axl_ClearFlag(5);
            Axl_ClearFlag(6);
            Axl_ClearFlag(7);
            Axl_ClearFlag(8);
            Axl_SetFlag(2);
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel + 0x10u));
            for (int32_t i = 0; i < s.count; ++i)
                (void)AxlAtomicRender(uint64_t{kAtomics + 0x20u * static_cast<uint32_t>(i)});
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        void cases()
        {
            const Scene scenes[] = {{},        {0u, 0u, 3}, {2u, 1u, 3}, {2u, 0x80000000u, 3}, {2u, 0u, 0},
                                    {2u, 0u, -1}, {2u, 0u, 1}};
            for (const bool guest : {false, true})
                for (const Scene &s : scenes)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    uint64_t result = 0;
                    std::vector<uint64_t> got, want;
                    const auto calls = [] {
                        std::vector<uint64_t> out;
                        for (const Seen &seen : stubs().seen)
                        {
                            out.push_back(seen.stub);
                            out.push_back(seen.a0);
                        }
                        return out;
                    };
                    same(
                        env, [&] { seedScene(s); },
                        [&] {
                            result = invoke<&Game_DrawModelAtomics_C03124>(
                                env, guest, kAddr_Game_DrawModelAtomics_C03124, gptr<void>(kSelf));
                            got = calls();
                        },
                        [&] {
                            model(s);
                            want = calls();
                        },
                        __LINE__);
                    GA2T_CHECK(static_cast<uint32_t>(result) == 1u);
                    GA2T_CHECK(got == want);
                    unsigned rendered = 0;
                    for (size_t i = 0; i < got.size(); i += 2)
                        rendered += got[i] == 2u ? 1u : 0u;
                    const bool draws = s.word != 0u && s.skip == 0u;
                    GA2T_CHECK(rendered == (draws && s.count > 0 ? static_cast<unsigned>(s.count) : 0u));
                }
        }
    }
#endif

    int runW224Draw()
    {
        const int before = ::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
        draw224::cases();
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Draw);
} // namespace tests
GA2_END_DISC_NS
