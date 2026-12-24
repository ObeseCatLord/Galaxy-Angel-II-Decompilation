// Synthetic sprite adjustment cases for t399.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t227.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void sprite399(bool guest,uint32_t setting,uint32_t replacement)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t sprite=0x900000u, owner=0x910000u, scene=0x920000u, data=0x930000u;
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t flags[]{0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,data); put32(data+flags[GA2_DISC],setting);
    put32(sprite,1); // C00527 does not render this kind.
    put32(sprite+0xc,0x13579bdfu); put32(owner+0x124,replacement);
    put32(sprite+0x18,0x3dcccccdu); put32(sprite+0x20,0x3e99999au);
    invoke<&C02650>(env,guest,kAddr_C02650,0ull,0ull,0ull,gptr<void>(sprite),gptr<void>(owner));
    const uint32_t top=setting?0x3dcccccdu:(GA2_FAMILY_IS(A)?0x3dcccc00u:0x3dcccd00u);
    const uint32_t bottom=setting?0x3e99999au:0x3e999980u;
    GA2T_CHECK(get32(sprite+0x18)==top && get32(sprite+0x20)==bottom);
    GA2T_CHECK(get32(sprite+0xc)==0x13579bdfu);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW399Sprite()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(uint32_t setting:{0u,1u}) for(uint32_t texture:{0u,0x2468ace0u})
        sprite399(guest,setting,texture);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW399Sprite);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
void voice399(bool guest,uint32_t mode,uint32_t forced,uint32_t enabled)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t flags[]{0x8b40,0x9d89,0x8b48,0xae9c,0x9d8d};
    constexpr uint32_t selected[]{0x544,0x554,0x544,0x5fc,0x554};
    constexpr uint32_t game=0x900000, scene=0x910000, data=0x920000, self=0x940000, record=0x950000;
    constexpr uint32_t first=0x960000, second=0x961000, third=0x962000, objects=0x970000;
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,data); put32(data+flags[GA2_DISC],enabled);
    put32(gameSlots[GA2_DISC],game); put32(game+selected[GA2_DISC],3);
    put32(game+(GA2_FAMILY_IS(A)?0x448u:(GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u)),mode);
    put32(game+(GA2_FAMILY_IS(A)?0x174u:0x178u)+12,record);
    put32(record+(GA2_FAMILY_IS(A)?0x16cu:0x170u),7);
    put32(self+0x184,forced); put32(self+0x10,first);
    put32(first,second); put32(second,third); put32(third,0);
    for (uint32_t i=0;i<3;++i) {
        const uint32_t item=first+0x1000*i, object=objects+0x1000*i;
        put32(item+0x60,object); put32(item+0x94,i==0?0:(i==1?7:9));
        put32(object+8,1); put32(object+0x10,0x20001234u);
    }
    invoke<&C02527>(env,guest,kAddr_C02527,::ga2::gptr<void>(self));
    for (uint32_t i=0;i<3;++i) {
        const bool on=forced || (mode<2 && enabled) || (mode==2 && i==2 && enabled) || mode>=6;
        GA2T_CHECK(get32(objects+0x1000*i+0x10)==(on?0x20001234u:0x1234u));
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW399Voice()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(uint32_t mode:{0u,1u,2u,3u,4u,5u,6u})
        for(uint32_t forced:{0u,1u}) for(uint32_t enabled:{0u,1u}) voice399(guest,mode,forced,enabled);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW399Voice);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
void tbox399(bool guest,uint32_t disabled,uint32_t active,uint32_t controlsEnabled,uint32_t setting)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t settings[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
    constexpr uint32_t tables[]{0x2e05b0,0x2fd8b8,0x2e2250,0x30bee8,0x2fece8};
    constexpr uint32_t self=0x900000, fade=0x910000, scene=0x920000, data=0x930000;
    constexpr uint32_t framework=0x950000, controls=0x960000, inputTable=0x970000, game=0x980000;
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,data); put32(data+settings[GA2_DISC],setting);
    put32(frameworkSlots[GA2_DISC],framework); put32(framework+0x24,controls); put32(controls+0x48,inputTable);
    put32(gameSlots[GA2_DISC],game);
    put32(self+0x164,fade); put32(self+0x168,active); put32(self+0x174,controlsEnabled); put32(self+0x188,disabled);
    put32(fade+0x1c18,0x40e00000); put32(fade+0x1c08,0);
    invoke<&C01882>(env,guest,kAddr_C01882,0.25f,::ga2::gptr<void>(self));
    GA2T_CHECK(get32(self+0x184)==(disabled?0u:0x3e800000u));
    if (!disabled && active) {
        const uint32_t index=GA2_DISC_IS(EIGOU_1) && setting>=3 ? 2 : setting;
        const float value=::ga2::load<float>(tables[GA2_DISC]+4*index);
        if (!(value<0.f)) GA2T_CHECK(get32(fade+0x1c18)==get32(tables[GA2_DISC]+4*index));
    } else GA2T_CHECK(get32(fade+0x1c18)==0x40e00000u);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW399Tbox()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(uint32_t disabled:{0u,1u}) for(uint32_t active:{0u,1u})
        for(uint32_t controls:{0u,1u}) for(uint32_t setting:{0u,2u}) tbox399(guest,disabled,active,controls,setting);
    if (GA2_DISC_IS(EIGOU_1))
        for(bool guest:{false,true}) for(uint32_t controls:{0u,1u}) tbox399(guest,0,1,controls,255);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW399Tbox);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
void tboxDirection399(bool guest,int direction)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t self=0x900000, fade=0x910000, scene=0x920000, data=0x930000;
    constexpr uint32_t framework=0x950000, controls=0x960000, inputTable=0x970000, game=0x980000;
    constexpr uint32_t child=0x990000, vtable=0x991000, voices=0x992000, busy=0x993000;
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,data);
    put32(frameworkSlots[GA2_DISC],framework); put32(framework+0x24,controls);
    put32(controls,child); put32(controls+0x48,inputTable); put32(child,vtable);
    put16(vtable+0x20,0); put32(vtable+0x24,stubAddress(0));
    put32(inputTable+4,0x1111); put32(inputTable+8,0x2222);
    put32(gameSlots[GA2_DISC],game);
    constexpr uint32_t keys=GA2_FAMILY_IS(A)?0x71c:(GA2_FAMILY_IS(B)?0xbc0:0xdac);
    put32(game+keys+4,1); put32(game+keys+8,1);
    put32(kData_Word_VoiceManager_t227,voices);
    for (uint32_t i=0;i<24;++i) put32(voices+8+4*i,busy);
    put32(busy+8,1);
    put32(self+0x164,fade); put32(self+0x168,1); put32(self+0x174,1);
    put32(self+0x178,4); put32(self+0x17c,direction>0?3:0);
    put32(fade+0x1c08,1); put32(fade+0x1c04,2); put32(fade+0x1c1c,0x40000000);
    stubs().results[0]=direction>0 ? std::vector<uint64_t>{1} : std::vector<uint64_t>{0,1};
    invoke<&C01882>(env,guest,kAddr_C01882,0.25f,::ga2::gptr<void>(self));
    GA2T_CHECK(get32(self+0x17c)==(direction>0?0u:3u));
    GA2T_CHECK(get32(fade+0x1c1c)==0x3fe00000u);
    GA2T_CHECK(stubs().seen.size()==(direction>0?1u:2u));
    if (!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a0==child && stubs().seen[0].a1==0x2222);
    if (direction<0 && stubs().seen.size()==2) GA2T_CHECK(stubs().seen[1].a0==child && stubs().seen[1].a1==0x1111);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW399TboxDirections()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) for (int direction:{-1,1}) tboxDirection399(guest,direction);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW399TboxDirections);
}
GA2_END_DISC_NS
