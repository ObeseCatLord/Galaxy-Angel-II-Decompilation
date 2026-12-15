#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    uint64_t reg(unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r])); }
    uint32_t lo(unsigned r) { return static_cast<uint32_t>(reg(r)); }
    uint64_t sx(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void set(unsigned r, uint64_t x) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], x); }
    void dispatch8(uint64_t &epoch, bool &hasRuntime)
    {
        auto *runtime=::ga2::g_env.runtime; hasRuntime=runtime!=nullptr;
        epoch=hasRuntime?runtime->eeScheduler().fiberEpoch():0u; ::ga2::abi::spin(8u);
    }
    bool resumed(R5900Context *&ctx,uint64_t epoch,bool hasRuntime)
    {
        ctx=::ga2::g_env.ctx; if(!ctx)return false; auto *runtime=::ga2::g_env.runtime;
        if(hasRuntime&&runtime&&runtime->eeScheduler().fiberEpoch()!=epoch&&!runtime->eeScheduler().fiberVirtualPass(ctx))
        { runtime->eeScheduler().fiberRearmResumeThrow(); throw EeDispatcherTransfer{}; }
        return true;
    }
}

// orig zettai 0x001027a8, mugen-1 0x00102808, mugen-2 0x00102830, eigou-1 0x00102808, eigou-2 0x00102808; cluster C00032
// Tests self's word against the candidate; the stock call keeps a0=self. A null candidate returns one.
uint32_t Common_TestStoredWord_C00032(gptr<void> self,gptr<void> candidate)
{
    auto *ctx=::ga2::g_env.ctx; const uint32_t entry=kAddr_Common_TestStoredWord_C00032;
    if(!ctx||ctx->pc!=entry){if(!candidate.addr)return 1u;const uint32_t v=Common_GetWord0C(self);if(v==candidate.addr)::ga2::store<uint32_t>(self.addr+0xcu,0u);return 0u;}
    const uint32_t sp=lo(29u)-0x20u;const uint64_t ra=reg(31u);set(29u,sx(sp));
    ::ga2::store<uint64_t>(sp,reg(16u));::ga2::store<uint64_t>(sp+8u,reg(17u));set(16u,reg(5u));set(17u,reg(4u));::ga2::store<uint64_t>(sp+0x10u,ra);
    set(2u,1u);
    if(!candidate.addr){set(2u,1u);set(16u,::ga2::load<uint64_t>(sp));set(17u,::ga2::load<uint64_t>(sp+8u));set(31u,::ga2::load<uint64_t>(sp+0x10u));set(29u,sx(sp+0x20u));ctx->branch_pc=entry+0x40u;ctx->pc=static_cast<uint32_t>(ra);ctx->in_delay_slot=false;return 1u;}
    // The generated jal does not prepare a0: it still holds s1 (the receiver).
    set(4u,sx(lo(17u)));set(31u,sx(entry+0x28u));ctx->pc=kAddr_Common_GetWord0C;ctx->branch_pc=entry+0x20u;ctx->in_delay_slot=false;
    uint64_t epoch;bool hasRuntime;dispatch8(epoch,hasRuntime);ctx=::ga2::g_env.ctx;if(!ctx)return 0u;
    const uint32_t v=Common_GetWord0C(gptr<void>(lo(4u)));ctx=::ga2::g_env.ctx;if(!ctx)return 0u;
    set(2u,sx(v));ctx->branch_pc=kAddr_Common_GetWord0C+4u;ctx->pc=entry+0x28u;ctx->in_delay_slot=false;
    if(!resumed(ctx,epoch,hasRuntime))return 0u;
    const uint32_t live=lo(16u),parent=lo(17u);if(v==live){::ga2::store<uint32_t>(parent+0xcu,0u);ctx->branch_pc=entry+0x30u;}else ctx->branch_pc=entry+0x30u;
    set(2u,0u);set(16u,::ga2::load<uint64_t>(sp));set(17u,::ga2::load<uint64_t>(sp+8u));set(31u,::ga2::load<uint64_t>(sp+0x10u));set(29u,sx(sp+0x20u));ctx->branch_pc=entry+0x40u;ctx->pc=static_cast<uint32_t>(ra);ctx->in_delay_slot=false;return 0u;
}

// orig zettai 0x00126dd0, mugen-1 0x00126fa0, mugen-2 0x00126e50, eigou-1 0x00127060, eigou-2 0x00126fa0; cluster C00660
// Releases the optional voice buffer and clears its pointer after C00024 returns.
void Common_ReleaseVoiceBuffer_C00660(gptr<void> self)
{
    auto *ctx=::ga2::g_env.ctx;const uint32_t entry=kAddr_Common_ReleaseVoiceBuffer_C00660;const bool direct=ctx&&ctx->pc==entry;
    uint32_t sp=0; if(direct){sp=lo(29u)-0x10u;const uint64_t ra=reg(31u);set(29u,sx(sp));::ga2::store<uint64_t>(sp,reg(16u));::ga2::store<uint64_t>(sp+8u,ra);set(16u,reg(4u));}
    const uint32_t owner=direct?lo(16u):self.addr;const uint32_t p=::ga2::load<uint32_t>(owner+4u);if(direct){set(2u,sx(p));set(5u,sx(p));}
    if(p){
#if GA2_DISC_IS(ZETTAI)
      constexpr uint32_t heap=0x2b6420u,file=0x2dbbf0u,line=0xc4u;
#elif GA2_DISC_IS(MUGEN_1)
      constexpr uint32_t heap=0x2d2920u,file=0x2f8400u,line=0xc4u;
#elif GA2_DISC_IS(MUGEN_2)
      constexpr uint32_t heap=0x2b7f20u,file=0x2dd770u,line=0xc4u;
#elif GA2_DISC_IS(EIGOU_1)
      constexpr uint32_t heap=0x2e09a0u,file=0x306680u,line=0xd1u;
#else
      constexpr uint32_t heap=0x2d39a0u,file=0x2f9500u,line=0xc4u;
#endif
      if(direct){set(4u,sx(heap));set(6u,sx(file));set(7u,line);set(31u,sx(entry+0x34u));ctx->pc=kAddr_C00024;ctx->branch_pc=entry+0x2cu;ctx->in_delay_slot=false;uint64_t epoch;bool hasRuntime;dispatch8(epoch,hasRuntime);ctx=::ga2::g_env.ctx;if(!ctx)return;C00024(gptr<void>(lo(4u)),gptr<void>(lo(5u)),reg(6u),reg(7u));ctx=::ga2::g_env.ctx;if(!resumed(ctx,epoch,hasRuntime))return;::ga2::store<uint32_t>(lo(16u)+4u,0u);ctx->pc=entry+0x34u;}
      else {C00024(gptr<void>(heap),gptr<void>(p),file,line);::ga2::store<uint32_t>(owner+4u,0u);return;}
    }
    if(direct){set(16u,::ga2::load<uint64_t>(sp));set(31u,::ga2::load<uint64_t>(sp+8u));set(29u,sx(sp+0x10u));ctx->branch_pc=entry+0x40u;ctx->in_delay_slot=false;ctx->pc=static_cast<uint32_t>(reg(31u));}
}

// orig zettai 0x00126f30, mugen-1 0x00127100, mugen-2 0x00126fb0, eigou-1 0x001271c0, eigou-2 0x00127100; cluster C00663
// Reads the word at self+8 and returns it only when it is one or two.
uint32_t Common_GetVoiceState_C00663(gptr<void> self)
{
    auto *ctx=::ga2::g_env.ctx;const uint32_t entry=kAddr_Common_GetVoiceState_C00663;const bool direct=ctx&&ctx->pc==entry;
    if(!direct){const uint32_t v=Common_GetWord9C(gptr<void>(self.addr+8u));return v==1u||v==2u?v:0u;}
    const uint32_t sp=lo(29u)-0x10u;const uint64_t ra=reg(31u);set(29u,sx(sp));::ga2::store<uint64_t>(sp,ra);set(4u,sx(self.addr+8u));set(31u,sx(entry+0x10u));ctx->pc=kAddr_Common_GetWord9C;ctx->branch_pc=entry+8u;ctx->in_delay_slot=false;
    uint64_t epoch;bool hasRuntime;dispatch8(epoch,hasRuntime);ctx=::ga2::g_env.ctx;if(!ctx)return 0u;const uint32_t v=Common_GetWord9C(gptr<void>(lo(4u)));ctx=::ga2::g_env.ctx;if(!ctx)return 0u;
    set(2u,sx(v));ctx->pc=entry+0x10u;ctx->branch_pc=kAddr_Common_GetWord9C+4u;ctx->in_delay_slot=false;
    if(!resumed(ctx,epoch,hasRuntime))return 0u;
    set(4u,sx(v));set(3u,1u);const bool lessThanTwo=static_cast<int32_t>(v)<2;set(5u,sx(lessThanTwo?1u:0u));ctx->branch_pc=entry+0x18u;
    uint32_t result=v;
    if(v==1u) { /* beq taken; v1 remains one */ }
    else if(lessThanTwo) { set(2u,0u); /* bnel taken, delay slot executes */ }
    else { set(3u,2u); if(v!=2u) { set(2u,3u);set(2u,0u); } }
    set(31u,::ga2::load<uint64_t>(sp));set(29u,sx(sp+0x10u));ctx->branch_pc=entry+0x40u;ctx->pc=static_cast<uint32_t>(ra);ctx->in_delay_slot=false;return static_cast<uint32_t>(reg(2u));
}

// orig zettai 0x00127528, mugen-1 0x00127718, mugen-2 0x001275a8, eigou-1 0x00127860, eigou-2 0x00127718; cluster C00678
// Releases the optional animation buffer, then clears its pointer and owner fields.
void Common_ReleaseAnimationBuffer_C00678(gptr<void> self)
{
    auto *ctx=::ga2::g_env.ctx;const uint32_t entry=kAddr_Common_ReleaseAnimationBuffer_C00678;const bool direct=ctx&&ctx->pc==entry;
    uint32_t sp=0;if(direct){sp=lo(29u)-0x10u;const uint64_t ra=reg(31u);set(29u,sx(sp));::ga2::store<uint64_t>(sp,reg(16u));::ga2::store<uint64_t>(sp+8u,ra);set(16u,reg(4u));}
    const uint32_t owner=direct?lo(16u):self.addr;const uint32_t p=::ga2::load<uint32_t>(owner+4u);if(direct){set(2u,sx(p));set(5u,sx(p));}
    if(p){
#if GA2_DISC_IS(ZETTAI)
      constexpr uint32_t heap=0x2b6420u,file=0x2dbc48u;
#elif GA2_DISC_IS(MUGEN_1)
      constexpr uint32_t heap=0x2d2920u,file=0x2f8458u;
#elif GA2_DISC_IS(MUGEN_2)
      constexpr uint32_t heap=0x2b7f20u,file=0x2dd7c8u;
#elif GA2_DISC_IS(EIGOU_1)
      constexpr uint32_t heap=0x2e09a0u,file=0x3066d8u;
#else
      constexpr uint32_t heap=0x2d39a0u,file=0x2f9558u;
#endif
      if(direct){set(4u,sx(heap));set(6u,sx(file));set(7u,0x75u);set(31u,sx(entry+0x34u));ctx->pc=kAddr_C00024;ctx->branch_pc=entry+0x2cu;ctx->in_delay_slot=false;uint64_t epoch;bool hasRuntime;dispatch8(epoch,hasRuntime);ctx=::ga2::g_env.ctx;if(!ctx)return;C00024(gptr<void>(lo(4u)),gptr<void>(lo(5u)),reg(6u),reg(7u));ctx=::ga2::g_env.ctx;if(!resumed(ctx,epoch,hasRuntime))return;::ga2::store<uint32_t>(lo(16u)+4u,0u);::ga2::store<uint32_t>(lo(16u),0u);ctx->pc=entry+0x34u;}
      else {C00024(gptr<void>(heap),gptr<void>(p),file,0x75u);::ga2::store<uint32_t>(owner+4u,0u);::ga2::store<uint32_t>(owner,0u);return;}
    }
    if(direct){set(16u,::ga2::load<uint64_t>(sp));set(31u,::ga2::load<uint64_t>(sp+8u));set(29u,sx(sp+0x10u));ctx->branch_pc=entry+0x44u;ctx->in_delay_slot=false;ctx->pc=static_cast<uint32_t>(reg(31u));}
}

// orig zettai 0x0012f280, mugen-1 0x0012faf8, mugen-2 0x0012f940, eigou-1 0x0012fc58, eigou-2 0x0012faf8; cluster C00822
// Mask the flags and enter the separate JR block after the conditional stores.
void Common_ClearVoiceFlags_C00822(uint64_t condition, gptr<void> address)
{
    const uint32_t p = address.addr;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Common_ClearVoiceFlags_C00822;
    ::ga2::store<uint32_t>(p, ::ga2::load<uint32_t>(p) & 0xfffffff7u);
    const uint32_t masked = ::ga2::load<uint32_t>(p) & 0xffffff1fu;
    ::ga2::store<uint32_t>(p, masked);
    if (!condition)
    {
        ::ga2::store<uint32_t>(p + 8u, 5u);
        ::ga2::store<uint32_t>(p + 4u, 0u);
    }
    if (!direct) return;
    set(6u, sx(p));
    set(5u, sx(0xffffff1fu));
    set(3u, sx(masked));
    set(2u, 5u);
    ctx->pc = kAddr_Common_ClearVoiceFlags_C00822 + 0x40u;
    ctx->branch_pc = kAddr_Common_ClearVoiceFlags_C00822 + 0x30u;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    ::ga2::g_env.ctx->pc = lo(31u);
}

// orig zettai 0x00131b08, mugen-1 0x00132488, mugen-2 0x001321c8, eigou-1 0x001325e8, eigou-2 0x00132488; cluster C00879
// Tests the mode bit and negative float, then tail-jumps to C00827 with self+0x24.
uint64_t CSpaceSoundSourceControlShot1_vfn_5_C00879(gptr<void> self)
{
    auto *ctx=::ga2::g_env.ctx;const uint32_t entry=kAddr_CSpaceSoundSourceControlShot1_vfn_5_C00879;const bool direct=ctx&&ctx->pc==entry;const uint32_t flags=::ga2::load<uint32_t>(self.addr+0x14u);
    if(!direct){if((flags>>1u)&1u)return 1u;const float x=::ga2::load<float>(self.addr+0x18u);if(0.0f<=x)return 0u;return Common_CheckOptionalTypeFive_C00827(gptr<void>(self.addr+0x24u));}
    const uint32_t sp=lo(29u)-0x10u;const uint64_t ra=reg(31u);set(29u,sx(sp));::ga2::store<uint64_t>(sp,ra);const uint32_t bit=(static_cast<int32_t>(flags)>>1)&1;set(3u,sx(bit));
    if(bit){set(2u,1u);set(31u,::ga2::load<uint64_t>(sp));set(29u,sx(sp+0x10u));ctx->branch_pc=entry+0x44u;ctx->pc=static_cast<uint32_t>(ra);ctx->in_delay_slot=false;return 1u;}
    const float x=::ga2::load<float>(self.addr+0x18u);ctx->f[1]=x;ctx->f[0]=0.0f;set(2u,0u);const bool ge=0.0f<=x;ctx->fcr31=(ctx->fcr31&~0x00800000u)|(ge?0x00800000u:0u);
    if(ge){set(2u,0u);set(31u,::ga2::load<uint64_t>(sp));set(29u,sx(sp+0x10u));ctx->branch_pc=entry+0x44u;ctx->pc=static_cast<uint32_t>(ra);ctx->in_delay_slot=false;return 0u;}
    set(31u,::ga2::load<uint64_t>(sp));set(4u,sx(self.addr+0x24u));set(29u,sx(sp+0x10u));ctx->branch_pc=entry+0x38u;ctx->pc=kAddr_Common_CheckOptionalTypeFive_C00827;ctx->in_delay_slot=false;return Common_CheckOptionalTypeFive_C00827(gptr<void>(lo(4u)));
}

GA2_END_DISC_NS
