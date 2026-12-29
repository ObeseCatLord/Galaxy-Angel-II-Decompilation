// t319: resource cache, camera lifetime and unit state routines.
#include "ga2gen.h"
#include "ga2/vu0.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sx319(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
constexpr uint32_t heap319[]={0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
constexpr uint32_t fmt319[]={0x2e44b8,0x301b88,0x2e6158,0x3101f8,0x302fb8};
constexpr uint32_t releaseFile319[]={0x2e0348,0x2fd638,0x2e1fe8,0x30bc68,0x2fea68};
constexpr uint32_t db319[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t cam319[]={0x2d50a0,0x2f1798,0x2d6be8,0x2ff928,0x2f2858};
constexpr uint32_t lists319[]={0x4e6598,0x504120,0x4e8218,0x5129a0,0x5055a0};
constexpr uint32_t count319[]={0x2ccb20,0x2e9070,0x2ce640,0x2f7120,0x2ea120};
constexpr uint32_t manager319[]={0x2d3d80,0x2f0380,0x2d5880,0x2fe480,0x2f1440};
void identity319(uint32_t p) {
    namespace v=::ga2::vu0;
    v::set(4,v::sub<v::XYZW>(v::reg(4),v::reg(0),v::reg(0)));
    v::set(4,v::add<v::W>(v::reg(4),v::reg(4),v::reg(0)));
    v::set(5,v::mr32<v::XYZW>(v::reg(5),v::reg(4)));
    v::set(6,v::mr32<v::XYZW>(v::reg(6),v::reg(5)));
    v::set(7,v::mr32<v::XYZW>(v::reg(7),v::reg(6)));
    v::sqc2(p+0x30,v::reg(4)); v::sqc2(p+0x20,v::reg(5));
    v::sqc2(p+0x10,v::reg(6)); v::sqc2(p,v::reg(7));
}
}
// orig zettai 0x1cc580, mugen-1 0x1e4088, mugen-2 0x1ce020, eigou-1 0x1edfc8, eigou-2 0x1e4c68; cluster C03247
uint32_t Game_RequestFileCacheEntry_C03247(gptr<void> self,int32_t index,gptr<const char> name,uint64_t user) {
    ::ga2::GuestFrame f(0x20); w114::save(f,0x10,31);
    return C00735(gptr<void>(load<uint32_t>(self.addr+static_cast<uint32_t>(index)*4u)),name,1,user,1,user!=1,0,0,0);
}
// orig zettai 0x1cc060, mugen-1 0x1e3b68, mugen-2 0x1cdb00, eigou-1 0x1edaa8, eigou-2 0x1e4748; cluster C03239
gptr<void> Game_LoadCachedTexture_C03239(gptr<void> self,int32_t index,gptr<const char> path,uint64_t suffix,uint64_t user) {
    ::ga2::GuestFrame f(0x140);
    w114::save(f,0x100,16); w114::save(f,0x108,17); w114::save(f,0x110,18);
    w114::save(f,0x118,19); w114::save(f,0x120,20); w114::save(f,0x128,21); w114::save(f,0x130,31);
    if(!Axl_SplitPathParts(path,gptr<char>(0),gptr<char>(0),f.ptr<char>(0),gptr<char>(0),gptr<char>(0),0x80)) return gptr<void>(0);
    auto node=Axl_FindNodeByName(f.ptr<const char>(0));
    if(node.addr) { Axl_AddRef(node); return node; }
    (void)Libc_sprintf_C05663(f.ptr<char>(0x80),gptr<const char>(fmt319[GA2_DISC]),suffix ? suffix : sx319(fmt319[GA2_DISC]-8),
        sx319(path.addr),0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    const auto image=C00727(gptr<void>(load<uint32_t>(self.addr+static_cast<uint32_t>(index)*4u)),
        f.ptr<const char>(0x80),1,gptr<void>(heap319[GA2_DISC]),user);
    if(!image.addr) return gptr<void>(0);
    node=AxlTexCreateFromAGI(image,sx319(f.addr()),1,0);
    (void)C00024(gptr<void>(heap319[GA2_DISC]),image,fmt319[GA2_DISC]+8,0x159);
    return node;
}
// orig zettai 0x1d2928, mugen-1 0x1eab58, mugen-2 0x1d43c8, eigou-1 0x1f4b48, eigou-2 0x1eb738; cluster C03338
void Game_ChangeAdvResource_C03338(gptr<void> self,int32_t index) {
    ::ga2::GuestFrame f(0x50);
    w114::save(f,0x10,16); w114::save(f,0x18,17); w114::save(f,0x20,18);
    w114::save(f,0x28,19); w114::save(f,0x30,20); w114::save(f,0x38,21); w114::save(f,0x40,31);
    auto ensure=[]() {
        uint32_t p=load<uint32_t>(db319[GA2_DISC]);
        if(!p) { p=C00059(0x154).addr; Game_InitAdvModeResourceDB_C03221(gptr<void>(p)); store<uint32_t>(db319[GA2_DISC],p); }
        return p;
    };
    const auto a=Game_AddressOfRecord38(gptr<void>(ensure()),1);
    const auto b=Game_AddressOfRecord38(gptr<void>(ensure()),2);
    const uint64_t suffix=Game_ReturnArg0(sx319(a.addr));
    auto x=Game_ElementAddr28(a,index), y=Game_ElementAddr28(b,index);
    if(x.addr && !load<uint8_t>(x.addr)) x=gptr<void>(0);
    if(y.addr && !load<uint8_t>(y.addr)) y=gptr<void>(0);
    const uint32_t old1=load<uint32_t>(self.addr+0x64),old2=load<uint32_t>(self.addr+0x68);
    store<uint32_t>(f.addr(),old1); store<uint32_t>(f.addr()+4,old2);
    store<uint32_t>(self.addr+0x64,x.addr ? C00191(gptr<const char>(x.addr),suffix).addr : 0);
    store<uint32_t>(self.addr+0x68,y.addr ? C00191(gptr<const char>(y.addr),suffix).addr : 0);
    Common_ReleasePoolNode_C00195(sx319(old1)); Common_ReleasePoolNode_C00195(sx319(old2));
    for(uint32_t i=0;i<2;++i) {
        (void)Common_ReplaceReference_C00617(sx319(load<uint32_t>(self.addr+0x48)),
            sx319(load<uint32_t>(self.addr+0x54+8*i)),sx319(load<uint32_t>(self.addr+0x64)));
        (void)Common_ReplaceReference_C00617(sx319(load<uint32_t>(self.addr+0x48)),
            sx319(load<uint32_t>(self.addr+0x58+8*i)),sx319(load<uint32_t>(self.addr+0x68)));
    }
    store<uint32_t>(self.addr+0x6c,static_cast<uint32_t>(index));
}
// orig zettai 0x16a088, mugen-1 0x174ab8, mugen-2 0x16bb28, eigou-1 0x178778, eigou-2 0x1755d8; cluster C01836
void CSLGCamera_vfn_1(gptr<void> self,uint64_t flags) {
    {
        ::ga2::GuestFrame f(0x50);
        w114::save(f,0x10,16); w114::save(f,0x18,17); w114::save(f,0x20,18);
        w114::save(f,0x28,19); w114::save(f,0x30,20); w114::save(f,0x38,21); w114::save(f,0x40,22); w114::save(f,0x48,31);
        store<uint32_t>(self.addr+0xc8,cam319[GA2_DISC]);
        Game_ResetModelPair_C01846(self);
        for(uint32_t j=0;j<2;++j) {
            uint32_t p=load<uint32_t>(lists319[GA2_DISC]+4*j);
            // Only the first list has a sixth entry on family B.
            const uint32_t entries = j == 0 && !GA2_FAMILY_IS(A) ? 6u : 5u;
            for(uint32_t i=0;i<entries;++i,p+=0x10) {
                uint32_t begin=load<uint32_t>(p+4),end=load<uint32_t>(p+8);
                store<uint32_t>(f.addr()+4*j,begin);
                for(uint32_t q=begin;q!=end;q+=j ? 0x14 : 0x38) {}
                store<uint32_t>(p+8,begin);
            }
        }
        const uint32_t count=load<uint32_t>(count319[GA2_DISC])-1;
        store<uint32_t>(count319[GA2_DISC],count);
        if(!count) for(uint32_t j=0;j<2;++j) {
            const uint32_t base=load<uint32_t>(lists319[GA2_DISC]+4*j);
            if(!base) continue;
            uint32_t n=load<uint32_t>(base-8);
            while(n) {
                const uint32_t p=base+(--n)*0x10, begin=load<uint32_t>(p+4),end=load<uint32_t>(p+8);
                for(uint32_t q=begin;q!=end;q+=j ? 0x14 : 0x38) {}
                store<uint32_t>(f.addr()+4*j,begin);
                if(begin) (void)C00024(gptr<void>(heap319[GA2_DISC]),gptr<void>(begin),releaseFile319[GA2_DISC],0x86);
            }
            (void)C00062(gptr<void>(base-8));
        }
        auto ensure=[]() {
            uint32_t p=load<uint32_t>(manager319[GA2_DISC]);
            if(!p) {
#if GA2_FAMILY_IS(A)
                p=C00059(0x1c).addr; Common_InitObjectWithTable18(gptr<void>(p));
#else
                p=C00059(0x20).addr; Common_InitObjectWithTable1C(gptr<void>(p));
#endif
                store<uint32_t>(manager319[GA2_DISC],p);
            }
            return p;
        };
        C00491(gptr<void>(ensure())); C00492(gptr<void>(ensure()));
        C00446(self,0);
        if(flags&1) (void)C00060(self);
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x16f1a0, mugen-2 0x170c40; cluster C06839
// Construct the unit, its model and animation members, and its two work buffers.
void CUnit_Construct_C06839(gptr<void> self) {
    ::ga2::GuestFrame f(0x30); w114::save(f,0x20,16); w114::save(f,0x28,31);
    const uint32_t p=self.addr;
    auto word=[p](uint32_t off,uint32_t v) { store<uint32_t>(p+off,v); };
    (void)Common_ConstructObjBase_C01461(self,0x81,0,0);
#if GA2_DISC_IS(ZETTAI)
    word(8,0x2d5178); word(0x2c,0x2d51b8);
#else
    word(8,0x2d6cc0); word(0x2c,0x2d6d00);
#endif
    for(uint32_t o : {0x348u,0x360u,0x340u,0x344u,0x358u,0x35cu}) word(o,0);
#if GA2_DISC_IS(ZETTAI)
    word(0x24,0x2d51d0);
#else
    word(0x24,0x2d6d18);
#endif
    CLODModel_CLODModel(gptr<void>(p+0x628));
    Game_InitEnemyUnitModelFields(gptr<void>(p+0x650));
    for(uint32_t o : {0x7f4u,0x818u,0x83cu,0x860u,0x884u,0x8a8u,0x8ccu,0x8f0u,0x914u,0x940u})
        CHGObjAnime_CHGObjAnime(gptr<void>(p+o));
    word(0x2f0,0); word(0x620,0xffffffffu); word(0x48,2); word(0x178,1); word(0x160,1);
    word(0x164,0); word(0x168,0xffffffffu); word(0x170,0); word(0x624,0); word(0x7d0,0); word(0x7d4,0);
    namespace v=::ga2::vu0;
    v::sqc2(p+0x180,v::reg(0)); v::sqc2(p+0x190,v::reg(0));
    for(uint32_t o : {0x1a8u,0x1bcu,0x1c0u,0x1c4u,0x228u,0x22cu,0x230u,0x234u,
        0x208u,0x20cu,0x210u,0x214u,0x218u,0x21cu,0x220u,0x224u,0x238u,0x23cu,
        0x240u,0x244u}) word(o,0);
    word(0x1b0,0x3f800000); word(0x1b4,0x3f800000); word(0x1b8,0); word(0x248,0); word(0x24c,0);
    v::sqc2(p+0x250,v::reg(0)); word(0x7ec,0x3f800000); word(0x7f0,0x40000000);
    for(uint32_t o=0x1cc;o<=0x200;o+=4) word(o,0);
    for(uint32_t o : {0x368u,0x36cu,0x370u,0x260u,0x2f8u,0x2f4u,0x2fcu,0x300u,0x304u}) word(o,0);
    v::sqc2(p+0x320,v::reg(0));
    for(uint32_t o : {0x330u,0x334u,0x364u,0x338u,0x1c8u,0x34cu,0x350u}) word(o,0);
    for(uint32_t i=0;i<80;++i) { word(0x374+4*i,0); word(0x4b0+4*i,0); }
    word(0x600,0); word(0x7dc,1); word(0x604,0);
    identity319(p+0x710); identity319(p+0x750); identity319(p+0x790);
    for(uint32_t o : {0x264u,0x268u,0x26cu,0x5ecu,0x2c0u,0x2c4u,0x2c8u,0x2ccu,0x2d0u}) word(o,0);
    v::sqc2(p+0x2e0,v::reg(0)); word(0x608,0); word(0x60c,0);
    const uint32_t first=C00061(0x400).addr;
    word(0x610,0); word(0x938,first);
    Game_FillIndexedColors_C06909(self,0,100,0);
    word(0x93c,C00061(0x400).addr);
    Game_FillIndexedColors_C06909(self,1,100,0);
    for(uint32_t i=0;i<8;++i) word(0x2b8-4*i,0);
    word(0x7e0,0x3fb33333); word(0x7e4,0x42480000);
    word(0x61c,0); word(0x614,0); word(0x618,0);
}

// orig zettai 0x162cc8, mugen-2 0x164768; cluster C06808
// Advance the selected unit entry and queue the corresponding model transition.
void Game_StepUnitEntry_C06808(gptr<void> self,gptr<int32_t> params) {
    ::ga2::GuestFrame f(0x40);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,21); w114::save(f,0x30,31);
    const uint32_t p=self.addr, a=params.addr;
    auto entry=[p,a](uint32_t off) { return load<uint32_t>(p+0x174+4*load<uint32_t>(a+off)); };
    auto advance=[](uint32_t t,int32_t delta) {
        if(!load<uint32_t>(t+0x1ec)) return;
        const int32_t cur=load<int32_t>(t+0x1e8), limit=load<int32_t>(t+0x1e4);
        const int32_t next=cur<limit ? static_cast<int32_t>(static_cast<uint32_t>(cur)+static_cast<uint32_t>(
            ::ga2::cvtWS(static_cast<float>(delta)*load<float>(t+0x298)))) : limit;
        store<int32_t>(t+0x1e8,next);
    };
    const uint32_t t=entry(0);
    if(t && load<uint32_t>(t+0x364)) {
        advance(t,load<int32_t>(p+0x564));
        const int32_t n=load<int32_t>(a+4);
        if(n>0) {
            constexpr uint32_t sysSlot[]={0x2cca6c,0,0x2ce58c,0,0};
            const uint32_t sys=load<uint32_t>(sysSlot[GA2_DISC]);
            const uint32_t selected=load<uint32_t>(sys+0x174+4*load<uint32_t>(sys+0x544));
            const int32_t mode=load<int32_t>(t+0x168);
            int32_t amount=::ga2::cvtWS(static_cast<float>(n)*load<float>(t+0x284));
            if(amount<1) amount=1;
            if(!mode && load<int32_t>(selected+0x1d0)<=0) amount=0;
            if(mode==load<int32_t>(selected+0x168) &&
               load<int32_t>(load<uint32_t>(sys+0x174)+0x1d0)<=0) amount=0;
            store<uint32_t>(t+0x264,0);
            store<uint32_t>(t+0x1d0,load<uint32_t>(t+0x1d0)-static_cast<uint32_t>(amount));
            store<uint32_t>(t+0x614,load<uint32_t>(t+0x614)+static_cast<uint32_t>(amount));
            if(load<uint32_t>(p+0x54c)) {
                const uint32_t other=entry(8);
                if(other && load<uint32_t>(other+0x364))
                    store<uint32_t>(other+0x618,load<uint32_t>(other+0x618)+static_cast<uint32_t>(amount));
            }
        }
        const uint32_t idx=load<uint32_t>(a+8);
        store<uint32_t>(t+0x374+idx*4,1); store<uint32_t>(t+0x4b0+idx*4,0);
        if(load<uint32_t>(t+0x168)==load<uint32_t>(p+0x544) && Game_GetWord448(self)==2) {
            float value; const uint32_t bits=0x3e23d70a; std::memcpy(&value,&bits,4);
            (void)Game_C01740(self,value);
            const uint32_t sys=load<uint32_t>(GA2_DISC_IS(ZETTAI) ? 0x2b6640u : 0x2b8140u);
            // The queue array and its index come from separate globals.
            const uint32_t manager=load<uint32_t>(GA2_DISC_IS(ZETTAI) ? 0x2cca6cu : 0x2ce58cu);
            const uint32_t queues=load<uint32_t>(sys+0xc);
            const uint32_t q=load<uint32_t>(queues+4*Game_GetWord448(gptr<void>(manager)));
            const int32_t range=Game_RangeBaseOfWord168(gptr<void>(t));
            const int32_t kind=load<int32_t>(a+0x10);
            int32_t group=-1;
            if(range==1 || Game_RangeBaseOfWord168(gptr<void>(t))==0x33) {
                if(kind==0) group=4; else if(kind==1 || kind==2) group=5;
            } else {
                if(kind==0) group=11; else if(kind==1 || kind==2) group=12;
            }
            if(group>=0) Game_QueueModelPair_C01837(gptr<void>(q),group,sx319(t+0x180));
        }
    }
    if(load<uint32_t>(p+0x54c)) {
        const uint32_t other=entry(8);
        if(other && load<uint32_t>(other+0x364)) advance(other,load<int32_t>(a+0xc));
    }
}
#endif
GA2_END_DISC_NS
