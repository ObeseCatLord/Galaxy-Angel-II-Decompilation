// t283: model collection task constructors and group reference setters.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sx283(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sys=0x2b6640, count=0x2bceb8, va=0x2d4e90, vb=0x2d4eb8, vc=0x2d4ed0, draw=0x2d3f28;
constexpr uint32_t handler86=0x19ccd0, update86=0x19d0b0, cb86=0x19ce70;
constexpr uint32_t handler00=0x199b40, update00=0x1998b8, cb00=0x1997b8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sys=0x2b8140, count=0x2be9b8, va=0x2d69d8, vb=0x2d6a00, vc=0x2d6a18, draw=0x2d5a28;
constexpr uint32_t handler86=0x19e770, update86=0x19eb50, cb86=0x19e910;
constexpr uint32_t handler00=0x19b5e0, update00=0x19b358, cb00=0x19b258;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sys=0x2d2b40, count=0x2d93b8, va=0x2f1588, vb=0x2f15b0, vc=0x2f15c8, draw=0x2f0528;
constexpr uint32_t handler86=0x1aaa70, update86=0x1aae30, cb86=0x1aac00;
constexpr uint32_t handler69=0x1dee30, update69=0x1df570, cb69=0x1df568, word69=0x5093e0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sys=0x2e0bc0, count=0x2e7438, va=0x2ff718, vb=0x2ff740, vc=0x2ff758, draw=0x2fe628;
constexpr uint32_t handler86=0x1b0010, update86=0x1b03d0, cb86=0x1b01a0;
constexpr uint32_t handler69=0x1e6910, update69=0x1e7070, cb69=0x1e7068, word69=0x517c68;
#else
constexpr uint32_t sys=0x2d3bc0, count=0x2da460, va=0x2f2648, vb=0x2f2670, vc=0x2f2688, draw=0x2f15e8;
constexpr uint32_t handler86=0x1ab5f8, update86=0x1ab9b8, cb86=0x1ab788;
constexpr uint32_t handler69=0x1df9c8, update69=0x1e0108, cb69=0x1e0100, word69=0x50a860;
#endif
void saveRegisters283(const ::ga2::GuestFrame &f, bool extra) {
    for(unsigned i=0;i<(extra?6u:5u);++i) w114::save(f,8u*i,16u+i);
    w114::save(f,extra?0x30u:0x28u,w114::kRa);
    store<uint32_t>(f.addr()+(extra?0x38u:0x30u),std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
}
uint32_t base283(uint32_t handler,uint32_t update) {
    const uint32_t obj=C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(obj),0x82u,handler,0u);
    const uint32_t n=load<uint32_t>(count)+1u;
    store<uint32_t>(obj+8,va); store<uint32_t>(obj+0x2c,vb);
    store<uint32_t>(obj+0x24,vc); store<uint32_t>(count,n); store<uint32_t>(obj+0x50,update);
    const uint32_t rec=C00059(0x28u).addr;
    ::ga2::g_env.ctx->f[20]=0.f;
    store<uint32_t>(rec,3); store<uint32_t>(rec+8,0); store<uint32_t>(rec+4,0);
    store<uint32_t>(rec+0x1c,draw); store<float>(rec+0xc,0.f);
    store<uint32_t>(obj+0x60,rec);
    for(uint32_t off=0x10;off<=0x18;off+=4) store<uint32_t>(rec+off,0);
    store<uint32_t>(rec+0x20,0); store<uint32_t>(rec+0x24,0);
    C00422(gptr<void>(load<uint32_t>(load<uint32_t>(sys)+4)),rec);
    return obj;
}
void arm283(uint32_t obj,uint32_t cb) {
    const uint32_t r=load<uint32_t>(obj+0x60);
    store<uint32_t>(r+0x10,1); store<uint32_t>(r+0x18,1);
    store<uint32_t>(r+0x20,cb); store<uint32_t>(r+0x24,obj); store<uint32_t>(r+0x14,0);
}
int32_t index283(uint32_t obj,uint32_t key) {
    const int32_t n=load<int32_t>(obj+0x50);
    for(int32_t i=0;i<n;++i) if(load<uint32_t>(obj+0x54u+4u*static_cast<uint32_t>(i))==key) return i;
    return -1;
}
void identity283(uint32_t model) {
    namespace vu=::ga2::vu0;
    const vu::Vec z=vu::reg(0);
    vu::Vec a=vu::sub<vu::XYZW>(vu::reg(4),z,z);
    a=vu::add<vu::W>(a,a,z);
    const vu::Vec b=vu::mr32<vu::XYZW>(vu::reg(5),a);
    const vu::Vec c=vu::mr32<vu::XYZW>(vu::reg(6),b);
    const vu::Vec d=vu::mr32<vu::XYZW>(vu::reg(7),c);
    vu::sqc2(model+0x40,a); vu::sqc2(model+0x30,b); vu::sqc2(model+0x20,c); vu::sqc2(model+0x10,d);
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d);
}
uint32_t model283(uint32_t obj,uint32_t descOff) {
    const uint32_t system=load<uint32_t>(kData_Ptr_Game_t200);
#if GA2_FAMILY_IS(A)
    const uint32_t pools=system+0x5c0, table=load<uint32_t>(system+0x5b4);
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t pools=system+0x734, table=load<uint32_t>(system+0x728);
#else
    const uint32_t pools=system+0x670, table=load<uint32_t>(system+0x664);
#endif
    const uint32_t model=Common_CloneModel_C00641(gptr<void>(pools),gptr<void>(load<uint32_t>(table+descOff))).addr;
    store<uint32_t>(obj+0x64,model);
    identity283(model);
    const uint32_t owner=load<uint32_t>(obj+0x68);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t table2=load<uint32_t>(owner+0x764);
#elif GA2_FAMILY_IS(A)
    const uint32_t table2=load<uint32_t>(owner+0x624);
#else
    const uint32_t table2=load<uint32_t>(owner+0x684);
#endif
    const uint32_t to=model+0x10;
    const uint32_t slot=load<uint32_t>(table2)+0x78;
    const uint32_t adjusted=table2+static_cast<uint32_t>(load<int16_t>(slot));
    const uint32_t from=static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t,uint64_t)>(load<uint32_t>(slot+4),sx283(adjusted),sx283(table2)));
    const __m128i a=::ga2::load128(from), b=::ga2::load128(from+0x10),
                  c=::ga2::load128(from+0x20), d=::ga2::load128(from+0x30);
    ::ga2::store128(to,a); ::ga2::store128(to+0x10,b);
    ::ga2::store128(to+0x20,c); ::ga2::store128(to+0x30,d);
    const uint32_t rec=load<uint32_t>(load<uint32_t>(obj+0x64)+4);
    Axl_SetFloat_4(gptr<void>(rec),0.f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(obj+0x64)+4)),1);
    return model;
}
void create86_283(uint32_t obj,uint32_t input,bool full) {
    arm283(obj,cb86);
    store<uint32_t>(obj+0x68,input);
    if(full) {
#if GA2_FAMILY_IS(A)
        store<uint32_t>(obj+0x6c,Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_Game_t200))));
#elif GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(obj+0x6c,load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t200)+0x4f0));
#else
        store<uint32_t>(obj+0x6c,load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t200)+0x450));
#endif
    }
#if GA2_FAMILY_IS(A)
    (void)model283(obj,full?0xcc:0x24);
#elif GA2_DISC_IS(EIGOU_1)
    (void)model283(obj,0xb8);
#else
    (void)model283(obj,0xb8);
#endif
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(gptr<void>(13),full?input+0x180u:0u);
#else
    Game_UpdateVoiceReference_C01873(gptr<void>(13),full?input+0x190u:0u);
#endif
}
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x19d120, mugen-2 0x19ebc0; cluster C02486
#else
// orig mugen-1 0x1aaea0, eigou-1 0x1b0440, eigou-2 0x1aba28; cluster C02486
#endif
gptr<void> Game_CreateModelCollectionTask_C02486(gptr<void> self) {
    ::ga2::GuestFrame f(0x40); saveRegisters283(f,false);
    const uint32_t obj=base283(handler86,update86);
    create86_283(obj,self.addr,true);
    ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(f.addr()+0x30));
    return gptr<void>(obj);
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x199928, mugen-2 0x19b3c8; cluster C07000
gptr<void> Game_CreateModelCollectionTask_C07000(gptr<void> self) {
    ::ga2::GuestFrame f(0x40); saveRegisters283(f,false);
    const uint32_t obj=base283(handler00,update00);
    arm283(obj,cb00);
    store<uint32_t>(obj+0x68,self.addr);
    (void)model283(obj,0x24);
    Game_UpdateModelVoice_C06833(gptr<void>(0x69),0);
    ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(f.addr()+0x30));
    return gptr<void>(obj);
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1df338, eigou-1 0x1e6e38, eigou-2 0x1dfed0; cluster C03169
gptr<void> Game_CreateIndexedModelCollectionTask_C03169(gptr<void> self,uint32_t value,gptr<void> desc) {
    ::ga2::GuestFrame f(0x40); saveRegisters283(f,true);
    const uint32_t obj=base283(handler69,update69);
    arm283(obj,cb69);
    store<uint32_t>(obj+0x78,0);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t time=0x21c, scale=0x2e0, tableOff=0x764, flag=0x398;
#else
    constexpr uint32_t time=0x210, scale=0x2cc, tableOff=0x684, flag=0x378;
#endif
    store<uint32_t>(self.addr+flag,1u);
    // eigou-1 clears +0x228; the other two discs clear +0x21c.
    store<uint32_t>(self.addr+time+0xc,0);
    const uint32_t table=load<uint32_t>(self.addr+tableOff);
    const float factor=load<float>(self.addr+scale);
    const float product=static_cast<float>(load<int32_t>(desc.addr+0x2c))*factor;
    const uint32_t slot=load<uint32_t>(table)+0x28;
    const uint32_t adjusted=table+static_cast<uint32_t>(load<int16_t>(slot));
    const uint32_t fn=load<uint32_t>(slot+4);
    store<uint32_t>(obj+0x6c,value); store<uint32_t>(obj+0x68,self.addr);
    store<uint32_t>(obj+0x74,desc.addr); store<uint32_t>(obj+0x70,0);
    const uint32_t remaining=load<uint32_t>(self.addr+time)-static_cast<uint32_t>(::ga2::cvtWS(product));
    store<uint32_t>(self.addr+time,remaining);
    (void)::ga2::call<uint64_t(uint64_t,uint64_t)>(fn,sx283(adjusted),4);
    (void)Game_NewIndexedCloneSprite_C02404(0x51,load<uint32_t>(load<uint32_t>(obj+0x74)+8),1,0,0.f,0.f,0.f);
    store<uint32_t>(obj+0x88,load<uint32_t>(word69));
    Game_UpdateVoiceReference_C01873(gptr<void>(0x6f),self.addr+0x190u);
    store<uint32_t>(obj+0x7c,0);
    const float ratio=Game_ClampedRatioOfSlot_C01951(self);
    const float amount=load<float>(desc.addr+0x14)*ratio;
    store<uint32_t>(obj+0x8c,1u);
    store<uint32_t>(obj+0x80,0); store<float>(obj+0x84,amount);
    ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(f.addr()+0x38));
    return gptr<void>(obj);
}
#endif

#if GA2_FAMILY_IS(A)
#define UPDATE Game_UpdateGroupReferences_C06775
constexpr uint32_t levelOff=0x68, pairOff=0x90, activeOff=0x10c;
constexpr int64_t maxLevel=3;
#else
#define UPDATE Game_UpdateGroupReferences_C01474
constexpr uint32_t levelOff=0xa4, pairOff=0x16c, activeOff=0x364;
constexpr int64_t maxLevel=5;
#endif


#if GA2_FAMILY_IS(A)
// orig zettai 0x1579e0, mugen-2 0x159478; cluster C06779
void Game_SetGroupReferenceLevel_C06779(gptr<void> self,uint32_t key,int64_t level) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    const int32_t idx=index283(self.addr,key);
    if(idx<0) return;
    if(level<0) level=0;
    else if(level>maxLevel) level=maxLevel;
    store<uint32_t>(self.addr+levelOff+4u*static_cast<uint32_t>(idx),static_cast<uint32_t>(level));
    UPDATE(self);
}

// orig zettai 0x157bf0, mugen-2 0x159688; cluster C06781
void Game_SetGroupReferencePair_C06781(gptr<void> self,uint32_t key,uint64_t side) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    const int32_t idx=index283(self.addr,key);
    if(idx<0 || side>=2) return;
    const uint32_t i=static_cast<uint32_t>(idx);
    if(!load<uint32_t>(self.addr+activeOff+8*i+4*static_cast<uint32_t>(side))) return;
    const uint32_t dest=self.addr+pairOff+4*i;
    if(load<uint32_t>(dest)==side) return;
    store<uint32_t>(dest,static_cast<uint32_t>(side));
    UPDATE(self);
}

#else
// orig mugen-1 0x15db90, eigou-1 0x15fbf0, eigou-2 0x15e5c0; cluster C01491
void Game_SetGroupReferenceLevel_C01491(gptr<void> self,uint32_t key,int64_t level) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    const int32_t idx=index283(self.addr,key);
    if(idx<0) return;
    if(level<0) level=0;
    else if(level>maxLevel) level=maxLevel;
    store<uint32_t>(self.addr+levelOff+4u*static_cast<uint32_t>(idx),static_cast<uint32_t>(level));
    UPDATE(self);
}

// orig mugen-1 0x15dfb0, eigou-1 0x160010, eigou-2 0x15e9e0; cluster C01495
void Game_SetGroupReferencePair_C01495(gptr<void> self,uint32_t key,uint64_t side) {
    ::ga2::GuestFrame f(0x10); w114::save(f,0,w114::kRa);
    const int32_t idx=index283(self.addr,key);
    if(idx<0 || side>=2) return;
    const uint32_t i=static_cast<uint32_t>(idx);
    if(!load<uint32_t>(self.addr+activeOff+8*i+4*static_cast<uint32_t>(side))) return;
    const uint32_t dest=self.addr+pairOff+4*i;
    if(load<uint32_t>(dest)==side) return;
    store<uint32_t>(dest,static_cast<uint32_t>(side));
    UPDATE(self);
}

#endif
#undef UPDATE
GA2_END_DISC_NS

