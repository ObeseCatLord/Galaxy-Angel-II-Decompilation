// t283: synthetic collection constructors and reference setters.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t system283=0x00710000u, input283=0x00711000u, table283=0x00712000u,
                   desc283=0x00713000u, clump283=0x00714000u, motion283=0x00715000u,
                   owner283=0x00716000u, vt283=0x00717000u, matrix283=0x00718000u,
                   bank283=0x00719000u, key283=0x0071a000u, poolObj283=0x00810000u, poolAtom283=0x00820000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sys283=0x2b6640, count283=0x2bceb8, bankWord283=0x2ccfac, status283=0x2cca6c;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sys283=0x2b8140, count283=0x2be9b8, bankWord283=0x2ceacc, status283=0x2ce58c;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sys283=0x2d2b40, count283=0x2d93b8, bankWord283=0x2e952c, status283=0x2e8fbc;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sys283=0x2e0bc0, count283=0x2e7438, bankWord283=0x2f75dc, status283=0x2f7070;
#else
constexpr uint32_t sys283=0x2d3bc0, count283=0x2da460, bankWord283=0x2ea5dc, status283=0x2ea06c;
#endif
// Callback addresses loaded by the constructors' LUI/ADDIU pairs.
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t cb86_283=0x19ce70, cb00_283=0x1997b8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t cb86_283=0x19e910, cb00_283=0x19b258;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t cb86_283=0x1aac00, cb69_283=0x1df568, word283=0x5093e0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t cb86_283=0x1b01a0, cb69_283=0x1e7068, word283=0x517c68;
#else
constexpr uint32_t cb86_283=0x1ab788, cb69_283=0x1e0100, word283=0x50a860;
#endif
#if GA2_FAMILY_IS(A)
constexpr uint32_t poolOff283=0x5c0, tableOff283=0x5b4, ownerOff283=0x624, level283=0x68,
                   pair283=0x90, active283=0x10c, flags283=0xac, max283=3;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t poolOff283=0x734, tableOff283=0x728, ownerOff283=0x764, level283=0xa4,
                   pair283=0x16c, active283=0x364, flags283=0x19c, max283=5;
#else
constexpr uint32_t poolOff283=0x670, tableOff283=0x664, ownerOff283=0x684, level283=0xa4,
                   pair283=0x16c, active283=0x364, flags283=0x19c, max283=5;
#endif
void seed283() {
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memset(mem(0x00700000u),0,0x20000u);
    t181test::seedDefaultHeap();
    constexpr uint32_t hp=0x700000, slots=0x702000, tags=0x702100, free=0x702200;
    put32(hp+4,slots); put32(hp+8,slots+0x40);
    put32(hp+0x14,tags); put32(hp+0x18,tags+0x40);
    put32(hp+0x20,free); put32(hp+0x24,free); put32(hp+0x28,free+0x40); put32(hp+0x2c,free+0x80);
    for(uint32_t i=0;i<16;++i) put32(free+4*i,i);
    put32(kData_Ptr_HandleTables_t105,hp); put32(kData_Word_NoSlotHandle_t175,0x0badc0de);
    // The scene manager owns the draw list. Only the game object owns the model pools.
    constexpr uint32_t scene283=0x00707000u;
    put32(sys283,scene283); put32(count283,40);
    put32(scene283+4,0x705000); put32(0x705000+0x2c,0x706000);
    put32(0x706000,0x706000); put32(0x706004,0x706000);
    put32(bankWord283,bank283); put32(status283,system283);
#if !GA2_FAMILY_IS(A)
    put32(word283,0x12345678u);
#endif
    // A separate valid pool catches accidental allocation through the scene manager.
    put32(scene283+tableOff283,table283);
    AxlFixedMemPool_Init(gptr<void>(scene283+poolOff283),0x00830000,0x2000,0x400);
    AxlFixedMemPool_Init(gptr<void>(scene283+poolOff283+0x18),0x00840000,0x2000,0x800);
    put32(scene283+0x448,1); put32(scene283+0x450,1); put32(scene283+0x4f0,1);
    put32(system283+tableOff283,table283);
    put32(table283+0x24,desc283);
#if GA2_FAMILY_IS(A)
    put32(table283+0xcc,desc283);
#else
    put32(table283+0xb8,desc283); put32(table283+4*0x51,desc283);
#endif
    put32(desc283+0xc,clump283); put32(desc283+0x1c,motion283);
    put32(motion283+0x10,0x5f544d41); put32(motion283+0x14,1);
    put32(input283+ownerOff283,owner283);
    vtableSlot(owner283,vt283,0x78,0x10,stubAddress(0));
    for(uint32_t i=0;i<16;++i) put32(matrix283+4*i,i%5==0?0x3f800000u:0u);
    AxlFixedMemPool_Init(gptr<void>(system283+poolOff283),poolObj283,0x2000,0x400);
    AxlFixedMemPool_Init(gptr<void>(system283+poolOff283+0x18),poolAtom283,0x2000,0x800);
    stubs().results[0]={matrix283};
}
void constructors283(bool guest) {
    for(unsigned which=0;which<
#if GA2_FAMILY_IS(A)
        2
#else
        2
#endif
        ;++which) {
        Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
        seed283(); env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
        uint32_t obj=0;
        if(which==0)
            obj=static_cast<uint32_t>(invoke<&Game_CreateModelCollectionTask_C02486>(env,guest,kAddr_Game_CreateModelCollectionTask_C02486,gptr<void>(input283)));
        else {
#if GA2_FAMILY_IS(A)
            obj=static_cast<uint32_t>(invoke<&Game_CreateModelCollectionTask_C07000>(env,guest,kAddr_Game_CreateModelCollectionTask_C07000,gptr<void>(input283)));
#else
            // Indexed constructor's time and scale yield 10 - (2 * 2) = 6.
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t time=0x21c, scale=0x2e0, flag=0x398;
#else
            constexpr uint32_t time=0x210, scale=0x2cc, flag=0x378;
#endif
            put32(input283+time,10); put32(input283+scale,floatBitsOf(2.f));
            put32(key283+0x2c,2); put32(key283+0x14,floatBitsOf(0.5f)); put32(key283+8,matrix283);
            // The indexed callback uses the slot at +0x28.
            vtableSlot(owner283,vt283,0x28,0x10,stubAddress(0));
            obj=static_cast<uint32_t>(invoke<&Game_CreateIndexedModelCollectionTask_C03169>(env,guest,kAddr_Game_CreateIndexedModelCollectionTask_C03169,gptr<void>(input283),uint32_t{17},gptr<void>(key283)));
            GA2T_CHECK(get32(input283+time)==6 && get32(input283+flag)==1u);
            GA2T_CHECK(get32(obj+0x6c)==17 && get32(obj+0x74)==key283);
#endif
        }
        GA2T_CHECK(obj!=0);
#if GA2_FAMILY_IS(A)
        GA2T_CHECK(get32(count283)==41);
#else
        // C03169 also constructs a clone sprite through C02404.
        GA2T_CHECK(get32(count283)==(which==1 ? 42u : 41u));
#endif
        GA2T_CHECK(get32(obj+0x68)==input283);
        const uint32_t rec=get32(obj+0x60);
        GA2T_CHECK(get32(rec)==3);
        GA2T_CHECK(get32(rec+0x10)==1u && get32(rec+0x18)==1u);
        GA2T_CHECK(get32(rec+0x24)==obj);
        GA2T_CHECK(get32(rec+0x1c)!=0);
#if GA2_FAMILY_IS(A)
        GA2T_CHECK(get32(rec+0x20)==(which==0 ? cb86_283 : cb00_283));
#else
        GA2T_CHECK(get32(rec+0x20)==(which==0 ? cb86_283 : cb69_283));
#endif
#if !GA2_FAMILY_IS(A)
        if(which==1) {
            GA2T_CHECK(get32(obj+0x78)==0 && get32(obj+0x7c)==0);
            GA2T_CHECK(get32(obj+0x80)==0 && get32(obj+0x8c)==1u);
            GA2T_CHECK(get32(obj+0x88)==0x12345678u);
            GA2T_CHECK(get32(obj+0x84)==floatBitsOf(0.5f));
        }
#endif
        GA2T_CHECK(!stubs().seen.empty());
        if(!stubs().seen.empty()) {
            GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0)==owner283+0x10);
#if GA2_FAMILY_IS(A)
            GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a1)==owner283);
#else
            if(which==0) GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a1)==owner283);
#endif
#if !GA2_FAMILY_IS(A)
            if(which==1) GA2T_CHECK(stubs().seen[0].a1==4);
#endif
        }
        if(
#if GA2_FAMILY_IS(A)
           true
#else
           which==0
#endif
           ) {
            const uint32_t model=get32(obj+0x64);
            GA2T_CHECK(model>=poolObj283 && model<poolObj283+0x2000);
            if(which==0) GA2T_CHECK(get32(obj+0x6c)==0);
            for(uint32_t i=0;i<16;++i) GA2T_CHECK(get32(model+0x10+4*i)==(i%5==0?0x3f800000u:0u));
        }
        GA2T_CHECK(!guest || env.preserved());
    }
}
void setters283(bool guest) {
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    seed283(); env.prepare();
    constexpr uint32_t self=0x0071b000, key=0x1234;
    put32(self+0x50,2); put32(self+0x54,key); put32(self+0x58,key+1);
    // With no active flags, the update sets the selected index to -1.
    const auto level=[&](uint32_t k,int64_t v) {
#if GA2_FAMILY_IS(A)
        invoke<&Game_SetGroupReferenceLevel_C06779>(env,guest,kAddr_Game_SetGroupReferenceLevel_C06779,gptr<void>(self),k,v);
#else
        invoke<&Game_SetGroupReferenceLevel_C01491>(env,guest,kAddr_Game_SetGroupReferenceLevel_C01491,gptr<void>(self),k,v);
#endif
    };
    const auto pair=[&](uint32_t k,uint64_t side) {
#if GA2_FAMILY_IS(A)
        invoke<&Game_SetGroupReferencePair_C06781>(env,guest,kAddr_Game_SetGroupReferencePair_C06781,gptr<void>(self),k,side);
#else
        invoke<&Game_SetGroupReferencePair_C01495>(env,guest,kAddr_Game_SetGroupReferencePair_C01495,gptr<void>(self),k,side);
#endif
    };
    put32(self+level283,99); put32(self+level283+4,99);
    level(key,-1); GA2T_CHECK(get32(self+level283)==0);
    level(key+1,99); GA2T_CHECK(get32(self+level283+4)==max283);
    level(key+9,2); GA2T_CHECK(get32(self+level283)==0 && get32(self+level283+4)==max283);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t selected=0xa4;
#else
    constexpr uint32_t selected=0x194;
#endif
    // The update clears selection when no low flags are active.
    put32(self+selected,123);
    level(key,0); GA2T_CHECK(get32(self+selected)==0xffffffffu);
    put32(self+pair283,0); put32(self+active283+4,1);
    put32(self+selected,123);
    pair(key,0); GA2T_CHECK(get32(self+pair283)==0);
    pair(key,2); pair(key,0x100000001ull); pair(key+9,1);
    GA2T_CHECK(get32(self+pair283)==0);
    pair(key,1); GA2T_CHECK(get32(self+pair283)==1);
    GA2T_CHECK(get32(self+selected)==0xffffffffu);
    put32(self+selected,123);
    pair(key,1); GA2T_CHECK(get32(self+pair283)==1 && get32(self+selected)==123);
    put32(self+0x50,0);
    level(key,2); pair(key,0);
    GA2T_CHECK(get32(self+pair283)==1 && get32(self+selected)==123);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW283() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { setters283(guest); constructors283(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW283);
}
GA2_END_DISC_NS
