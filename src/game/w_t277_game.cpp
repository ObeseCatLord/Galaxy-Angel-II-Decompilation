// t277: unit aim updates and model object constructors.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t game277=0x2cca6c, pool277=0x2b6640, count277=0x2bceb8;
constexpr uint32_t vt277=0x2d4e90, va277=0x2d4eb8, vb277=0x2d4ed0, drawvt277=0x2d3f28;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t game277=0x2e8fbc, pool277=0x2d2b40, count277=0x2d93b8;
constexpr uint32_t vt277=0x2f1588, va277=0x2f15b0, vb277=0x2f15c8, drawvt277=0x2f0528;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t game277=0x2ce58c, pool277=0x2b8140, count277=0x2be9b8;
constexpr uint32_t vt277=0x2d69d8, va277=0x2d6a00, vb277=0x2d6a18, drawvt277=0x2d5a28;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t game277=0x2f7070, pool277=0x2e0bc0, count277=0x2e7438;
constexpr uint32_t vt277=0x2ff718, va277=0x2ff740, vb277=0x2ff758, drawvt277=0x2fe628;
#else
constexpr uint32_t game277=0x2ea06c, pool277=0x2d3bc0, count277=0x2da460;
constexpr uint32_t vt277=0x2f2648, va277=0x2f2670, vb277=0x2f2688, drawvt277=0x2f15e8;
#endif
uint32_t addr277(uint32_t p) { return load<uint32_t>(p); }
gptr<void> gamePtr277() { return gptr<void>(addr277(game277)); }
void quad277(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
gptr<void> base277(uint32_t handler,uint32_t destroy,uint32_t drawcb,unsigned zeroReg) {
    auto obj=C00059(0x160);
    (void)Common_ConstructObjBase_C01461(obj,0x82,handler,0);
    store<uint32_t>(count277,addr277(count277)+1u);
    store<uint32_t>(obj.addr+8,vt277);
    store<uint32_t>(obj.addr+0x2c,va277);
    store<uint32_t>(obj.addr+0x24,vb277);
    store<uint32_t>(obj.addr+0x50,destroy);
    auto draw=C00059(0x28);
    for(uint32_t i=0;i<10;++i) store<uint32_t>(draw.addr+4*i,0);
    ::ga2::g_env.ctx->f[zeroReg]=0.f;
    store<uint32_t>(draw.addr,3);
    store<uint32_t>(draw.addr+0x1c,drawvt277);
    store<uint32_t>(obj.addr+0x60,draw.addr);
    C00422(gptr<void>(addr277(addr277(pool277)+4)),draw.addr);
    store<uint32_t>(draw.addr+0x20,drawcb);
    store<uint32_t>(draw.addr+0x24,obj.addr);
    return obj;
}
void drawFlags277(uint32_t obj) {
    const uint32_t draw=addr277(obj+0x60);
    store<uint32_t>(draw+0x18,1);
    store<uint32_t>(draw+0x10,1);
    store<uint32_t>(draw+0x14,0);
}
}
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x15d960, eigou-1 0x15f9c0, eigou-2 0x15e390; cluster C01489
void Game_SetGroupBitByKey_C01489(gptr<void> self,int64_t key,uint64_t on) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    const int32_t n=load<int32_t>(self.addr+0x50);
    for(int32_t i=0;i<n;++i) {
        if(static_cast<int64_t>(load<int32_t>(self.addr+0x54+4u*i))!=key) continue;
        const uint32_t bit=1u<<(i&31);
        uint32_t mask=load<uint32_t>(self.addr+0x19c);
        store<uint32_t>(self.addr+0x19c,on ? mask|bit : mask&~bit);
        Game_UpdateGroupReferences_C01474(self);
        return;
    }
}
// orig mugen-1 0x1afcb0, eigou-1 0x1b5778, eigou-2 0x1b0848; cluster C02571
void Game_StopVoiceIfEmpty_C02571(gptr<void> self) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    if(addr277(addr277(self.addr+0x28)+0x174)==0)
        Game_UpdateVoiceReference_C01873(gptr<void>(0x38),0);
}
// orig mugen-1 0x1a7fc8, eigou-1 0x1ad568, eigou-2 0x1a8b50; cluster C02441
gptr<void> Game_CreateScaledVoiceEffect_C02441(gptr<float> position) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kS0); w114::save(f,8,w114::kRa);
    auto p=Game_NewScaledModelEffect_C02438(position,7,1,0.5f,1.5f);
    if(p.addr) Game_UpdateVoiceReference_C01873(gptr<void>(0x48),p.addr+0x70u);
    return p;
}
#endif
#if GA2_FAMILY_IS(A)
// orig zettai 0x19a060, mugen-2 0x19bb00; cluster C07006
gptr<void> Game_CreateModelAtQuad_C07006(gptr<void> position) {
    ::ga2::GuestFrame f(0x30);
    for(unsigned i=0;i<4;++i) w114::save(f,8*i,w114::kS0+i);
    w114::save(f,0x20,w114::kRa); store<float>(f.addr()+0x28,::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t handler=0x19a230, destroy=0x199ff0, cb=0x199c68;
#else
    constexpr uint32_t handler=0x19bcd0, destroy=0x19ba90, cb=0x19b708;
#endif
    auto obj=base277(handler,destroy,cb,20);
    quad277(obj.addr+0x70,position.addr);
    drawFlags277(obj.addr);
    auto game=gamePtr277();
    constexpr uint32_t pools=
#if GA2_DISC_IS(EIGOU_1)
        0x734;
#elif GA2_FAMILY_IS(A)
        0x5c0;
#else
        0x670;
#endif
    constexpr uint32_t subOff=
#if GA2_DISC_IS(EIGOU_1)
        0x764;
#elif GA2_FAMILY_IS(A)
        0x624;
#else
        0x684;
#endif
    auto model=Common_CloneModel_C00641(gptr<void>(game.addr+pools),gptr<void>(addr277(addr277(game.addr+0x5b4)+0x20)));
    store<uint32_t>(obj.addr+0x64,model.addr);
    Axl_SetFloat_4(gptr<void>(addr277(model.addr+4)),0.f);
    Axl_SetWord_0(gptr<void>(addr277(model.addr+4)),1);
    quad277(model.addr+0x40,obj.addr+0x70);
    EffectModelAnimUpdate(model,0.f);
    Common_UpdateObjectFrames(model);
    Game_UpdateModelVoice_C06833(gptr<void>(0x48),obj.addr+0x70u);
    ::ga2::g_env.ctx->f[20]=load<float>(f.addr()+0x28);
    return obj;
}
#endif
// orig zettai 0x19d730, mugen-1 0x1ab498, mugen-2 0x19f1d0, eigou-1 0x1b0a38, eigou-2 0x1ac020; cluster C02492
gptr<void> Game_CreateModelFromObject_C02492(gptr<void> other) {
    ::ga2::GuestFrame f(0x40);
    for(unsigned i=0;i<5;++i) w114::save(f,8*i,w114::kS0+i);
    w114::save(f,0x28,w114::kRa); store<float>(f.addr()+0x30,::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t handler=0x19d368, destroy=0x19d6c0, cb=0x19d4f8;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t handler=0x1ab0e0, destroy=0x1ab428, cb=0x1ab270;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t handler=0x19ee08, destroy=0x19f160, cb=0x19ef98;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t handler=0x1b0680, destroy=0x1b09c8, cb=0x1b0810;
#else
    constexpr uint32_t handler=0x1abc68, destroy=0x1abfb0, cb=0x1abdf8;
#endif
    auto obj=base277(handler,destroy,cb,20);
    auto game=gamePtr277();
    constexpr uint32_t pools=
#if GA2_DISC_IS(EIGOU_1)
        0x734;
#elif GA2_FAMILY_IS(A)
        0x5c0;
#else
        0x670;
#endif
    constexpr uint32_t subOff=
#if GA2_DISC_IS(EIGOU_1)
        0x764;
#elif GA2_FAMILY_IS(A)
        0x624;
#else
        0x684;
#endif
    auto model=Common_CloneModel_C00641(gptr<void>(game.addr+pools),gptr<void>(addr277(addr277(game.addr+
#if GA2_DISC_IS(EIGOU_1)
        0x728
#elif GA2_FAMILY_IS(A)
        0x5b4
#else
        0x664
#endif
        )+
#if GA2_FAMILY_IS(A)
        0xb0
#else
        0x9c
#endif
        )));
    store<uint32_t>(obj.addr+0x64,model.addr);
    t35vu::makeIdentity(model.addr+0x10);
    const uint32_t sub=addr277(other.addr+subOff), table=addr277(sub);
    const int16_t adjust=load<int16_t>(table+0x78);
    const uint32_t src=::ga2::call<uint32_t(uint32_t,uint32_t)>(addr277(table+0x7c),sub+adjust,sub);
    for(uint32_t i=0;i<4;++i) quad277(model.addr+0x10+16*i,src+16*i);
    Axl_SetFloat_4(gptr<void>(addr277(model.addr+4)),0.f);
    Axl_SetWord_0(gptr<void>(addr277(model.addr+4)),1);
    const uint32_t part=obj.addr+0x60;
#if GA2_FAMILY_IS(A)
    const uint32_t word=Game_GetWord448(gamePtr277());
#else
    #if GA2_DISC_IS(EIGOU_1)
    const uint32_t word=addr277(game.addr+0x4f0);
#else
    const uint32_t word=addr277(game.addr+0x450);
#endif
#endif
    store<uint32_t>(part+8,other.addr);
    store<float>(part+0xc,0.f);
    store<uint32_t>(part+0x10,word);
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(gptr<void>(0x48),other.addr+0x180u);
#else
    Game_UpdateVoiceReference_C01873(gptr<void>(0x48),other.addr+0x190u);
#endif
    ::ga2::g_env.ctx->f[20]=load<float>(f.addr()+0x30);
    return obj;
}
// orig zettai 0x1c5560, mugen-1 0x1c9c18, mugen-2 0x1c7000, eigou-1 0x1d1268, eigou-2 0x1ca7b0; cluster C03028
gptr<void> Game_CreateModelAtValues_C03028(gptr<void> parent,gptr<void> other,int64_t index,
                                          float x,float y,float z,float r,float g,float b) {
    ::ga2::GuestFrame f(0x90);
    for(unsigned i=0;i<7;++i) store<float>(f.addr()+0x58+8*i,::ga2::g_env.ctx->f[20+i]);
    w114::save(f,0x20,w114::kS0); w114::save(f,0x28,w114::kS1);
    w114::save(f,0x30,w114::kS2); w114::save(f,0x38,w114::kS3);
    w114::save(f,0x40,w114::kS4); w114::save(f,0x48,w114::kS5); w114::save(f,0x50,w114::kRa);
    auto code=[](uint32_t cluster) -> uint32_t {
        // addresses of C03025, C03026 and C03027 on each disc
#if GA2_DISC_IS(ZETTAI)
        return cluster==25?0x1c4ae8u:cluster==26?0x1c4e80u:0x1c54f0u;
#elif GA2_DISC_IS(MUGEN_1)
        return cluster==25?0x1c91c8u:cluster==26?0x1c9550u:0x1c9ba8u;
#elif GA2_DISC_IS(MUGEN_2)
        return cluster==25?0x1c6588u:cluster==26?0x1c6920u:0x1c6f90u;
#elif GA2_DISC_IS(EIGOU_1)
        return cluster==25?0x1d0800u:cluster==26?0x1d0ba0u:0x1d11f8u;
#else
        return cluster==25?0x1c9d60u:cluster==26?0x1ca0e8u:0x1ca740u;
#endif
    };
    const float args[]={r,g,b,x,y,z};
    for(unsigned i=0;i<6;++i) ::ga2::g_env.ctx->f[20+i]=args[i];
    auto obj=base277(code(25),code(27),code(26),26);
    const uint32_t draw=addr277(obj.addr+0x60);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t budget=0x1dc, transform=0x710;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t budget=0x21c, transform=0x870;
#else
    constexpr uint32_t budget=0x210, transform=0x780;
#endif
    store<uint32_t>(other.addr+budget,addr277(other.addr+budget)-addr277(parent.addr+0x20));
    store<float>(obj.addr+0x84,r); store<float>(obj.addr+0x88,g); store<float>(obj.addr+0x8c,b);
    store<uint32_t>(obj.addr+0x68,parent.addr);
    store<float>(obj.addr+0x78,x); store<float>(obj.addr+0x6c,x);
    store<float>(obj.addr+0x7c,y); store<float>(obj.addr+0x70,y);
    store<float>(obj.addr+0x80,z); store<float>(obj.addr+0x74,z);
    store<uint32_t>(obj.addr+0x94,other.addr); store<uint32_t>(obj.addr+0x90,0);
    if(index==-1) {
        store<uint32_t>(obj.addr+0x64,0);
        store<float>(f.addr()+0x10,x); store<float>(f.addr()+0x14,y);
        store<float>(f.addr()+0x18,z); store<float>(f.addr()+0x1c,1.f);
#if GA2_FAMILY_IS(A)
        Game_UpdateModelVoice_C06833(gptr<void>(0x16),f.addr()+0x10u);
#else
        Game_UpdateVoiceReference_C01873(gptr<void>(0x16),f.addr()+0x10u);
#endif
    } else {
        auto game=gamePtr277();
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t table=0x728, pool=0x734;
#elif GA2_FAMILY_IS(A)
        constexpr uint32_t table=0x5b4, pool=0x5c0;
#else
        constexpr uint32_t table=0x664, pool=0x670;
#endif
        auto model=Common_CloneModel_C00641(gptr<void>(game.addr+pool),
            gptr<void>(addr277(addr277(game.addr+table)+static_cast<uint32_t>(index)*4u)));
        store<uint32_t>(obj.addr+0x64,model.addr);
        t35vu::makeIdentity(model.addr+0x10);
        t35vu::multiplyRows(model.addr+0x10,other.addr+transform,model.addr+0x10,4);
        store<float>(model.addr+0x40,x); store<float>(model.addr+0x44,y);
        store<float>(model.addr+0x48,z); store<float>(model.addr+0x4c,1.f);
        Axl_SetFloat_4(gptr<void>(addr277(model.addr+4)),0.f);
        Axl_SetWord_0(gptr<void>(addr277(model.addr+4)),1);
    }
    store<uint32_t>(draw+0x10,1); store<uint32_t>(draw+0x18,1); store<uint32_t>(draw+0x14,0);
    for(unsigned i=0;i<7;++i) ::ga2::g_env.ctx->f[20+i]=load<float>(f.addr()+0x58+8*i);
    return obj;
}
namespace {
namespace vu=::ga2::vu0;
float dot277(uint32_t a,uint32_t b) {
    vu::Vec x=vu::lqc2(a); const vu::Vec y=vu::lqc2(b);
    x=vu::mul<vu::XYZ>(x,x,y);
    x=vu::add<vu::X>(x,x,vu::bc<1>(x));
    x=vu::add<vu::X>(x,x,vu::bc<2>(x));
    vu::set(4,x); vu::set(5,y); ::ga2::setGpr128(25,vu::qmfc2(x));
    return vu::lane<vu::x>(x);
}
void normalize277(uint32_t p) {
    const vu::Vec x=vu::lqc2(p);
    vu::Vec y=t35vu::squaredLength(vu::reg(5),x), z=vu::reg(6);
    z=t35vu::normalise(x,y,z);
    vu::set(4,x); vu::set(5,y); vu::set(6,z); vu::sqc2(p,z);
}
void turn277(uint32_t self,uint32_t work,uint32_t direction,uint32_t aim,uint32_t matrix,
             uint32_t rate,uint32_t state,float dt) {
    if(!(dot277(self+direction,self+aim)<::ga2::floatFromBits(0x3f7fbe76u))) {
        store<uint32_t>(self+state,2); return;
    }
    t35vu::makeIdentity(work);
    if(!Common_BuildAlignRotation_C00067(gptr<float>(work),gptr<float>(self+direction),
        gptr<float>(self+aim),load<float>(self+rate)*dt)) {
        store<uint32_t>(self+state,0); return;
    }
    t35vu::multiplyRows(self+direction,work,self+direction,1);
    t35vu::multiplyRows(self+matrix,work,self+matrix,4);
}
uint32_t vcall277(uint32_t object,uint32_t offset,uint32_t arg) {
    const uint32_t entry=addr277(object)+offset;
    const int32_t adjust=load<int16_t>(entry);
    return ::ga2::call<uint32_t(uint32_t,uint32_t,uint32_t,uint64_t)>(
        addr277(entry+4),object+adjust,arg,object,w114::reg(7));
}
uint32_t vquery277(uint32_t object) {
    const uint32_t entry=addr277(object)+0x38;
    const int32_t adjust=load<int16_t>(entry);
    return ::ga2::call<uint32_t(uint32_t,uint32_t)>(addr277(entry+4),object+adjust,object);
}
#if GA2_FAMILY_IS(A)
constexpr uint32_t pos277=0x180, dir277=0x190, target277=0x2fc, state277=0x5ec,
    aim277=0x5f0, mat277=0x710, rate277=0x230, near277=0x350, far277=0x34c,
    busy277=0x24c, active277=0x338, list277=0x344, timer277=0x9bc, limit277=0x9c0;
#else
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t target277=0x360,state277=0x720,aim277=0x730,mat277=0x870,
    rate277=0x278,near277=0x3d4,far277=0x3d0,busy277=0x294,active277=0x398,
    list277=0x3c8,timer277=0xbac,limit277=0xbb0;
#else
constexpr uint32_t target277=0x340,state277=0x648,aim277=0x650,mat277=0x780,
    rate277=0x26c,near277=0x3a4,far277=0x3a0,busy277=0x288,active277=0x378,
    list277=0x398,timer277=0xaac,limit277=0xab0;
#endif
constexpr uint32_t pos277=0x190,dir277=0x1a0;
#endif
void approach277(uint32_t s,uint32_t work,float dt) {
    const uint32_t target=addr277(s+target277);
    (void)Game_CallResolveTransitionIfNoCrossing_C01699(gamePtr277(),gptr<float>(work),
        gptr<float>(s+pos277),gptr<float>(target+pos277));
#if GA2_FAMILY_IS(A)
    Game_TrackTargetDirection_C06891(gptr<void>(s),gptr<float>(work),dt);
#else
    Game_TrackTargetDirection_C02148(gptr<void>(s),gptr<float>(work),dt);
#endif
}
void swing277(uint32_t s,float dt) {
#if GA2_FAMILY_IS(A)
    Game_SelectSwingTargets_C06892(gptr<void>(s),dt);
#else
    Game_ResetFloatsAndStepSwing_C02179(gptr<void>(s),dt);
#endif
}
#if GA2_FAMILY_IS(A)
constexpr uint32_t phase277=0x970, childOff277=0x624, stop277=0x1a8;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t phase277=0xb50, childOff277=0x764, stop277=0x1b8;
#else
constexpr uint32_t phase277=0xa50, childOff277=0x684, stop277=0x1b8;
#endif
// States 3 and 4 inspect the last record in the array. The pointer at list277
// is already the end of the array; the word at active277 is a flag.
void phase277Update(uint32_t s,uint32_t phase,bool enter) {
    if(enter && phase==0) {
        store<uint32_t>(s+phase277,1);
        (void)vcall277(addr277(s+childOff277),0x28,1);
        (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),s+pos277,gptr<void>(s));
    } else if(!enter && phase==2 && !addr277(s+active277)) {
        store<uint32_t>(s+phase277,3);
        (void)vcall277(addr277(s+childOff277),0x28,3);
        (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),s+pos277,gptr<void>(s));
    }
    phase=addr277(s+phase277);
    if(phase==1 && !vquery277(addr277(s+childOff277))) {
        store<uint32_t>(s+phase277,2);
        (void)vcall277(addr277(s+childOff277),0x28,2);
        Game_QueueTreesOfKind9D_C01878(s);
    }
    phase=addr277(s+phase277);
    if(!enter && phase==3 && vquery277(addr277(s+childOff277))!=1) {
        store<uint32_t>(s+phase277,0);
        (void)vcall277(addr277(s+childOff277),0x28,0);
        Game_QueueTreesOfKind9D_C01878(s);
    }
}
void faceTarget277(uint32_t s,uint32_t work,float dt) {
    Game_ResetSwingAndStep(gptr<void>(s),dt);
    if(load<float>(s+stop277)!=0.f) return;
    const uint32_t target=addr277(s+target277);
    const auto targetPos=vu::lqc2(target+pos277);
    const auto delta=vu::sub<vu::XYZ>(targetPos,targetPos,vu::lqc2(s+pos277));
    vu::sqc2(work,delta);
    normalize277(work);
    t35vu::makeIdentity(work+0x20);
    if(!Common_BuildAlignRotation_C00067(gptr<float>(work+0x20),gptr<float>(s+dir277),
        gptr<float>(work),load<float>(s+rate277)*dt)) {
        store<uint32_t>(s+state277,0); return;
    }
    t35vu::multiplyRows(s+dir277,work+0x20,s+dir277,1);
    t35vu::multiplyRows(s+mat277,work+0x20,s+mat277,4);
}
// The original saves F20/F21 (A) or F20/F21/F22 (B/C) in the guest frame.
// Restore from those words on every exit, including the early state 3 return.
void setFloat277(unsigned reg,float value) {
    ::ga2::g_env.ctx->f[reg]=::ga2::floatFromBits(::ga2::bitsOfFloat(value));
}
void saveFloat277(const ::ga2::GuestFrame &frame,uint32_t offset,unsigned reg) {
    store<uint32_t>(frame.addr()+offset,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[reg]));
}
struct RestoreFloats277 {
    uint32_t frame;
    ~RestoreFloats277() {
#if GA2_FAMILY_IS(A)
        setFloat277(21,::ga2::floatFromBits(load<uint32_t>(frame+0x158)));
        setFloat277(20,::ga2::floatFromBits(load<uint32_t>(frame+0x150)));
#else
        setFloat277(22,::ga2::floatFromBits(load<uint32_t>(frame+0xe8)));
        setFloat277(21,::ga2::floatFromBits(load<uint32_t>(frame+0xe0)));
        setFloat277(20,::ga2::floatFromBits(load<uint32_t>(frame+0xd8)));
#endif
    }
};
void update277(gptr<void> self,float dt,float distance) {
    const uint32_t s=self.addr;
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x160); const uint32_t work=f.addr(), scratch=f.addr()+0x80;
    w114::save(f,0x120,w114::kS0); w114::save(f,0x128,w114::kS1);
    w114::save(f,0x130,w114::kS2); w114::save(f,0x138,w114::kS3);
    w114::save(f,0x140,w114::kS4); w114::save(f,0x148,w114::kRa);
    saveFloat277(f,0x158,21);
    saveFloat277(f,0x150,20);
    RestoreFloats277 restore{f.addr()};
    setFloat277(21,dt);
    setFloat277(20,distance);
#else
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame f(0xf0);
#else
    ::ga2::GuestFrame f(0xf0);
#endif
    w114::save(f,0xb0,w114::kS0); w114::save(f,0xb8,w114::kS1);
    w114::save(f,0xc0,w114::kS2); w114::save(f,0xc8,w114::kS3);
    w114::save(f,0xd0,w114::kRa);
    saveFloat277(f,0xe8,22);
    saveFloat277(f,0xd8,20);
    saveFloat277(f,0xe0,21);
    RestoreFloats277 restore{f.addr()};
    setFloat277(22,dt);
    setFloat277(20,distance);
    const uint32_t work=f.addr(),scratch=f.addr()+0x10;
#endif
    const uint32_t state=addr277(s+state277);
    if(state==0) {
#if GA2_FAMILY_IS(A)
        if(distance<=load<float>(s+near277)) {
            const uint32_t forward=f.addr()+0x10,axis=f.addr()+0x20,quat=f.addr()+0x30, matrix=f.addr()+0x40;
            Game_CopyQuadFromChildVfn78_C02176(self,gptr<void>(forward));
            Game_CopySubObjectQuad_C02178(self,gptr<void>(axis));
            normalize277(forward); normalize277(axis);
            Axl_QuatIdentity(gptr<float>(quat));
            const int32_t random=static_cast<int32_t>(Axl_NextRandomFromGlobalState());
            float angle=::ga2::fdivS(::ga2::cvtWS(random),::ga2::floatFromBits(0x4effffffu))*::ga2::floatFromBits(0x40490fdau);
            Axl_AxisAngleToQuat(gptr<float>(quat),gptr<float>(axis),angle+angle);
            Axl_QuatToMatrix(gptr<float>(matrix),gptr<float>(quat));
            store<uint32_t>(forward+12,0); t35vu::multiplyRows(forward,matrix,forward,1);
            Axl_QuatIdentity(gptr<float>(quat));
            Axl_AxisAngleToQuat(gptr<float>(quat),gptr<float>(forward),::ga2::floatFromBits(0x3e490fdau));
            Axl_QuatToMatrix(gptr<float>(matrix),gptr<float>(quat));
            store<uint32_t>(axis+12,0); t35vu::multiplyRows(axis,matrix,s+aim277,1);
            normalize277(s+aim277);
            store<uint32_t>(s+state277,1);
        }
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t pickFlag=0x39c, idleFlag=0x3a0;
#else
        constexpr uint32_t pickFlag=0x37c, idleFlag=0x380;
#endif
        const bool pick=addr277(s+pickFlag)!=0;
        const uint32_t point=addr277(s+target277)+pos277;
        if(!pick && addr277(s+idleFlag)==1) store<uint32_t>(s+state277,2);
        if(pick && distance<=load<float>(s+near277)) {
            const float own=Game_GetFloatByState16C(self)*load<float>(s+
#if GA2_DISC_IS(EIGOU_1)
                0x968
#else
                0x860
#endif
            );
            const uint32_t target=addr277(s+target277);
            setFloat277(21,own);
            const float other=Game_GetFloatByState16C(gptr<void>(target))*load<float>(target+
#if GA2_DISC_IS(EIGOU_1)
                0x968
#else
                0x860
#endif
            );
            setFloat277(20,other);
            const float ratio=::ga2::fdivS(other,own);
            setFloat277(20,ratio);
            Game_RandomSpreadDirection_C02141(self,gptr<void>(s+aim277),distance,own+other);
            store<uint32_t>(s+state277,1);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t limit=0x62c;
#else
            constexpr uint32_t limit=0x580;
#endif
            if(ratio<load<float>(gamePtr277().addr+limit)) store<uint32_t>(s+state277,2);
        }
#endif
#if GA2_FAMILY_IS(A)
        approach277(s,work,dt);
#else
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(gamePtr277(),gptr<float>(work),
            gptr<float>(s+pos277),gptr<float>(point));
        Game_TrackTargetDirection_C02148(self,gptr<float>(work),dt);
#endif
    } else if(state==1) {
        turn277(s,scratch,dir277,aim277,mat277,rate277,state277,dt);
    } else if(state==2) {
#if GA2_FAMILY_IS(A)
        if(load<float>(s+far277)<=distance && !addr277(s+busy277))
            store<uint32_t>(s+state277,0);

#else
        if(load<float>(s+far277)<=distance && !addr277(s+busy277) && addr277(s+
#if GA2_DISC_IS(EIGOU_1)
            0x39c
#else
            0x37c
#endif
            )==1)
            store<uint32_t>(s+state277,0);
        const uint32_t target=addr277(s+target277);
        const uint32_t slot=
#if GA2_DISC_IS(EIGOU_1)
            0x400;
#else
            0x3d0;
#endif
        if(addr277(s+slot+4u*addr277(target+0x168))==1 && Game_IsWord16COneOrConst(self)==1)
            store<uint32_t>(s+state277,0);
#endif
        swing277(s,dt);
    } else if(state==3) {
        const uint32_t record=addr277(addr277(s+list277)-4u);
        if(distance<=load<float>(record+0x14)*::ga2::floatFromBits(0x3f8cccccu))
            phase277Update(s,addr277(s+phase277),true);
        else if(addr277(s+phase277)==1)
            phase277Update(s,1,true);
        if(addr277(s+phase277)==2 && vquery277(addr277(s+childOff277))!=1 && !addr277(s+active277)) {
            if(distance<=load<float>(record+0x14) && load<float>(record+0x18)<=distance) {
                store<uint32_t>(s+state277,5);
                return;
            }
        }
        if(distance<=load<float>(record+0x18)) store<uint32_t>(s+state277,4);
        approach277(s,work,dt);
    } else if(state==4) {
        const uint32_t record=addr277(addr277(s+list277)-4u);
        if(!addr277(s+active277)) phase277Update(s,addr277(s+phase277),false);
        if(load<float>(record+0x14)<=distance) {
            if(!addr277(s+busy277)) store<uint32_t>(s+state277,3);
            swing277(s,dt);
        } else Game_ResetSwingAndStep(self,dt);
    } else if(state==5) {
        faceTarget277(s,work,dt);
    } else if(state==0x35) {
        if(distance<=load<float>(s+limit277)) store<uint32_t>(s+state277,0x36);
        approach277(s,work,dt);
    } else if(state==0x36) {
        if(load<float>(s+timer277)<=distance) store<uint32_t>(s+state277,0x35);
        swing277(s,dt);
    } else if(state==0x37) {
        Game_ResetSwingAndStep(self,dt);
        if(!addr277(s+active277)) store<uint32_t>(s+state277,0);
    }
}
}
#if GA2_FAMILY_IS(A)
// orig zettai 0x172300, mugen-2 0x173da0; cluster C06855
void Game_UnitAimUpdate_C06855(gptr<void> self,float dt,float distance) {
    update277(self,dt,distance);
}
#else
// orig mugen-1 0x17cfa0, eigou-1 0x180db0, eigou-2 0x17dac0; cluster C01955
void Game_UnitAimUpdate_C01955(gptr<void> self,float dt,float distance) {
    update277(self,dt,distance);
}
#endif
GA2_END_DISC_NS
