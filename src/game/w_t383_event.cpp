// Process the event resource and transition its CG pair.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
namespace {
gptr<void> ptr383(uint32_t p) { return gptr<void>(p); }
uint32_t handles383() {
    uint32_t p=load<uint32_t>(0x2e0a40);
    if(!p) { p=C00059(0x144c).addr; Common_InitRaHandleTables_C00077(ptr383(p)); store<uint32_t>(0x2e0a40,p); }
    return p;
}
uint32_t event383() {
    uint32_t p=load<uint32_t>(0x2feff8);
    if(!p) { p=C00059(0x138).addr; AdvMode_CEventMode_CEventMode(ptr383(p)); store<uint32_t>(0x2feff8,p); }
    return p;
}
uint32_t framework383() {
    uint32_t p=load<uint32_t>(0x2fe2e4);
    if(!p) { p=C00059(0xc8).addr; CFramework_Init_C00296(ptr383(p)); store<uint32_t>(0x2fe2e4,p); }
    return p;
}
uint32_t eventValue383() {
    const uint32_t handles=handles383();
    return HandleTable_GetValue(ptr383(handles),Game_GetTableWord14(ptr383(event383()),0));
}
}
#endif
// orig eigou-1 0x20f110; cluster C03758
uint32_t C03758(gptr<void> self,uint64_t unused,uint64_t flag,int64_t mode,gptr<int32_t> args)
{
#if GA2_DISC_IS(EIGOU_1)
    (void)unused;
    ::ga2::GuestFrame f(0x60);
    for(unsigned i=0;i<8;++i) w114::save(f,i*8,16+i);
    w114::save(f,0x40,30); w114::save(f,0x48,31);
    auto *ctx=::ga2::g_env.ctx;
    struct Saved { decltype(ctx) c; uint32_t sp; ~Saved() { c->f[20]=std::bit_cast<float>(load<uint32_t>(sp+0x50)); c->f[21]=std::bit_cast<float>(load<uint32_t>(sp+0x58)); } } saved{ctx,f.addr()};
    store<uint32_t>(f.addr()+0x50,std::bit_cast<uint32_t>(ctx->f[20]));
    store<uint32_t>(f.addr()+0x58,std::bit_cast<uint32_t>(ctx->f[21]));
    if(mode!=4) return 4;
    const uint32_t resource=HandleTable_GetValue(ptr383(handles383()),load<uint32_t>(self.addr+0x14));
    const int32_t key=load<int32_t>(args.addr);
    if(!flag) {
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)|4u);
        Game_ClearListedKeyOfTwo(ptr383(load<uint32_t>(0x2f80c0)));
        Game_RequestAdvEventResource_C03374(ptr383(resource),key,1);
        Game_ClearListedMask2OfTwo(ptr383(load<uint32_t>(0x2f80c0)));
    }
    if(!(load<uint32_t>(self.addr+4)&4u)) return Game_IsWordA4Final(ptr383(resource)) ? 0u : 1u;
    if(Game_AllListedNodesStateOnePair(ptr383(load<uint32_t>(0x2f80c0)),1)) {
        const int32_t x=load<int32_t>(args.addr+4), y=load<int32_t>(args.addr+8);
        const int32_t ticks=load<int32_t>(args.addr+12);
        const uint64_t converted=Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(ticks)));
        ctx->f[21]=Libgcc_truncdfsf2(Libgcc_muldf3(converted,load<uint64_t>(0x311748)));
        const auto controls=Common_ElementAddr50(ptr383(framework383()),0);
        if(Common_AnyChildVfn08ByIndex_C00360(controls,0x10)) ctx->f[21]*=0.25f;
        const uint32_t target=eventValue383();
        ctx->f[20]=0.f;
        Game_StoreFloatPair68_C03389(ptr383(target),static_cast<float>(x),static_cast<float>(y));
        C03376(0.f,0.f,ptr383(resource),key,6,0);
        Game_UpdateCgPairAndStep_C03387(ptr383(eventValue383()),0.f,0.f,ctx->f[21]);
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)&~4u);
        (void)Cg_SetVisible(ptr383(load<uint32_t>(self.addr+0x34)),ptr383(load<uint32_t>(self.addr+0x38)),0);
    } else if(Game_GetBit0Of16_6(self)) {
        (void)Cg_SetVisible(ptr383(load<uint32_t>(self.addr+0x34)),ptr383(load<uint32_t>(self.addr+0x38)),1);
    }
    return 1;
#else
    (void)self; (void)unused; (void)flag; (void)mode; (void)args;
    return 0;
#endif
}
GA2_END_DISC_NS
