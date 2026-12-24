#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_FAMILY_IS(A)
// orig zettai 0x178ee8, mugen-2 0x17a988; cluster C06873
// Finish the offset shot when its linked object is no longer active.
void Game_FinishOffsetShot_C06873(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x48u)==3u) return;
    const uint32_t target=load<uint32_t>(s+0x54u);
    if(target && load<uint32_t>(target+0x364u) && load<int32_t>(target+0x1d0u)>0) return;
    const uint32_t shot=load<uint32_t>(s+0x58u);
    if(load<uint32_t>(shot+0xd0u)) (void)Game_CreateModelTask_C07010(gptr<void>(s+0xa0u),-1,gptr<void>(0u));
    store<uint32_t>(load<uint32_t>(s+0x58u)+0xd0u,0u);
    Game_QueueTreeAt5CAndClear_C02041(self);
    store<uint32_t>(s+0x48u,3u);
}
#endif

// orig zettai 0x178dc8, mugen-1 0x183b48, mugen-2 0x17a868, eigou-1 0x187a68, eigou-2 0x184668; cluster C02031
// Set the requested state for states 1 and 2.
void Game_RequestOffsetState_C02031(float dt,gptr<void> self,uint32_t value)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
    const uint32_t state=load<uint32_t>(self.addr+0x48u);
    if(state!=1u && state!=2u) return;
    store<uint32_t>(self.addr+0x64u,value);
    if(load<uint32_t>(self.addr+0x50u)&1u)
    {
        store<float>(self.addr+0xfcu,dt);
        store<uint32_t>(self.addr+0x48u,4u);
    }
    else
    {
        Game_CreateOffsetShot_C02027(self);
        store<uint32_t>(self.addr+0x48u,5u);
    }
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1cec30, eigou-1 0x1d62e0, eigou-2 0x1cf7c8; cluster C03068
// Forward the incoming arguments with the two fixed task indices.
gptr<void> Game_CreateIndexedPair_C03068(gptr<void> parent,uint64_t word,gptr<void> matrix)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kRa);
    return Game_CreateTransformedTask_C03066(parent,word,matrix,0x21,0x22);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x18be68; cluster C02121
// CUnitFriend::vfn_8: attach a pair task to frame 300.
void CUnitFriend_vfn_8(gptr<void> self)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kS0+1u); w114::save(f,0x10u,w114::kRa);
    const uint32_t game=load<uint32_t>(0x2f7070u);
    const uint32_t frame=Game_GetClumpFrameByUserId_C01933(self,300u).addr;
    (void)Game_CreatePairTask_C03184(gptr<void>(load<uint32_t>(game+0xea4u)+0x1b80u),self,frame+0x70u);
}
#endif
GA2_END_DISC_NS
