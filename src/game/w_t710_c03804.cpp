#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1ee090, mugen-1 0x207058, mugen-2 0x1efb48, eigou-1 0x213298, eigou-2 0x207cc0; cluster C03804
uint32_t C03804(gptr<void>,uint64_t,uint64_t,uint64_t count,gptr<const int32_t> words)
{
    ::ga2::GuestFrame frame(0x30);
    for(unsigned i=0;i<4;++i)w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
    if(count!=2)return 4;
    constexpr uint32_t slots[]={0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
    constexpr uint32_t sizes[]={0x84,0x88,0x84,0x88,0x88};
    const uint32_t packed=(load<uint32_t>(words.addr)<<16)|load<uint32_t>(words.addr+4);
    uint32_t render=load<uint32_t>(slots[GA2_DISC]);
    if(!render){
        render=C00059(sizes[GA2_DISC]).addr;
        Game_InitObject2D6308(gptr<void>(render));
        store<uint32_t>(slots[GA2_DISC],render);
    }
    C03930(gptr<void>(render),static_cast<int32_t>(packed),0,1);
    return 0;
}
GA2_END_DISC_NS
