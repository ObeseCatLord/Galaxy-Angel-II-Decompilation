// Synthetic scene selection and event dispatch fixtures.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, scene=0x910000, child=0x920000, material=0x930000,
    config=0x940000, table=0x950000, slots=0x951000, generations=0x952000,
    event=0x960000, object=0x970000, framework=0x980000, manager=0x990000,
    db=0x9a0000, reader=0x9b0000, data=0x9c0000, section=0x9d0000,
    keys=0x9e0000, strings=0x9f0000, bank=0xa00000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t materials[]{0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t managers[]{0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
constexpr uint32_t dbSlots[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t sectionNames[]{0x2e5030,0x302700,0x2e6cd0,0x310e78,0x303b30};
constexpr uint32_t banks[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(materials[GA2_DISC],material);
    put32(handles[GA2_DISC],table);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,object); put32(generations+4,0);
    put32(events[GA2_DISC],event); put32(event+0x24,1); put32(event+0x28,1);
    put32(frameworks[GA2_DISC],framework);
    put32(managers[GA2_DISC],manager);
    env.prepare();
}

void selection(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    auto run=[&](uint64_t mode) {
        return invoke<&Game_SelectSceneMaterial_C03771>(env,guest,kAddr_Game_SelectSceneMaterial_C03771,
            uint64_t(0),uint64_t(0),uint64_t(0),mode,gptr<void>(config));
    };
    put32(config,0x1234); put32(config+4,0x5678); put32(config+8,0x00340002);
    GA2T_CHECK(run(0)==4 && get32(material+0x54)==0);
    GA2T_CHECK(run(2)==3);
    GA2T_CHECK(get32(material+0x54)==5 && get32(material+0x58)==0x12345678);
    GA2T_CHECK(run(3)==3);
    constexpr uint32_t offsets[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    const uint32_t words=child+offsets[GA2_DISC];
    GA2T_CHECK(get32(child+0x54)==0 && get32(child+0x64)==0);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(words+0x54)==2 && get32(words+0x58)==0x34);
#else
    GA2T_CHECK(get32(words+0x64)==2 && get32(words+0x94)==0x34);
#endif
    GA2T_CHECK(get32(material+0x54)==6);
    put32(config+8,0xffffffff);
    GA2T_CHECK(run(3)==4 && get32(material+0x54)==6);
    put32(config+8,0);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(run(3)==4);
#else
    GA2T_CHECK(run(3)==3);
#endif
    put32(config+8,6);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(run(3)==4);
#else
    GA2T_CHECK(run(3)==3);
#endif
    put32(config+8,7);
    GA2T_CHECK(run(3)==4);
    GA2T_CHECK(!guest || env.preserved());
}

void dispatch(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    GA2T_CHECK(invoke<&Game_EnsureGalaxyScene_C03811>(env,guest,kAddr_Game_EnsureGalaxyScene_C03811)==0);
    constexpr uint32_t keyOffset=GA2_DISC_IS(EIGOU_1)?0x10c:0xe8;
    constexpr uint32_t flagOffset=GA2_DISC_IS(EIGOU_1)?0x114:0xf0;
    constexpr uint32_t slotBase=GA2_DISC_IS(EIGOU_1)?0xd0:0xa0;
    constexpr uint32_t slotFlags=GA2_DISC_IS(EIGOU_1)?0:8;
    constexpr uint32_t slotId=GA2_DISC_IS(EIGOU_1)?8:16;
    put32(manager+slotBase+slotId,0x100);
    put32(manager+slotBase+slotFlags,1);
    put32(self+keyOffset,0x100); put32(self+flagOffset,0);
    const auto result=invoke<&Game_DispatchSceneEvent_C03834>(env,guest,kAddr_Game_DispatchSceneEvent_C03834,gptr<void>(self));
    GA2T_CHECK(result==0 && get32(self+keyOffset)==0);
    GA2T_CHECK(get32(manager+slotBase+slotFlags)==3);
    GA2T_CHECK(get32(manager+slotBase+(GA2_DISC_IS(EIGOU_1)?12:20))==0x3e000000);
    GA2T_CHECK(!guest || env.preserved());
}

void request(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    auto run=[&](uint64_t mode) {
        return invoke<&Game_RequestSceneEvent_C03847>(env,guest,kAddr_Game_RequestSceneEvent_C03847,
            uint64_t(0),uint64_t(0),uint64_t(0),mode,gptr<void>(config));
    };
    put32(dbSlots[GA2_DISC],db); put32(db+0x150,reader); put32(banks[GA2_DISC],bank);
    constexpr uint32_t name=sectionNames[GA2_DISC];
    const char label[]="section355";
    std::memcpy(mem(name),label,sizeof(label));
    uint32_t hash=0;
    for(char c:label) { if(!c) break; hash=hash*0x25u+static_cast<uint8_t>(c); }
    put32(reader+4,1); put32(reader+0xc,data);
    put32(data,2); put32(data+0x14,1); put32(data+8,section); put32(data+0xc,keys); put32(data+0x10,1);
    put32(section,hash); put32(section+4,name); put32(section+8,0);
    std::memcpy(mem(strings),"event355",9);
    put32(keys+4,7); put32(keys+0xc,strings);
    put32(config,7); put32(object+0x228,0xfeed);
    GA2T_CHECK(run(0)==4 && get32(object+0x228)==0xfeed);
    GA2T_CHECK(run(1)==0 && get32(object+0x228)==7);
    GA2T_CHECK(!(get32(reader+4)&2) && (!guest || env.preserved()));
}
}
int runW355Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { selection(guest); dispatch(guest); request(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW355Functions);
}
GA2_END_DISC_NS
