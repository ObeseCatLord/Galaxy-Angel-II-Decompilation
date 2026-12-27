// C01641: exercise the manager's real constructors and allocation path on a seeded heap.
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t105.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj310=0x00900000u, root310=0x00920000u, color310=0x00921000u;
constexpr uint32_t fw310=0x00930000u, resource310=0x00950000u;
constexpr uint32_t sysWord310[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t rootWord310[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t fwWord310[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t resourceWord310[]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
void manager310(bool guest)
{
    Env e;
    if (!e.ok) return;
    e.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t pool=0x00a00000u, poolSize=0x40000u;
    std::memset(mem(pool),0,poolSize+0x40u);
    ::t36test::seedHeap(kData_Heap_Default, pool, poolSize);
    std::memset(mem(obj310),0xc3,0x1000u);
    std::memset(mem(root310),0,0x2200u);
    std::memset(mem(fw310),0,0x100u);
    std::memset(mem(resource310),0,0x200u);
    put32(resource310+0xa4u,1u); // C00651 rejects this state before opening a file.
    put32(rootWord310[GA2_DISC],root310);
    put32(root310+4u,color310);
    put32(fwWord310[GA2_DISC],fw310);
    put32(resourceWord310[GA2_DISC],resource310);
    put32(sysWord310[GA2_DISC],0u);
    constexpr uint32_t arg1=0x81234567u,arg2=0xfedcba98u;
    invoke<&Game_InitSlgManager_C01641>(e,guest,kAddr_Game_InitSlgManager_C01641,gptr<void>(obj310),arg1,arg2);
    GA2T_CHECK(get32(resource310+0xa4u)==1u);
    GA2T_CHECK(get32(sysWord310[GA2_DISC])==obj310);
    GA2T_CHECK(get32(color310+0x40u)==0xff000000u);
    GA2T_CHECK(get32(fw310+0x20u)==1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t argOff=0x164u, anchor=0x420u, matrix=0x4c0u, mgr=0x514u;
    constexpr uint32_t vtable[]={0x2d4df0u,0x2f14e8u,0x2d6938u,0x2ff678u,0x2f25a8u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t argOff=0x168u, anchor=0x4c8u, matrix=0x570u, mgr=0x5c4u;
    constexpr uint32_t vtable[]={0x2d4df0u,0x2f14e8u,0x2d6938u,0x2ff678u,0x2f25a8u};
#else
    constexpr uint32_t argOff=0x168u, anchor=0x428u, matrix=0x4d0u, mgr=0x524u;
    constexpr uint32_t vtable[]={0x2d4df0u,0x2f14e8u,0x2d6938u,0x2ff678u,0x2f25a8u};
#endif
    GA2T_CHECK(get32(obj310+8u)==vtable[GA2_DISC]);
    GA2T_CHECK(get32(obj310+argOff)==arg1);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(obj310+0x654u)==arg2);
#else
    GA2T_CHECK(get32(obj310+0x5a8u)==arg2);
#endif
#else
    GA2T_CHECK(get32(obj310+0x704u)==0xffffffffu);
#endif
    const uint32_t node=get32(obj310+anchor+4u);
    GA2T_CHECK(node>=pool && node<pool+poolSize);
    if (node>=pool && node<pool+poolSize) {
        GA2T_CHECK(get32(node+8u)==node && get32(node+12u)==node);
    }
    for (unsigned i=0;i<6;++i) {
        const uint32_t p=get32(obj310+mgr+4u*i);
        if (i==4) GA2T_CHECK(p==0u);
        else GA2T_CHECK(p>=pool && p<pool+poolSize);
    }
    for (unsigned i=0;i<16;++i) {
        const float want=(i%5u)==0u?1.f:0.f;
        GA2T_CHECK(get32(obj310+matrix+4u*i)==floatBitsOf(want));
    }
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW310Manager()
{
    const int before=::ga2test::counters().failures;
    manager310(false); manager310(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW310Manager);
}
GA2_END_DISC_NS
