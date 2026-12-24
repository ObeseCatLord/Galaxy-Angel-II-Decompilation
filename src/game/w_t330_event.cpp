// t330: event commands and the two-disc resource request.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <cstring>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t fw330[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t slots330[]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
constexpr uint32_t handles330[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t event330[]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t eventSize330[]={0xf8u,0x100u,0xf8u,0x138u,0x100u};
uint32_t framework330() {
    const uint32_t slot=fw330[GA2_DISC];
    uint32_t p=load<uint32_t>(slot);
    if(!p) {
        p=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(p));
        store<uint32_t>(slot,p);
    }
    return p;
}
struct F20Save330 {
    uint32_t bits;
    explicit F20Save330(const ::ga2::GuestFrame &f) {
        std::memcpy(&bits,&::ga2::g_env.ctx->f[20],4);
        store<uint32_t>(f.addr()+0x28u,bits);
    }
    void restore() { std::memcpy(&::ga2::g_env.ctx->f[20],&bits,4); }
};

}
// orig zettai 0x1eda80, mugen-1 0x206a48, mugen-2 0x1ef538, eigou-1 0x212c00, eigou-2 0x2076b0; cluster C03794
// Start or query the timed event command; duration is in milliseconds.
uint64_t C03794(gptr<void> self,uint64_t unused,uint64_t flag,int64_t count,gptr<int32_t> config) {
    (void)unused;
    ::ga2::GuestFrame f(0x30u); w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u); w114::save(f,0x20u,31u); F20Save330 saved(f);
    uint64_t mode=1u;
    if(!flag) {
        const uint32_t n=static_cast<uint32_t>(count);
        if(n-1u>=2u) { saved.restore(); return 4u; }
        float duration=::ga2::fdivS(static_cast<float>(load<int32_t>(config.addr)),1000.f);
        ::ga2::g_env.ctx->f[20]=duration;
        if(count>=2 && load<uint32_t>(config.addr+4u)) {
            store<float>(self.addr+0x30u,duration);
        } else {
            const auto child=Common_ElementAddr50(gptr<void>(framework330()),0);
            if(Common_AnyChildVfn08ByIndex_C00360(child,0x10)) duration*=0.25f;
            ::ga2::g_env.ctx->f[20]=duration;
            store<float>(self.addr+0x30u,duration);
        }
    } else if(load<float>(self.addr+0x30u)<=0.f) mode=0u;
    saved.restore();
    return Game_DispatchAndClearEventKey_C03722(self,mode);
}

// orig zettai 0x1ef218, mugen-1 0x2082e8, mugen-2 0x1f0cd0, eigou-1 0x214880, eigou-2 0x209048; cluster C03833
// Dispatch based on the slot associated with the current event mode.
uint64_t C03833(gptr<void> self) {
    ::ga2::GuestFrame f(0x30u); w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u); w114::save(f,0x20u,31u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t keyOff=0x10cu;
#else
    constexpr uint32_t keyOff=0xe8u;
#endif
    const int32_t id=load<int32_t>(self.addr+keyOff);
    if(Common_IsSlotFlagSet(gptr<void>(load<uint32_t>(slots330[GA2_DISC])),id))
        return Game_DispatchAndClearEventKey_C03722(self,1u);
    const uint32_t hs=handles330[GA2_DISC];
    uint32_t h=load<uint32_t>(hs);
    if(!h) {
        h=C00059(0x144cu).addr; Common_InitRaHandleTables_C00077(gptr<void>(h));
        store<uint32_t>(hs,h);
    }
    const uint32_t es=event330[GA2_DISC];
    uint32_t e=load<uint32_t>(es);
    if(!e) {
        e=C00059(eventSize330[GA2_DISC]).addr; AdvMode_CEventMode_CEventMode(gptr<void>(e));
        store<uint32_t>(es,e);
    }
    const uint32_t key=Game_GetTableWord14(gptr<void>(e),5u);
    const uint32_t value=HandleTable_GetValue(gptr<void>(h),key);
    return Game_DispatchAndClearEventKey_C03722(self,Game_AnySlot5CFlagSet(gptr<void>(value))?1u:0u);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1dd7d8, mugen-2 0x1df280; cluster C07209
// Request a file named by the selected resource string and formatted data address.
void C07209(gptr<void> unused,uint64_t category,int32_t index,uint64_t user) {
    (void)unused;
    ::ga2::GuestFrame f(0xc0u);
    w114::save(f,0x80u,16u); w114::save(f,0x88u,17u); w114::save(f,0x90u,18u);
    w114::save(f,0x98u,19u); w114::save(f,0xa0u,20u); w114::save(f,0xa8u,21u);
    w114::save(f,0xb0u,22u); w114::save(f,0xb8u,31u);
    uint32_t group=static_cast<uint32_t>(category);
    if(Game_GetGlobalWord_2cda28()) { group=900u; index%=100; }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t db=0x2d4820u, fmt=0x2e5090u, cache=0x2cd9a8u;
#else
    constexpr uint32_t db=0x2d6320u, fmt=0x2e6d30u, cache=0x2cf4c8u;
#endif
    uint32_t p=load<uint32_t>(db);
    if(!p) {
        p=C00059(0x154u).addr; Game_InitAdvModeResourceDB_C03221(gptr<void>(p));
        store<uint32_t>(db,p);
    }
    const uint32_t table=Game_FindIntMapValue3236(gptr<void>(p),static_cast<int32_t>(group));
    if(!table) return;
    const auto name=Game_FindFixString30ByKey_C03219(gptr<void>(table),static_cast<uint32_t>(index),1u);
    if(!name.addr || !load<uint8_t>(name.addr)) return;
    (void)Game_FindIntMapValue3236(gptr<void>(p),static_cast<int32_t>(category));
    const auto data=Game_AddressOfData3232();
    (void)Libc_sprintf_C05663(gptr<char>(f.addr()),gptr<const char>(fmt),data.addr,name.addr,
                             0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)Game_RequestFileCacheEntry_C03247(gptr<void>(load<uint32_t>(cache)),0,gptr<const char>(f.addr()),user);
}
#endif
GA2_END_DISC_NS
