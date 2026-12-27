// Synthetic scene selection and interface transition cases.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_n5_c.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, scene=0x910000u, child=0x920000u, object=0x940000u,
    owner=0x950000u, table=0x960000u, records=0x970000u;
constexpr uint32_t scenes[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
void boot343(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(scenes[GA2_DISC],scene);
    put32(scene+0x1cu,child);
}
void sceneWord343(bool guest)
{
    Env e; if(!e.ok) return;
    boot343(e);
    constexpr uint32_t offsets[]{0x8b48u,0x9d94u,0x8b50u,0xaea8u,0x9d98u};
    const uint32_t p=child+offsets[GA2_DISC];
    put16(p,0x45u); put16(p+2u,0x123u);
    constexpr uint32_t wordOffsets[]{0x5c54u,0x7324u,0x5c5cu,0x769cu,0x7328u};
    const uint32_t wordIndex=GA2_FAMILY_IS(A)?0x14u:0x18u;
    put32(child+wordOffsets[GA2_DISC]+4u*wordIndex,0x12345678u);
    auto run=[&] { return invoke<&C01236>(e,guest,kAddr_C01236); };
    GA2T_CHECK(static_cast<uint32_t>(run())==0x1234500u+0x12345678u);
    put16(p,0u); put16(p+2u,0u);
    GA2T_CHECK(static_cast<uint32_t>(run())==0x12345778u);
    // The lower halfword is added before the second shift, including carry.
    put16(p,0x100u); put16(p+2u,0x123u);
    GA2T_CHECK(static_cast<uint32_t>(run())==0x13585678u);
    GA2T_CHECK(!guest || e.preserved());
}
void select343(bool guest)
{
    Env e; if(!e.ok) return;
    boot343(e);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t gate=0x6f0u, enabled=GA2_DISC_IS(ZETTAI)?0x8b40u:0x8b48u;
    constexpr uint32_t slot=GA2_DISC_IS(ZETTAI)?0x2cca70u:0x2ce590u, output=0x670u;
    auto run=[&](int64_t n) { invoke<&C06814>(e,guest,kAddr_C06814,gptr<void>(self),n); };
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gate=0xd80u, enabled=0xae9cu, slot=0x2f7074u, output=0xc70u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t gate=0xb94u, enabled=0x9d89u, slot=0x2e8fc0u, output=0xb04u;
#else
    constexpr uint32_t gate=0xb94u, enabled=0x9d8du, slot=0x2ea070u, output=0xb04u;
#endif
    auto run=[&](int64_t n) { invoke<&C01678>(e,guest,kAddr_C01678,gptr<void>(self),n); };
#endif
    put32(self+output,0xabcdefu);
    run(0);
    put32(self+gate,1u); run(-1);
    run(0); // scene gate is clear
    GA2T_CHECK(get32(self+output)==0xabcdefu);
    *mem(child+enabled)=1u;
    put32(slot,table); put32(table+4u,records); put32(table+8u,records);
    run(0); // empty keyed table: no record can be claimed
    GA2T_CHECK(get32(self+output)==0xabcdefu && get32(slot)==table);
    // Each type is a separate entry in the keyed record. Make only one
    // selectable and check both the slot and the claim's counter.
    constexpr uint32_t entries=0x980000u, items=0x990000u;
#if GA2_DISC_IS(EIGOU_1)
    // Resolve key 0 through the last searchable C01675 slot, past null
    // slots, to selection 1 (the scene word).
    constexpr uint32_t sceneEntry=0x9a0000u;
    put32(self+0x17cu+12u*4u,sceneEntry);
    put32(sceneEntry+0x760u,0u); put32(sceneEntry+0x170u,1u);
    put32(0x30b788u+4u,3u); put32(child+0x769cu+12u,1u);
#endif
    for(uint32_t type:{0x24u,0x25u,0x26u}) {
        std::memset(mem(table),0,0x200u);
        std::memset(mem(records),0,0x20u);
        std::memset(mem(entries),0,0x600u);
        std::memset(mem(items),0,0x40u);
        put32(table+4u,records); put32(table+8u,records+0x14u);
        put32(records,0u); put32(records+8u,entries); put32(records+0xcu,entries+0x18u*39u);
        const uint32_t entry=entries+0x18u*type;
        put32(entry,0x77u); put32(entry+0xcu,items);
#if GA2_DISC_IS(EIGOU_1)
        put32(entry+0x10u,items+0x24u);
        put32(items,0xe0u); put32(items+4u,0xe4u);
        put32(items+0x10u,9u);
        *mem(items+0x1cu)=3u; *mem(items+0x1fu)=2u; // weight and score
        // Bit 1 forces a pick; the second case exercises the weighted path.
        *mem(items+0x20u)=type==0x25u?0u:2u;
        put32(kData_Thresholds_C01799+4u,4u);
        put32(kData_RngState_7fd890,3u);
        put32(kData_RngState_7fd890+20u,(type==0x25u?1u:5u)<<1);
        put32(kData_RngState_7fd890+24u,7u<<1);
        constexpr uint32_t counter=0x10u;
#else
        put32(entry+0x10u,items+0x20u);
        put32(items,0xe0u); put32(items+4u,0xe4u);
        *mem(items+0xdu)=3u; *mem(items+0xeu)=0u; *mem(items+0xfu)=2u;
        put32(items+0x14u,9u);
        const uint32_t thresholds[]{0u,1u,1u,1u,2u,2u};
        for(uint32_t i=0;i<6u;++i) put32(kData_Table6_2e0260+4u*i,thresholds[i]);
        put32(kData_RngState_7fd890,0u);
        put32(kData_RngState_7fd890+8u,5u<<1);
        put32(kData_RngState_7fd890+12u,7u<<1);
        constexpr uint32_t counter=0x14u;
#endif
        put32(self+output,type==0x26u?0x25u:0u);
        put32(self+output+4u,0xabcdefu);
        run(-0x100000000ll); run(1); // negative whole register and absent key
        GA2T_CHECK(get32(self+output+4u)==0xabcdefu && get32(items+counter)==9u);
        run(0);
        GA2T_CHECK(get32(self+output)==type && get32(items+counter)==10u);
#if GA2_DISC_IS(EIGOU_1)
        // C01819 must also install the picked record in the first free slot.
        GA2T_CHECK(get32(table+0x10u)==items && get32(table+0x14u)==1u);
        GA2T_CHECK(get32(table+0x20u)==0xe4u && get32(table+0x24u)==0u && get32(table+0x28u)==0x77u);
#endif
    }
    GA2T_CHECK(!guest || e.preserved());
}
void interface343(bool guest)
{
    Env e; if(!e.ok) return;
    boot343(e);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t slot=0x2b6640u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t slot=0x2d2b40u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t slot=0x2b8140u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot=0x2e0bc0u;
#else
    constexpr uint32_t slot=0x2d3bc0u;
#endif
    constexpr uint32_t ownerSlot=owner+0x100u;
    put32(slot,ownerSlot); put32(ownerSlot,owner); put32(owner+0x34u,table);
    put16(table+0x20u,static_cast<uint16_t>(-16)); put32(table+0x24u,stubAddress(0));
    auto run=[&](int64_t mode) { invoke<&C04051>(e,guest,kAddr_C04051,gptr<void>(self),gptr<void>(object),mode); };
    run(0);
    put32(self+0x48u,1u); run(3);
    GA2T_CHECK(stubs().seen.empty() && get32(self+0x48u)==1u);
    put32(self+0x48u,0u); put32(object+0x6cu,4u); run(5);
    GA2T_CHECK(stubs().seen.empty());
    put32(self+0x48u,1u); put32(object+0x6cu,0u); put32(object+0x74u,0u); run(5);
    GA2T_CHECK(get32(self+0x48u)==1u);
    GA2T_CHECK(get32(self+0xa0u)==2u && stubs().seen.size()==1u);
    if(stubs().seen.size()==1u) {
        const auto &s=stubs().seen[0];
        GA2T_CHECK(s.a0==owner-16u && s.a1==9u && s.a2==1u && s.a3==owner);
    }
    put32(self+0x48u,0u); put32(object+0x74u,2u); run(5);
    GA2T_CHECK(get32(self+0xa0u)==1u && stubs().seen.size()==2u);
    if(stubs().seen.size()==2u) {
        const auto &s=stubs().seen[1];
        GA2T_CHECK(s.a0==owner-16u && s.a1==5u && s.a2==0u && s.a3==owner);
    }
    put32(object+0x74u,4u); run(5);
    GA2T_CHECK(stubs().seen.size()==2u);
    // State 3 installs the scene transition on the manager's selected handle.
    constexpr uint32_t managers[]{0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
    constexpr uint32_t handles[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    constexpr uint32_t offsets[]{0x1fcu,0x200u,0x1fcu,0x260u,0x200u};
    constexpr uint32_t flags[]{0x1e8u,0x1ecu,0x1e8u,0x24cu,0x1ecu};
    constexpr uint32_t manager=0x980000u, pool=0x981000u, target=0x982000u;
    put32(managers[GA2_DISC],manager);
    put32(manager+(GA2_DISC_IS(EIGOU_1)?0x30u:0x2cu),0x10000u);
    put32(handles[GA2_DISC],pool);
    put32(pool+4u,pool+0x100u); put32(pool+8u,pool+0x104u);
    put32(pool+0x14u,pool+0x110u); put32(pool+0x110u,1u);
    put32(pool+0x100u,target);
    put32(target+flags[GA2_DISC],1u); // Keep the CG slot busy.
    put32(object+0x74u,3u); run(5);
    GA2T_CHECK(get32(target+offsets[GA2_DISC])==kAddr_Game_SetInterfaceSceneReordered_C04065);
    GA2T_CHECK(get32(target+offsets[GA2_DISC]+4u)==self);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW343Scene()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { sceneWord343(guest); select343(guest); interface343(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW343Scene);
}
GA2_END_DISC_NS
