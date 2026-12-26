#include "ga2gen.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t232.h"
#include "w_t181_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t sceneAddr = 0x00920000u;
constexpr uint32_t sceneChildAddr = 0x00930000u;
constexpr uint32_t sceneObjectAddr = 0x00940000u;
constexpr uint32_t wordsAddr = 0x00950000u;
constexpr uint32_t lastAddr = 0x00951000u;
constexpr uint32_t rootDataAddr = 0x00960000u;
constexpr uint32_t frameworkAddr = 0x00970000u;
constexpr uint32_t sceneSlots[] = {0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t frameworkSlots[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t rootSlots[] = {0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};

void setupScene()
{
    put32(frameworkSlots[GA2_DISC], frameworkAddr);
    put32(sceneSlots[GA2_DISC], sceneChildAddr);
    put32(sceneChildAddr + 0x1cu, sceneAddr);
    constexpr uint32_t owner = 0x980000u, ring = 0x990000u, sentinel = 0x991000u;
    put32(get32(rootSlots[GA2_DISC]) + 0xcu, rootDataAddr);
    put32(get32(rootSlots[GA2_DISC]) + 4u, ring);
    put32(ring + 0x2cu, sentinel);
    put32(sentinel, sentinel);
    for (uint32_t offset : {4u, 0x18u})
    {
        const uint32_t header = ring + 0x100u + 4u * offset;
        put32(ring + offset, header);
        put32(header + 8u, header);
        put32(header + 12u, header);
    }
    constexpr uint32_t gameSlots[] = {0x2cca6cu, 0x2e8fbcu, 0x2ce58cu, 0x2f7070u, 0x2ea06cu};
    put32(gameSlots[GA2_DISC], owner);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t objects = 0x53cu, words = 0x538u, last = 0x530u;
    put32(sceneAddr + 0x5fcu, 0u);
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t objects = 0x5ecu, words = 0x5e8u, last = 0x5e0u;
#else
    constexpr uint32_t objects = 0x54cu, words = 0x548u, last = 0x540u;
#endif
    put32(sceneAddr + 0x554u, 0u);
#endif
    put32(sceneAddr + objects, sceneObjectAddr);
    put32(sceneAddr + words, wordsAddr);
    put32(sceneAddr + last, lastAddr);
}

void caseC01234(bool guest, uint64_t flags)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedNodePool();
    seedCgPool();
    seedDefaultHeap();
    env.prepare();

    // The RA root and its empty owned-object ring are initialized by the real callees.
    const uint32_t root = C00059(0x144cu).addr;
    Common_InitRaHandleTables_C00077(gptr<void>(root));
    put32(kData_Word_C00090_HandleTable_t131, root);
    put32(rootSlots[GA2_DISC], 0x9b0000u);
    setupScene();

    // self owns component; component points at the scene and an empty CG ring.
    const uint32_t usedBeforeScene = heapUsed();
    const uint32_t self = C00059(0x20u).addr;
    const uint32_t usedWithScene = heapUsed();
    const uint32_t component = C00059(0x20u).addr;
    const uint32_t childList = C00059(0x20u).addr;
    put32(self, 0u);
    put32(self + 8u, component);
    put32(component, sceneAddr);
    put32(component + 4u, childList);
    put32(childList, childList);
    put32(childList + 4u, childList);

    // The entry has no floating-point instructions; all caller FPU words must survive unchanged.
    const uint32_t f20 = floatBitsOf(env.ctx.f[20]);
    const uint32_t f21 = floatBitsOf(env.ctx.f[21]);
    const uint32_t f22 = floatBitsOf(env.ctx.f[22]);
    const auto result = invoke<&CScene_Slg_vfn_7>(env, guest, kAddr_CScene_Slg_vfn_7, gptr<void>(self), flags);

    // The deleting path returns the storage to the heap, which reuses the vtable slot.
    GA2T_CHECK(heapUsed() == ((flags & 1u) ? usedBeforeScene : usedWithScene));
    if (!(flags & 1u))
    {
        GA2T_CHECK(result == kData_Vt_Scene_t232);
        GA2T_CHECK(get32(self + 4u) == kData_Vt_Scene_t232);
    }
    GA2T_CHECK(get32(frameworkAddr + 0x20u) == 1u && get32(rootDataAddr + 0x18u) == 0xffffffffu);
    GA2T_CHECK(get32(kData_Word_C00090_HandleTable_t131) == root);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == f20 && floatBitsOf(env.ctx.f[21]) == f21 && floatBitsOf(env.ctx.f[22]) == f22);
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW439C01234()
{
    const auto previousEnvironment = ::ga2::g_env;
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        caseC01234(guest, 0u);
        caseC01234(guest, 1u);
        caseC01234(guest, 0x100u);
    }
    ::ga2::g_env = previousEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW439C01234);
}
GA2_END_DISC_NS
