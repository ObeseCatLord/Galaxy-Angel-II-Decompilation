// t325: slot probes on zettai and mugen-2.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t holder325=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
}
// orig zettai 0x1627b0, mugen-2 0x164250; cluster C06807
// Probe the selected slot or scan the holder's slots, then consume and queue the hit.
uint32_t Game_ProbeSlotAndQueue_C06807(gptr<void> self,gptr<void> request)
{
    ::ga2::GuestFrame f(0x80);
    for(unsigned i=0;i<7;++i) w114::save(f,0x30+8*i,16+i);
    w114::save(f,0x68,31);
    store<float>(f.addr()+0x70,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{f.addr()+0x70};
    const uint32_t p=request.addr;
    const uint32_t index=load<uint32_t>(p+0x24);
    const uint32_t owner=load<uint32_t>(self.addr+0x174+index*4);
    int32_t amount=::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(p+0x20)))*load<float>(owner+0x278));
    if(amount<2) amount=2;
    store<uint32_t>(p+0x20,static_cast<uint32_t>(amount));
    if(!load<uint32_t>(self.addr+0x5f0))
        store<uint32_t>(p+0x20,0);
    const uint32_t h=load<uint32_t>(holder325);
    const uint32_t mode=Game_GetWord448(gptr<void>(h));
    auto sphere=[&](uint32_t slot,uint32_t point) {
        const float r=Game_GetFloatByRange168(gptr<void>(slot))*load<float>(slot+0x7ec);
        Game_ComputeObjectPointByRange(gptr<void>(slot),gptr<void>(point));
        return Common_PointNearSegment_C00065(r,gptr<const void>(point),gptr<const void>(p),gptr<const void>(p+0x10));
    };
    auto finish=[&](uint32_t hit,bool consume)->uint32_t {
        if(consume) Game_ConsumeFirstPositiveNode_C02344(load<uint32_t>(hit+0x624),request);
        const uint32_t current=Game_GetWord448(gptr<void>(h));
        const uint32_t target=load<uint32_t>(load<uint32_t>(h+0xc)+current*4);
        const int32_t group=load<int32_t>(p+0x30);
        if(group>=0 && group<3) Game_QueueModelPair_C01837(gptr<void>(target),group==0?0x13:0x14,hit+0x180);
        return hit;
    };
    if(mode==0 || mode==1 || mode==3) {
        for(uint32_t i=0;i<0x50;++i) {
            const uint32_t slot=load<uint32_t>(h+0x174+4*i);
            if(!slot || !load<uint32_t>(slot+0x364) || Game_RangeBaseOfWord168(gptr<void>(slot))!=10 ||
               load<int32_t>(slot+0x1d0)<=0 || !sphere(slot,f.addr())) continue;
            store<uint32_t>(p+0x38,load<uint32_t>(slot+0x168));
            store<uint32_t>(slot+0x374+index*4,1);
            store<uint32_t>(slot+0x4b0+index*4,0);
            return finish(slot,true);
        }
        return 0;
    }
    if(mode!=2 && mode!=5) return 0;
    if(index==load<uint32_t>(h+0x544)) {
        constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
        const uint32_t hs=handles[GA2_DISC];
        uint32_t table=load<uint32_t>(hs);
        if(!table) {
            table=C00059(0x144c).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(hs,table);
        }
        uint32_t node=Common_ObjectOfLink(gptr<void>(table),0x8f).addr;
        while(node) {
            if(!Game_GetWord_C02385(gptr<void>(node))) {
                const auto point=Game_GetAddressPlus70_C02383(gptr<void>(node));
                if(Common_PointNearSegment_C00065(Game_GetConstantFloat_C02384(),gptr<const void>(point.addr),
                    gptr<const void>(p),gptr<const void>(p+0x10))) {
                    Game_InitializeHalfScale_C02382(gptr<void>(node));
                    return 0;
                }
            }
            const uint32_t next=load<uint32_t>(node+0x1c);
            node=next?next-0x1c:0;
        }
        const uint32_t slot=Game_GetWord2FCOfCurrentObject(self);
        if(!slot) return 0;
        const float radius=Game_GetFloatByRange168(gptr<void>(slot));
        Game_ComputeObjectPointByRange(gptr<void>(slot),gptr<void>(f.addr()+0x10));
        if(!Common_PointNearSegment_C00065(radius,gptr<const void>(f.addr()+0x10),
             gptr<const void>(p),gptr<const void>(p+0x10)) ||
           !Game_ProbeNearestHit_C02335(load<uint32_t>(slot+0x624),request)) return 0;
        store<uint32_t>(p+0x38,load<uint32_t>(slot+0x168));
        const uint32_t selected=load<uint32_t>(h+0x174+4*index);
        if(selected && load<uint32_t>(selected+0x364) && load<uint32_t>(selected+0x1ec)) {
            const int32_t limit=load<int32_t>(selected+0x1e4), old=load<int32_t>(selected+0x1e8);
            if(old>=limit) store<uint32_t>(selected+0x1e8,static_cast<uint32_t>(limit));
            else {
                const int32_t delta=::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(p+0x28)))*load<float>(selected+0x298));
                store<uint32_t>(selected+0x1e8,static_cast<uint32_t>(old)+static_cast<uint32_t>(delta));
            }
        }
        return finish(slot,true);
    }
    for(uint32_t i=0;i<0x50;++i) {
        const uint32_t slot=load<uint32_t>(h+0x174+4*i);
        if(!slot || !load<uint32_t>(slot+0x364) || Game_RangeBaseOfWord168(gptr<void>(slot))==10 ||
           !sphere(slot,f.addr()+0x20)) continue;
        const uint32_t target=load<uint32_t>(slot+0x624);
        if(!Game_ProbeNearestHit_C02335(target,request)) continue;
        store<uint32_t>(p+0x38,load<uint32_t>(slot+0x168));
        const uint32_t selected=load<uint32_t>(h+0x174+4*index);
        if(selected && load<uint32_t>(selected+0x364) && load<uint32_t>(selected+0x1ec)) {
            const int32_t limit=load<int32_t>(selected+0x1e4), old=load<int32_t>(selected+0x1e8);
            if(old>=limit) store<uint32_t>(selected+0x1e8,static_cast<uint32_t>(limit));
            else {
                const int32_t delta=::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(p+0x28)))*load<float>(selected+0x298));
                store<uint32_t>(selected+0x1e8,static_cast<uint32_t>(old)+static_cast<uint32_t>(delta));
            }
        }
        return finish(slot,true);
    }
    return 0;
}
GA2_END_DISC_NS
#endif
