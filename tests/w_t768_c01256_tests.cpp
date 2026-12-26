#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t213_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry[5]={0x149300u,0x14c568u,0x149b68u,0x14d960u,0x14d180u};
constexpr uint32_t kSelf=0x00a00000u,kModeObj=0x00a01000u,kListA=0x00a02000u,kListB=0x00a02100u;
constexpr uint32_t kModeSlot[5]={0x2cdb80u,0x2ea1b0u,0x2cf6a0u,0x2f82b0u,0x2eb260u};
constexpr uint32_t kObjectSlot[5]={0x2d4810u,0x2f0e64u,0x2d6310u,0x2feff4u,0x2f1f24u};
constexpr uint32_t kMovieSlot[5]={0x2d3d84u,0x2f0384u,0x2d5884u,0x2fe484u,0x2f1444u};
constexpr uint32_t kObjectSize[5]={0x84u,0x88u,0x84u,0x88u,0x88u};
constexpr uint32_t kMaskShadow= kData_SlotWords_7f8df0 + 0x20u;
constexpr uint32_t kManagerSeed=0x00a03000u,kMovieSeed=0x00a04000u,kMovieInner=0x00a04100u;

void base(Env &e,uint32_t mode,bool drawLists)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t181test::seedDefaultHeap();
    t213test::seedDraw();
    std::memset(mem(kSelf),0,0x100u);
    std::memset(mem(kModeObj),0,0x100u);
    put32(kModeSlot[GA2_DISC],kModeObj);
    put32(kModeObj+0x50u,mode);
    if(drawLists) {
        put32(kListA,kListA);put32(kListA+8u,kListA);
        put32(kListB,kListB);put32(kListB+8u,kListB);
        put32(kSelf+0x0cu,kListA);
        put32(kSelf+0x10u,kListB);
    }
    put64(kMaskShadow,0x1122334455667788ull);
}

void frameCheck(uint32_t entrySp)
{
    const uint32_t f=entrySp-0x20u;
    GA2T_CHECK(get64(f+0x00u)==pattern(16u));
    GA2T_CHECK(get64(f+0x08u)==pattern(17u));
    GA2T_CHECK(get64(f+0x10u)==pattern(18u));
    GA2T_CHECK(get64(f+0x18u)==kReturn);
}

void runCase(bool guest,uint32_t mode,bool drawLists,bool preexisting)
{
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;
    base(e,mode,drawLists);
    if(preexisting && mode==0u) {
        put32(kObjectSlot[GA2_DISC],kManagerSeed);
        put32(kManagerSeed+0x74u,0xffffffffu);
    }
    if(preexisting && mode==1u) {
        put32(kMovieSlot[GA2_DISC],kMovieSeed);
        put32(kMovieSeed+4u,kMovieInner);
        put32(kMovieInner+8u,0u);
        put32(kMovieInner+0x30u,0xabcdef01u);
    }
    const uint32_t sp=get(e.ctx,29u);
    invoke<&CScene_Adv_vfn_3>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf));
    GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
    frameCheck(sp);
    GA2T_CHECK((get64(kMaskShadow)>>32u)==0u);
    GA2T_CHECK(static_cast<uint32_t>(get64(kMaskShadow))==0x55667788u);
    if(mode==0u) {
        const uint32_t manager=get32(kObjectSlot[GA2_DISC]);
        GA2T_CHECK(manager!=0u);
        if(!preexisting) {
            GA2T_CHECK(manager!=0u && get32(manager+0x74u)==0xffffffffu);
            GA2T_CHECK(get32(manager+0u)!=0u);
            GA2T_CHECK(kObjectSize[GA2_DISC]==(GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2)?0x84u:0x88u));
        } else {
            GA2T_CHECK(manager==kManagerSeed && get32(manager+0x74u)==0xffffffffu);
        }
    } else {
        GA2T_CHECK(get32(kObjectSlot[GA2_DISC])==0u);
    }
    if(mode==1u) {
        const uint32_t movie=get32(kMovieSlot[GA2_DISC]);
        GA2T_CHECK(movie!=0u);
        const uint32_t inner=get32(movie+4u);
        GA2T_CHECK(inner!=0u && get32(inner+0x30u)==0u);
        if(preexisting) GA2T_CHECK(movie==kMovieSeed && inner==kMovieInner);
    } else {
        GA2T_CHECK(get32(kMovieSlot[GA2_DISC])==0u);
    }
}
} // namespace

int runW768C01256()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        runCase(guest,0u,false,false);
        runCase(guest,0u,true,true);
        runCase(guest,1u,false,false);
        runCase(guest,1u,false,true);
        runCase(guest,2u,false,false);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW768C01256);
}
GA2_END_DISC_NS
