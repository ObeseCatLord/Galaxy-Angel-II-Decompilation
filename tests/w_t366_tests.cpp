// Synthetic scene diagnostics and scene state fixtures.
#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"
#include "w_t172_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, scene=0x910000, root=0x920000, views=0x930000,
    view=0x940000, lights=0x950000, framework=0x960000, textures=0x970000,
    packet=0x980000, manager=0x990000, table=0x9a0000, transforms=0x9b0000;
constexpr uint32_t roots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t counters[]{0x2cdb18,0x2ea148,0x2cf638,0x2f8248,0x2eb1f8};
constexpr uint32_t windows[]{0x2b6590,0x2d2a90,0x2b8090,0x2e0b10,0x2d3b10};
void diagnostics366(bool guest)
{
    Env env;
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    auto run=[&] {
        invoke<&C03939>(env,guest,kAddr_C03939,gptr<void>(object));
    };
    put32(object+0x74,0xffffffff);
    put32(counters[GA2_DISC],99);
    run();
    GA2T_CHECK(get32(counters[GA2_DISC])==99);
    put32(object+0x74,0); put32(object+4,1);
    run();
    GA2T_CHECK(get32(counters[GA2_DISC])==99);
    put32(object+4,0); put32(object+0x10,scene);
    put32(roots[GA2_DISC],manager); put32(manager+0xc,table);
    put32(scene+0x14,1); put32(table+4,transforms);
    put32(transforms,floatBitsOf(1.f)); put32(transforms+4,floatBitsOf(2.f));
    put32(transforms+8,floatBitsOf(3.f));
    put32(windows[GA2_DISC]+0x14,0);
    // The renderer still runs when the two diagnostic words differ.
    constexpr uint32_t diagnostic[]{0x2b6610,0x2d2b10,0x2b8110,0x2e0b90,0x2d3b90};
    put32(diagnostic[GA2_DISC],1); put32(diagnostic[GA2_DISC]+4,2);
    put32(roots[GA2_DISC],root); put32(root+0xc,views); put32(root+8,lights);
    put32(views,view); put32(view+0xc0,floatBitsOf(1.f)); put32(view+0xc4,floatBitsOf(1.f));
    put32(frameworks[GA2_DISC],framework);
    constexpr uint32_t width=GA2_FAMILY_IS(A)?0xb4:0xb8;
    put32(framework+width,640); put32(framework+width+4,448);
    t172test::openPacketState(packet);
    put32(Axl_GetStateMember().addr+8,640); put32(Axl_GetStateMember().addr+0xc,448);
    // The root is also the manager; its transform table lives at +0xc.
    put32(root+0xc,table); put32(table,view); put32(table+0x18,0);
    put32(table+4,transforms); put32(scene,0);
    // View one shares the transform object. Its virtual table pointer lives at +0xc8.
    put32(transforms+0xc0,floatBitsOf(1.f)); put32(transforms+0xc4,floatBitsOf(1.f));
    vtableSlot(transforms+0xc8,0x9c0000,0x18,0,stubAddress(0));
    put32(kData_BlockTable_7f96e8+0x2004,0);
    put16(kData_BlockTable_7f96e8+0x2008,2);
    put16(kData_BlockTable_7f96e8+0x200a,0x100);
    put16(kData_BlockTable_7f96e8+0x200c,2);
    put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
    put32(kData_NodeList_7fb700+4,kData_NodeList_7fb700);
    AxlFixedMemPool_Init(gptr<void>(kData_TexPool),textures,0x60*8,0x60);
    put32(counters[GA2_DISC]+4,99);
    run();
    GA2T_CHECK(get32(counters[GA2_DISC])==0 && get32(counters[GA2_DISC]+4)==0);
    GA2T_CHECK(get32(table+0x18)==1 && stubs().seen.size()==1 && stubs().seen[0].a0==transforms);
    // Matching words also exercise the conversion path with the text window disabled.
    put32(diagnostic[GA2_DISC]+4,1);
    put32(counters[GA2_DISC]+4,99);
    run();
    GA2T_CHECK(get32(counters[GA2_DISC]+4)==0 && stubs().seen.size()==1);
    GA2T_CHECK(!guest || env.preserved());
}
}

#if GA2_FAMILY_IS(A)
namespace {
void unitScene366(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t unit=0x900000, current=0x910000;
    // Range 10 with a valid current record skips the reset; the vector constant is still written.
    put32(unit+0x168,10); put32(unit+0x664,current);
    put32(current+0x94,3); put32(current+0x98,1);
    put32(unit+0x1e0,1); put32(unit+0x1dc,0xffffffffu);
    put32(unit+0x160,0); put32(unit+0x2f4,6);
    put32(unit+0x1cc,1); put32(unit+0x1d0,1); put32(unit+0x1d8,1);
    invoke<&C06884>(env,guest,kAddr_C06884,0.25f,gptr<void>(unit));
    GA2T_CHECK(get32(unit+0x1dc)==0);
    GA2T_CHECK(get32(unit+0x740)==0 && get32(unit+0x744)==0 && get32(unit+0x748)==0);
    GA2T_CHECK(get32(unit+0x74c)==0x3f800000u);
    // An inactive unit leaves its timer untouched even with a negative value.
    put32(unit+0x1e0,0); put32(unit+0x1dc,0xffffffffu); put32(unit+0x26c,0);
    invoke<&C06884>(env,guest,kAddr_C06884,0.5f,gptr<void>(unit));
    GA2T_CHECK(get32(unit+0x1dc)==0xffffffffu);
    // With no candidate records, a unit outside the current scene still integrates its motion.
    constexpr uint32_t scene=0x920000;
    constexpr uint32_t sceneSlots[]{0x2cca6c,0,0x2ce58c,0,0};
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x544,11);
    put32(unit+0x1dc,1); put32(unit+0x26c,0);
    put32(unit+0x160,1); put32(unit+0x2f4,6); put32(unit+0x5ec,7);
    put32(unit+0x180,floatBitsOf(1.f)); put32(unit+0x184,0); put32(unit+0x188,0);
    put32(unit+0x18c,floatBitsOf(1.f)); put32(unit+0x190,floatBitsOf(2.f));
    put32(unit+0x1a8,floatBitsOf(3.f)); put32(unit+0x1b0,floatBitsOf(4.f));
    put32(unit+0x1b4,floatBitsOf(100.f)); put32(unit+0x1b8,floatBitsOf(2.f));
    vtableSlot(unit+8,0x930000,0x20,0,stubAddress(0));
    put32(unit+0x264,123);
    invoke<&C06884>(env,guest,kAddr_C06884,0.25f,gptr<void>(unit));
    GA2T_CHECK(get32(unit+0x320)==floatBitsOf(1.f));
    GA2T_CHECK(get32(unit+0x180)==floatBitsOf(7.f));
    GA2T_CHECK(get32(unit+0x1b0)==floatBitsOf(4.5f));
    GA2T_CHECK(get32(unit+0x264)==0);
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==unit);
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a1==0x50u);
    GA2T_CHECK(get32(unit+0x1ac)==floatBitsOf(3.f));
    GA2T_CHECK(!guest || env.preserved());
    // A stopped unit keeps its previous position and still clamps a falling scale.
    put32(unit+0x24c,1); put32(unit+0x1a8,0); put32(unit+0x1e0,0);
    put32(unit+0x1b8,floatBitsOf(-4.f)); put32(unit+0x1b4,floatBitsOf(4.f));
    put32(unit+0x1ac,floatBitsOf(17.f)); put32(unit+0x320,floatBitsOf(-9.f));
    env.prepare();
    invoke<&C06884>(env,guest,kAddr_C06884,0.25f,gptr<void>(unit));
    GA2T_CHECK(get32(unit+0x320)==floatBitsOf(-9.f) && get32(unit+0x180)==floatBitsOf(7.f));
    GA2T_CHECK(get32(unit+0x1b0)==floatBitsOf(4.f) && get32(unit+0x1ac)==0);
    GA2T_CHECK(stubs().seen.size()==1);
    GA2T_CHECK(!guest || env.preserved());
    // A valid opposing unit points back at this one before the scan reaches its end.
    constexpr uint32_t other=0x950000u, index=13u;
    // The main unit is elsewhere. Steering and separation still run for this unit.
    put32(unit+0x6a8u,unit);
    put32(unit+0x180u,0); put32(unit+0x184u,0); put32(unit+0x188u,0);
    constexpr uint32_t handle=0x960000u;
    put32(other+0x62cu,handle); put32(handle+0x24u,handle+0x80u);
    put32(handle+0x44u,handle+0x60u); put32(handle+0x50u,1);
    put32(handle+0x64u,handle+0x70u); put32(handle+0x70u,2);
    put32(handle+0x88u,handle+0x90u); put32(handle+0x94u,handle+0xa0u);
    put32(handle+0xc0u,handle+0x100u);
    put32(other+0x180u,floatBitsOf(30.f)); put32(other+0x188u,floatBitsOf(40.f));
    put32(scene+0x174u+4u*index,other);
    put32(other+0x168u,1u); put32(other+0x364u,1u); put32(other+0x2fcu,unit);
    constexpr uint32_t pending=unit+0x374u+4u*index, elapsed=unit+0x4b0u+4u*index;
    put32(pending,1); put32(elapsed,0);
    env.prepare();
    invoke<&C06884>(env,guest,kAddr_C06884,0.0625f,gptr<void>(unit));
    GA2T_CHECK(get32(elapsed)==floatBitsOf(0.0625f) && get32(pending)==1 && get32(unit+0x610u)==1);
    put32(unit+0x24cu,0);
    env.prepare();
    invoke<&C06884>(env,guest,kAddr_C06884,0.25f,gptr<void>(unit));
    GA2T_CHECK(get32(elapsed)==0 && get32(pending)==0 && get32(unit+0x610u)==1);
    GA2T_CHECK(get32(unit+0x368u)==1u);
    if(guest) GA2T_CHECK(env.ctx.vu0_q==50.f);
    GA2T_CHECK(stubs().seen.size()==2 && stubs().seen[1].a1==scene+4u*index);
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif

int runW366Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1)
        {
            Env env;
            if(env.ok) {
                clearArena();
                env.prepare();
                constexpr uint32_t offset=GA2_DISC_IS(EIGOU_1)?0x178u:0x174u;
                put32(object+offset+12u,view);
                GA2T_CHECK(invoke<&Game_GetTableWord174>(env,guest,kAddr_Game_GetTableWord174,gptr<void>(object),3)==view);
                if(guest) GA2T_CHECK(get(env.ctx,5u)==object+12u);
            }
        }
#endif
        diagnostics366(guest);
#if GA2_FAMILY_IS(A)
        unitScene366(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW366Functions);
}
GA2_END_DISC_NS
