// t342: resource insertion, object creation and display transitions.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t signedWord342(uint32_t x) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));
}
constexpr uint32_t insertQueue[]{0x2cca74,0x2e8fc4,0x2ce594,0x2f7078,0x2ea074};
// Addresses loaded from each disc's instruction listing.
struct ObjectData342 {
    uint32_t init, counter, table8, table24, table2c, callback, manager, path, pair;
};
constexpr ObjectData342 objectData[]{
    {0x19fce0,0x2bceb8,0x2d4e90,0x2d4ed0,0x2d4eb8,0x1a06f0,0x2cca6c,0x2e2ed8,0x19f830},
    {0x1ada30,0x2d93b8,0x2f1588,0x2f15c8,0x2f15b0,0x1ae3b8,0x2e8fbc,0x300448,0x1ad580},
    {0x1a1780,0x2be9b8,0x2d69d8,0x2d6a18,0x2d6a00,0x1a2190,0x2ce58c,0x2e4b78,0x1a12d0},
    {0x1b34b0,0x2e7438,0x2ff718,0x2ff758,0x2ff740,0x1b3e38,0x2f7070,0x30e9e8,0x1b3000},
    {0x1ae5b8,0x2da460,0x2f2648,0x2f2688,0x2f2670,0x1aef40,0x2ea06c,0x301878,0x1ae108}
};
}

// orig zettai 0x165fa0, mugen-1 0x1705a0, mugen-2 0x167a40, eigou-1 0x174270, eigou-2 0x1710c0; cluster C01755
// Append the cached path node, using the queue insertion routine at its end.
void C01755(gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0x10,31);
    const auto node=C00191(path,0);
    store<uint32_t>(frame.addr(),node.addr);
    const uint32_t queue=load<uint32_t>(insertQueue[GA2_DISC]);
    const uint32_t cursor=load<uint32_t>(queue+8);
    if(cursor==load<uint32_t>(queue+12)) {
        C06371(gptr<void>(queue),gptr<void>(cursor),gptr<const uint32_t>(frame.addr()));
    } else {
        if(cursor) store<uint32_t>(cursor,node.addr);
        store<uint32_t>(queue+8,cursor+4);
    }
}

// orig zettai 0x1a04c8, mugen-1 0x1ae1a8, mugen-2 0x1a1f68, eigou-1 0x1b3c28, eigou-2 0x1aed30; cluster C02546
// Construct the object and optionally attach its display object.
gptr<void> C02546(uint32_t owner,uint64_t texture,uint32_t visible,uint32_t arg,uint32_t extra)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x00,16); w114::save(frame,0x08,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22); w114::save(frame,0x38,23);
    w114::save(frame,0x40,30);
    w114::save(frame,0x48,31);
    const auto &data=objectData[GA2_DISC];
    const auto object=C00059(0x160);
    const uint32_t p=object.addr;
    (void)Common_ConstructObjBase_C01461(object,0x98,signedWord342(data.init),0);
    store<uint32_t>(data.counter,load<uint32_t>(data.counter)+1);
    store<uint32_t>(p+8,data.table8);
    store<uint32_t>(p+0x24,data.table24);
    store<uint32_t>(p+0x2c,data.table2c);
    store<uint32_t>(p+0x50,data.callback);
    store<uint32_t>(p+0x64,0x42000000);
    store<uint32_t>(p+0x68,0x43b40000);
    store<uint32_t>(p+0x70,0xff);
    store<uint32_t>(p+0x6c,0);
    store<uint32_t>(p+0x74,0);
    store<uint32_t>(p+0x78,0);
    store<uint32_t>(p+0x80,0);
    store<uint32_t>(p+0x7c,1);
    const int32_t random=static_cast<int32_t>(Common_RandomNext31());
    const uint32_t manager=load<uint32_t>(data.manager);
    const int32_t divisor=load<int32_t>(load<uint32_t>(manager+(GA2_FAMILY_IS(A)?0x660:GA2_DISC_IS(EIGOU_1)?0xc6c:0xb00))+0x180);
    if(!divisor) __builtin_trap();
    store<uint32_t>(p+0x84,arg);
    store<uint32_t>(p+0x88,1);
    store<uint32_t>(p+0x90,owner);
    store<uint32_t>(p+0x94,extra);
    store<uint32_t>(p+0x98,0);
    store<uint32_t>(p+0x9c,0);
    store<int32_t>(p+0x8c,random%divisor);
    if(!texture) {
        store<uint32_t>(p+0x60,0);
    } else {
        auto head=[&]() {
#if GA2_FAMILY_IS(A)
            return Game_GetWord458(gptr<void>(load<uint32_t>(data.manager)));
#else
            return load<uint32_t>(load<uint32_t>(data.manager)+(GA2_DISC_IS(EIGOU_1)?0x500:0x460));
#endif
        };
        auto display=OpenGObj(gptr<void>(head()),gptr<const char>(data.path),gptr<void>(static_cast<uint32_t>(texture)),1,20000);
        store<uint32_t>(p+0x60,display.addr);
        (void)Cg_SetPosition(32.f,360.f,gptr<void>(head()),display);
        (void)Cg_SetVisible(gptr<void>(head()),display,static_cast<int32_t>(visible));
        (void)Cg_SetFloats60(0.f,0.f,gptr<void>(head()),display);
        Cg_SetPair(gptr<void>(head()),display,data.pair,p);
    }
    return object;
}
namespace {
constexpr uint32_t resourceDB342[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t textureManager342[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
uint32_t ensureResource342() {
    const uint32_t slot=resourceDB342[GA2_DISC];
    uint32_t db=load<uint32_t>(slot);
    if(!db) {
        db=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(slot,db);
    }
    return db;
}
}

// orig zettai 0x1d49a8, mugen-1 0x1ecbd8, mugen-2 0x1d6448, eigou-1 0x1f6c88, eigou-2 0x1ed7b8; cluster C03375
// Replace the active resource display, retaining the previous slot until the new one is ready.
void C03375(gptr<void> self,int32_t index,uint64_t rectangle)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x00,16); w114::save(frame,0x08,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21); w114::save(frame,0x30,22);
    w114::save(frame,0x38,31);
    store<float>(frame.addr()+0x40,::ga2::g_env.ctx->f[20]);
    Game_SetBit0OfWord48(self,0);
    const auto record=Game_AddressOf14(gptr<void>(ensureResource342()));
    const uint64_t suffix=Game_ReturnArg0(signedWord342(record.addr));
    const auto path=Game_ElementAddr28(record,index);
    gptr<void> display(0);
    bool nonempty=false;
    if(!path.addr || !load<uint8_t>(path.addr)) {
        if(rectangle)
            display=Common_AddDisplayRect_C00582(gptr<void>(load<uint32_t>(self.addr+0x4c)),
                0x80000000u,1000,0.f,0.f,640.f,480.f);
    } else {
        const auto texture=Game_LoadCachedTexture_C03239(gptr<void>(load<uint32_t>(textureManager342[GA2_DISC])),
            1,gptr<const char>(path.addr),suffix,0);
        if(texture.addr) {
            display=OpenGObj(gptr<void>(load<uint32_t>(self.addr+0x4c)),gptr<const char>(path.addr),texture,0,1000);
            Common_ReleasePoolNode_C00195(signedWord342(texture.addr));
        }
        if(display.addr) nonempty=Game_IsAdvResourceElementNonEmpty_C03345(index)!=0;
    }
    uint32_t bits=load<uint32_t>(self.addr+0x48);
    store<uint32_t>(self.addr+0x48,nonempty ? bits|2u : bits&~2u);
    store<int32_t>(self.addr+0xa0,index);
    const int32_t slot=static_cast<int32_t>(static_cast<uint32_t>(load<int32_t>(self.addr+0x9c))+1u)%2;
    store<int32_t>(self.addr+0x9c,slot);
    const uint32_t entry=self.addr+0x50+static_cast<uint32_t>(slot)*4u;
    const uint32_t old=load<uint32_t>(entry);
    if(old) {
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(self.addr+0x4c)),gptr<void>(old));
        store<uint32_t>(entry,0);
    }
    if(display.addr)
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x4c)),display,1);
    const uint32_t x=load<uint32_t>(self.addr+0x68), y=load<uint32_t>(self.addr+0x6c);
    store<uint32_t>(entry,display.addr);
    store<uint32_t>(self.addr+0x80,0); store<uint32_t>(self.addr+0x84,0);
    store<uint32_t>(self.addr+0x78,x); store<uint32_t>(self.addr+0x70,x);
    store<uint32_t>(self.addr+0x58+static_cast<uint32_t>(slot)*8u,x);
    store<uint32_t>(self.addr+0x7c,y); store<uint32_t>(self.addr+0x74,y);
    store<uint32_t>(self.addr+0x5c+static_cast<uint32_t>(slot)*8u,y);
    Game_StepCgPairAnim(self,0.f);
    store<uint32_t>(self.addr+0x68,0); store<uint32_t>(self.addr+0x6c,0);
    ::ga2::g_env.ctx->f[20]=load<float>(frame.addr()+0x40);
}
#if !GA2_DISC_IS(EIGOU_1)
namespace {
constexpr uint32_t framework342[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
constexpr uint32_t scene342[]{0x2d3be8,0x2f01e8,0x2d56e8,0,0x2f12a8};
constexpr uint32_t bgm342[]{0x2b68f0,0x2d2df0,0x2b83f0,0,0x2d3e70};
constexpr uint32_t blend342[]{0x2b68f4,0x2d2df4,0x2b83f4,0,0x2d3e74};
constexpr uint32_t selectionOffset342=GA2_FAMILY_IS(A)?0x174:0x19c;
constexpr uint32_t countOffset342=GA2_FAMILY_IS(A)?0x15c:0x184;
constexpr uint32_t modeOffset342=GA2_FAMILY_IS(A)?0x170:0x198;
constexpr uint32_t angleOffset342=GA2_FAMILY_IS(A)?0x160:0x188;
constexpr uint32_t tableOffset342=GA2_FAMILY_IS(A)?0xe0:0xf0;
float selectionAngle342(int32_t index,int32_t count) {
    const float tau=::ga2::floatFromBits(0x40c90fda);
    const int32_t negative=static_cast<int32_t>(0u-static_cast<uint32_t>(index));
    float angle=::ga2::fdivS(static_cast<float>(negative)*tau,static_cast<float>(count));
    while(angle<0.f) angle+=tau;
    while(tau<angle) angle-=tau;
    return angle;
}
int32_t remainder342(uint32_t value,int32_t count) {
    if(!count) __builtin_trap();
    int32_t n=static_cast<int32_t>(value);
    if(n==INT32_MIN && count==-1) return 0;
    return n%count;
}
}
#endif

// orig zettai 0x14b4d8, mugen-1 0x14e810, mugen-2 0x14bd40, eigou-2 0x14f428; cluster C06763
// Handle selection, navigation and the transition of the slot display.
#if !GA2_DISC_IS(EIGOU_1)
void C06763(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x20,31);
#else
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21); w114::save(frame,0x30,31);
#endif
    w114::save(frame,0x00,16); w114::save(frame,0x08,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    const uint32_t p=self.addr;
    auto word=[&](uint32_t offset) { return load<int32_t>(p+offset); };
    auto put=[&](uint32_t offset,int32_t value) { store<int32_t>(p+offset,value); };
    uint32_t framework=load<uint32_t>(framework342[GA2_DISC]);
    if(!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(framework342[GA2_DISC],framework);
    }
    const auto children=Common_ElementAddr50(gptr<void>(framework),0);
    auto key=[&](int32_t k) { return Common_DispatchKeyToObjects_C00361(children,k)!=0; };
    auto child=[&](int32_t k) { return Common_AnyChildVfn20ByIndex_C00363(children,k)!=0; };
    auto idle=[&]() { return load<float>(p+0x1b8)==0.f; };
    bool moved=false;
#if GA2_FAMILY_IS(B)
    bool leaving=false;
#endif
    if(key(5)
#if GA2_FAMILY_IS(B)
       && idle()
#endif
    ) {
#if GA2_FAMILY_IS(B)
        put(0x1bc,0);
#endif
        const int32_t count=word(countOffset342);
        if(count>0) {
            const int32_t selected=word(selectionOffset342);
            const int32_t target=word(tableOffset342+4u*static_cast<uint32_t>(selected));
            for(int32_t i=0;i<count;++i) {
                if(word(tableOffset342+4u*static_cast<uint32_t>(i))!=target) continue;
                put(selectionOffset342,i); put(modeOffset342,0);
                const float a=selectionAngle342(i,count);
                store<float>(p+angleOffset342,a);
                store<float>(p+angleOffset342+4,a);
                store<float>(p+angleOffset342+8,a);
                store<float>(p+angleOffset342+12,1.f);
                break;
            }
        }
        (void)Common_C00842(10);
        put(GA2_FAMILY_IS(A)?0x17c:0x1a4,0);
        C01284(self,word(selectionOffset342));
        uint32_t scene=load<uint32_t>(scene342[GA2_DISC]);
        if(!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(scene342[GA2_DISC],scene);
        }
        const auto obj=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1c)));
        const uint32_t idx=static_cast<uint32_t>(word(selectionOffset342));
        const int32_t type=word(tableOffset342+4u*idx);
        Game_SetWordAt(obj,GA2_FAMILY_IS(A)?0x15:0x19,static_cast<uint32_t>(type));
#if GA2_FAMILY_IS(A)
        Game_SetWordAt(obj,0x16,static_cast<uint32_t>(word(tableOffset342+0x18+4u*idx)));
#endif
        if(type==word(GA2_FAMILY_IS(A)?0x188:0x1b0)) {
            const int32_t prior=static_cast<int32_t>(static_cast<uint32_t>(type)-1u);
            const uint32_t value=Game_GetIndexedWord(obj,prior);
            Game_SetWordAt(obj,prior,value+static_cast<uint32_t>(word(GA2_FAMILY_IS(A)?0x18c:0x1b4)));
        }
#if GA2_FAMILY_IS(B)
        const int32_t count2=word(countOffset342);
        for(int32_t i=0;i<count2;++i)
            Game_SetWordAt(obj,static_cast<int32_t>(static_cast<uint32_t>(word(0xf0+4u*static_cast<uint32_t>(i)))+0x23u),
                           static_cast<uint32_t>(word(0x108+4u*static_cast<uint32_t>(i))));
#endif
        put(GA2_FAMILY_IS(A)?0x178:0x1a0,1);
    } else {
        if(word(GA2_FAMILY_IS(A)?0x158:0x180) && key(6)
#if GA2_FAMILY_IS(B)
           && idle()
#endif
        ) {
#if GA2_FAMILY_IS(B)
            leaving=true;
#endif
            (void)Common_C00842(5);
            Common_SetBlendDefault(gptr<void>(load<uint32_t>(blend342[GA2_DISC])),2,0);
#if GA2_DISC_IS(ZETTAI)
            Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(bgm342[GA2_DISC])),0.5f);
#else
            Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(bgm342[GA2_DISC])),0.5f);
#endif
            put(GA2_FAMILY_IS(A)?0x178:0x1a0,3);
        } else if(child(3)
#if GA2_FAMILY_IS(B)
                  && idle()
#endif
        ) {
            moved=true;
            (void)Common_C00842(0);
            const int32_t count=word(countOffset342);
            if(!count) __builtin_trap();
            put(modeOffset342,1);
            put(selectionOffset342,remainder342(static_cast<uint32_t>(word(selectionOffset342))+static_cast<uint32_t>(count)-1u,count));
        } else if(child(4)
#if GA2_FAMILY_IS(B)
                  && idle()
#endif
        ) {
            moved=true;
            (void)Common_C00842(0);
            const int32_t count=word(countOffset342);
            if(!count) __builtin_trap();
            put(modeOffset342,-1);
            put(selectionOffset342,remainder342(static_cast<uint32_t>(word(selectionOffset342))+1u,count));
        }
#if GA2_FAMILY_IS(B)
        if(!leaving && !moved && word(0x168+4u*static_cast<uint32_t>(word(selectionOffset342))) && idle() && (child(1)||child(2))) {
            (void)Common_C00842(0);
            store<uint32_t>(p+0x1bc,0x3ea0d97b);
        }
#endif
    }
    if(moved) {
        const float a=selectionAngle342(word(selectionOffset342),word(countOffset342));
        store<float>(p+angleOffset342+4,a);
        store<uint32_t>(p+angleOffset342+8,load<uint32_t>(p+angleOffset342));
        put(angleOffset342+12,0);
#if GA2_FAMILY_IS(A)
        Game_RefreshSlotDisplay_C06762(self);
#else
        Game_LoadAxisScalesForSlot_C07287(self);
#endif
    }
}
#endif
GA2_END_DISC_NS
