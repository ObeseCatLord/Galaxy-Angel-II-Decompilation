// Synthetic scene selection, event dispatch and staff roll state tests.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, scene=0x910000, child=0x920000,
    rows=0x930000, heap=0x940000, block=0x950000, table=0x970000,
    slots=0x980000, generations=0x990000, node=0x9a0000, mode=0x9b0000,
    entries=0x9c0000, manager=0x9d0000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t states[]{0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t modes[]{0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
void boot347(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void selection347(bool guest) {
    Env env; if(!env.ok) return;
    boot347(env);
    seedHeap(kData_Obj_DefaultHeap,block,0x40000);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    constexpr uint32_t flags=GA2_DISC_IS(ZETTAI)?4u:GA2_DISC_IS(EIGOU_2)?16u:12u;
    put32(child+flags,0x101);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t count=0x8c, list=0x90;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t count=0xb0, list=0xb4;
#else
    constexpr uint32_t count=0xc8, list=0xcc;
#endif
    put32(self+count,4); put32(self+list,rows);
    put32(rows,11); put32(rows+4,1); put32(rows+8,1);
    put32(rows+12,22); put32(rows+16,1); put32(rows+20,2);
    put32(rows+24,33); put32(rows+28,0); put32(rows+32,2);
    put32(rows+36,44); put32(rows+40,1); put32(rows+44,99);
    const auto result=static_cast<uint32_t>(invoke<&Game_SelectSceneWord_C01010>(
        env,guest,kAddr_Game_SelectSceneWord_C01010,gptr<void>(self)));
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(result==11 || result==22 || result==33 || result==44);
#else
    GA2T_CHECK(result==11 || result==22 || result==44);
#endif
    GA2T_CHECK(!guest || env.preserved());
    env.prepare();
    put32(self+count,1); put32(rows+8,1); put32(rows+4,1);
    put32(child+flags,0);
    const auto none=static_cast<uint32_t>(invoke<&Game_SelectSceneWord_C01010>(
        env,guest,kAddr_Game_SelectSceneWord_C01010,gptr<void>(self)));
    GA2T_CHECK(none==0xffffffffu);
    GA2T_CHECK(!guest || env.preserved());
    env.prepare();
    put32(child+flags,GA2_FAMILY_IS(A)?0x80u:0x100u);
    GA2T_CHECK(static_cast<uint32_t>(invoke<&Game_SelectSceneWord_C01010>(
        env,guest,kAddr_Game_SelectSceneWord_C01010,gptr<void>(self)))==11u);
    env.prepare();
    put32(rows,77); put32(rows+8,99);
    const auto only=static_cast<uint32_t>(invoke<&Game_SelectSceneWord_C01010>(
        env,guest,kAddr_Game_SelectSceneWord_C01010,gptr<void>(self)));
    GA2T_CHECK(only==77);
    GA2T_CHECK(!guest || env.preserved());
}
void entry347(bool guest) {
    Env env; if(!env.ok) return;
    boot347(env);
    put32(handles[GA2_DISC],table); put32(table+0xc,slots); put32(slots,self);
    put32(states[GA2_DISC],node); put32(node+0x54,1);
    const auto call=[&](int64_t key) {
        return static_cast<uint32_t>(invoke<&Game_ApplySceneEntry_C03943>(
            env,guest,kAddr_Game_ApplySceneEntry_C03943,gptr<void>(self),key));
    };
    GA2T_CHECK(call(-1)==0);
    env.prepare(); GA2T_CHECK(call(5)==0); // busy scene
    put32(node+0x54,0); put32(scenes[GA2_DISC],scene); put32(scene+0x1c,rows);
    put32(modes[GA2_DISC],mode);
    put32(mode+0x14,entries); put32(entries,1);
    put32(entries+0x10+4,5); put32(entries+0x10+0x54,entries+0x100);
    put32(entries+0x100,0); // matching record with no applicable flags
    env.prepare(); GA2T_CHECK(call(6)==0);
    env.prepare(); GA2T_CHECK(call(5)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void dispatch347(bool guest) {
    Env env; if(!env.ok) return;
    boot347(env);
    put32(handles[GA2_DISC],table); put32(table+4,slots); put32(table+8,slots+8);
    put32(table+0x14,generations); put32(generations+4,0); put32(slots+4,node);
    constexpr uint32_t managers[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    put32(managers[GA2_DISC],manager); put32(manager+8,1);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t dbSlots[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    put32(dbSlots[GA2_DISC],entries);
    put32(entries+8,rows); put32(rows+4,0); // empty resource map
#else
    constexpr uint32_t eventModes[]{0,0x2f0e68,0,0x2feff8,0x2f1f28};
    put32(eventModes[GA2_DISC],mode); put32(mode+0x18,1);
    constexpr uint32_t base=GA2_DISC_IS(EIGOU_1)?0xb0:0x90;
    constexpr uint32_t slot=GA2_DISC_IS(EIGOU_1)?5:3;
    for(unsigned i=0;i<6;++i) put32(node+base+8*i,0xffffffffu);
    put32(node+base+8*slot,7); put32(node+base+8*slot+4,12);
#endif
    invoke<&Game_DispatchInterfaceEvent_C03616>(env,guest,kAddr_Game_DispatchInterfaceEvent_C03616,
        gptr<void>(self),uint64_t(7),int32_t(12),uint64_t(0));
#if !GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(node+base+8*slot)==7 && get32(node+base+8*slot+4)==12);
#endif
    GA2T_CHECK(get32(managers[GA2_DISC])==manager && get32(handles[GA2_DISC])==table);
    GA2T_CHECK(!guest || env.preserved());
}
void staff347(bool guest) {
    Env env; if(!env.ok) return;
    boot347(env);
    put32(self+0x60,0); put32(self+0x64,0xffffffffu); put32(self+0x54,0x1234);
    invoke<&Game_ConfigureStaffRoll_C04208>(env,guest,kAddr_Game_ConfigureStaffRoll_C04208,
        gptr<void>(self),int64_t(0x100000001ll));
    GA2T_CHECK(get32(self+0x54)==0x1234); // full width mode is neither 0 nor 1
    env.prepare();
    invoke<&Game_ConfigureStaffRoll_C04208>(env,guest,kAddr_Game_ConfigureStaffRoll_C04208,
        gptr<void>(self),int64_t(1));
    GA2T_CHECK(get32(self+0x54)==0x1234 && get32(self+0x64)==0xffffffffu);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW347Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        selection347(guest); entry347(guest); dispatch347(guest); staff347(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW347Functions);
}
GA2_END_DISC_NS
