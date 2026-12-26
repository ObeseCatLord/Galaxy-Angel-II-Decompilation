// Synthetic direct and guest tests for the indexed enable-bit gate and texture replacement.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/data_addr_wave_t90.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00900000u, db=0x00910000u, scene=0x00920000u;
constexpr uint32_t bitStore=0x00930000u, pair=0x00940000u, elements=0x00950000u;
constexpr uint32_t node=0x00970000u, poolNodes=0x00a00000u;
constexpr uint32_t scenes[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t resources[]{0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t bitAdjust[]{0u,8u,8u,8u,0xcu};

void base(Env &env, uint32_t enabled)
{
    clearArena(); env.prepare();
    put32(scenes[GA2_DISC],scene); put32(scene+0x1cu,bitStore-bitAdjust[GA2_DISC]);
    put32(resources[GA2_DISC],db);
    // C03230: one 0x28-byte element at the requested index.
    put32(db+0x14u+0x2cu,elements); put32(db+0x14u+0x30u,elements+4u*0x28u);
    std::memcpy(mem(elements+3u*0x28u),"dir/ship.agi",13u);
    // C03235/C03227: key 3 maps to bit index 0.
    put32(db+0x130u,pair); put32(db+0x134u,pair+8u);
    put32(pair,3u); put32(pair+4u,0u);
    // C01572 reads bit zero from words + 8, not from the vector header.
    put32(bitStore+8u,enabled);
}

void gate(bool guest, uint32_t enabled)
{
    Env env; if(!env.ok) return;
    base(env,enabled);
    put32(self+0x84u,0x12345678u);
    invoke<&C04203>(env,guest,kAddr_C04203,gptr<void>(self),int32_t{3},uint32_t{0x55u},
                    1.f,2.f,3.f,0.75f,4.f,5.f);
    GA2T_CHECK(get32(self+0x84u)==(enabled ? 0x80808080u : 0x12345678u));
    GA2T_CHECK(env.preserved());
}

void replace(bool guest)
{
    Env env; if(!env.ok) return;
    base(env,1u);
    put32(kData_Word_2cd9a8_t90,0x00980000u);
    put32(poolNodes+0x10u,0u);
    put32(kData_Obj_NodePool_C00038+8u,poolNodes);
    put32(kData_Obj_NodePool_C00038+0xcu,0u);
    put32(kData_Obj_NodePool_C00038+0x10u,0u);
    put32(kData_Obj_NodePool_C00038+0x14u,0u);
    put32(self+(GA2_FAMILY_IS(A)?0x88u:0x90u),0u);
    put32(kData_NodeList_7fb700,node+0x1cu);
    put32(node+0x1cu,kData_NodeList_7fb700);
    put32(node+0x18u,4u);
    std::memcpy(mem(node+0x34u),"ship",5u);
    put32(self+(GA2_FAMILY_IS(A)?0x9cu:0xacu),7u);
    invoke<&C04203>(env,guest,kAddr_C04203,gptr<void>(self),int32_t{3},uint32_t{0x55u},
                    1.f,2.f,3.f,0.75f,4.f,5.f);
    GA2T_CHECK(get32(self+0x74u)==node);
    GA2T_CHECK(get32(node+0x18u)==5u);
    GA2T_CHECK(get32(self+0x78u)==floatBitsOf(1.f));
    GA2T_CHECK(get32(self+0x7cu)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x80u)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x84u)==0x80808080u);
#if !GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(self+0x88u)==floatBitsOf(4.f));
    GA2T_CHECK(get32(self+0x8cu)==floatBitsOf(5.f));
#endif
    GA2T_CHECK(env.preserved());
}
}

int runW459C04203()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        gate(guest,0u);
        replace(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW459C04203);
}
GA2_END_DISC_NS
