// Synthetic direct and guest tests for unchanged and replaced effect flags.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t166.h"
#include "w_t115_support.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00940000u;
constexpr uint32_t db=0x00950000u;
constexpr uint32_t header=0x00951000u;
constexpr uint32_t durations[]{0x002cd9d8u,0u,0x002cf4f8u,0u,0u};

void setup(Env &env)
{
    clearArena();
    env.prepare();
    put32(self,0x20u);
    put32(self+8u,5u);
    put32(self+0x0cu,7u);
    put32(self+0x10u,0u);
    put32(self+0x14u,0u);
    put32(self+0x1cu,floatBitsOf(3.25f));
    put32(self+0x20u,floatBitsOf(-2.5f));
    put32(self+0x38u,0xfeedbeefu);
    put32(durations[GA2_DISC] + 4u,0x41234567u);
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    // Empty signed-key tree: header is its own end marker.
    put32(db+8u,header);
    put32(header+4u,0u);
}

void caseSame(bool guest)
{
    Env env;
    if(!env.ok) return;
    setup(env);
    const auto run=[&](uint64_t flags) {
        invoke<&C07202>(env,guest,kAddr_C07202,gptr<void>(self),int64_t{1},flags);
    };
    run(7u);
    GA2T_CHECK(get32(self+0x0cu)==7u);
    GA2T_CHECK(get32(self+0x10u)==0u && get32(self+0x14u)==0u);
    GA2T_CHECK(get32(self+0x38u)==0xfeedbeefu); // fast path skips the delay-slot clear
    GA2T_CHECK(get32(self+0x2cu)==0x41234567u);
    GA2T_CHECK(get32(self+0x30u)==floatBitsOf(480.0f));
    GA2T_CHECK(get32(self+0x34u)==floatBitsOf(1.0f));
    GA2T_CHECK(get32(self+0x3cu)==2u && get32(self+0x40u)==6u);
    GA2T_CHECK(get32(self+0x44u)==floatBitsOf(0.5f));
    GA2T_CHECK(get32(self+0x48u)==0x3e999999u && get32(self+0x4cu)==0x3f199999u);
    GA2T_CHECK(get32(self+0x50u)==floatBitsOf(3.25f));
    GA2T_CHECK(get32(self+0x54u)==floatBitsOf(-2.5f));
    GA2T_CHECK(get32(self)==0x22u);
    GA2T_CHECK(!guest || env.preserved());
}

void caseReplace(bool guest)
{
    Env env;
    if(!env.ok) return;
    setup(env);
    put32(self+0x0cu,6u);
    put32(self+0x10u,0u);
    put32(self+0x14u,0u);
    put32(self+0x38u,0xabcdef01u);
    invoke<&C07202>(env,guest,kAddr_C07202,gptr<void>(self),int64_t{2},uint64_t{7});
    GA2T_CHECK(get32(self+0x0cu)==7u);
    GA2T_CHECK(get32(self+0x10u)==0u && get32(self+0x14u)==0u);
    GA2T_CHECK(get32(self+0x38u)==0u);
    GA2T_CHECK(get32(self+0x2cu)==0u); // empty resource DB yields no model effect
    GA2T_CHECK(get32(self+0x30u)==floatBitsOf(480.0f));
    GA2T_CHECK(get32(self+0x50u)==floatBitsOf(3.25f));
    GA2T_CHECK(get32(self+0x54u)==floatBitsOf(-2.5f));
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW465C07202()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        caseSame(guest);
        caseReplace(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW465C07202);
}
GA2_END_DISC_NS
#endif
