#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t12.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void small395(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    constexpr uint32_t object=0x900000u, slots=0x910000u, target=0x920000u;
    constexpr uint32_t stateOffset=GA2_FAMILY_IS(A)?0x16cu:0x170u;
    put32(kData_Word_2cca70, slots);
    put32(slots+0x14,4); put32(slots+0x18,1);
    put32(slots+0x30,floatBitsOf(0.5f));
    put32(object+stateOffset, 0x12345678u);
    invoke<&C01687>(env, guest, kAddr_C01687, gptr<void>(object), 0.375f);
    GA2T_CHECK(get32(object+stateOffset)==6);
    GA2T_CHECK(get32(slots+0x14)==4 && get32(slots+0x30)==floatBitsOf(0.875f));
    constexpr uint32_t turnLimits[]{0x2cd8e8,0x2e9ee8,0x2cf408,0x2f7fd8,0x2eaf98};
    put32(turnLimits[GA2_DISC],0x3f800000u); put32(turnLimits[GA2_DISC]+4,0xbf800000u);
    // A time above the upper limit takes the callee's return for both targets.
    invoke<&C02061>(env, guest, kAddr_C02061, 3.25f,
                    gptr<void>(object), gptr<void>(target));
    GA2T_CHECK(get32(object+stateOffset)==6);
    // Both stored targets face the supplied position, so both must be updated.
    constexpr uint32_t first=0x930000u, second=0x940000u, anchor1=0x950000u, anchor2=0x960000u;
    constexpr uint32_t pairOffset=GA2_FAMILY_IS(A)?0x9b0u:GA2_DISC_IS(EIGOU_1)?0xba0u:0xaa0u;
    constexpr uint32_t position=GA2_FAMILY_IS(A)?0x180u:0x190u;
    constexpr uint32_t index=GA2_FAMILY_IS(A)?0x620u:GA2_DISC_IS(EIGOU_1)?0x760u:0x680u;
    constexpr uint32_t active=GA2_FAMILY_IS(A)?0x338u:GA2_DISC_IS(EIGOU_1)?0x398u:0x378u;
    constexpr uint32_t timer=GA2_FAMILY_IS(A)?0x1e8u:GA2_DISC_IS(EIGOU_1)?0x228u:0x21cu;
    put32(object+pairOffset,first); put32(object+pairOffset+4,second);
    put32(first+0x48,anchor1); put32(second+0x48,anchor2);
    put32(target+position,floatBitsOf(2.f));
    for (uint32_t anchor : {anchor1,anchor2}) {
        put32(anchor+position+0x10,floatBitsOf(1.f));
        put32(anchor+index,0xffffffffu); put32(anchor+timer,17);
    }
    invoke<&C02061>(env,guest,kAddr_C02061,0.f,gptr<void>(object),gptr<void>(target));
    GA2T_CHECK(get32(first+0x4c)==target && get32(first+0xa0)==1);
    GA2T_CHECK(get32(second+0x4c)==target && get32(second+0xa0)==1);
    GA2T_CHECK(get32(anchor1+active)==1 && get32(anchor1+timer)==0);
    GA2T_CHECK(get32(anchor2+active)==1 && get32(anchor2+timer)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW395Small()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true}) small395(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW395Small);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void command395(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
    constexpr uint32_t self=0x900000u, framework=0x910000u, controls=0x920000u;
    constexpr uint32_t table=0x930000u, event=0x940000u, handleTable=0x950000u, words=0x960000u;
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,controls);
    put32(controls+0x48,table); put32(handles[GA2_DISC],handleTable); put32(events[GA2_DISC],event);
    put32(words,0x00560012); put32(words+4,0x2468);
    put32(words+8,0x00110031); put32(words+12,0x1357);
    put32(words+16,0xffffffffu); put32(words+20,0x9876);
    auto run=[&](int64_t opcode,int64_t count) {
        return invoke<&C03766>(env,guest,kAddr_C03766,gptr<void>(self),uint64_t(0),uint64_t(1),opcode,count,gptr<const uint32_t>(words));
    };
    GA2T_CHECK(run(0x18,0)==4);
    GA2T_CHECK(run(0x1a,0)==4);
    GA2T_CHECK(run(0x19,6)==1);
    constexpr uint32_t frameSize=GA2_FAMILY_IS(A)?0x90u:GA2_DISC_IS(EIGOU_1)?0xd0u:0xa0u;
    const uint32_t sp=kStack-frameSize;
    GA2T_CHECK(get32(sp)==0 && get32(sp+4)==0x12 && get32(sp+8)==0x56);
    GA2T_CHECK(get32(sp+12)==0x2468 && get32(sp+16)==10);
    GA2T_CHECK(get32(sp+0x14)==(GA2_DISC_IS(EIGOU_1)?2u:1u));
    GA2T_CHECK(get32(sp+0x18)==0x31 && get32(sp+0x1c)==0x11);
    GA2T_CHECK(get32(sp+0x28)==(GA2_DISC_IS(EIGOU_1)?4u:2u));
    GA2T_CHECK(get32(sp+0x2c)==0xffffffffu && get32(sp+0x30)==0);
    // Single-record command 0x1a uses slot 2 on Eigou-1 and slot 1 elsewhere.
    GA2T_CHECK(run(0x1a,4)==1);
    GA2T_CHECK(get32(sp)==(GA2_DISC_IS(EIGOU_1)?2u:1u));
    GA2T_CHECK(get32(sp+4)==0x12 && get32(sp+8)==0x56);
    GA2T_CHECK(get32(sp+12)==0x2468 && get32(sp+16)==0x1357);
#if GA2_DISC_IS(EIGOU_1)
    // Eigou-1 command 0x70 uses five consecutive slots rather than three even slots.
    put32(words+24,0x00220044); put32(words+28,0x5678);
    put32(words+32,0x00330055); put32(words+36,0x6789);
    GA2T_CHECK(run(0x70,10)==1);
    GA2T_CHECK(get32(sp+0x14)==1 && get32(sp+0x28)==2);
    GA2T_CHECK(get32(sp+0x3c)==3 && get32(sp+0x50)==4);
    GA2T_CHECK(get32(sp+0x54)==0x55 && get32(sp+0x58)==0x33);
    GA2T_CHECK(get32(sp+0x5c)==0x6789 && get32(sp+0x60)==10);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW395Command()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) command395(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW395Command);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void scene395(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
    constexpr uint32_t databases[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    constexpr uint32_t interfaces[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    constexpr uint32_t table=0x900000u, slots=0x910000u, generations=0x920000u;
    constexpr uint32_t event=0x930000u, first=0x940000u, second=0x950000u;
    constexpr uint32_t manager=0x960000u, interfaceObject=0x970000u, db=0x980000u, records=0x990000u;
    put32(handles[GA2_DISC],table); put32(events[GA2_DISC],event);
    put32(databases[GA2_DISC],db); put32(interfaces[GA2_DISC],manager);
    put32(table+4,slots); put32(table+8,slots+16); put32(table+0x14,generations);
    for(uint32_t i=1;i<=3;++i) put32(generations+4*i,1);
    put32(slots+4,first); put32(slots+8,second); put32(slots+12,interfaceObject);
    put32(event+0x14,0x10001); put32(event+0x18,0x10002); put32(manager+8,0x10003);
    put32(interfaceObject+0x70,0xffffffffu);
    put16(records,0xffff); put16(records+2,static_cast<uint16_t>(-13)); put16(records+4,27);
    put16(records+6,0xffff); put16(records+8,0xffff);
#if GA2_FAMILY_IS(A)
    for(uint32_t i=0;i<3;++i) put16(records+0x10+6*i,0xffff);
#else
    for(uint32_t i=0;i<(GA2_DISC_IS(EIGOU_1)?6u:4u);++i) put16(records+0x14+8*i,0xffff);
#endif
    const uint32_t pairOffset=GA2_DISC_IS(EIGOU_1)?0x8c:0x88;
    put32(event+pairOffset+0xc,0x12345678u);
    invoke<&C03974>(env,guest,kAddr_C03974,gptr<void>(records),uint64_t(1));
    GA2T_CHECK(get32(first+0xa0)==0xffffffffu && get32(first+0xa4)==(GA2_DISC_IS(EIGOU_1)?7u:6u));
    GA2T_CHECK(get32(first+0x70)==0xc1500000u && get32(first+0x74)==0x41d80000u);
    GA2T_CHECK(get32(event+pairOffset+0xc)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW395Scene()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) scene395(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW395Scene);
}
GA2_END_DISC_NS
