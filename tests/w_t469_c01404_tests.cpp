#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t181_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t kFrameworkSlot[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kSceneVtable[]{0x2d3c68u,0x2f0268u,0x2d5768u,0x2fe368u,0x2f1328u};
constexpr uint32_t kTempVtable[]{0x2d4b28u,0x2f1178u,0x2d6628u,0x2ff308u,0x2f2238u};
constexpr uint32_t kEntry[]{0x154e48u,0x158d60u,0x155740u,0x15ad28u,0x159bd0u};
constexpr uint32_t kFramework=0x00930000u;
void scene(bool guest,bool nested,bool deleteSelf)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    seedDefaultHeap();
    seedCgPool();
    put32(kFrameworkSlot[GA2_DISC],kFramework);
    std::memset(mem(kFramework),0,0x80u);
    put32(kFramework+0x1cu,0x11223344u);
    put32(kData_Word_FontRefs_t173,2u);

    const uint32_t emptyBytes=heapUsed();
    const uint32_t initialBlocks=get32(kData_Heap_t181+0x38u);
    const uint32_t self=C00059(0x100u).addr;
    std::memset(mem(self),0,0x100u);
    const uint32_t selfBytes=heapUsed();
    uint32_t owned=0u, list=0u, node=0u;
    if(nested)
    {
        owned=C00059(0x40u).addr;
        std::memset(mem(owned),0,0x40u);
        list=C00059(0x20u).addr;
        node=cgNode(1u);
        std::memset(mem(list),0,0x20u);
        std::memset(mem(node),0,0x40u);
        put32(list,node); put32(list+4u,node);
        put32(node,list); put32(node+4u,list); put32(node+8u,3u);
        put32(owned,list); put32(owned+4u,node);
        put32(self+8u,owned);
    }
    put32(self+4u,0xabcdef01u);
    put32(self+0xcu,0x76543210u);
    const uint32_t heapBefore=heapUsed();
    (void)invoke<&CScene_MatTest_vfn_7>(env,guest,kEntry[GA2_DISC],gptr<void>(self),
                                         static_cast<uint64_t>(deleteSelf?1u:0u));
    GA2T_CHECK(get32(kFrameworkSlot[GA2_DISC])==kFramework);
    // Freed payloads can be reused for heap links. Check exact live bytes instead.
    GA2T_CHECK(heapUsed()==(deleteSelf?emptyBytes:selfBytes));
    if(!deleteSelf) GA2T_CHECK(get32(self+4u)==kSceneVtable[GA2_DISC]);
    GA2T_CHECK(get32(kFramework+0x1cu)==0x76543210u);
    GA2T_CHECK(get32(kData_Word_FontRefs_t173)==1u);
    if(!deleteSelf) GA2T_CHECK(get32(self+8u)==0u);
    if(nested)
    {
        GA2T_CHECK(get32(kData_Heap_t181+0x38u)==initialBlocks+(deleteSelf?0u:1u));
        GA2T_CHECK(freedCg()==std::vector<uint32_t>{node});
        GA2T_CHECK(heapUsed()<heapBefore);
    }
    else
        GA2T_CHECK(get32(self+8u)==0u);
    if(!deleteSelf)
    {
        const uint32_t sp=kStack-0x30u;
        GA2T_CHECK(get64(sp)==pattern(16u)&&get64(sp+8u)==pattern(17u));
        GA2T_CHECK(get64(sp+0x10u)==pattern(18u)&&get64(sp+0x18u)==pattern(19u));
        GA2T_CHECK(get64(sp+0x20u)==pattern(20u)&&get64(sp+0x28u)==kReturn);
    }
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get(env.ctx,29u)==kStack);
}
}
int runW469C01404()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true})
    {
        scene(guest,false,false);
        scene(guest,true,false);
        scene(guest,true,true);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW469C01404);
}
GA2_END_DISC_NS
