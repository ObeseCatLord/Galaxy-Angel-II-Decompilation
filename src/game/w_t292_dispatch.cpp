#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t systemWord=0x2e8fbcu, handles=0x2d29c0u, emptyWord=0x5092e8u;
#else
constexpr uint32_t systemWord=0x2ea06cu, handles=0x2d3a40u, emptyWord=0x50a768u;
#endif
uint32_t table292()
{
    uint32_t p=load<uint32_t>(handles);
    if(!p) { p=C00059(0x144cu).addr; Common_InitRaHandleTables_C00077(gptr<void>(p)); store<uint32_t>(handles,p); }
    return p;
}
void release292(uint32_t self,uint32_t off)
{
    Common_QueueTreeOfHandle_C00102(table292(),load<uint32_t>(self+off));
    store<uint32_t>(self+off,load<uint32_t>(emptyWord));
}
}
// orig mugen-1 0x1bf488, eigou-2 0x1c0020; cluster C07302
// Dispatch the indexed unit operation and maintain its two queued handles.
uint64_t Game_DispatchUnitOperation_C07302(gptr<void> unit,gptr<void> self)
{
    ::ga2::GuestFrame f(0x70u);
    for(unsigned i=0;i<7;++i) w114::save(f,0x20u+8u*i,16u+i);
    w114::save(f,0x58u,w114::kRa);
    store<float>(f.addr()+0x60u,::ga2::g_env.ctx->f[20]);
    const uint32_t system=load<uint32_t>(systemWord);
    const uint32_t object=Game_GetTableWord178(gptr<void>(system),0x46);
    const uint32_t mode=static_cast<uint32_t>(Common_GetIndexedByte2(unit,0u));
    const uint32_t s=self.addr;
    switch(mode)
    {
    case 0:
        if(object)
        {
            const uint32_t frame=Game_GetClumpFrameByUserId_C01933(gptr<void>(object),100u).addr;
            auto a=Game_NewIndexedCloneSprite_C02404(0x67,frame+0x70u,2u,1u,0.0f,0.0f,3.0f);
            store<uint32_t>(s+0xb0u,load<uint32_t>(a.addr+0x30u));
            auto b=Game_NewIndexedCloneSprite_C02404(0x68,frame+0x70u,2u,1u,0.0f,0.0f,8.0f);
            store<uint32_t>(s+0xb4u,load<uint32_t>(b.addr+0x30u));
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x76u),frame+0xa0u,b);
            store<uint32_t>(object+0x338u,0u);
        }
        break;
    case 1:
        if(object)
        {
            const uint32_t frame=Game_GetClumpFrameByUserId_C01933(gptr<void>(object),100u).addr;
            release292(s,0xb0u); release292(s,0xb4u);
            (void)Game_NewIndexedCloneSprite_C02404(0x69,frame+0x70u,1u,1u,0.0f,0.0f,0.0f);
            const uint32_t game=load<uint32_t>(systemWord);
            const uint32_t parent=load<uint32_t>(game+0xcb8u)+0x1180u;
            (void)Game_CreateTransformedTask_C03066(gptr<void>(parent),object,gptr<void>(frame+0x70u),0x2a,0x2b);
        }
        break;
    case 2: if(object) store<uint32_t>(object+0x338u,0u); break;
    case 3: if(object) store<uint32_t>(object+0x338u,1u); break;
    case 4: if(object) { release292(s,0xb0u); release292(s,0xb4u); } break;
    case 10:
        for(int32_t i=0;i<0x4f;++i)
        {
            const uint32_t p=Game_GetTableWord178(gptr<void>(load<uint32_t>(systemWord)),i);
            if(p && load<uint32_t>(p+0x3bcu) && Game_IsWord16COneOrConst(gptr<void>(p))==1u)
                (void)Game_WalkWordRange_C02214(gptr<void>(p));
        }
        break;
    default: break;
    }
    return 0u;
}
GA2_END_DISC_NS
#endif
