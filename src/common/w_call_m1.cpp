#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "ps2_runtime_macros.h"

#include <cstdint>
#include <initializer_list>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t m1r(unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n])); }
    uint64_t m1word(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void m1put(unsigned n, uint64_t x)
    {
        auto *c = ::ga2::g_env.ctx;
        c->r[n] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(x), _mm_srli_si128(c->r[n], 8));
    }
    uint64_t m1dispatch(uint32_t entry, uint32_t site, uint32_t target, uint32_t ret)
    {
        auto *c = ::ga2::g_env.ctx;
        auto *rt = ::ga2::g_env.runtime;
        const uint64_t epoch = rt ? rt->eeScheduler().fiberEpoch() : 0u;
        m1put(31u, ret);
        c->branch_pc = entry + site;
        c->in_delay_slot = false;
        c->pc = target;
        ::ga2::abi::spin(8u);
        return epoch;
    }
    void m1finish(uint64_t epoch)
    {
        auto *rt = ::ga2::g_env.runtime;
        auto *c = ::ga2::g_env.ctx;
        if (rt && rt->eeScheduler().fiberEpoch() != epoch && !rt->eeScheduler().fiberVirtualPass(c))
        {
            rt->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    void m1return(uint32_t entry, uint32_t jr, uint32_t frame)
    {
        auto *c = ::ga2::g_env.ctx;
        m1put(29u, m1word(static_cast<uint32_t>(m1r(29u)) + frame));
        c->branch_pc = entry + jr;
        c->in_delay_slot = false;
        c->pc = static_cast<uint32_t>(m1r(31u));
    }
    void m1leafReturn(uint32_t callee, uint32_t jr)
    {
        auto *c = ::ga2::g_env.ctx;
        c->branch_pc = callee + jr;
        c->in_delay_slot = false;
        c->pc = static_cast<uint32_t>(m1r(31u));
    }
}

// orig zettai 0x165f48, mugen-1 0x170548, mugen-2 0x1679e8, eigou-1 0x174218, eigou-2 0x171068; cluster C01753
// Creates the cached 16-byte mapping record once.
void Game_C01753()
{
    constexpr uint32_t global[]{0x2cca74u,0x2e8fc4u,0x2ce594u,0x2f7078u,0x2ea074u};
    constexpr uint32_t lui[]{0x2d0000u,0x2f0000u,0x2d0000u,0x2f0000u,0x2f0000u};
    constexpr uint32_t target[]{0x103928u,0x103988u,0x1039b0u,0x103988u,0x103988u};
    auto *c = ::ga2::g_env.ctx;
    if (!c || c->pc != kAddr_Game_C01753)
    {
        const uint32_t slot = global[GA2_DISC];
        if (::ga2::load<uint32_t>(slot)) return;
        const uint32_t p = C00059(0x10u).addr;
        ::ga2::store<uint32_t>(p+4u,0u); ::ga2::store<uint32_t>(p+8u,0u); ::ga2::store<uint32_t>(p+12u,0u);
        ::ga2::store<uint32_t>(slot,p);
        return;
    }
    constexpr uint32_t e=kAddr_Game_C01753;
    const uint32_t f=static_cast<uint32_t>(m1r(29u))-0x20u;
    m1put(29u,m1word(f));
    ::ga2::store<uint64_t>(f+0x10u,m1r(16u));
    ::ga2::store<uint64_t>(f+0x18u,m1r(31u));
    const uint32_t slot=global[GA2_DISC];
    m1put(16u,slot);
    m1put(2u,lui[GA2_DISC]);
    m1put(3u,m1word(::ga2::load<uint32_t>(slot)));
    m1put(31u,m1r(31u)); // sw $ra in the branch delay slot is observed on both paths.
    if (static_cast<uint32_t>(m1r(3u))==0u)
    {
        m1put(4u,0x10u);
        const auto ep=m1dispatch(e,0x1cu,target[GA2_DISC],e+0x24u);
        const uint32_t p=C00059(0x10u).addr; m1finish(ep);
        m1put(2u,p);
        ::ga2::store<uint32_t>(p+4u,0u); ::ga2::store<uint32_t>(p+8u,0u); ::ga2::store<uint32_t>(p+12u,0u);
        ::ga2::store<uint32_t>(static_cast<uint32_t>(m1r(16u)),static_cast<uint32_t>(m1r(2u)));
    }
    m1put(16u,::ga2::load<uint64_t>(f+0x10u)); m1put(31u,::ga2::load<uint64_t>(f+0x18u));
    m1return(e,0x3cu,0x20u);
}

// orig zettai 0x27da10, mugen-1 0x299570, mugen-2 0x27f4d0, eigou-1 0x2a62f0, eigou-2 0x29a5f0; cluster C06071
// Writes the CScene vtable slot and optionally tail-dispatches default release.
void CScene_vfn_7(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t vtable[]{0x2d3c68u,0x2f0268u,0x2d5768u,0x2fe368u,0x2f1328u};
    auto *c=::ga2::g_env.ctx;
    if (!c || c->pc!=kAddr_CScene_vfn_7)
    {
        field<uint32_t>(self,4u)=vtable[GA2_DISC];
        if (flags&1u) (void)C00060(self);
        return;
    }
    constexpr uint32_t e=kAddr_CScene_vfn_7;
    const uint32_t f=static_cast<uint32_t>(m1r(29u))-0x10u;
    m1put(29u,m1word(f));
    m1put(2u,vtable[GA2_DISC]);
    m1put(5u,m1r(5u)&1u);
    ::ga2::store<uint64_t>(f,m1r(31u));
    field<uint32_t>(self,4u)=static_cast<uint32_t>(m1r(2u));
    if (m1r(5u)!=0u)
    {
        m1put(31u,::ga2::load<uint64_t>(f));
        m1put(29u,m1word(f+0x10u));
        c->branch_pc=e+0x20u; c->in_delay_slot=false; c->pc=kAddr_C00060;
        auto *rt=::ga2::g_env.runtime;
        const uint64_t epoch=rt?rt->eeScheduler().fiberEpoch():0u;
        (void)C00060(self);
        m1finish(epoch);
        return;
    }
    m1put(31u,::ga2::load<uint64_t>(f));
    m1return(e,0x2cu,0x10u);
}

// orig zettai 0x128b60, mugen-1 0x1293d8, mugen-2 0x129220, eigou-1 0x129538, eigou-2 0x1293d8; cluster C00711
// Allocates and initializes the shared half-float record once.
void Common_InitFileCacheRecord()
{
    constexpr uint32_t global[]{0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
    constexpr uint32_t lui[]{0x2b0000u,0x2d0000u,0x2c0000u,0x2e0000u,0x2d0000u};
    constexpr uint32_t alloc[]{0x103928u,0x103988u,0x1039b0u,0x103988u,0x103988u};
    constexpr uint32_t init[]{0x128c68u,0x1294e0u,0x129328u,0x129640u,0x1294e0u};
    auto *c=::ga2::g_env.ctx;
    if (!c || c->pc!=kAddr_Common_InitFileCacheRecord)
    {
        const uint32_t slot=global[GA2_DISC]; if (::ga2::load<uint32_t>(slot)) return;
        const uint32_t p=C00059(0x14u).addr; Common_InitHalfFloatRecord(gptr<void>(p)); ::ga2::store<uint32_t>(slot,p); return;
    }
    constexpr uint32_t e=kAddr_Common_InitFileCacheRecord;
    const uint32_t f=static_cast<uint32_t>(m1r(29u))-0x20u; m1put(29u,m1word(f));
    ::ga2::store<uint64_t>(f,m1r(16u)); ::ga2::store<uint64_t>(f+8u,m1r(17u)); ::ga2::store<uint64_t>(f+0x10u,m1r(31u));
    const uint32_t slot=global[GA2_DISC]; m1put(17u,slot); m1put(2u,lui[GA2_DISC]); m1put(3u,m1word(::ga2::load<uint32_t>(slot)));
    if (static_cast<uint32_t>(m1r(3u))==0u)
    {
        m1put(4u,0x14u); auto ep=m1dispatch(e,0x20u,alloc[GA2_DISC],e+0x28u);
        const uint32_t p=C00059(0x14u).addr; m1finish(ep); m1put(2u,p); m1put(16u,p); m1put(4u,p);
        ep=m1dispatch(e,0x2cu,init[GA2_DISC],e+0x34u);
        Common_InitHalfFloatRecord(gptr<void>(static_cast<uint32_t>(m1r(4u)))); m1finish(ep);
        c=::ga2::g_env.ctx; c->branch_pc=init[GA2_DISC]+0x20u; c->in_delay_slot=false; c->pc=e+0x34u;
        m1put(1u,0x3f000000u); m1put(2u,0xffffffff80000000ull);
        c->f[0]=0.5f;
        // The native child stores +0,+c,+8,+4; its return leaves v0/r1/f0 as listed.
        ::ga2::store<uint32_t>(static_cast<uint32_t>(m1r(16u))+12u,0x3f000000u);
        ::ga2::store<uint32_t>(static_cast<uint32_t>(m1r(16u))+8u,0x80000000u);
        ::ga2::store<uint32_t>(static_cast<uint32_t>(m1r(16u))+4u,0u);
        ::ga2::store<uint32_t>(slot,static_cast<uint32_t>(m1r(16u)));
    }
    m1put(16u,::ga2::load<uint64_t>(f)); m1put(17u,::ga2::load<uint64_t>(f+8u)); m1put(31u,::ga2::load<uint64_t>(f+0x10u));
    m1return(e,0x44u,0x20u);
}

// orig zettai -, mugen-1 0x15b288, mugen-2 0x157b18, eigou-1 0x15d280, eigou-2 0x15bcb8; cluster C01444
// Creates the cached one-node list on discs carrying this entry.
#if !GA2_DISC_IS(ZETTAI)
void Game_C01444()
{
    constexpr uint32_t global[]{0u,0x2d947cu,0x2bea7cu,0x2e751cu,0x2da524u};
    constexpr uint32_t lui[]{0u,0x2e0000u,0x2c0000u,0x2e0000u,0x2e0000u};
    constexpr uint32_t alloc[]{0u,0x103988u,0x1039b0u,0x103988u,0x103988u};
    constexpr uint32_t init[]{0u,0x121648u,0x1214b0u,0x121648u,0x121648u};
    auto *c=::ga2::g_env.ctx;
    if (!c || c->pc!=kAddr_Game_C01444)
    {
        const uint32_t slot=global[GA2_DISC]; if (::ga2::load<uint32_t>(slot)) return;
        const uint32_t p=C00059(8u).addr; Common_ListInit(gptr<void>(p)); ::ga2::store<uint32_t>(slot,p); return;
    }
    constexpr uint32_t e=kAddr_Game_C01444;
    const uint32_t f=static_cast<uint32_t>(m1r(29u))-0x20u; m1put(29u,m1word(f));
    ::ga2::store<uint64_t>(f,m1r(16u)); ::ga2::store<uint64_t>(f+8u,m1r(17u)); ::ga2::store<uint64_t>(f+0x10u,m1r(31u));
    const uint32_t slot=global[GA2_DISC]; m1put(17u,slot); m1put(2u,lui[GA2_DISC]); m1put(3u,m1word(::ga2::load<uint32_t>(slot)));
    if (!static_cast<uint32_t>(m1r(3u)))
    {
        m1put(4u,8u); const auto ep=m1dispatch(e,0x20u,alloc[GA2_DISC],e+0x28u);
        const uint32_t p=C00059(8u).addr; m1finish(ep); m1put(2u,p); m1put(16u,p); m1put(4u,p);
        const auto ep2=m1dispatch(e,0x2cu,init[GA2_DISC],e+0x34u);
        Common_ListInit(gptr<void>(static_cast<uint32_t>(m1r(4u)))); m1finish(ep2);
        c=::ga2::g_env.ctx; c->branch_pc=init[GA2_DISC]+4u; c->in_delay_slot=false; c->pc=e+0x34u;
        ::ga2::store<uint32_t>(slot,static_cast<uint32_t>(m1r(16u)));
    }
    m1put(16u,::ga2::load<uint64_t>(f)); m1put(17u,::ga2::load<uint64_t>(f+8u)); m1put(31u,::ga2::load<uint64_t>(f+0x10u));
    m1return(e,0x44u,0x20u);
}
#endif

// orig zettai 0x11a9f8, mugen-1 0x11ac00, mugen-2 0x11aa78, eigou-1 0x11ac00, eigou-2 0x11ac00; cluster C00494
// Initializes the movie sequence object and its 20-byte state.
void Common_InitMovieSequence(gptr<void> self, uint32_t value)
{
    constexpr uint32_t vtable[]{0x2d3ff0u,0x2f05f0u,0x2d5af0u,0x2fe6f0u,0x2f16b0u};
    constexpr uint32_t target[]{0x103928u,0x103988u,0x1039b0u,0x103988u,0x103988u};
    auto *c=::ga2::g_env.ctx;
    if (!c || c->pc!=kAddr_Common_InitMovieSequence)
    {
        field<uint32_t>(self,4u)=vtable[GA2_DISC]; const uint32_t p=C00059(0x14u).addr;
        field<uint32_t>(self,0u)=p; ::ga2::store<uint32_t>(p,value); ::ga2::store<uint32_t>(p+12u,0u); ::ga2::store<uint32_t>(p+4u,0u); return;
    }
    constexpr uint32_t e=kAddr_Common_InitMovieSequence;
    const uint32_t f=static_cast<uint32_t>(m1r(29u))-0x20u; m1put(29u,m1word(f));
    ::ga2::store<uint64_t>(f,m1r(16u)); ::ga2::store<uint64_t>(f+8u,m1r(17u)); ::ga2::store<uint64_t>(f+0x10u,m1r(31u));
    m1put(17u,m1r(4u)); m1put(2u,vtable[GA2_DISC]); m1put(4u,0x14u);
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(m1r(17u))),4u)=static_cast<uint32_t>(m1r(2u));
    m1put(16u,m1r(5u));
    const auto ep=m1dispatch(e,0x24u,target[GA2_DISC],e+0x2cu);
    const uint32_t p=C00059(0x14u).addr; m1finish(ep); m1put(2u,p);
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(m1r(17u))),0u)=p;
    ::ga2::store<uint32_t>(p,static_cast<uint32_t>(m1r(16u)));
    m1put(17u,::ga2::load<uint64_t>(f+8u)); m1put(16u,::ga2::load<uint64_t>(f)); m1put(31u,::ga2::load<uint64_t>(f+0x10u));
    ::ga2::store<uint32_t>(p+12u,0u); ::ga2::store<uint32_t>(p+4u,0u);
    m1return(e,0x48u,0x20u);
}

// orig zettai 0x11a110, mugen-1 0x11a268, mugen-2 0x11a190, eigou-1 0x11a268, eigou-2 0x11a268; cluster C00471
// Initializes the movie manager and its 0x68-byte state block.
void Common_InitMovieManager(gptr<void> self)
{
    constexpr uint32_t vtable[]{0x2d3fc0u,0x2f05c0u,0x2d5ac0u,0x2fe6c0u,0x2f1680u};
    constexpr uint32_t target[]{0x103928u,0x103988u,0x1039b0u,0x103988u,0x103988u};
    auto *c=::ga2::g_env.ctx;
    if (!c || c->pc!=kAddr_Common_InitMovieManager)
    {
        field<uint32_t>(self,8u)=0x3fffu; field<uint32_t>(self,0u)=vtable[GA2_DISC];
        const uint32_t p=C00059(0x68u).addr; field<uint32_t>(self,4u)=p;
        for (uint32_t off : {0x30u,0u,4u,0x10u,0x18u,8u}) ::ga2::store<uint32_t>(p+off,0u);
        return;
    }
    constexpr uint32_t e=kAddr_Common_InitMovieManager;
    const uint32_t f=static_cast<uint32_t>(m1r(29u))-0x10u; m1put(29u,m1word(f));
    ::ga2::store<uint64_t>(f,m1r(16u)); ::ga2::store<uint64_t>(f+8u,m1r(31u));
    m1put(16u,m1r(4u)); m1put(3u,0x3fffu); m1put(2u,vtable[GA2_DISC]);
    m1put(4u,0x68u); field<uint32_t>(gptr<void>(static_cast<uint32_t>(m1r(16u))),8u)=static_cast<uint32_t>(m1r(3u));
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(m1r(16u))),0u)=static_cast<uint32_t>(m1r(2u)); // JAL delay slot
    const auto ep=m1dispatch(e,0x24u,target[GA2_DISC],e+0x2cu);
    const uint32_t p=C00059(0x68u).addr; m1finish(ep); m1put(2u,p);
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(m1r(16u))),4u)=static_cast<uint32_t>(m1r(2u));
    m1put(31u,::ga2::load<uint64_t>(f+8u)); m1put(16u,::ga2::load<uint64_t>(f));
    for (uint32_t off : {0x30u,0u,4u,0x10u,0x18u,8u}) ::ga2::store<uint32_t>(p+off,0u);
    m1return(e,0x50u,0x10u);
}

GA2_END_DISC_NS
