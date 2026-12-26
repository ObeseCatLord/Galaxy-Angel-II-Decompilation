#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t194_support.h"
#include "w_t185_support.h"
#include "w_t115_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf = 0x00910000u;
constexpr uint32_t kPool = 0x00c00000u;
constexpr uint32_t kPoolSize = 0x00020000u;
constexpr uint32_t kHeapImageSize = 0x300u + kPoolSize + 0x40u;

uint32_t sceneSize(uint32_t selector)
{
    switch (selector)
    {
    case 1:
#if GA2_DISC_IS(ZETTAI)
        return 0x1a4u;
#elif GA2_DISC_IS(EIGOU_1)
        return 0x1c8u;
#elif GA2_DISC_IS(MUGEN_2)
        return 0x1a4u;
#else
        return 0x1e0u;
#endif
    case 5: return 0x38u;
    case 2:
#if GA2_DISC_IS(EIGOU_1)
        return 0x24u;
#else
        return 0x20u;
#endif
    case 3: return 0x0cu;
    case 4: return 0x14u;
    case 6:
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return 0x24u;
#else
        return 0x28u;
#endif
    case 7: return 0x14u;
    case 8: return 0x08u;
    case 9: return 0x10u;
    case 10: return 0x18u;
    case 11: return 0x58u;
#if !GA2_DISC_IS(ZETTAI)
    case 12:
#if GA2_DISC_IS(MUGEN_2)
        return 0x118u;
#else
        return 0x16cu;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    case 13:
#if GA2_DISC_IS(EIGOU_1)
        return 0x59cu;
#else
        return 0x69cu;
#endif
#endif
#endif
    default: return 0u;
    }
}

void initializeReference(uint32_t selector, gptr<void> scene)
{
    switch (selector)
    {
#if GA2_DISC_IS(ZETTAI)
    case 1: Game_InitSceneTitle(scene); break;
#else
    case 1:
#if GA2_DISC_IS(EIGOU_1)
        (void)C01005(scene);
#else
        (void)Game_InitializeSceneTitle_C07284(scene);
#endif
        break;
#endif
    case 5: (void)Game_InitSceneConfig_C01091(scene); break;
    case 2:
#if GA2_DISC_IS(EIGOU_1)
        (void)C01258(scene);
#else
        (void)Game_InitializeAdvObject_C06761(scene);
#endif
        break;
    case 3: C01233(scene); break;
    case 4: Game_InitSceneAngelSelect(scene); break;
    case 6: (void)Game_InitSceneGameOver_C01311(scene); break;
    case 7: Common_StoreStaticAddress_C01335(scene); break;
    case 8: Game_InitSceneMovie(scene); break;
    case 9: Game_SetVtblCScene_SaveLoadAt4(scene); break;
    case 10:
#if GA2_DISC_IS(EIGOU_1)
        C01152(scene);
#else
        (void)Game_InitSceneOmake_C06760(scene);
#endif
        break;
    case 11: (void)Game_InitSlgNowLoading_C01421(scene); break;
#if !GA2_DISC_IS(ZETTAI)
    case 12: Game_InitSceneDiscChange(scene); break;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    case 13:
#if GA2_DISC_IS(EIGOU_1)
        C01455(scene);
#else
        (void)Game_InitSceneTutorial_C07290(scene);
#endif
        break;
#endif
#endif
    default: break;
    }
}

void seedHeap()
{
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    ::t36test::seedHeap(kData_Heap_Default, kPool, kPoolSize);
    put32(kData_Word_FontRefs_t173, 1u); // Preloaded font texture for loading and SLG scenes.
}
std::vector<uint8_t> heapImage()
{
    std::vector<uint8_t> out(kHeapImageSize);
    std::memcpy(out.data(), mem(kData_Heap_Default - 0x100u), 0x300u);
    std::memcpy(out.data() + 0x300u, mem(kPool), kPoolSize + 0x40u);
    return out;
}

void seedSelector3Dependencies()
{
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t roots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t resources[]{0x2b68e0,0x2c2de0,0x2b83e0,0x2e0e60,0x2d3e60};
    constexpr uint32_t scene=0x940000, child=0xa00000, root=0x970000;
    constexpr uint32_t color=0x971000, framework=0x980000, resource=0x990000;
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(roots[GA2_DISC],root); put32(root+4,color);
    put32(frameworkSlots[GA2_DISC],framework);
    put32(resources[GA2_DISC],resource); put32(resource+0xa4,1);
}

#if GA2_DISC_IS(EIGOU_1)
void seedEigou1SoundFixture(PS2Runtime &runtime)
{
    constexpr uint32_t galaxy=0xb10000, scene=0xb20000, sound=0xa00000;
    constexpr uint32_t stereo=0xa10000, movie=0xa30000;
    constexpr uint32_t send=0xa40000, records=0xa42000;
    seedHeap();
    t194test::seedPrinter(runtime); t185test::seedStdout();
    std::memset(mem(galaxy),0,0x20); std::memset(mem(scene),0,0xaf00);
    std::memset(mem(sound),0,0x1000); std::memset(mem(stereo),0,0xe000);
    std::memset(mem(0xa20000),0,0x20); std::memset(mem(movie),0,0x10);
    std::memset(mem(send),0,0x1200); std::memset(mem(records),0,0x400);
    put32(0x2fe2e8,galaxy); put32(galaxy+0x1c,scene);
    put32(0x2e759c,1); put32(0x2e0e60,sound); put32(0x2e0e70,stereo);
    put32(stereo+0xd880,0xffffffffu); put32(0x2fe480,0xa20000); put32(0x2fe484,movie);
    put32(kData_Word_ScreamIndex_t200,0); put32(kData_Ptr_ScreamSend_t200,send);
    put32(kData_Ptr_ScreamRecords_t200,records); put32(kData_Word_ScreamFree_t200,0x800);
    put32(kData_Word_ScreamHold_t200,1); put32(kData_Word_ScreamPending_t200,0);
    put32(kData_Word_ScreamLoadPending_t190,0); put32(kData_Word_ScreamQuiet_t200,1);
    std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
    std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
    const uint32_t settings=scene+0xae98;
    *mem(settings+1)=1; *mem(settings+2)=1;
    *mem(settings+4)=5; *mem(settings+5)=5; *mem(settings+6)=5; *mem(settings+7)=5;
    *mem(0x2e7591)=18; *mem(0x2e7589)=34;
    for(uint32_t table : {0x2e7568u,0x2e7570u,0x2e7578u,0x2e7580u}) *mem(table+1)=50;
    put32(0x309dcc,1024); put32(0x309dd0,512);
}

void eigou1SoundSelector(bool guest, uint32_t selector)
{
    auto run=[&](bool reference, uint32_t &result, std::array<uint32_t,4> &facts,
                 std::vector<uint8_t> &image) {
        clearArena();
        t194test::World world;
        seedEigou1SoundFixture(world.runtime);
        if (selector != 1u) {
            put32(0x2fe480u,0); put32(0x2fe484u,0);
            *mem(0xb20000u+0xae9au)=0;
            for (uint32_t table:{0x2e7568u,0x2e7570u,0x2e7578u,0x2e7580u}) *mem(table)=50;
            *mem(0x2e7590u)=17; *mem(0x2e7588u)=33;
        }
        t194test::onThread(world,[&](R5900Context &ctx,PS2Runtime &runtime) {
            ::ga2::g_env.ctx=&ctx;
            if(reference) {
                result=C00059(sceneSize(selector)).addr;
                initializeReference(selector,gptr<void>(result));
            } else if(guest) {
                result=static_cast<uint32_t>(t169test::enter<&CGalaxyAngel2SceneFactory_vfn_1>(
                    kAddr_CGalaxyAngel2SceneFactory_vfn_1,ctx,runtime,{kSelf,selector}));
            } else {
                ctx.pc=0x00400100u;
                result=CGalaxyAngel2SceneFactory_vfn_1(gptr<void>(kSelf),selector).addr;
            }
        });
        facts={get32(result+4),get32(result+8),get32(0x2e759c),get32(0x2fe2e8)};
        image=heapImage();
    };
    uint32_t actual=0, expected=0;
    std::array<uint32_t,4> actualFacts{}, expectedFacts{};
    std::vector<uint8_t> actualHeap, expectedHeap;
    run(false,actual,actualFacts,actualHeap); run(true,expected,expectedFacts,expectedHeap);
    GA2T_CHECK(actual!=0u && actual==expected);
    GA2T_CHECK(actualFacts==expectedFacts);
    GA2T_CHECK(actualHeap==expectedHeap);
    const uint32_t table = selector==1u ? 0x2fea98u : selector==2u ? 0x2ff060u :
                           selector==10u ? 0x2fef18u : 0x2ff3e0u;
    GA2T_CHECK(actualFacts[0]==table && actualFacts[1]==(selector==1u ? 1u : 0u));
    GA2T_CHECK(actualFacts[2]==0u && actualFacts[3]==0xb10000u);
}
#endif

void validSelector(bool guest, uint32_t selector)
{
#if GA2_DISC_IS(EIGOU_1)
    if(selector==1u || selector==2u || selector==10u || selector==13u) { eigou1SoundSelector(guest, selector); return; }
#endif
    Env env;
    if (!env.ok)
    {
        GA2T_CHECK(env.ok);
        return;
    }
    clearArena();
    env.prepare();
    seedHeap();
    if(selector==3u) seedSelector3Dependencies();
    std::memset(mem(kSelf), 0xa5, 0x20u);

    std::array<uint32_t, 32> fBefore{};
    for (unsigned i = 0; i < fBefore.size(); ++i)
        fBefore[i] = floatBitsOf(env.ctx.f[i]);
    const uint64_t savedS0 = get(env.ctx, 16u);
    const uint64_t savedRa = get(env.ctx, 31u);
    const uint64_t raw = invoke<&CGalaxyAngel2SceneFactory_vfn_1>(
        env, guest, kAddr_CGalaxyAngel2SceneFactory_vfn_1, gptr<void>(kSelf), selector);
    const uint32_t actual = static_cast<uint32_t>(raw);
    const auto actualHeap = heapImage();
    GA2T_CHECK(get64(kStack - 0x10u) == savedS0);
    GA2T_CHECK(get64(kStack - 0x08u) == savedRa);
    for (unsigned i = 20; i < fBefore.size(); ++i)
        GA2T_CHECK(floatBitsOf(env.ctx.f[i]) == fBefore[i]);
    GA2T_CHECK(env.preserved());

    clearArena();
    env.prepare();
    seedHeap();
    if(selector==3u) seedSelector3Dependencies();
    std::memset(mem(kSelf), 0xa5, 0x20u);
    const gptr<void> expected = C00059(sceneSize(selector));
    initializeReference(selector, expected);
    const auto expectedHeap = heapImage();

    GA2T_CHECK(actual != 0u && actual == expected.addr);
    GA2T_CHECK(actualHeap == expectedHeap);

}

void invalidSelector(bool guest, uint32_t selector)
{
    Env env;
    if (!env.ok)
    {
        GA2T_CHECK(env.ok);
        return;
    }
    clearArena();
    env.prepare();
    seedHeap();
    std::memset(mem(kSelf), 0x6d, 0x20u);
    const auto heapBefore = heapImage();
    const uint64_t savedS0 = get(env.ctx, 16u);
    const uint64_t savedRa = get(env.ctx, 31u);
    const uint64_t raw = invoke<&CGalaxyAngel2SceneFactory_vfn_1>(
        env, guest, kAddr_CGalaxyAngel2SceneFactory_vfn_1, gptr<void>(kSelf), selector);
    GA2T_CHECK(static_cast<uint32_t>(raw) == 0u);
    GA2T_CHECK(heapImage() == heapBefore);
    GA2T_CHECK(get64(kStack - 0x10u) == savedS0);
    GA2T_CHECK(get64(kStack - 0x08u) == savedRa);
    GA2T_CHECK(env.preserved());
}
}

int runW438C00992()
{
    const auto previousEnvironment = ::ga2::g_env;
    const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t maxSelector = 11u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t maxSelector = 12u;
#else
    constexpr uint32_t maxSelector = 13u;
#endif
    for (bool guest : {false, true})
    {
        for (uint32_t selector = 1u; selector <= maxSelector; ++selector)
            validSelector(guest, selector);
        for (uint32_t selector : {0u, maxSelector + 1u, 0xffffffffu})
            invalidSelector(guest, selector);
    }
    ::ga2::g_env = previousEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW438C00992);
}
GA2_END_DISC_NS
