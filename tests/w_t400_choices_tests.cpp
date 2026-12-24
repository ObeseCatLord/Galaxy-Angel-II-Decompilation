// Synthetic unshuffled and shuffled event choices across all disc layouts.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_n5_c.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void choices400(bool guest,bool shuffle)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t owner=0x900000, db=0x910000, header=0x920000;
    constexpr uint32_t handle=0x930000, manager=0x940000, slots=0x950000, gen=0x960000;
    constexpr uint32_t image=0x970000, panel=0x980000, texts=0x990000, source=0x9a0000;
    constexpr uint32_t countOffset=GA2_FAMILY_IS(A)?0x9c:GA2_DISC_IS(EIGOU_1)?0xc8:0xa0;
    constexpr uint32_t selectedOffset=GA2_FAMILY_IS(A)?0x98:GA2_DISC_IS(EIGOU_1)?0xc4:0x9c;
    constexpr uint32_t modeOffset=GA2_FAMILY_IS(A)?0x88:GA2_DISC_IS(EIGOU_1)?0xb4:0x8c;
    constexpr uint32_t textOffset=GA2_FAMILY_IS(A)?0x4d4:GA2_DISC_IS(EIGOU_1)?0x500:0x4d8;
    constexpr uint32_t orderOffset=GA2_FAMILY_IS(A)?0x65a:GA2_DISC_IS(EIGOU_1)?0x686:0x65e;
    constexpr uint32_t positionOffset=GA2_FAMILY_IS(A)?0x668:GA2_DISC_IS(EIGOU_1)?0x694:0x66c;
    put32(kData_Ptr_ResourceDb_C04209_t166,db); put32(db+8,header); put32(header+4,0);
#if GA2_FAMILY_IS(A)
    put32(kData_Word_2cda28,0);
#endif
    put32(kData_Ptr_HandleTable_t104,handle); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(handle+4,slots); put32(handle+8,slots+8); put32(handle+0x14,gen);
    put32(manager+0xc,0x10000); put32(manager+0x10,0x10001);
    put32(gen,1); put32(gen+4,1); put32(slots,image); put32(slots+4,panel);
    put32(owner+0x48,0x40); // keeps the later C03592 effect update inactive
    for (uint32_t i=0;i<3;++i) {
        put32(texts+4*i,source+0x100*i);
        ::ga2::store<uint8_t>(source+0x100*i,static_cast<uint8_t>('A'+i));
        ::ga2::store<uint8_t>(source+0x100*i+1,0);
    }
    put32(kData_RngState_7fd890,0); put32(kData_RngState_7fd890+8,4);
    put32(kData_RngState_7fd890+12,2); put32(kData_RngState_7fd890+16,0);
    env.prepare();
    invoke<&C03598>(env,guest,kAddr_C03598,gptr<void>(owner),int32_t(12),int32_t(34),gptr<void>(texts),
                    int64_t(3),shuffle?0x100000000ull:0ull,int64_t(1));
    GA2T_CHECK(get32(owner+0x48)==0x58 && get32(owner+0x6c)==12 && get32(owner+0x70)==34);
    GA2T_CHECK(get32(owner+0x7c)==0xffffffff && get32(owner+countOffset)==3 && get32(owner+selectedOffset)==0);
    GA2T_CHECK(get32(owner+0x4c)==1 && get32(owner+modeOffset)==(GA2_DISC_IS(EIGOU_1)?8u:6u));
    GA2T_CHECK(get32(owner+modeOffset+4)==0 && get32(owner+positionOffset)==floatBitsOf(105.f));
    GA2T_CHECK(get32(owner+positionOffset+0xc)==0x3e2aaaaa);
    for (uint32_t i=0;i<3;++i) {
        const uint32_t expected=shuffle?2-i:i;
        GA2T_CHECK(get16(owner+orderOffset+2*i)==expected);
        GA2T_CHECK(::ga2::load<uint8_t>(owner+textOffset+0x41*i)==static_cast<uint8_t>('A'+expected));
        GA2T_CHECK(::ga2::load<uint8_t>(owner+textOffset+0x41*i+0x40)==0);
    }
    GA2T_CHECK(get32(kData_RngState_7fd890)==(shuffle?3u:0u));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW400Choices()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) for (bool shuffle:{false,true}) choices400(guest,shuffle);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW400Choices);
}
GA2_END_DISC_NS
