// Synthetic empty-resource dialog setup and per-disc display modes.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t166.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void dialog400(bool guest,uint32_t style,uint32_t skip, bool aliasStyle=false, bool aliasArgument=false, bool aliasEvent=false)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t frame=kStack-(GA2_FAMILY_IS(B)?0x70u:0x80u);
    const uint32_t owner=aliasArgument ? kStack-(GA2_DISC_IS(EIGOU_1)?0x98u:0x74u) : 0x900000u;
    constexpr uint32_t db=0x910000, header=0x920000, table=0x930000;
    constexpr uint32_t eventMgr=0x940000, interfaceMgr=0x950000, slots=0x960000, gen=0x970000;
    constexpr uint32_t event=0x980000, display=0x990000, image=0x9a0000, panel=0x9b0000;
    constexpr uint32_t text=0x9c0000, slotMgr=0x9e0000;
    const uint32_t textObj=aliasStyle ? frame+(GA2_FAMILY_IS(B)?0xcu:0x10u)-0x1c08u :
                           aliasEvent ? frame+0xcu-0x1c08u : 0x9d0000u;
    constexpr uint32_t textOffset=GA2_FAMILY_IS(A)?0xd3:GA2_DISC_IS(EIGOU_1)?0xff:0xd7;
    constexpr uint32_t nameOffset=GA2_FAMILY_IS(A)?0xa0:GA2_DISC_IS(EIGOU_1)?0xcc:0xa4;
    constexpr uint32_t objectOffset=GA2_FAMILY_IS(A)?0x67c:GA2_DISC_IS(EIGOU_1)?0x6a8:0x680;
    constexpr uint32_t modeOffset=GA2_FAMILY_IS(A)?0x88:GA2_DISC_IS(EIGOU_1)?0xb4:0x8c;
    put32(kData_Ptr_ResourceDb_C04209_t166,db); put32(db+8,header); put32(header+4,0);
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_EventMode_t104,eventMgr);
    put32(kData_Ptr_InterfaceMgr_t104,interfaceMgr); put32(kData_Ptr_ActivateSlotMgr_t104,slotMgr);
    put32(table+4,slots); put32(table+8,slots+16); put32(table+0x14,gen);
    for (uint32_t i=0;i<4;++i) put32(gen+4*i,1);
    put32(slots,event); put32(slots+4,display); put32(slots+8,image); put32(slots+12,panel);
    put32(eventMgr+0x18,0x10000); put32(interfaceMgr+0x14,0x10001);
    put32(interfaceMgr+0xc,0x10002); put32(interfaceMgr+0x10,0x10003);
    put32(owner+0x48,0x40); put32(owner+0x6c,23); put32(owner+objectOffset,textObj);
    if (aliasEvent) { // A found slot, with an active object on the initially resolved event.
        constexpr uint32_t effect=0x9f0000;
        put32(event+0x50,effect); put32(effect+8,0xffffffffu); put32(effect+0x70,1);
    }
    put32(textObj+0x1c18,floatBitsOf(1.f));
    ::ga2::store<uint8_t>(text,0); ::ga2::store<uint8_t>(owner+nameOffset,0xff);
    env.prepare();
    if (aliasStyle) {
#if GA2_FAMILY_IS(B)
        set(env.ctx,16,pattern(16)&0xffffffff00000000ull); set(env.ctx,17,0); set(env.ctx,18,0);
#else
        set(env.ctx,16,0); set(env.ctx,17,pattern(17)&0xffffffff00000000ull);
#endif
    }
    if (aliasEvent) set(env.ctx,16,0);
    if (aliasArgument) {
#if GA2_DISC_IS(EIGOU_1)
        set(env.ctx,18,0x0000000100000050ull); set(env.ctx,22,0xffffffff00000016ull);
        set(env.ctx,23,0x0000000100000022ull); set(env.ctx,30,0xffffffff00000000ull);
#else
        set(env.ctx,22,(pattern(22)&0xffffffff00000000ull)|0x50u);
        set(env.ctx,23,(pattern(23)&0xffffffff00000000ull)|1u);
#endif
    }
    uint64_t saved[10]; for(unsigned i=0;i<8;++i) saved[i]=get(env.ctx,16+i);
    saved[8]=get(env.ctx,30); saved[9]=get(env.ctx,31);
    const float savedF20=env.ctx.f[20];
    if (guest) {
        set(env.ctx,4,owner); set(env.ctx,5,12); set(env.ctx,6,aliasArgument?1:0); set(env.ctx,7,34);
        set(env.ctx,8,style); set(env.ctx,9,text); set(env.ctx,10,0xffffffffffffffffull);
        set(env.ctx,11,aliasArgument && GA2_DISC_IS(EIGOU_1)?kReturn:0x1234);
        put64(kStack,1); put64(kStack+8,0x11223344); put64(kStack+16,0x55667788); put64(kStack+24,skip);
        if (aliasArgument) { put32(owner+0x48,0x50); put32(owner+0x6c,GA2_DISC_IS(EIGOU_1)?0xffffffffu:23u); }
        env.ctx.f[12]=0.5f; env.ctx.pc=kAddr_C03597;
        ::ga2::abi::callin<&C03597,0u>(::ga2::g_arena,&env.ctx,&env.scope.runtime);
    } else {
        env.ctx.pc=0x400100;
        C03597(gptr<void>(owner),12,0,34,style,gptr<const uint8_t>(text),-1,0x1234,1,0x11223344,0x55667788,skip,0.5f);
    }
    if (aliasArgument) {
        GA2T_CHECK(get32(owner+(GA2_DISC_IS(EIGOU_1)?0x6acu:0x684u))==(GA2_DISC_IS(EIGOU_1)?0xffffffffu:23u));
#if GA2_FAMILY_IS(B)
        // owner+0x48 is the upper word of saved s6. Setting flag 0x10 changes the restored value.
        saved[6] |= uint64_t{0x10} << 32;
        GA2T_CHECK(get32(owner+0x48)==(pattern(22)>>32 | 0x10u));
#endif
        for(unsigned i=0;i<8;++i) GA2T_CHECK(get(env.ctx,16+i)==saved[i]);
        GA2T_CHECK(get(env.ctx,30)==saved[8] && get(env.ctx,31)==saved[9]);
        GA2T_CHECK(floatBitsOf(env.ctx.f[20])==floatBitsOf(savedF20));
        return;
    }
    if (aliasStyle || aliasEvent) {
        GA2T_CHECK(get32(owner+modeOffset)==(aliasEvent?1u:GA2_DISC_IS(EIGOU_1)?6u:4u));
        GA2T_CHECK(get32(owner+modeOffset+4)==0);
        for(unsigned i=0;i<8;++i) GA2T_CHECK(get(env.ctx,16+i)==saved[i]);
        GA2T_CHECK(get(env.ctx,30)==saved[8] && get(env.ctx,31)==saved[9]);
        GA2T_CHECK(floatBitsOf(env.ctx.f[20])==floatBitsOf(savedF20));
        return;
    }
    const uint32_t masked=style&(GA2_DISC_IS(EIGOU_1)?7u:3u);
    uint32_t expected;
#if GA2_DISC_IS(EIGOU_1)
    expected=masked==3?12u:(masked==2 || masked==4)?13u:6u;
#else
    expected=masked==3?10u:masked==2?11u:4u;
#endif
    GA2T_CHECK(get32(owner+0x6c)==0xffffffff && get32(owner+0x70)==34);
    GA2T_CHECK(get32(owner+0x78)==style && get32(owner+0x7c)==0xffffffff && get32(owner+0x80)==0x1234);
    GA2T_CHECK(get32(owner+0x48)==0x50 && get32(owner+0x4c)==1);
    GA2T_CHECK(get32(owner+modeOffset)==expected && get32(owner+modeOffset+4)==(masked==1));
    GA2T_CHECK(::ga2::load<uint8_t>(owner+nameOffset)==0 && ::ga2::load<uint8_t>(owner+textOffset)==0);
    GA2T_CHECK(get32(textObj+0x1c18)==0 && get32(textObj+0x1c08)==0);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(owner+0x6ac)==0x55667788 && get32(owner+0x6b0)==0x11223344);
#elif GA2_FAMILY_IS(B)
    GA2T_CHECK(get32(owner+0x684)==0x55667788 && get32(owner+0x688)==0x11223344);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW400Dialog()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) for(uint32_t style:{0u,1u,2u,3u,4u})
        for(uint32_t skip:{0u,1u}) dialog400(guest,style,skip);
    dialog400(true,3,1,true);
#if !GA2_FAMILY_IS(A)
    dialog400(true,0,1,false,true);
#endif
#if GA2_DISC_IS(EIGOU_1)
    dialog400(true,0,1,false,false,true);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW400Dialog);
}
GA2_END_DISC_NS
