// Synthetic HUD projection, selection, color and visibility checks.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t7.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_n5_b.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x940000, system=0x950000, scene=0x990000;
constexpr uint32_t target=0x9a0000, sceneData=0x9b0000, table=0x9c0000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t systemSlot=0x2f7070, sceneSlot=0x2fe2e8, stateSlot=0x2f8074;
constexpr uint32_t mode=0x4f0, targetOffset=0x5c4, systemState=0x5fc;
constexpr uint32_t active=0x3ec, count=0x208, screenCount=0x214, record=0x96c, pending=0x970;
constexpr uint32_t flags=0x748, slots=0xb24, matrix=0x570;
constexpr uint32_t lists[]={0x974,0xa04,0xa28,0xa4c,0xa70,0xadc,0xb00,0xab8,0xa94,0x998,0x9bc,0x9e0,0xb2c};
#else
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t systemSlot=0x2e8fbc, sceneSlot=0x2f01e8, stateSlot=0x2e9f84;
#else
constexpr uint32_t systemSlot=0x2ea06c, sceneSlot=0x2f12a8, stateSlot=0x2eb034;
#endif
constexpr uint32_t mode=0x450, targetOffset=0x524, systemState=0x554;
constexpr uint32_t active=0x3bc, count=0x204, screenCount=0x208, record=0x864, pending=0x868;
constexpr uint32_t flags=0x668, slots=0xa1c, matrix=0x4d0;
constexpr uint32_t lists[]={0x86c,0x8fc,0x920,0x944,0x968,0x9d4,0x9f8,0x9b0,0x98c,0x890,0x8b4,0x8d8,0xa24};
#endif
uint32_t cg(unsigned i) { return 0x970000+0x100*i; }
void setupHud()
{
    put32(kData_Word_7f8d60,0);
    put32(systemSlot,system);
    put32(system+mode,0);
    put32(stateSlot,0);
    put32(object+flags,0);
    put32(object+0x168,0);
    put32(object+0x16c,0);
    put32(object+0x174,0);
    put32(object+0x178,0);
    put32(sceneSlot,scene);
    put32(scene+0x1c,sceneData);
    put32(system+targetOffset,target);
    put32(system+systemState,0);
    put32(system+matrix+0x00,floatBitsOf(1.0f));
    put32(system+matrix+0x14,floatBitsOf(1.0f));
    put32(system+matrix+0x28,floatBitsOf(1.0f));
    put32(system+matrix+0x30,floatBitsOf(2048.0f));
    put32(system+matrix+0x34,floatBitsOf(2048.0f));
    put32(system+matrix+0x3c,floatBitsOf(1.0f));
    put32(target+0x3c,floatBitsOf(0.5f));
    put32(object+active,1);
    put32(object+count,2);
    put32(object+screenCount,1);
    put32(object+0x200,4);
    put32(object+record,0x9d0000);
    put32(object+pending,1);
    put32(object+0x1a8,floatBitsOf(1.0f));
    for(unsigned i=0;i<13;++i) {
        const uint32_t list=object+lists[i], ptr=0x980000+4*i;
        put32(list+4,ptr);
        put32(list+8,ptr+4);
        put32(list+0x10,0);
        put32(list+0x1c,0);
        put32(ptr,cg(i));
        put32(cg(i)+0x38,0x11223344u+i);
    }
    put32(object+slots,table);
    put32(object+slots+4,table);
    for(unsigned i=0;i<256;++i)
        *mem(kData_Table_2fe718+i)=static_cast<uint8_t>(i);
}
void hud374(bool guest)
{
    Env env;
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    setupHud();
    // The inactive path hides the nine primary lists and the main list.
    put32(object+active,0);
    for(unsigned i=0;i<13;++i) put32(object+lists[i]+0x1c,1);
    env.prepare();
    invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
    for(unsigned i=0;i<9;++i) GA2T_CHECK((get32(object+lists[i]+0x1c)&1u)==0);
    GA2T_CHECK((get32(object+lists[12]+0x1c)&1u)==0);
    for(unsigned i=9;i<12;++i) GA2T_CHECK((get32(object+lists[i]+0x1c)&1u)==1);
    GA2T_CHECK(!guest || env.preserved());

    // Project the origin through a translated matrix and finish the index table.
    setupHud();
#if GA2_DISC_IS(EIGOU_1)
    put32(object+0x178,4);
#else
    put32(object+0x16c,2);
#endif
    env.prepare();
    invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
    GA2T_CHECK(get32(object+0x1b0)==floatBitsOf(320.0f));
    GA2T_CHECK(get32(object+0x1b4)==floatBitsOf(240.0f));
    GA2T_CHECK((get32(object+lists[0]+0x1c)&1u)==1);
    GA2T_CHECK((get32(cg(0)+0x38)>>24)==127);
    // The final pass retains each list's own RGB while replacing alpha.
    GA2T_CHECK(get32(cg(0)+0x38)==0x7f223344u);
    GA2T_CHECK(get32(cg(1)+0x38)==0x7f223345u);
    GA2T_CHECK(get32(table)==0 && get32(table+4*128)==0x80000060u);
    GA2T_CHECK(get32(table+4*129)==0x8016ffffu);
    GA2T_CHECK(!guest || env.preserved());

    // A zero homogeneous coordinate leaves the previous screen position alone.
    setupHud();
    put32(system+matrix+0x3c,0);
    put32(object+0x1b0,floatBitsOf(17.0f));
    put32(object+0x1b4,floatBitsOf(19.0f));
    env.prepare();
    invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
    GA2T_CHECK(get32(object+0x1b0)==floatBitsOf(17.0f));
    GA2T_CHECK(get32(object+0x1b4)==floatBitsOf(19.0f));
    GA2T_CHECK((get32(object+lists[0]+0x1c)&1u)==0);
    GA2T_CHECK(!guest || env.preserved());

    // A projected point beyond the right edge is positioned but hidden.
    setupHud();
    put32(system+matrix+0x30,floatBitsOf(3000.0f));
    env.prepare();
    invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
    GA2T_CHECK(get32(object+0x1b0)==floatBitsOf(1272.0f));
    GA2T_CHECK((get32(object+lists[0]+0x1c)&1u)==0);
    GA2T_CHECK(!guest || env.preserved());

    // Mode 3 uses the auxiliary colors and skips the final index update.
    setupHud();
    put32(system+mode,3);
    put32(stateSlot,1);
    put32(object+flags,0xb00);
#if GA2_DISC_IS(EIGOU_1)
    put32(object+0x178,4);
#else
    put32(object+0x16c,2);
#endif
    for(unsigned i=0;i<1024;++i)
        put32(kData_Table1024Anchor+0x10+4*i,floatBitsOf(0.25f));
    env.prepare();
    invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
    GA2T_CHECK(get32(cg(10)+0x38)==0x50ff0000u);
    GA2T_CHECK(get32(cg(11)+0x38)==0xaab4ffffu);
    GA2T_CHECK(!guest || env.preserved());

    // The first color flag takes precedence when both flags are set.
    // Original branches: mugen-1 0x18dc0c/0x18dc3c, eigou-1
    // 0x1931f4/0x193224, eigou-2 0x18e72c/0x18e75c.
    struct ColorCase { uint32_t flags, rgb; };
    constexpr ColorCase colors[]={{0x100,0xff0000u},{0x200,0xffff00u},
                                   {0x300,0xff0000u}};
    for (uint32_t testMode : {0u,3u}) {
        for (const auto &c : colors) {
            setupHud();
            put32(system+mode,testMode);
            put32(stateSlot,testMode==3 ? 1 : 0);
            put32(object+flags,c.flags);
            for(unsigned i=0;i<1024;++i)
                put32(kData_Table1024Anchor+0x10+4*i,floatBitsOf(0.25f));
            env.prepare();
            invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
            const unsigned colorList=testMode==3 ? 10 : 3;
            GA2T_CHECK((get32(cg(colorList)+0x38)&0x00ffffffu)==c.rgb);
            GA2T_CHECK(!guest || env.preserved());
        }
    }

    // The selection list has six entries. Matching the system target selects
    // entry 5; a different target takes the disc's state/phase path.
    setupHud();
    put32(system+mode,3);
    put32(stateSlot,1);
    const uint32_t list=object+lists[2], entries=0x981000;
    put32(list+4,entries);
    put32(list+8,entries+24);
    for(unsigned i=0;i<6;++i) put32(entries+4*i,0x971000+0x100*i);
    env.prepare();
    invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
    GA2T_CHECK(get32(list+0x10)==5);
    put32(list+0x10,0);
    put32(object+0x168,7);
    put32(object+0x174,1);
    env.prepare();
    invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(list+0x10)==3);
#else
    GA2T_CHECK(get32(list+0x10)==2);
#endif
    GA2T_CHECK(!guest || env.preserved());

    // Exercise each selection result with six actual entries. On the two
    // table-driven discs an unhandled index must leave selection untouched.
    struct SelectionCase { uint32_t state, phase; int32_t expected; };
#if GA2_DISC_IS(EIGOU_1)
    constexpr SelectionCase cases[]={{0,0,3},{1,0,2},{2,0,1},{4,0,4}};
#else
    // Secondary jump-table entries use a different phase-zero selection on Eigou-2.
    constexpr int32_t secondaryZero=GA2_DISC_IS(EIGOU_2)?3:1;
    constexpr SelectionCase cases[]={{0,0,3},{0,1,2},{0,2,4},{1,0,3},
        {10,0,secondaryZero},{10,1,2},{10,2,4},
        {50,0,secondaryZero},{51,0,secondaryZero},{60,0,secondaryZero},{70,0,secondaryZero},
        {2,0,-1},{49,0,-1},{52,0,-1},{69,0,-1},{71,0,-1}};
#endif
    for(const auto &c:cases) {
        setupHud();
        put32(system+mode,3);
        put32(stateSlot,1);
        put32(object+0x168,7);
#if GA2_DISC_IS(EIGOU_1)
        put32(object+0x178,c.state);
#else
        put32(object+0x16c,c.state);
        put32(object+0x174,c.phase);
#endif
        const uint32_t selectionList=object+lists[2], selectionEntries=0x981000;
        put32(selectionList+4,selectionEntries);
        put32(selectionList+8,selectionEntries+24);
        put32(selectionList+0x10,0xffffffffu);
        for(unsigned i=0;i<6;++i) put32(selectionEntries+4*i,cg(20+i));
        env.prepare();
        invoke<&C02190>(env,guest,kAddr_C02190,gptr<void>(object));
        GA2T_CHECK(get32(selectionList+0x10)==static_cast<uint32_t>(c.expected));
        GA2T_CHECK(!guest || env.preserved());
    }
}
}
int runW374Hud()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) hud374(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW374Hud);
}
GA2_END_DISC_NS
#endif
