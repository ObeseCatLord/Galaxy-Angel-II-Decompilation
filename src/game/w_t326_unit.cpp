// t326: unit crest initialization and unit model tasks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
    uint64_t sx326(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
}

// orig zettai 0x173f70, mugen-2 0x175a10; cluster C06860
// Initialize the unit and the crest fields.
void CUnitCrest_Init_C06860(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    CUnit_Construct_C06839(self);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t crest=0x2d51e8, table=0x2d5260, other=0x2d5248;
#else
    constexpr uint32_t crest=0x2d6d30, table=0x2d6da8, other=0x2d6d90;
#endif
    store<uint32_t>(self.addr+0x24,table);
    store<uint32_t>(self.addr+8,crest);
    store<uint32_t>(self.addr+0x2c,other);
    store<uint32_t>(self.addr+0x99c,0);
    store<uint32_t>(self.addr+0x970,0);
    for(uint32_t off=0x97c;off<=0x998;off+=4) store<uint32_t>(self.addr+off,0);
}

// orig zettai 0x16fa88, mugen-2 0x171528; cluster C06841
// Create tasks for entries of kind two, then queue the unit model pair.
void Game_UpdateUnitModelTasks_C06841(gptr<void> self,gptr<void> vectors,int32_t count)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    uint32_t cursor=load<uint32_t>(self.addr+0x340);
    int32_t kind=load<int32_t>(self.addr+0x168), n=0;
    auto entry=[&] { return load<uint32_t>(cursor); };
    const bool trail=kind==3;
    int32_t type=load<int32_t>(entry());
    if(type!=3 && !(type==2 && count==0)) {
        for(;;) {
            if(type==3 || n==count || n>=4) break;
            if(type==2) {
                if(trail) {
                    for(int32_t j=0;j<10;++j)
                        (void)Game_CreateTrailModelTask_C07076(self,load<uint32_t>(self.addr+0x2fc),
                            gptr<void>(entry()),vectors,sx326(static_cast<uint32_t>(count)),1,
                            static_cast<float>(j)*::ga2::floatFromBits(0x3c83126e));
                } else {
                    kind=load<int32_t>(self.addr+0x168);
                    const auto vec=gptr<void>(vectors.addr+static_cast<uint32_t>(n)*0x10u);
                    const uint32_t word=load<uint32_t>(self.addr+0x2fc);
                    if(kind==2) (void)Game_NewVectorShotTask_C07093(self,word,gptr<void>(entry()),vec,1);
                    else if(kind==1) (void)Game_NewCostedShotTask_C07033(self,word,gptr<void>(entry()),vec,1);
                    else if(kind==4) (void)Game_CreateShotModelTask_C07058(self,word,gptr<void>(entry()),vec,1);
                    else if(kind==5) (void)Game_CreateRotatedModelTask_C07106(self,word,gptr<void>(entry()),vec,1);
                }
                ++n;
            }
            cursor+=4;
            type=load<int32_t>(entry());
        }
    }
    if(count>0) {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t manager=0x2b6640, root=0x2cca6c;
#else
        constexpr uint32_t manager=0x2b8140, root=0x2ce58c;
#endif
        const uint32_t list=load<uint32_t>(load<uint32_t>(manager)+0xc);
        const uint32_t index=Game_GetWord448(gptr<void>(load<uint32_t>(root)));
        Game_QueueModelPair_C01837(gptr<void>(load<uint32_t>(list+index*4)),2,sx326(self.addr+0x180));
    }
}
GA2_END_DISC_NS
#endif
