#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
int32_t Common_GetIndexedByte2(::ga2::gptr<void>, uint32_t);
#if GA2_DISC_IS(EIGOU_1)
int32_t Common_GetIndexedByte2B(::ga2::gptr<void>, uint32_t);
#endif
uint32_t Common_C00698(::ga2::gptr<void>);
uint32_t Common_C00699(::ga2::gptr<void>);
uint32_t Common_GetBit2OfWord7878(::ga2::gptr<void>);
uint32_t Common_GetBit3OfWord7878(::ga2::gptr<void>);

namespace
{
uint64_t raw(unsigned r) { return uint64_t(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r])); }
uint32_t low(unsigned r) { return uint32_t(raw(r)); }
uint64_t sx(uint32_t v) { return uint64_t(int64_t(int32_t(v))); }
void put(unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], int64_t(v)); }
void put32(unsigned r, uint32_t v) { put(r, sx(v)); }
bool direct(uint32_t entry) { return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == entry; }
uint64_t dispatch(uint32_t site, uint32_t target, uint32_t link)
{
    auto *ctx = ::ga2::g_env.ctx; put32(31, link); ctx->branch_pc = site; ctx->in_delay_slot = false; ctx->pc = target;
    auto *rt = ::ga2::g_env.runtime;
    if (!rt) return 0;
    const auto epoch = rt->eeScheduler().fiberEpoch(); ::ga2::abi::spin(8u);
    return epoch;
}
void completeDispatch(uint64_t epoch)
{
    auto *rt=::ga2::g_env.runtime; if (!rt) return;
    if (rt->eeScheduler().fiberEpoch()!=epoch && !rt->eeScheduler().fiberVirtualPass(::ga2::g_env.ctx))
    { rt->eeScheduler().fiberRearmResumeThrow(); throw EeDispatcherTransfer{}; }
}
void finishCall(uint32_t target, uint32_t returnPc, uint32_t jrOffset, uint32_t result)
{
    auto *ctx = ::ga2::g_env.ctx; put32(2, result); ctx->branch_pc = target + jrOffset;
    ctx->in_delay_slot = false; ctx->pc = returnPc;
}
uint32_t finish(uint32_t entry, uint32_t jrOffset, uint32_t frame, uint32_t frameSize, uint32_t savedRaOffset)
{
    auto *ctx = ::ga2::g_env.ctx; put(31, ::ga2::load<uint64_t>(frame + savedRaOffset));
    const uint32_t ra = low(31); put32(29, frame + frameSize); ctx->branch_pc = entry + jrOffset;
    ctx->in_delay_slot = false; ctx->pc = ra; return low(2);
}

int32_t indexedGuest(uint32_t target, uint32_t returnPc)
{
    const uint32_t obj = low(4), index = low(5), inner = ::ga2::load<uint32_t>(obj);
    const uint32_t block = ::ga2::load<uint32_t>(inner + 8u) + index;
    const int32_t value = int32_t(int8_t(::ga2::load<uint8_t>(block + 2u)));
    put32(2, inner); put32(3, block); put(2, uint64_t(int64_t(value)));
    auto *ctx = ::ga2::g_env.ctx; ctx->branch_pc = target + 0x0cu; ctx->in_delay_slot = false; ctx->pc = returnPc;
    return value;
}


}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
// orig Eigou-1 0x14a940; C01176.
uint32_t COmakeChapterSelectPage_HasFlag4_C01176(::ga2::gptr<void> self)
{
    const uint32_t entry=kAddr_COmakeChapterSelectPage_HasFlag4_C01176;
    auto *ctx=::ga2::g_env.ctx;
    if (!direct(entry))
        return Cg_TestFlag4(::ga2::gptr<void>(::ga2::load<uint32_t>(self.addr+4u)), ::ga2::gptr<void>(::ga2::load<uint32_t>(self.addr+0x14u))) != 0u;
    const uint32_t frame=low(29)-0x10u; put32(29,frame); ::ga2::store<uint64_t>(frame,raw(31));
    put32(5,::ga2::load<uint32_t>(low(4)+0x14u));
    put32(4,::ga2::load<uint32_t>(low(4)+4u));
    const uint32_t callee=kAddr_Cg_TestFlag4;
    const uint64_t epoch=dispatch(entry+0x0cu,callee,entry+0x14u);
    ctx=::ga2::g_env.ctx;
    const uint32_t liveObj=low(5);
    if (!liveObj) { put32(2,0); ctx->branch_pc=callee+0x18u; }
    else if (::ga2::load<uint32_t>(liveObj+8u)!=4u) { put32(2,0); ctx->branch_pc=callee+0x18u; }
    else { put32(2,(::ga2::load<uint32_t>(liveObj+0x10u)&4u)?1u:0u); ctx->branch_pc=callee+0x24u; }
    ctx->pc=entry+0x14u; completeDispatch(epoch); ctx=::ga2::g_env.ctx;
    // sltu v0,zero,v0 follows the callee's return.
    put32(2,low(2)!=0u ? 1u : 0u);
    const uint64_t ra=::ga2::load<uint64_t>(frame); put(31,ra); put32(29,frame+0x10u);
    ctx=::ga2::g_env.ctx; ctx->branch_pc=entry+0x1cu; ctx->in_delay_slot=false; ctx->pc=uint32_t(ra);
    return low(2);
}

// orig Eigou-1 0x14a8e8; C01175.
uint32_t COmakeChapterSelectPage_IsNotVisible_C01175(::ga2::gptr<void> self)
{
    const uint32_t entry=kAddr_COmakeChapterSelectPage_IsNotVisible_C01175;
    auto *ctx=::ga2::g_env.ctx;
    if (!direct(entry)) {
        const auto m=::ga2::gptr<void>(::ga2::load<uint32_t>(self.addr+4u));
        return Cg_TestVisible(m,::ga2::gptr<void>(::ga2::load<uint32_t>(self.addr+0x14u)))==0u &&
               Cg_TestVisible(m,::ga2::gptr<void>(::ga2::load<uint32_t>(self.addr+0x18u)))==0u;
    }
    const uint32_t frame=low(29)-0x20u; put32(29,frame);
    ::ga2::store<uint64_t>(frame,raw(16)); ::ga2::store<uint64_t>(frame+8u,raw(17)); ::ga2::store<uint64_t>(frame+16u,raw(31));
    put(16,raw(4)); put32(17,0u);
    const uint32_t callee=kAddr_Cg_TestVisible;
    // First JAL at +0x1c; lw a1,self+0x14 is its delay instruction.
    put32(4,::ga2::load<uint32_t>(low(16)+4u)); put32(5,::ga2::load<uint32_t>(low(16)+0x14u));
    const uint64_t epoch0=dispatch(entry+0x1cu,callee,entry+0x24u);
    ctx=::ga2::g_env.ctx; const uint32_t obj0=low(5);
    uint32_t v=obj0 && ((::ga2::load<uint32_t>(obj0+0x10u)&0x20000000u)!=0u);
    if (obj0) put32(3,0x20000000u);
    put32(2,v); ctx->branch_pc=callee+0x18u; completeDispatch(epoch0);
    if (v) { put32(2,0u); ctx->branch_pc=entry+0x24u; }
    else {
        put32(5,::ga2::load<uint32_t>(low(16)+0x18u)); put32(4,::ga2::load<uint32_t>(low(16)+4u));
        const uint64_t epoch1=dispatch(entry+0x30u,callee,entry+0x38u);
        ctx=::ga2::g_env.ctx; const uint32_t obj1=low(5); v=obj1 && ((::ga2::load<uint32_t>(obj1+0x10u)&0x20000000u)!=0u);
        if (obj1) put32(3,0x20000000u);
        put32(2,v); ctx->branch_pc=callee+0x18u; completeDispatch(epoch1);
        put32(17,v?0u:1u); put32(2,low(17)); ctx->branch_pc=entry+0x3cu;
    }
    ctx=::ga2::g_env.ctx; put32(2,low(17));
    put(16,::ga2::load<uint64_t>(frame)); put(17,::ga2::load<uint64_t>(frame+8u)); put(31,::ga2::load<uint64_t>(frame+16u));
    const uint32_t ra=low(31); put32(29,frame+0x20u); ctx->branch_pc=entry+0x4cu; ctx->in_delay_slot=false; ctx->pc=ra;
    return low(2);
}
#endif

// orig Mugen-1 0x1c14f8, Eigou-1 0x1c8770, Eigou-2 0x1c2090; C02898.
uint32_t Game_StoreIndexedByte2AtSceneState_C02898(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t targetOff = 0xecc, callee = kAddr_Common_GetIndexedByte2B;
#else
    constexpr uint32_t targetOff = 0xce0, callee = kAddr_Common_GetIndexedByte2;
#endif
    const uint32_t target = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(kData_GamePtr_2cca6c) + targetOff);
    if (!direct(kAddr_Game_StoreIndexedByte2AtSceneState_C02898))
    {
        const auto p = ::ga2::gptr<void>(self.addr);
        const int32_t v = [&] {
#if GA2_DISC_IS(EIGOU_1)
            return Common_GetIndexedByte2B(p, 0);
#else
            return Common_GetIndexedByte2(p, 0);
#endif
        }();
        ::ga2::field<int32_t>(::ga2::gptr<void>(target), 0x178) = v;
        ::ga2::field<uint32_t>(::ga2::gptr<void>(target), 0x174) = 1;
        ::ga2::field<uint32_t>(::ga2::gptr<void>(target), 0x180) = 0;
        ::ga2::field<uint32_t>(::ga2::gptr<void>(target), 0x17c) = 0;
        return 0;
    }
    auto *ctx = ::ga2::g_env.ctx; const uint32_t entry = kAddr_Game_StoreIndexedByte2AtSceneState_C02898;
    const uint32_t frame = low(29)-0x20u; put32(29,frame); ::ga2::store<uint64_t>(frame,raw(16));
    ::ga2::store<uint64_t>(frame+8,raw(17)); ::ga2::store<uint64_t>(frame+16,raw(31));
    put32(17,1); put32(5,0); put32(4,self.addr);
#if GA2_DISC_IS(EIGOU_1)
    put32(3,::ga2::load<uint32_t>(kData_GamePtr_2cca6c));
    put32(2,0x002f0000u);
#elif GA2_DISC_IS(EIGOU_2)
    put32(3,::ga2::load<uint32_t>(kData_GamePtr_2cca6c));
    put32(2,0x002f0000u);
#else
    put32(2,0x002f0000u); put32(3,::ga2::load<uint32_t>(kData_GamePtr_2cca6c));
#endif
    put32(16,target);
    const uint64_t epoch=dispatch(entry+0x20u,callee,entry+0x28u);
    (void)indexedGuest(callee,entry+0x28u);
    completeDispatch(epoch);
    const int32_t v=static_cast<int32_t>(low(2));
    put(31,::ga2::load<uint64_t>(frame+16));
    ::ga2::field<int32_t>(::ga2::gptr<void>(low(16)),0x178)=v;
    put32(2,0);
    ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16)),0x174)=1;
    ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16)),0x180)=0;
    ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16)),0x17c)=0;
    put(17,::ga2::load<uint64_t>(frame+8)); put(16,::ga2::load<uint64_t>(frame));
    return finish(entry,0x48u,frame,0x20u,16u);
}
#endif

// orig all five discs; C03844.
// The two virtual getters are invoked at distinct dispatch checkpoints; each resume uses the live a0.
uint32_t Game_C03844(::ga2::gptr<void> self, uint64_t arg1, uint64_t arg2, uint64_t arg3)
{
    (void)arg1; (void)arg2;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t root=0x002b68f0u, rootHigh=0x002b0000u, get2=kAddr_Common_GetBit2OfWord7878, get3=kAddr_Common_GetBit3OfWord7878;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t root=0x002d2df0u, rootHigh=0x002d0000u, get2=kAddr_Common_C00699, get3=kAddr_Common_C00698;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t root=0x002b83f0u, rootHigh=0x002c0000u, get2=kAddr_Common_C00699, get3=kAddr_Common_C00698;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t root=0x002e0e70u, rootHigh=0x002e0000u, get2=kAddr_Common_C00699, get3=kAddr_Common_C00698;
#else
    constexpr uint32_t root=0x002d3e70u, rootHigh=0x002d0000u, get2=kAddr_Common_C00699, get3=kAddr_Common_C00698;
#endif
    const uint32_t entry=kAddr_Game_C03844;
    auto *ctx=::ga2::g_env.ctx;
    if (!direct(entry))
    {
        if (arg3) return 4u;
        const uint32_t base=::ga2::load<uint32_t>(root);
#if GA2_DISC_IS(ZETTAI)
        if (!Common_GetBit2OfWord7878(::ga2::gptr<void>(base))) return 0;
        return Common_GetBit3OfWord7878(::ga2::gptr<void>(base)) ? 0u : 1u;
#else
        if (!Common_C00699(::ga2::gptr<void>(base))) return 0;
        return Common_C00698(::ga2::gptr<void>(base)) ? 0u : 1u;
#endif
    }
    const uint32_t frame=low(29)-0x10u; put32(29,frame); ::ga2::store<uint64_t>(frame,raw(16)); ::ga2::store<uint64_t>(frame+8,raw(31));
    put32(2,4);
    if (arg3==0)
    {
        const uint32_t base=::ga2::load<uint32_t>(root);
        put32(2,rootHigh); put32(16,root); put32(4,base);
        const uint64_t epoch1=dispatch(entry+0x1cu,get2,entry+0x24u);
        uint32_t first;
#if GA2_DISC_IS(ZETTAI)
        first=Common_GetBit2OfWord7878(::ga2::gptr<void>(low(4)));
#else
        first=Common_C00699(::ga2::gptr<void>(low(4)));
#endif
        finishCall(get2,entry+0x24u,
#if GA2_DISC_IS(ZETTAI)
                   0x8u,
#else
                   0x10u,
#endif
                   first); completeDispatch(epoch1);
        ctx=::ga2::g_env.ctx; first=low(2);
        if (first)
        {
            put32(4,::ga2::load<uint32_t>(low(16))); const uint64_t epoch2=dispatch(entry+0x2cu,get3,entry+0x34u);
            uint32_t second;
#if GA2_DISC_IS(ZETTAI)
            second=Common_GetBit3OfWord7878(::ga2::gptr<void>(low(4)));
#else
            second=Common_C00698(::ga2::gptr<void>(low(4)));
#endif
            finishCall(get3,entry+0x34u,
#if GA2_DISC_IS(ZETTAI)
                       0x8u,
#else
                       0x10u,
#endif
                       second); completeDispatch(epoch2);
            ctx=::ga2::g_env.ctx; second=low(2); put32(2,second ? 0u : 1u); ctx->branch_pc=entry+0x38u;
        }
        else { put32(2,0); ctx->branch_pc=entry+0x24u; }
    }
    const uint32_t result=low(2);
    put(16,::ga2::load<uint64_t>(frame));
    finish(entry,0x48u,frame,0x10u,8u);
    return result;
}
GA2_END_DISC_NS
