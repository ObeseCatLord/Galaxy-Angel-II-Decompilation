#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t unit=0x900000, scene=0x910000, selected=0x920000;
constexpr uint32_t target=0x930000, vtable=0x940000;
void enemy397(bool guest, uint32_t mode, uint32_t active, uint32_t targetFlag, int32_t health, bool reselect=false)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_DISC_IS(ZETTAI)
    put32(0x2cca6c,scene);
#else
    put32(0x2ce58c,scene);
#endif
    const uint32_t index=reselect ? 1u : 3u;
    put32(scene+0x544,index); put32(scene+0x174+4*index,selected);
    put32(selected+0x2fc,reselect ? unit : 0u);
    put32(selected+0x5ec,5);
    put32(unit+0x2f0,active); put32(unit+0x2f4,mode);
    put32(unit+0x2f8,0x1234); put32(unit+0x2fc,target); put32(unit+0x1fc,0x5678);
    put32(unit+8,vtable); put16(vtable+0x28,static_cast<uint16_t>(-8));
    put32(vtable+0x2c,stubAddress(0));
    put32(target+0x364,targetFlag); put32(target+0x1d0,static_cast<uint32_t>(health));
    invoke<&CUnitEnemy_vfn_4>(env,guest,kAddr_CUnitEnemy_vfn_4,gptr<void>(unit),0.25f);
    const bool callback=active==1 && mode==2 && targetFlag!=0 && health>0;
    if (callback) {
        GA2T_CHECK(stubs().seen.size()==1);
        if(stubs().seen.size()==1) {
            GA2T_CHECK(stubs().seen[0].a0==unit-8);
            GA2T_CHECK(stubs().seen[0].a1==scene+4*index);
            GA2T_CHECK(stubs().seen[0].f12==0x3e800000);
            GA2T_CHECK(stubs().seen[0].f20==0x3e800000);
        }
        GA2T_CHECK(get32(unit+0x2f4)==2);
        GA2T_CHECK(get32(unit+0x2fc)==target);
    } else if(active==1 && (mode==2 || mode==3)) {
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(get32(unit+0x2f4)==0);
        GA2T_CHECK(get32(unit+0x2f8)==0);
        GA2T_CHECK(get32(unit+0x2fc)==unit);
        GA2T_CHECK(get32(unit+0x1fc)==0);
    } else {
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(get32(unit+0x2f4)==mode);
        GA2T_CHECK(get32(unit+0x2fc)==target);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW397Enemy()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for (bool guest : {false,true}) {
        enemy397(guest,2,1,1,8);
        enemy397(guest,2,1,1,8,true);
        enemy397(guest,2,1,0,8);
        enemy397(guest,2,1,1,0);
        enemy397(guest,3,1,0,8);
        enemy397(guest,2,0,1,8);
        enemy397(guest,12,1,1,8);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW397Enemy);
}
GA2_END_DISC_NS
