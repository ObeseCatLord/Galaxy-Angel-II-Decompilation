// Friend-unit tactical update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
uint32_t game405() { return load<uint32_t>(GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c); }
uint32_t record405(int32_t index) { return Game_GetTableWord174(gptr<void>(game405()),index); }
bool alive405(uint32_t unit) { return unit && load<uint32_t>(unit+0x364) && load<int32_t>(unit+0x1d0)>0; }
void aim405(uint32_t object,float dt)
{
    const uint32_t entry=load<uint32_t>(object+8)+0x28;
    const uint32_t adjusted=object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),gptr<void>(adjusted),dt);
}
float distance405(uint32_t first,uint32_t second)
{
    auto a=vu::lqc2(first), b=vu::lqc2(second);
    b=vu::sub<vu::XYZ>(b,a,b); b=vu::mul<vu::XYZ>(b,b,b);
    b=vu::add<vu::X>(b,b,vu::bc<1>(b)); b=vu::add<vu::X>(b,b,vu::bc<2>(b));
    vu::set(4,a); vu::set(5,b); vu::setQ(vu::sqrt(vu::lane<vu::x>(b)));
    return vu::q();
}
void reset405(gptr<void> self,uint32_t clearAux)
{
    const uint32_t object=self.addr, randomize=load<uint32_t>(object+0x1f4);
    store<uint32_t>(object+0x2f4,0); store<uint32_t>(object+0x2f8,0);
    store<uint32_t>(object+0x300,object); store<uint32_t>(object+0x2fc,object);
    if(clearAux) store<uint32_t>(object+0x1fc,0);
    if(randomize) Game_RandomizeFloatPair(self);
}
}
// orig zettai 0x17ca40, mugen-2 0x17e4e0; cluster C06878
// Update the friend's target and tactical steering.
void CUnitFriend_vfn_4(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x38,ctx->f[20]); store<float>(frame.addr()+0x40,ctx->f[21]);
    struct Restore { uint32_t sp; R5900Context *ctx; ~Restore(){ctx->f[20]=load<float>(sp+0x38); ctx->f[21]=load<float>(sp+0x40);} } restore{frame.addr(),ctx};
    ctx->f[21]=dt;
    const uint32_t object=self.addr;
    if(load<uint32_t>(object+0x2f0)!=1) return;
    switch(load<uint32_t>(object+0x2f4)) {
    case 0: Game_SelectNearbyUnit_C06887(self,dt); return;
    case 1: Game_UpdateBoundarySteering_C06888(self,dt); return;
    case 2:
        if(!alive405(load<uint32_t>(object+0x2fc))) { reset405(self,1); return; }
        Game_UpdateRangeEmitters_C06897(dt,self); aim405(object,dt); return;
    case 4: {
        if(!alive405(load<uint32_t>(object+0x300))) { reset405(self,0); return; }
        bool checkTarget=Game_RangeBaseOfWord168(self)==0;
        if(!checkTarget) checkTarget=Game_RangeBaseOfWord168(self)==0x32;
        if(checkTarget) {
            const uint32_t target=load<uint32_t>(object+0x2fc);
            if(!load<uint32_t>(target+0x1dc)) {
                const int32_t range=Game_RangeBaseOfWord168(gptr<void>(target));
                if(range==1 || Game_RangeBaseOfWord168(gptr<void>(load<uint32_t>(object+0x2fc)))==0x33) {
                    uint32_t current=load<uint32_t>(object+0x2fc);
                    store<uint32_t>(current+0x2f4,6);
                    Game_LinkPositiveResource_C01934(gptr<void>(current),self);
                    current=load<uint32_t>(object+0x2fc);
                    Game_LinkPositiveResourceNext_C01935(gptr<void>(current),self);
                    current=load<uint32_t>(object+0x2fc);
                    store<uint32_t>(current+0x2f8,0); aim405(object,dt); return;
                }
            }
        }
        for(int32_t index=0;index<0x50;++index) {
            if(!Game_CheckRange168Transition(self,index)) continue;
            if(!record405(index) || !load<uint32_t>(record405(index)+0x364) || load<int32_t>(record405(index)+0x1d0)<=0) continue;
            const uint32_t candidate=record405(index);
            const float radius=Game_GetFloatByRange168(gptr<void>(candidate));
            const float distance=distance405(object+0x180,candidate+0x180);
            const float margin=distance-radius*load<float>(candidate+0x7f0);
            ctx->f[20]=margin;
            const uint32_t anchor=load<uint32_t>(object+0x300);
            if(load<uint32_t>(anchor+0x374+4*static_cast<uint32_t>(index)) &&
               record405(index)!=load<uint32_t>(object+0x2fc) && margin<load<float>(object+0x34c)) {
                store<uint32_t>(object+0x2fc,candidate); store<uint32_t>(object+0x304,1); break;
            }
        }
        aim405(object,dt); return;
    }
    case 5: {
        const uint32_t anchor=load<uint32_t>(object+0x300);
        if(!anchor || !load<uint32_t>(anchor+0x364)) { reset405(self,1); return; }
        Game_UpdateRangeEmitters_C06897(dt,self); aim405(object,dt);
        if(!alive405(load<uint32_t>(object+0x2fc))) {
            const uint32_t replacement=load<uint32_t>(object+0x300);
            store<uint32_t>(object+0x2f4,4); store<uint32_t>(object+0x2fc,replacement); store<uint32_t>(object+0x304,0);
        }
        return;
    }
    default: return;
    }
}
#endif
GA2_END_DISC_NS
