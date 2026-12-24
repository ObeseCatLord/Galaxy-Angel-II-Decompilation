// Unit effect construction and model queueing.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
#if GA2_FAMILY_IS(A)
// orig zettai 0x16fd20, mugen-2 0x1717c0; cluster C06842
// Start the owner's effects from the first kind-three record onward.
void C06842(gptr<void> self,uint64_t alternate)
{
    ::ga2::GuestFrame frame(0x20);
    for(unsigned i=0;i<3;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x18,31);
    if(alternate && load<uint32_t>(self.addr+0x168)==3) {
        (void)Game_CreateOwnerEffect_C07088(self.addr);
        return;
    }
    uint32_t cursor=load<uint32_t>(self.addr+0x340);
    while(load<uint32_t>(load<uint32_t>(cursor))!=3) cursor+=4;
    while(cursor!=load<uint32_t>(self.addr+0x344)) {
        const uint32_t info=load<uint32_t>(cursor);
        switch(load<uint32_t>(self.addr+0x168)) {
        case 1: (void)Game_CreatePairModelEffect_C07046(self.addr,info); break;
        case 2: (void)Game_CreateCounterEffect_C07100(self.addr,load<uint32_t>(self.addr+0x2fc),info); break;
        case 3: (void)Game_CreateShotEffect_C07082(self.addr,load<uint32_t>(self.addr+0x2fc),info); break;
        case 4: (void)Game_NewModelSetEffect_C07064(self,gptr<void>(info),1); break;
        case 5: (void)Game_NewModelCostTask_C07130(self,load<uint32_t>(self.addr+0x2fc),gptr<void>(info)); break;
        }
        cursor+=4;
    }
    constexpr uint32_t root=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    constexpr uint32_t manager=GA2_DISC_IS(ZETTAI)?0x2b6640:0x2b8140;
    const uint32_t table=load<uint32_t>(load<uint32_t>(manager)+0xc);
    const uint32_t index=Game_GetWord448(gptr<void>(load<uint32_t>(root)));
    const uint64_t target=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self.addr+0x180)));
    Game_QueueModelPair_C01837(gptr<void>(load<uint32_t>(table+4*index)),3,target);
}
#endif
GA2_END_DISC_NS
