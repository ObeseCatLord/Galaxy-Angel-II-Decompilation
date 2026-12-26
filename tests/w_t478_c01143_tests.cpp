#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, object=0x910000u, scene=0x920000u,
    data=0x930000u, rows=0x940000u, output=0x950000u, records=0x960000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t valueOffsets[]{0x60u,0xe4u,0x60u,0x104u,0xe4u};
constexpr uint32_t fillCountOffsets[]{0x44u,0xc4u,0x44u,0xe4u,0xc4u};
constexpr uint32_t fillLimitOffsets[]{0x40u,0xc0u,0x40u,0xe0u,0xc0u};
constexpr uint32_t setCountOffsets[]{0x40u,0xc0u,0x40u,0xe0u,0xc0u};
constexpr uint32_t outputOffsets[]{0x58u,0xd8u,0x58u,0xf8u,0xd8u};
constexpr uint32_t entriesOffsets[]{0x64u,0xe8u,0x64u,0x108u,0xe8u};
constexpr uint32_t sumOffsets[]{0x5cu,0xdcu,0x5cu,0xfcu,0xdcu};
constexpr uint32_t stackF20Offset=GA2_FAMILY_IS(A)?0x10u:0x18u;
constexpr uint32_t cgObjectOffset=GA2_FAMILY_IS(A)?0x18u:0x1cu;

void seed(Env &env, uint32_t state)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(self),0,0x220u);
    std::memset(mem(object),0,0x100u);
    std::memset(mem(scene),0,0x40u);
    std::memset(mem(data),0,0x3000u);
    std::memset(mem(rows),0,0x400u);
    std::memset(mem(output),0,0x400u);
    std::memset(mem(records),0,0x400u);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1cu,data);
    put32(self+4u,0u);             // Cg_Start manager; unused by kind-zero objects.
    put32(self+0x0cu,state);
    put32(self+0x14u,0xffffffffu); // skip the optional BGM-manager branch.
    put32(self+cgObjectOffset,object);
    put32(self+valueOffsets[GA2_DISC],floatBitsOf(3.25f));
    put32(object+8u,0u);           // Cg object kind 0.
    put32(object+0x38u,0x12345678u);
    put32(object+0x74u,floatBitsOf(9.f));
    put32(object+0x70u,9u);
    put32(object+0x3cu,0u);
    if (state==0u)
        put32(object+0x10u,0x20000000u); // mode 2 is accepted only with bit 29 set.
    put32(self+fillCountOffsets[GA2_DISC],0u);
    put32(self+fillLimitOffsets[GA2_DISC],0u);
    put32(self+setCountOffsets[GA2_DISC],0u);
    put32(self+outputOffsets[GA2_DISC],output);
    put32(self+entriesOffsets[GA2_DISC],records);
    put32(self+sumOffsets[GA2_DISC],0xdeadbeefu);
    put32(self+0x20u,0u);
}

void runCase(bool guest, uint32_t state)
{
    Env env;
    if (!env.ok) return;
    seed(env,state);
    const float savedF20=env.ctx.f[20];
    const uint32_t entrySp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t s0=pattern(16u), s1=pattern(17u), ra=kReturn;
    invoke<&COmakeScoreAttackPage_vfn_7>(env,guest,kAddr_COmakeScoreAttackPage_vfn_7,gptr<void>(self));

    GA2T_CHECK(get32(object+0x70u)==0u && get32(object+0x74u)==floatBitsOf(0.f));
    if (state==0u) {
        GA2T_CHECK(get32(object+0x10u)==0x20000002u);
        GA2T_CHECK(get32(object+0x38u)==0xff345678u);
    } else {
        GA2T_CHECK(get32(object+0x10u)==0x20000001u);
        GA2T_CHECK(get32(object+0x38u)==0x00345678u);
    }
    GA2T_CHECK(get32(self+sumOffsets[GA2_DISC])==0u);
    GA2T_CHECK(get32(self+outputOffsets[GA2_DISC])==output);
    GA2T_CHECK(get32(self+entriesOffsets[GA2_DISC])==records);
    GA2T_CHECK(env.ctx.f[20]==savedF20);
    GA2T_CHECK(get(env.ctx,29u)==entrySp);
    GA2T_CHECK(get64(entrySp-0x20u)==s0);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get64(entrySp-0x18u)==ra);
#else
    GA2T_CHECK(get64(entrySp-0x18u)==s1);
    GA2T_CHECK(get64(entrySp-0x10u)==ra);
#endif
    GA2T_CHECK(get32(entrySp-0x20u+stackF20Offset)==floatBitsOf(savedF20));
    GA2T_CHECK(env.preserved());
}
}

int runW478C01143()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) {
        runCase(guest,0u);
        runCase(guest,1u);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW478C01143);
}
#endif
GA2_END_DISC_NS
