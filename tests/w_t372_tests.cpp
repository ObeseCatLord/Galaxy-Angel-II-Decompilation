// Synthetic particle, scene initialization and audio command fixtures.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0xa00000, scene=0xa10000, flags=0xa20000,
    framework=0xa30000, manager=0xa40000, node=0xa50000, args=0xa60000;
constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
void setup372(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1c,flags);
}
void init372(bool guest)
{
    Env env; if(!env.ok) return;
    setup372(env);
    put32(kData_Word_FontRefs_t173,4);
    uint32_t references=4;
    for(uint64_t mode:{0ull,1ull,7ull,2ull}) {
        env.prepare();
#if GA2_FAMILY_IS(A)
        constexpr uint32_t state=0xcf4, four=0xd10;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t state=0x109c, four=0x10bc;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t state=0xe30, four=0xe4c;
#else
        constexpr uint32_t state=0xe34, four=0xe50;
#endif
        put32(object+state+0x18u,0x87654321u);
        invoke<&C01341>(env,guest,kAddr_C01341,gptr<void>(object),mode);
        GA2T_CHECK(get32(object+state+0x18u)==(GA2_DISC_IS(EIGOU_1)?0u:0x87654321u));
        GA2T_CHECK(get32(object+state)==mode && get32(object+four)==4);
#if GA2_FAMILY_IS(A)
        GA2T_CHECK(get32(object+0xd2c)==0xffffffffu);
#endif
        GA2T_CHECK(get32(kData_Word_FontRefs_t173)==++references);
        GA2T_CHECK(!guest || env.preserved());
    }
}
void particle372(bool guest)
{
    Env env; if(!env.ok) return;
    setup372(env);
    t44idx::setupLibc(); t157test::seedStdio();
    auto str=[](uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); };
    constexpr uint32_t inner[]{0x2e4ee8,0x3025b8,0x2e6b88,0x310d30,0x3039e8};
    constexpr uint32_t outer[]{0x2e4f70,0x302640,0x2e6c10,0x310db8,0x303a70};
    const uint32_t k=inner[GA2_DISC], o=outer[GA2_DISC];
    str(k,"ACCEL"); str(k+8,"COLOR%d"); str(k+0x10,"COLOR%d_TIME");
    str(k+0x20,"SIZE%d"); str(k+0x28,"SIZE%d_TIME"); str(k+0x38,"K");
    str(k+0x40,"K_V_MIN"); str(k+0x48,"LIFE"); str(k+0x50,"LIFE_BIAS");
    str(k+0x60,"INITVEL_MIN"); str(k+0x70,"INITVEL_MAX"); str(k+0x80,"TEXTURE");
    for(uint32_t i=0;i<7;++i) {
        constexpr uint32_t offsets[]{0,8,0x10,0x20,0x30,0x40,0x50};
        char name[8]; name[0]='K'; name[1]=static_cast<char>('0'+i); name[2]=0;
        str(o+offsets[i],name);
    }
    str(o+0x60,"VECTOR"); str(o+0x70,"VECTOR2");
    t44idx::buildTable({{"fixture",{{"ACCEL","1,2,3"},{"K0","1"},{"K1","2"},{"K2","3"},
        {"K3","4"},{"K4","5"},{"K5","6"},{"K6","1"},{"K7","7"},
        {"VECTOR","1,2,3,180,90,6,7,8,9"},{"VECTOR2","1,2,3"},{"TEXTURE","dummy"}}}});
    const uint32_t head=kData_NodeList_7fb700;
    put32(head,node+0x1c); put32(node+0x1c,head);
    str(node+0x34,"dummy"); put32(node+0x18,1);
    put32(t44idx::kReader+4,3);
    invoke<&C03524>(env,guest,kAddr_C03524,gptr<::ga2::types::CIdxRead>(t44idx::kReader),gptr<void>(object));
    GA2T_CHECK(get32(object+0xc0)==1 && get32(object+0xcc)==4 && get32(object+0xd8)==1);
    const float radians=floatOf(0x3c8efa34);
    GA2T_CHECK(get32(object+0xe8)==floatBitsOf(180.f*radians));
    GA2T_CHECK(get32(object+0xec)==floatBitsOf(90.f*radians));
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_DISC_IS(EIGOU_1)
void sound372(bool guest)
{
    Env env; if(!env.ok) return;
    setup372(env);
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t sounds[]{0x2b68e0,0x2d2de0,0x2b83e0,0,0x2d3e60};
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,node);
    put32(sounds[GA2_DISC],manager);
    constexpr uint32_t flagBase=GA2_DISC_IS(ZETTAI)?0x8b3c:
        GA2_DISC_IS(MUGEN_2)?0x8b44:GA2_DISC_IS(MUGEN_1)?0x9d85:0x9d89;
    *gptr<uint8_t>(flags+flagBase+4)=1;
    *gptr<uint8_t>(flags+flagBase+3)=1;
    put32(args,1); put32(args+4,0xffffffffu); put32(object+0xe8,99);
    auto run=[&](uint64_t poll,uint64_t count) {
        env.prepare();
        return invoke<&C07218>(env,guest,kAddr_C07218,gptr<void>(object),uint64_t(0),static_cast<int64_t>(poll),count,gptr<uint32_t>(args));
    };
    GA2T_CHECK(run(0,1)==4 && get32(object+0xe8)==99);
    GA2T_CHECK(run(0,2)==0 && get32(object+0xe8)==0);
    put32(args+4,5); put32(object+0xec,0x40000000);
    GA2T_CHECK(run(0,2)==1 && get32(object+0xe8)==0 && get32(object+0xec)==0);
    put32(object+0xec,0x40000000);
    GA2T_CHECK(run(1,2)==0);
    put32(object+0xec,0x3f800000);
    GA2T_CHECK(run(1,2)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
void music372(bool guest)
{
    Env env; if(!env.ok) return;
    setup372(env);
    constexpr uint32_t bgm=GA2_DISC_IS(MUGEN_1)?0x2d2df0:0x2d3e70;
    put32(bgm,manager); put32(manager+8,0);
    put32(args,33); put32(args+4,500); put32(args+8,250); put32(args+12,100); put32(args+16,1);
    auto run=[&](uint64_t poll,int64_t count) {
        env.prepare();
        return invoke<&C07315>(env,guest,kAddr_C07315,uint64_t(0),uint64_t(0),poll,count,gptr<uint32_t>(args));
    };
    constexpr uint32_t flagWord=(GA2_DISC_IS(EIGOU_2)?0xcu:8u)+0x54+4;
    GA2T_CHECK(run(0,0)==4 && get32(flags+flagWord)==0);
    GA2T_CHECK(run(1,5)==0 && get32(flags+flagWord)==0);
    GA2T_CHECK(run(0,5)==0 && get32(flags+flagWord)==2);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW372Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        init372(guest); particle372(guest);
#if !GA2_DISC_IS(EIGOU_1)
        sound372(guest);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        music372(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW372Functions);
}
GA2_END_DISC_NS
