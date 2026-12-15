#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg64(const R5900Context &ctx,unsigned r)
    { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r])); }
    uint32_t reg32(const R5900Context &ctx,unsigned r)
    { return static_cast<uint32_t>(reg64(ctx,r)); }
    uint64_t sx(uint32_t x)
    { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void set64(R5900Context &ctx,unsigned r,uint64_t x)
    { ::ga2::abi::setScalarReg(ctx.r[r],x); }
    void set32(R5900Context &ctx,unsigned r,uint32_t x)
    { set64(ctx,r,sx(x)); }

    constexpr uint32_t stateOffset(bool first)
    {
        if (first)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return 0x160u;
#else
            return 0x164u;
#endif
        }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return 0x618u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        return 0xaa8u;
#else
        return 0xbb4u;
#endif
    }

    void completeDispatch(PS2Runtime *runtime,uint64_t epoch)
    {
        if (!runtime) return;
        auto &scheduler=runtime->eeScheduler();
        auto *ctx=::ga2::g_env.ctx;
        if (scheduler.fiberEpoch()!=epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void beginCall(R5900Context &ctx,uint32_t site,uint32_t callee,unsigned delayReg,uint64_t delayValue)
    {
        set32(ctx,31u,site+8u); // JAL link
        set64(ctx,delayReg,delayValue); // execute the JAL delay instruction before dispatch
        ctx.branch_pc=site;
        ctx.in_delay_slot=false;
        ctx.pc=callee;
    }

    uint32_t seekIfState(uint32_t entry,uint32_t expected,uint32_t stateOff,::ga2::gptr<void> self)
    {
        auto *ctx=::ga2::g_env.ctx;
        if (!ctx || ctx->pc!=entry)
        {
            const uint32_t game=::ga2::load<uint32_t>(kData_GamePtr_2cca6c);
            if (::ga2::load<uint32_t>(game+stateOff)==expected)
            {
                const auto p=::ga2::gptr<uint32_t>(self.addr);
                Common_SeekStream(p,static_cast<int32_t>(Common_GetTableWord(p,0)));
            }
            return 0u;
        }

        const uint64_t entryRa=reg64(*ctx,31u);
        const uint32_t frame=reg32(*ctx,29u)-0x10u;
        set32(*ctx,29u,frame);
        ::ga2::store<uint64_t>(frame,reg64(*ctx,16u));
        ::ga2::store<uint64_t>(frame+8u,entryRa);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        set32(*ctx,2u,0x002d0000u); // LUI v0,0x2d
#else
        set32(*ctx,2u,0x002f0000u); // LUI v0,0x2f
#endif
        set32(*ctx,5u,expected);
        const uint32_t game=::ga2::load<uint32_t>(kData_GamePtr_2cca6c);
        set32(*ctx,3u,game); // lw v1,disc-specific global pointer
        const uint32_t state=::ga2::load<uint32_t>(game+stateOff);
        set32(*ctx,2u,state);
        ctx->branch_pc=entry+0x1cu; // bne v0,a1,+6
        ctx->pc=entry+0x20u;
        ctx->in_delay_slot=true;
        set64(*ctx,16u,reg64(*ctx,4u)); // daddu s0,a0,zero in the branch delay slot
        ctx=::ga2::g_env.ctx;
        ctx->in_delay_slot=false;

        if (state==expected)
        {
            // jal Common_GetTableWord; its delay slot sets a1=0.
            constexpr uint32_t site=0x24u;
            beginCall(*ctx,entry+site,kAddr_Common_GetTableWord,5u,0u);
            auto *runtime=::ga2::g_env.runtime;
            uint64_t epoch=0;
            if (runtime) { epoch=runtime->eeScheduler().fiberEpoch(); ::ga2::abi::spin(8u); }
            ctx=::ga2::g_env.ctx;
            const uint32_t callSelf=reg32(*ctx,4u);
            const int32_t callIndex=static_cast<int32_t>(reg32(*ctx,5u));
            const uint32_t result=Common_GetTableWord(::ga2::gptr<uint32_t>(callSelf),callIndex);
            // C00500: lw v0,0(a0); sll a1,2; lw v1,8(v0); addu a1,a1,v1;
            // jr ra with lw v0,4(a1) in its delay slot.
            const uint32_t table=::ga2::load<uint32_t>(callSelf);
            set32(*ctx,2u,table);
            set32(*ctx,5u,reg32(*ctx,5u)<<2u);
            const uint32_t tableBase=::ga2::load<uint32_t>(table+8u);
            set32(*ctx,3u,tableBase);
            set32(*ctx,5u,reg32(*ctx,5u)+tableBase);
            set32(*ctx,2u,result);
            ctx->branch_pc=kAddr_Common_GetTableWord+0x10u;
            ctx->in_delay_slot=false;
            ctx->pc=reg32(*ctx,31u);
            completeDispatch(runtime,epoch);

            // Caller resumes at daddu a0,s0,zero; JAL delay slot forwards the result in a1.
            ctx=::ga2::g_env.ctx;
            set64(*ctx,4u,reg64(*ctx,16u));
            const uint64_t offset=reg64(*ctx,2u);
            beginCall(*ctx,entry+0x30u,kAddr_Common_SeekStream,5u,offset);
            runtime=::ga2::g_env.runtime;
            epoch=0;
            if (runtime) { epoch=runtime->eeScheduler().fiberEpoch(); ::ga2::abi::spin(8u); }
            ctx=::ga2::g_env.ctx;
            const uint32_t seekSelf=reg32(*ctx,4u);
            const int32_t seekOffset=static_cast<int32_t>(reg32(*ctx,5u));
            Common_SeekStream(::ga2::gptr<uint32_t>(seekSelf),seekOffset);
            // C00508's live GPR effects; the native above applies its stores in stock order.
            const uint32_t stream=::ga2::load<uint32_t>(seekSelf);
            set32(*ctx,3u,stream);
            const uint32_t base=::ga2::load<uint32_t>(stream+4u);
            set32(*ctx,2u,base);
            ::ga2::store<uint32_t>(stream+0x10u,0u);
            const uint32_t position=base+static_cast<uint32_t>(seekOffset);
            set32(*ctx,2u,position);
            ::ga2::store<uint32_t>(stream+8u,position);
            ctx->branch_pc=kAddr_Common_SeekStream+0x10u;
            ctx->in_delay_slot=false;
            ctx->pc=reg32(*ctx,31u);
            completeDispatch(runtime,epoch);
        }

        ctx=::ga2::g_env.ctx;
        set32(*ctx,2u,0u); // caller's unconditional move v0,zero after the conditional/call sequence
        set64(*ctx,16u,::ga2::load<uint64_t>(frame));
        set64(*ctx,31u,::ga2::load<uint64_t>(frame+8u));
        const uint32_t returnPc=reg32(*ctx,31u);
        set32(*ctx,29u,frame+0x10u); // jr ra delay slot: addiu sp,sp,0x10
        ctx->branch_pc=entry+0x44u;
        ctx->in_delay_slot=false;
        ctx->pc=returnPc;
        return 0u;
    }
}

// orig zettai 0x1bd158, mugen-1 0x1c0428, mugen-2 0x1bebf8, eigou-1 0x1c7680, eigou-2 0x1c0fc0; cluster C02847
// Seeks the stream to table word zero when the first state selector is 2.
uint32_t Game_SeekStreamIfStateIs2_C02847(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs2_C02847,2u,stateOffset(true),self); }

// orig zettai 0x1bd1a8, mugen-1 0x1c0478, mugen-2 0x1bec48, eigou-1 0x1c76d0, eigou-2 0x1c1010; cluster C02848
// Seeks the stream to table word zero when the shared selector is 1.
uint32_t Game_SeekStreamIfStateIs1_C02848(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs1_C02848,1u,stateOffset(false),self); }

// orig zettai 0x1bd1f8, mugen-1 0x1c04c8, mugen-2 0x1bec98, eigou-1 0x1c7720, eigou-2 0x1c1060; cluster C02849
// Seeks the stream to table word zero when the shared selector is 2.
uint32_t Game_SeekStreamIfStateIs2_C02849(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs2_C02849,2u,stateOffset(false),self); }

// orig zettai 0x1bd248, mugen-1 0x1c0518, mugen-2 0x1bece8, eigou-1 0x1c7770, eigou-2 0x1c10b0; cluster C02850
// Seeks the stream to table word zero when the shared selector is 6.
uint32_t Game_SeekStreamIfStateIs6_C02850(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs6_C02850,6u,stateOffset(false),self); }

// orig zettai 0x1bd668, mugen-1 0x1c0988, mugen-2 0x1bf108, eigou-1 0x1c7be0, eigou-2 0x1c1520; cluster C02863
// Seeks the stream to table word zero when the shared selector is 4.
uint32_t Game_SeekStreamIfStateIs4_C02863(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs4_C02863,4u,stateOffset(false),self); }

// orig zettai 0x1bd708, mugen-1 0x1c0a28, mugen-2 0x1bf1a8, eigou-1 0x1c7c80, eigou-2 0x1c15c0; cluster C02865
// Seeks the stream to table word zero when the shared selector is 6.
uint32_t Game_SeekStreamIfStateIs6_C02865(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs6_C02865,6u,stateOffset(false),self); }

// orig zettai 0x1bd758, mugen-1 0x1c0a78, mugen-2 0x1bf1f8, eigou-1 0x1c7cd0, eigou-2 0x1c1610; cluster C02866
// Seeks the stream to table word zero when the shared selector is 7.
uint32_t Game_SeekStreamIfStateIs7_C02866(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs7_C02866,7u,stateOffset(false),self); }

// orig zettai 0x1bd7a8, mugen-1 0x1c0ac8, mugen-2 0x1bf248, eigou-1 0x1c7d20, eigou-2 0x1c1660; cluster C02867
// Seeks the stream to table word zero when the shared selector is 8.
uint32_t Game_SeekStreamIfStateIs8_C02867(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs8_C02867,8u,stateOffset(false),self); }

// orig mugen-1 0x1c1980, eigou-1 0x1c8bf8, eigou-2 0x1c2518; cluster C02921
// Third-disc entry: seeks the stream to table word zero when the shared selector is 3.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
uint32_t Game_SeekStreamIfStateIs3_C02921(::ga2::gptr<void> self)
{ return seekIfState(kAddr_Game_SeekStreamIfStateIs3_C02921,3u,stateOffset(false),self); }
#endif

GA2_END_DISC_NS
