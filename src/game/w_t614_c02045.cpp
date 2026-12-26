// orig zettai 0x179610, mugen-1 0x184308, mugen-2 0x17b0b0, eigou-1 0x188228, eigou-2 0x184e28; cluster C02045
// Resize the flyer vector to the live resource count, then allocate and construct each indexed trick flyer.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t kVectorOffset[5]={0x9b0u,0xaa0u,0x9b0u,0xba0u,0xaa0u};
constexpr uint32_t kCountSlot[5]={0x2ccfd0u,0x2e9558u,0x2ceaf0u,0x2f7608u,0x2ea608u};
constexpr uint32_t kExtraSlot[5]={0x2ccfd4u,0x2e955cu,0x2ceaf4u,0x2f760cu,0x2ea60cu};
constexpr uint32_t kManagerSlot[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
uint64_t sx(uint32_t x){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));}
uint32_t sra2(uint32_t x){return (x>>2u)|((x&0x80000000u)?0xc0000000u:0u);}
}

void C02045(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x60u);
    for(unsigned i=0;i<8u;++i) w114::save(frame,0x10u+8u*i,16u+i);
    w114::save(frame,0x50u,30u);
    w114::save(frame,0x58u,w114::kRa);
    const uint32_t vector=self.addr+kVectorOffset[GA2_DISC];
    const uint32_t firstSlot=kCountSlot[GA2_DISC];
    const uint32_t countWord=load<uint32_t>(firstSlot)+load<uint32_t>(kExtraSlot[GA2_DISC]);
    const uint64_t count=sx(countWord);
    const uint32_t begin=load<uint32_t>(vector+4u), end=load<uint32_t>(vector+8u);
    const uint32_t oldCountWord=sra2(end-begin);
    const uint64_t oldCount=sx(oldCountWord);
    store<uint32_t>(frame.addr()+4u,0u);
    store<uint32_t>(frame.addr()+8u,path.addr);
    if(count<oldCount) {
        const uint32_t newEnd=begin+countWord*4u;
        (void)Libc_memmove(gptr<void>(newEnd),gptr<const void>(end),0u);
        store<uint32_t>(vector+8u,newEnd);
    } else {
        const uint32_t extraWord=countWord-oldCountWord;
        Game_FlyerVecFillInsert_C06448(gptr<void>(vector),gptr<void>(end),sx(extraWord),gptr<const uint32_t>(frame.addr()+4u));
    }
    uint32_t i=0u;
    while(sx(i)<sx(load<uint32_t>(firstSlot)+load<uint32_t>(kExtraSlot[GA2_DISC]))) {
        const uint32_t manager=load<uint32_t>(kManagerSlot[GA2_DISC]);
        const gptr<void> target=C00419(gptr<void>(load<uint32_t>(manager+4u)),path,0u);
        const uint32_t slot=load<uint32_t>(vector+4u)+i*4u;
        const gptr<void> object=C00059(0x110u);
        const uint32_t first=load<uint32_t>(firstSlot);
        COCTrickFlyer_COCTrickFlyer(object,self.addr,target,i,static_cast<uint64_t>(!(sx(i)<sx(first))));
        store<uint32_t>(slot,object.addr);
        ++i;
    }
}
GA2_END_DISC_NS
