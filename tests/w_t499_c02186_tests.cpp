#include "ga2/bits.h"
#include "ga2gen.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t209_support.h"
#include "ga2/fpu.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t sys499=0x900000u, self499=0x902000u, pos499=0x904000u,
    shotInput499=0x906000u, shotParams499=0x908000u, matrix499=0x90a000u,
    models499=0x920000u, descs499=0x921000u, motions499=0x925000u,
    clump499=0x929000u, modes499=0x92a000u, atoms499=0xc14000u,
    objects499=0xc10000u, draw499=0x930000u, sentinel499=0x931000u;
constexpr uint32_t entry499[]{0u,0x18d030u,0u,0x192640u,0x18db50u};
constexpr uint32_t sysSlot499[]{0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t queues499[]{0x2ccb30u,0x2e9080u,0x2ce650u,0x2f7130u,0x2ea130u};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t modelTable499=0x728u, pools499=0x734u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t modelTable499=0x664u, pools499=0x670u;
#else
constexpr uint32_t modelTable499=0x664u, pools499=0x670u;
#endif
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t bank499=0x2f75dcu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t bank499=0x2e952cu;
#else
constexpr uint32_t bank499=0x2ea5dcu;
#endif
void boot499(Env &env) {
    clearArena(); stubs().reset();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(sysSlot499[GA2_DISC],sys499);
    put32(sys499+0x178u,self499); put32(sys499+0x17cu,pos499);
}
void seedEmission499() {
    t181test::seedNodePool(); t181test::seedDefaultHeap();
    put32(kData_Ptr_HandleTables_t105,0);
    put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    put32(kData_ObjCounter_t199,5); put32(kData_ListOwner_t199,draw499);
    put32(draw499+4u,draw499+0x100u); put32(draw499+0x12cu,sentinel499);
    put32(sentinel499,sentinel499); put32(sentinel499+4u,sentinel499);
    put32(kData_Ptr_SceneHolder_t195,draw499); put32(kData_Word_ObjSerial_t195,0x100u);
    put32(draw499+8u,draw499+0x200u);
    put32(kData_Word_HeapFree_t195,0x200000u);
    put32(sys499+modelTable499,models499);
    for(uint32_t i=0;i<0x40u;++i) {
        const uint32_t d=descs499+0x40u*i,m=motions499+0x20u*i;
        put32(models499+4u*i,d); put32(d+0xcu,clump499); put32(d+0x1cu,m);
        put32(m+0x10u,0x5f544d41u); put32(m+0x14u,1u);
    }
    put32(kData_Word_2cf7a4,0x21u); put32(kData_Word_2cf78c,0x31u);
    put32(clump499+4u,modes499); put32(clump499+8u,1u);
    put32(clump499+0x10u,modes499+0x100u); put32(clump499+0x18u,modes499+0x200u);
    put32(clump499+0x20u,modes499+0x300u); put32(modes499,1u);
    AxlFixedMemPool_Init(gptr<void>(sys499+pools499),objects499,0x1000u,0x400u);
    AxlFixedMemPool_Init(gptr<void>(sys499+pools499+0x18u),atoms499,0x2000u,0x800u);
    for(uint32_t i=0;i<16u;++i) put32(matrix499+4u*i,i%5u==0u?0x3f800000u:0u);
    put32(shotInput499+4u,matrix499); put32(shotInput499+0xcu,floatBitsOf(0.5f));
    put32(shotInput499+0x10u,floatBitsOf(2.25f));
    put32(self499+0x190u,floatBitsOf(1.f));
    put32(pos499+0x190u,floatBitsOf(4.f)); put32(pos499+0x194u,floatBitsOf(5.f));
    put32(pos499+0x198u,floatBitsOf(6.f));
    put32(shotParams499+0x0cu,floatBitsOf(0.25f));
    put32(shotParams499+0x10u,floatBitsOf(1.5f));
    put32(shotParams499+0x14u,floatBitsOf(3.f)); put32(shotParams499+0x1cu,floatBitsOf(1.f));
    put32(shotParams499+0x24u,0); put32(shotParams499+0x58u,0); put32(shotParams499+0x74u,0);
    put32(bank499+0x94u,0); put32(bank499+0x98u,0);
    put32(kData_RandomIndex,0);
    for(uint32_t i=0;i<521u;++i) put32(kData_RandomState+4u*i,0x01234567u*(i+1u));
    for(uint32_t i=0;i<6u*16u*2u;++i) put32(queues499[GA2_DISC]+4u*i,0);
}
void case499(bool guest) {
    Env env; if(!env.ok) return;
    boot499(env); seedEmission499();
    const uint64_t sp=::t115test::get(env.ctx,29u), s0=get(env.ctx,16u), s1=get(env.ctx,17u), ra=get(env.ctx,31u);
    const float old=2.25f, bias=0.25f, scale=1.5f;
    put32(shotInput499+0x10u,floatBitsOf(old));
    put32(shotParams499+0x0cu,floatBitsOf(bias));
    put32(shotParams499+0x10u,floatBitsOf(scale));
    const uint32_t secondRandom=0x01234567u*3u>>1u;
    const float expected=old+(bias+::ga2::fdivS(scale*static_cast<float>(static_cast<int32_t>(secondRandom)),::ga2::floatFromBits(0x4effffffu)));
    invoke<&C02186>(env,guest,entry499[GA2_DISC],gptr<void>(self499),gptr<void>(pos499),
        gptr<void>(shotInput499),gptr<void>(shotParams499));
    GA2T_CHECK(get32(shotInput499+0x10u)==floatBitsOf(expected));
    GA2T_CHECK(get32(kData_RandomIndex)==2u);
    GA2T_CHECK(get32(kData_ObjCounter_t199)>5u);
    const uint32_t frame=static_cast<uint32_t>(sp)-0x30u;
    GA2T_CHECK(::t115test::get(env.ctx,29u)==sp);
    GA2T_CHECK(get64(frame+0x10u)==s0 && get64(frame+0x18u)==s1 && get64(frame+0x20u)==ra);
    GA2T_CHECK(get32(frame)==floatBitsOf(4.f) && get32(frame+4u)==floatBitsOf(5.f) && get32(frame+8u)==floatBitsOf(6.f));
    GA2T_CHECK(env.preserved());
}
}
int runW499C02186() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) case499(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW499C02186);
}
#endif
GA2_END_DISC_NS
