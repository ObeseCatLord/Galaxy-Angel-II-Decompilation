// Post effect collision tests and the resulting task and scene record dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_FAMILY_IS(A)
namespace {
namespace vu = ::ga2::vu0;
constexpr uint32_t roots346[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t queues346[]{0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
constexpr uint32_t scratchCount346[]{0,0x2e954c,0,0x2f75fc,0x2ea5fc};
constexpr uint32_t scratchVectors346[]{0,0x508fc0,0,0x517840,0x50a440};
constexpr uint32_t otherCount346[]{0,0x2e9550,0,0x2f7600,0x2ea600};
constexpr uint32_t otherVectors346[]{0,0x508ff0,0,0x517870,0x50a470};
constexpr uint32_t model346 = GA2_DISC_IS(EIGOU_1)?0x360u:0x340u;
constexpr uint32_t tag346 = GA2_DISC_IS(EIGOU_1)?0xb58u:0xa58u;
constexpr uint32_t sceneIndex346 = GA2_DISC_IS(EIGOU_1)?0x760u:0x680u;

gptr<void> ptr346(uint32_t a) { return gptr<void>(a); }
uint32_t root346() { return load<uint32_t>(roots346[GA2_DISC]); }
void queue346(uint32_t owner, int32_t group) {
    const uint32_t queue=load<uint32_t>(queues346[GA2_DISC]);
    const uint32_t slots=load<uint32_t>(queue+0xc);
    const uint32_t index=load<uint32_t>(root346()+(GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u));
    Game_QueueModelPair_C01837(ptr346(load<uint32_t>(slots+4*index)),group,owner+0x190u);
}
// The VU normalizes the difference of the two positions before projecting it
// onto the direction at owner + 0x1a0. Keep the intermediate VU registers.
float projection346(uint32_t owner, uint32_t scratch) {
    const uint32_t target=load<uint32_t>(owner+model346);
    auto v=vu::sub<vu::XYZW>(vu::reg(4),vu::lqc2(target+0x190),vu::lqc2(owner+0x190));
    vu::set(4,v); vu::sqc2(scratch,v); v=vu::lqc2(scratch);
    auto sum=vu::mul<vu::XYZ>(vu::reg(5),v,v);
    sum=vu::add<vu::X>(sum,sum,vu::bc<1>(sum));
    sum=vu::add<vu::X>(sum,sum,vu::bc<2>(sum));
    const float length=vu::sqrt(vu::lane<0>(sum));
    vu::setQ(length);
    sum=vu::addq<vu::X>(sum,vu::reg(0),length);
    vu::setQ(vu::div(vu::lane<3>(vu::reg(0)),vu::lane<0>(sum)));
    auto normal=vu::sub<vu::XYZW>(vu::reg(6),vu::reg(0),vu::reg(0));
    normal=vu::mulq<vu::XYZ>(normal,v,vu::q());
    vu::set(6,normal); vu::sqc2(scratch,normal);
    // Both projections reload vf4 and vf5 before the three-lane multiply.
    const auto unit=vu::lqc2(scratch);
    const auto direction=vu::lqc2(owner+0x1a0);
    vu::set(5,direction);
    auto dot=vu::mul<vu::XYZ>(unit,unit,direction);
    dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot));
    dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
    vu::set(4,dot);
    return vu::lane<0>(dot);
}
void direction346(uint32_t owner, uint32_t scratch, uint32_t desc, uint32_t bias) {
    Game_RandomDirectionFromLink_C01720(root346(),ptr346(scratch),ptr346(owner),static_cast<int32_t>(bias));
    (void)desc;
}
void sound346(uint32_t owner, int32_t index) {
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[12]=0.f; ctx->f[13]=0.f; ctx->f[14]=0.f;
    (void)Game_NewIndexedCloneSprite_C02404(index,load<uint32_t>(owner+tag346),1,0,0.f,0.f,0.f);
}
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x17b088, eigou-1 0x17ee90, eigou-2 0x17bba8; cluster C01926
// Advance the selected effect using its distance, direction and timer.
void C01926(float elapsed, float distance, gptr<void> descriptor, gptr<void> object)
{
    ::ga2::GuestFrame frame(0xf0);
    for (unsigned i=0;i<7;++i) w114::save(frame,0x90+8*i,16+i);
    w114::save(frame,0xc8,31);
    uint32_t saved[3];
    for(unsigned i=0;i<3;++i) {
        std::memcpy(&saved[i],&::ga2::g_env.ctx->f[20+i],4);
        store<uint32_t>(frame.addr()+0xd0+8*i,saved[i]);
    }
    auto restore=[&] {
        for(unsigned i=0;i<3;++i) std::memcpy(&::ga2::g_env.ctx->f[20+i],&saved[i],4);
    };
    const uint32_t d=descriptor.addr, o=object.addr;
    const float ratio1=Game_ClampedRatioOfSlot_C01951(object);
    const float upper=load<float>(d+0x14)*ratio1;
    const float ratio2=Game_ClampedRatioOfSlot_C01951(object);
    const float lowerScale=load<float>(d+0x1c)*ratio2;
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[20]=upper; ctx->f[21]=elapsed; ctx->f[22]=distance;
    bool available=!(load<uint32_t>(o+(GA2_DISC_IS(EIGOU_1)?0x3a4u:0x384u)) && load<float>(o+0x1b8)!=0.f);
    bool crossingClear=true;
    if (lowerScale>0.f) {
        const uint32_t link=load<uint32_t>(d+8);
        if (link) {
            const float x=load<float>(o+0x190), z=load<float>(o+0x198);
            const float scale=::ga2::floatFromBits(0x3a83126e);
            const int32_t hit=Game_FindCrossingMapSegmentOfWord510(
                (load<float>(link+0x20)*lowerScale+x)*scale,
                (load<float>(link+0x28)*lowerScale+z)*scale,
                x*scale,z*scale,ptr346(root346()),gptr<float>(0));
            crossingClear=hit==0;
        }
    }
    if (load<uint32_t>(o+(GA2_DISC_IS(EIGOU_1)?0x220u:0x214u)) && load<int32_t>(o+(GA2_DISC_IS(EIGOU_1)?0x21cu:0x210u))<1) { restore(); return; }
    const int32_t type=load<int32_t>(d);
    const float timer=load<float>(d+0xb0);
    const int32_t mode=load<int32_t>(o+0x170);
    const bool marked=load<uint32_t>(d+4)==0x238cu;
    const uint32_t temp=frame.addr();
    if (type==1) {
        const float dot=projection346(o,temp);
        ctx->f[20]=dot;
        if (!(Libc_cosf(load<float>(d+0x10))<=dot) ||
            !(distance<=load<float>(d+0x14)) || !(load<float>(d+0x18)<=distance)) { restore(); return; }
        const float period=load<float>(d+0xc);
        if (mode==2) {
            if (period<=timer) {
                Game_CreateRotatedParamTask_C02248(descriptor,object);
                store<float>(d+0xb0,0.f);
            } else store<float>(d+0xb0,timer+elapsed);
        } else if (period<=timer) {
            const float radians=::ga2::floatFromBits(0x3c8efa34);
            (void)Game_RandomRotationRow2_C02242(ptr346(temp+0x10),ptr346(o+(GA2_DISC_IS(EIGOU_1)?0x870u:0x780u)),
                load<float>(d+0x50)*radians,load<float>(d+0x54)*radians);
            auto scale=vu::qmtc2AfterMfc1(load<float>(d+0x24),25);
            vu::set(5,scale);
            auto v=vu::mul<vu::XYZ>(vu::lqc2(temp+0x10),vu::lqc2(temp+0x10),vu::bc<0>(scale));
            vu::set(4,v); vu::sqc2(temp+0x10,v);
            (void)Game_CreateKindModelTask_C02453(d,mode);
            const uint32_t link=load<uint32_t>(d+8);
            for(unsigned i=0;i<3;++i) {
                ctx->f[12+i]=load<float>(link+0x30+4*i);
                ctx->f[15+i]=load<float>(temp+0x10+4*i);
            }
            (void)Game_CreateParamTask_C02238(object,descriptor,0);
            store<float>(d+0xb0,0.f);
            queue346(o,1);
        } else store<float>(d+0xb0,timer+elapsed);
        restore(); return;
    }
    if (type==2) {
        if (!(distance<=load<float>(d+0x14)) || !(load<float>(d+0x18)<=distance)) {
            // Both shot sequences restart when mode 3 leaves firing range.
            if (mode==3) {
                store<uint32_t>(scratchCount346[GA2_DISC],0);
                store<uint32_t>(otherCount346[GA2_DISC],0);
            }
            restore(); return;
        }
        if (mode<1 || mode>7) {
            restore(); return;
        }
        const bool special=marked;
        if (mode==3) {
            if (timer<=0.f) {
                const uint32_t counter=scratchCount346[GA2_DISC], vectors=scratchVectors346[GA2_DISC];
                if (special) {
                    if (!load<uint32_t>(counter)) {
                        for(unsigned i=0;i<3;++i) direction346(o,vectors+16*i,d,load<uint32_t>(d+0x28));
                        sound346(o,0x59);
                    }
                } else if (!load<uint32_t>(otherCount346[GA2_DISC])) {
                    for(unsigned i=0;i<3;++i) direction346(o,otherVectors346[GA2_DISC]+16*i,d,load<uint32_t>(d+0x28));
                }
                const uint32_t countSlot=special?counter:otherCount346[GA2_DISC];
                const int32_t count=load<int32_t>(countSlot);
                store<int32_t>(countSlot,count<10?count+1:0);
                store<float>(d+0xb0,count<10?elapsed:load<float>(d+0xc));
                ctx->f[12]=0.f;
                (void)Game_CreateModelPairTask_C03141(object,ptr346(load<uint32_t>(o+model346)),descriptor,
                    ptr346(special?vectors:otherVectors346[GA2_DISC]),0,2,special ? 0u : 1u,0,0.f);
                queue346(o,2);
            } else store<float>(d+0xb0,timer-elapsed);
            restore(); return;
        }
        if (!(timer<=0.f)) { store<float>(d+0xb0,timer-elapsed); restore(); return; }
        const uint32_t scratch=temp+(mode==1?0x20:mode==2?0x30:mode==4?0x40:mode==5?0x50:mode==6?0x60:0x70);
        if (mode==5) Game_DirectionToRandomEntry_C01672(root346(),ptr346(scratch),object,load<int32_t>(d+0x28));
        else direction346(o,scratch,d,load<uint32_t>(d+0x28));
        const uint32_t model=load<uint32_t>(o+model346);
        switch(mode) {
        case 1: (void)Game_CreateEffectTask_C03088(object,model,descriptor,ptr346(scratch),ptr346(0),0); break;
        case 2: (void)Game_NewRecordedShotTask_C03158(object,model,descriptor,ptr346(scratch),0,0); break;
        case 4: (void)Game_NewModelShotTask_C03126(object,model,descriptor,ptr346(scratch),0,0); break;
        case 5: (void)Game_CreateEffectRecordTask_C03102(object,model,descriptor,ptr346(scratch),0,0,0,0); break;
        case 6: (void)Game_NewRecordedMatrixShotTask_C03176(object,model,descriptor,ptr346(scratch),0,0); break;
        case 7: (void)Game_CreateEffectTask_C03088(object,model,descriptor,ptr346(scratch),ptr346(0),0); break;
        }
        store<float>(d+0xb0,load<float>(d+0xc));
        if(special) sound346(o,mode==1?9:mode==2?0x5a:mode==4?0x58:mode==5?5:mode==6?0x5b:0x5c);
        queue346(o,2);
        restore(); return;
    }
    if (type!=3 || !(distance<=upper) || !(load<float>(d+0x18)<=distance)) { restore(); return; }
    const uint32_t phase=load<uint32_t>(o+(GA2_DISC_IS(EIGOU_1)?0x720u:0x648u));
    if ((phase && phase!=3) || !available || !crossingClear) { restore(); return; }
    bool facing=false;
    if (load<float>(d+0x10)>0.f) {
        const float dot=projection346(o,temp+0x80);
        facing=Libc_cosf(load<float>(d+0x10))<=dot;
    }
    const uint32_t model=load<uint32_t>(o+model346);
    int32_t queue=0;
    switch(mode) {
    case 2: (void)Game_CreateCounterEffect_C03165(o,model,d); queue=3; break;
    case 3: (void)Game_CreateShotEffect_C03147(o,model,d); queue=1; break;
    case 4: if(facing) { (void)Game_NewModelSetEffect_C03134(object,model,descriptor,1); queue=2; } break;
    case 5: (void)Game_CreateEffectObject_C03120(object,model,descriptor); queue=3; break;
    case 6: (void)Game_StartSalvo_C03073(o,model,d); queue=3; break;
    case 7: (void)Game_CreateIndexedModelCollectionTask_C03169(object,model,descriptor); queue=3; break;
    default: if(facing) { (void)Game_CreateEffectObject_C03096(object,descriptor); queue=1; } break;
    }
    if(queue) queue346(o,queue);
    else if (load<int32_t>(o+(GA2_DISC_IS(EIGOU_1)?0x228u:0x21cu))<load<int32_t>(o+(GA2_DISC_IS(EIGOU_1)?0x224u:0x218u))) {
        const int32_t index=load<int32_t>(o+sceneIndex346);
        if(index>=0) Game_ClaimPostEffectSceneRecord_C01722(ptr346(root346()),index,0x1b);
    }
    restore();
}
#endif
#endif
GA2_END_DISC_NS
