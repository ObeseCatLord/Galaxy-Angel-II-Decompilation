// Literal short leaf and copy routines recovered from the supplied per-disc listings.
#include "ga2gen.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t c5sx(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    uint32_t c5lo(const R5900Context *c, unsigned r) { return static_cast<uint32_t>(_mm_cvtsi128_si64(c->r[r])); }
    void c5put(R5900Context *c, unsigned r, uint64_t x) { ::ga2::abi::setScalarReg(c->r[r], x); }
    void c5ret(uint32_t entry, uint32_t jr, uint32_t v0, const unsigned *regs=nullptr, const uint64_t *vals=nullptr, unsigned n=0)
    {
        R5900Context *c=::ga2::g_env.ctx;
        if (!c || c->pc!=entry) return;
        c5put(c,2,c5sx(v0));
        for(unsigned i=0;i<n;i++) c5put(c,regs[i],vals[i]);
        c->branch_pc=entry+jr; c->pc=c5lo(c,31); c->in_delay_slot=false;
    }
    void c5back(uint32_t entry,uint32_t branch,uint32_t resume,bool direct,bool publishBranch=true)
    {
        R5900Context*c=::ga2::g_env.ctx;
        if(direct&&c){if(publishBranch)c->branch_pc=entry+branch;c->pc=entry+resume;c->in_delay_slot=false;::ga2::abi::spin(32u);}
    }
    uint32_t load32(uint32_t p) { return ::ga2::load<uint32_t>(p); }
    void store32(uint32_t p,uint32_t v) { ::ga2::store<uint32_t>(p,v); }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kClearGlobal=0x002cf958u, kClearNodes=0x002cf940u;
    constexpr uint32_t kIndexBase=0x00830b80u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kClearGlobal=0x002ebf58u, kClearNodes=0x002ebf40u;
    constexpr uint32_t kIndexBase=0x0054e6c0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kClearGlobal=0x002d1458u, kClearNodes=0x002d1440u;
    constexpr uint32_t kIndexBase=0x00832800u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClearGlobal=0x002fa058u, kClearNodes=0x002fa040u;
    constexpr uint32_t kIndexBase=0x0055cf40u;
#else
    constexpr uint32_t kClearGlobal=0x002ed018u, kClearNodes=0x002ed000u;
    constexpr uint32_t kIndexBase=0x0054fb40u;
#endif
}

// orig zettai 0x28e0d0, mugen-1 0x2aa360, mugen-2 0x28fbe0, eigou-1 0x2b8320, eigou-2 0x2ab3e0; cluster C06433
// Returns self plus the literal signed byte offset from the JR delay slot.
int32_t Game_AddressPlus160_C06433(int32_t self)
{
    const uint32_t r=static_cast<uint32_t>(self)+0x160u;c5ret(kAddr_Game_AddressPlus160_C06433,0u,r);return static_cast<int32_t>(r);
}

// orig zettai 0x28ecc8, mugen-1 0x2ab200, mugen-2 0x2907d8, eigou-1 0x2b9228, eigou-2 0x2ac280; cluster C06451
// Copies count words and returns the advanced destination; the final JR delay slot publishes that pointer.
::ga2::gptr<uint32_t> Game_CopyWordsCount_C06451(::ga2::gptr<uint32_t> dst, int32_t count, ::ga2::gptr<const uint32_t> src)
{
    uint32_t d=dst.addr, n=static_cast<uint32_t>(count), v=0;
    const bool direct=::ga2::g_env.ctx && ::ga2::g_env.ctx->pc==kAddr_Game_CopyWordsCount_C06451;
    if(direct) v=c5lo(::ga2::g_env.ctx,2);
    while(n){ v=c5sx(load32(src.addr)); store32(d,static_cast<uint32_t>(v)); --n; d+=4u;
        if(n){auto*c=::ga2::g_env.ctx;if(direct){c5put(c,4,c5sx(d));c5put(c,5,c5sx(n));c5put(c,2,c5sx(v));}c5back(kAddr_Game_CopyWordsCount_C06451,0x1cu,8u,direct);if(direct){c=::ga2::g_env.ctx;d=c5lo(c,4);n=c5lo(c,5);v=c5lo(c,2);}}
    }
    if(direct){ auto*c=::ga2::g_env.ctx; c5put(c,4,c5sx(d)); c5put(c,5,c5sx(n)); c5put(c,2,c5sx(d)); c->branch_pc=kAddr_Game_CopyWordsCount_C06451+0x24u; c->pc=c5lo(c,31); c->in_delay_slot=false; }
    return ::ga2::gptr<uint32_t>(d);
}

// orig zettai 0x28ec90, mugen-1 0x2ab1c8, mugen-2 0x2907a0, eigou-1 0x2b91f0, eigou-2 0x2ac248; cluster C06450
// Fills [dst,end) with the repeated source word.
void Game_FillWordsUntil_C06450(::ga2::gptr<uint32_t> dst, ::ga2::gptr<uint32_t> end, ::ga2::gptr<const uint32_t> src)
{
    uint32_t d=dst.addr; const uint32_t e=end.addr; const bool direct=::ga2::g_env.ctx && ::ga2::g_env.ctx->pc==kAddr_Game_FillWordsUntil_C06450;
    uint64_t v=direct?static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[2])):0u;
    while(d!=e){ v=c5sx(load32(src.addr)); store32(d,static_cast<uint32_t>(v)); d+=4u;
        if(d!=e){auto*c=::ga2::g_env.ctx;if(direct){c5put(c,4,c5sx(d));c5put(c,2,c5sx(v));}c5back(kAddr_Game_FillWordsUntil_C06450,0x24u,0x10u,direct);if(direct){c=::ga2::g_env.ctx;d=c5lo(c,4);v=c5lo(c,2);}}
    }
    if(direct){ auto*c=::ga2::g_env.ctx; c5put(c,4,c5sx(d)); c5put(c,2,v); c->pc=c5lo(c,31); c->in_delay_slot=false; }
}

// orig zettai 0x293fb8, mugen-1 0x2b0468, mugen-2 0x295ac8, eigou-1 0x2be4b0, eigou-2 0x2b14e8; cluster C06565
// Fills [dst,end) with the repeated source word.
void Game_FillWordsUntil_C06565(::ga2::gptr<uint32_t> dst, ::ga2::gptr<uint32_t> end, ::ga2::gptr<const uint32_t> src)
{
    uint32_t d=dst.addr; const uint32_t e=end.addr; const bool direct=::ga2::g_env.ctx && ::ga2::g_env.ctx->pc==kAddr_Game_FillWordsUntil_C06565;
    uint64_t v=direct?static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[2])):0u;
    while(d!=e){ v=c5sx(load32(src.addr)); store32(d,static_cast<uint32_t>(v)); d+=4u;
        if(d!=e){auto*c=::ga2::g_env.ctx;if(direct){c5put(c,4,c5sx(d));c5put(c,2,c5sx(v));}c5back(kAddr_Game_FillWordsUntil_C06565,0x24u,0x10u,direct);if(direct){c=::ga2::g_env.ctx;d=c5lo(c,4);v=c5lo(c,2);}}
    }
    if(direct){ auto*c=::ga2::g_env.ctx; c5put(c,4,c5sx(d)); c5put(c,2,v); c->pc=c5lo(c,31); c->in_delay_slot=false; }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x28e400, mugen-2 0x28ff10; cluster C07277
// Stores the argument word at self+0x7dc.
void Game_StoreWord7DC_C07277(::ga2::gptr<void> self, uint32_t value)
{
    store32(self.addr+0x7dcu,value);
    if(auto*c=::ga2::g_env.ctx;c&&c->pc==kAddr_Game_StoreWord7DC_C07277){c->branch_pc=kAddr_Game_StoreWord7DC_C07277;c->pc=c5lo(c,31);c->in_delay_slot=false;}
}

#endif

// orig zettai 0x2427e8, mugen-1 0x25c3e8, mugen-2 0x244298, eigou-1 0x2690e8, eigou-2 0x25d458; cluster C04997
// Clears the disc's global word and two consecutive three-word nodes.
void Game_ClearRecordPair_C04997()
{
    store32(kClearGlobal,0u);
    store32(kClearNodes,0u);store32(kClearNodes+4u,0u);store32(kClearNodes+8u,0u);
    const bool direct=::ga2::g_env.ctx&&::ga2::g_env.ctx->pc==kAddr_Game_ClearRecordPair_C04997;
    R5900Context*c=::ga2::g_env.ctx;
    if(direct){c5put(c,2,0u);c5put(c,3,c5sx(kClearNodes+12u));c5back(kAddr_Game_ClearRecordPair_C04997,0x2cu,0x18u,direct);c=::ga2::g_env.ctx;}
    store32(kClearNodes+12u,0u);store32(kClearNodes+16u,0u);store32(kClearNodes+20u,0u);
    if(direct){const uint32_t last=c5lo(c,3);c5put(c,2,c5sx(0xffffffffu));c5put(c,3,c5sx(last+12u));c->pc=c5lo(c,31);c->in_delay_slot=false;}
}

// orig zettai 0x296320, mugen-1 0x2b27d8, mugen-2 0x297e30, eigou-1 0x2c0820, eigou-2 0x2b3858; cluster C06625
// Copies count doublewords, skipping source reads and writes when the destination is null.
void Game_CopyDoublewordsCount_C06625(::ga2::gptr<void> dst, int32_t count, ::ga2::gptr<const void> src)
{
    uint32_t n=static_cast<uint32_t>(count), d=dst.addr; uint64_t v=0;const bool hadCount=n!=0;
    bool copied=false; const bool direct=::ga2::g_env.ctx && ::ga2::g_env.ctx->pc==kAddr_Game_CopyDoublewordsCount_C06625;
    while(n){ --n; if(d){ v=::ga2::load<uint64_t>(src.addr); ::ga2::store<uint64_t>(d,v); copied=true; } d=static_cast<uint32_t>(d+8u);
        if(n){if(direct){auto*c=::ga2::g_env.ctx;c5put(c,2,c5sx(d));c5put(c,5,c5sx(n));if(copied)c5put(c,3,v);}c5back(kAddr_Game_CopyDoublewordsCount_C06625,0x2cu,8u,direct);if(direct){auto*c=::ga2::g_env.ctx;d=c5lo(c,2);n=c5lo(c,5);if(copied)v=static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[3]));}}
    }
    if(direct){ auto*c=::ga2::g_env.ctx; c5put(c,2,c5sx(d)); c5put(c,5,c5sx(n)); if(copied)c5put(c,3,v); c->branch_pc=hadCount?kAddr_Game_CopyDoublewordsCount_C06625+0x2cu:kAddr_Game_CopyDoublewordsCount_C06625; c->pc=c5lo(c,31); c->in_delay_slot=false; }
}

// orig zettai 0x262220, mugen-1 0x27de28, mugen-2 0x263cd0, eigou-1 0x28aba8, eigou-2 0x27ee98; cluster C05561
// Counts nonempty list entries whose two following words are nonzero.
int32_t Game_CountQualifiedList_C05561(::ga2::gptr<const void> list)
{
    constexpr uint32_t entry = kAddr_Game_CountQualifiedList_C05561;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    uint32_t p = list.addr, size = load32(p), count = 0;
    while (size)
    {
        if (load32(p + 4u) && load32(p + 8u))
            ++count;
        p += size + 4u;
        size = load32(p);
        if (direct)
        {
            c5put(ctx, 2, c5sx(p - 4u));
            c5put(ctx, 3, c5sx(size));
            c5put(ctx, 4, c5sx(p));
            c5put(ctx, 5, c5sx(size));
            c5put(ctx, 6, c5sx(count));
            if (size)
            {
                c5back(entry, 0x30u, 0x10u, true);
                ctx = ::ga2::g_env.ctx;
                p = c5lo(ctx, 4);
                size = c5lo(ctx, 5);
                count = c5lo(ctx, 6);
            }
        }
    }
    if (direct)
    {
        c5put(ctx, 5, 0u);
        c5put(ctx, 6, c5sx(count));
        ctx->branch_pc = entry + 0x38u;
        c5put(ctx, 2, c5sx(count));
        ctx->pc = c5lo(ctx, 31);
        ctx->in_delay_slot = false;
    }
    return static_cast<int32_t>(count);
}

// orig zettai 0x2622f0, mugen-1 0x27def8, mugen-2 0x263da0, eigou-1 0x28ac78, eigou-2 0x27ef68; cluster C05563
// Finds the first nonempty variable-sized list element containing key in [start,start+length).
::ga2::gptr<void> Game_FindListRange_C05563(::ga2::gptr<void> list, uint32_t key)
{
    constexpr uint32_t entry = kAddr_Game_FindListRange_C05563;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    uint32_t p = list.addr, size = load32(p);
    if (direct)
    {
        c5put(ctx, 7, c5sx(size));
        ctx->branch_pc = entry + 4u;
    }
    while (size)
    {
        if (load32(p + 4u))
        {
            const uint32_t start = load32(p + 8u);
            const uint32_t delta = key - start;
            // SUBU occupies the delay slot even for a zero start address.
            if (direct)
                c5put(ctx, 6, c5sx(delta));
            if (start && delta < load32(p + 12u))
            {
                if (direct)
                {
                    c5put(ctx, 3, 1u);
                    c5put(ctx, 2, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4])));
                    ctx->branch_pc = entry + 0x30u;
                    ctx->pc = c5lo(ctx, 31);
                    ctx->in_delay_slot = false;
                }
                return ::ga2::gptr<void>(p);
            }
        }
        p += size + 4u;
        size = load32(p);
        if (direct)
        {
            c5put(ctx, 2, c5sx(p - 4u));
            c5put(ctx, 3, c5sx(size));
            c5put(ctx, 4, c5sx(p));
            c5put(ctx, 7, c5sx(size));
            ctx->branch_pc = entry + 0x44u;
            if (size)
            {
                c5back(entry, 0x44u, 0x10u, true);
                ctx = ::ga2::g_env.ctx;
                p = c5lo(ctx, 4);
                key = c5lo(ctx, 5);
                size = c5lo(ctx, 7);
            }
        }
    }
    if (direct)
    {
        c5put(ctx, 2, 0u);
        ctx->pc = c5lo(ctx, 31);
        ctx->in_delay_slot = false;
    }
    return ::ga2::gptr<void>(0u);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x2805a0, mugen-2 0x282060, eigou-1 0x2a8e80, eigou-2 0x29d180; cluster C06128
// Returns self plus 0x2c from the JR delay slot.
int32_t Game_AddressPlus2C_C06128(int32_t self)
{
    const uint32_t r=static_cast<uint32_t>(self)+0x2cu; c5ret(kAddr_Game_AddressPlus2C_C06128,0u,r); return static_cast<int32_t>(r);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x285708, mugen-2 0x2871c8; cluster C07271
// Copies 16-byte units while destination differs from end.
void Game_Copy16Until_C07271(::ga2::gptr<void> dst, ::ga2::gptr<void> end, ::ga2::gptr<const void> src)
{
    uint32_t d=dst.addr; const bool direct=::ga2::g_env.ctx && ::ga2::g_env.ctx->pc==kAddr_Game_Copy16Until_C07271;
    uint64_t lo=0,hi=0; bool copied=false;
    while(d!=end.addr){ lo=::ga2::load<uint64_t>(src.addr); hi=::ga2::load<uint64_t>(src.addr+8u); ::ga2::store<uint64_t>(d,lo); ::ga2::store<uint64_t>(d+8u,hi); d+=16u; copied=true; if(d!=end.addr){if(direct){auto*c=::ga2::g_env.ctx;c5put(c,4,c5sx(d));c5put(c,2,lo);c5put(c,3,hi);}c5back(kAddr_Game_Copy16Until_C07271,0x34u,8u,direct,false);if(direct){auto*c=::ga2::g_env.ctx;d=c5lo(c,4);lo=static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[2]));hi=static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[3]));}} }
    if(direct){auto*c=::ga2::g_env.ctx; c5put(c,4,c5sx(d)); if(copied){c5put(c,2,lo);c5put(c,3,hi);} c->pc=c5lo(c,31); c->in_delay_slot=false;}
}

#endif

// orig zettai 0x272300, mugen-1 0x28df00, mugen-2 0x273dc0, eigou-1 0x29ac80, eigou-2 0x28ef80; cluster C05851
// Loads the word at the disc-specific table plus signed index*4.
int32_t Game_LoadIndexedWord_C05851(int32_t index)
{
    const uint32_t off=static_cast<uint32_t>(index)<<2; const uint32_t address=off+kIndexBase; const uint32_t r=load32(address);
    if(auto*c=::ga2::g_env.ctx;c&&c->pc==kAddr_Game_LoadIndexedWord_C05851){c5put(c,4,c5sx(address)); c5ret(kAddr_Game_LoadIndexedWord_C05851,0x10u,r);}
    return static_cast<int32_t>(r);
}

// orig zettai 0x27fef8, mugen-1 0x29ba58, mugen-2 0x2819b8, eigou-1 0x2a87d8, eigou-2 0x29cad8; cluster C06117
// Stores the greatest tree node whose unsigned key is <= the requested key, or the sentinel.
::ga2::gptr<void> Game_StoreUnsignedPredecessor_C06117(::ga2::gptr<void> out, ::ga2::gptr<void> tree, ::ga2::gptr<const uint32_t> keyPtr)
{
    const uint32_t sentinel=load32(tree.addr+4u); uint32_t node=load32(sentinel+4u), key=0, candidate=sentinel, v0=0, v1=node;const bool hasRoot=node!=0u;const bool direct=::ga2::g_env.ctx&&::ga2::g_env.ctx->pc==kAddr_Game_StoreUnsignedPredecessor_C06117;
    if(node){ key=load32(keyPtr.addr); do { const uint32_t nk=load32(node+0x10u); if(key<nk){v0=1u;candidate=node;v1=load32(node+8u);} else {v0=0u;v1=load32(node+0x0cu);} node=v1;if(node){if(direct){auto*c=::ga2::g_env.ctx;c5put(c,2,c5sx(load32(node+0x10u)));c5put(c,3,c5sx(node));c5put(c,5,c5sx(candidate));c5put(c,6,c5sx(key));}c5back(kAddr_Game_StoreUnsignedPredecessor_C06117,0x34u,0x18u,direct);if(direct){auto*c=::ga2::g_env.ctx;node=c5lo(c,3);candidate=c5lo(c,5);key=c5lo(c,6);}} } while(node); }
    store32(out.addr,candidate);
    if(auto*c=::ga2::g_env.ctx;c&&direct){c5put(c,5,c5sx(candidate));if(hasRoot)c5put(c,6,c5sx(key));c5put(c,3,c5sx(v1));c5put(c,2,c5sx(out.addr));c->branch_pc=kAddr_Game_StoreUnsignedPredecessor_C06117+0x40u;c->pc=c5lo(c,31);c->in_delay_slot=false;}
    return out;
}

// orig zettai 0x28ffc8, mugen-1 0x2ac4f8, mugen-2 0x291ad8, eigou-1 0x2ba540, eigou-2 0x2ad578; cluster C06488
// Stores the least tree node whose signed key is >= the requested key, or the sentinel.
::ga2::gptr<void> Game_StoreSignedLowerBound_C06488(::ga2::gptr<void> out, ::ga2::gptr<void> tree, ::ga2::gptr<const int32_t> keyPtr)
{
    const uint32_t sentinel=load32(tree.addr+4u); uint32_t node=load32(sentinel+4u), key=0, candidate=sentinel, v0=0, v1=node;const bool hasRoot=node!=0u;const bool direct=::ga2::g_env.ctx&&::ga2::g_env.ctx->pc==kAddr_Game_StoreSignedLowerBound_C06488;
    if(node){ key=load32(keyPtr.addr); do { const int32_t nk=static_cast<int32_t>(load32(node+0x10u)); if(nk<static_cast<int32_t>(key)){v0=1u;v1=load32(node+0x0cu);} else {v0=0u;candidate=node;v1=load32(node+8u);} node=v1;if(node){if(direct){auto*c=::ga2::g_env.ctx;c5put(c,2,c5sx(load32(node+0x10u)));c5put(c,3,c5sx(node));c5put(c,5,c5sx(candidate));c5put(c,6,c5sx(key));}c5back(kAddr_Game_StoreSignedLowerBound_C06488,0x34u,0x18u,direct);if(direct){auto*c=::ga2::g_env.ctx;node=c5lo(c,3);candidate=c5lo(c,5);key=c5lo(c,6);}} } while(node); }
    store32(out.addr,candidate);
    if(auto*c=::ga2::g_env.ctx;c&&direct){c5put(c,5,c5sx(candidate));if(hasRoot)c5put(c,6,c5sx(key));c5put(c,3,c5sx(v1));c5put(c,2,c5sx(out.addr));c->branch_pc=kAddr_Game_StoreSignedLowerBound_C06488+0x40u;c->pc=c5lo(c,31);c->in_delay_slot=false;}
    return out;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x2857a0, mugen-2 0x287260; cluster C07273
// Copies count 16-byte units, skipping all memory accesses when destination is null.
void Game_Copy16Count_C07273(::ga2::gptr<void> dst, int32_t count, ::ga2::gptr<const void> src)
{
    uint32_t n=static_cast<uint32_t>(count), d=dst.addr;const bool hadCount=n!=0; uint64_t lo=0,hi=0; bool copied=false;
    const bool direct=::ga2::g_env.ctx&&::ga2::g_env.ctx->pc==kAddr_Game_Copy16Count_C07273;
    while(n){--n;if(d){lo=::ga2::load<uint64_t>(src.addr);hi=::ga2::load<uint64_t>(src.addr+8u);::ga2::store<uint64_t>(d,lo);::ga2::store<uint64_t>(d+8u,hi);copied=true;}d=static_cast<uint32_t>(d+16u);if(n){if(direct){auto*c=::ga2::g_env.ctx;c5put(c,2,c5sx(d));c5put(c,5,c5sx(n));if(copied){c5put(c,3,lo);c5put(c,4,hi);}}c5back(kAddr_Game_Copy16Count_C07273,0x3cu,8u,direct);if(direct){auto*c=::ga2::g_env.ctx;d=c5lo(c,2);n=c5lo(c,5);if(copied){lo=static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[3]));hi=static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[4]));}}}}
    if(direct){auto*c=::ga2::g_env.ctx;c5put(c,2,c5sx(d));c5put(c,5,c5sx(n));if(copied){c5put(c,3,lo);c5put(c,4,hi);}c->branch_pc=hadCount?kAddr_Game_Copy16Count_C07273+0x3cu:kAddr_Game_Copy16Count_C07273;c->pc=c5lo(c,31);c->in_delay_slot=false;}
}

#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x2a15a8, eigou-1 0x2ae328, eigou-2 0x2a2628; cluster C06229
// Copies count 20-byte records, skipping the memory operations for null destination.
void Game_Copy20Count_C06229(::ga2::gptr<void> dst, int32_t count, ::ga2::gptr<const void> src)
{
    uint32_t n=static_cast<uint32_t>(count),d=dst.addr;const bool hadCount=n!=0;uint64_t lo=0,mid=0;uint32_t tail=0;bool copied=false;
    const bool direct=::ga2::g_env.ctx&&::ga2::g_env.ctx->pc==kAddr_Game_Copy20Count_C06229;
    while(n){--n;if(d){lo=::ga2::load<uint64_t>(src.addr);mid=::ga2::load<uint64_t>(src.addr+8u);tail=load32(src.addr+16u);::ga2::store<uint64_t>(d,lo);::ga2::store<uint64_t>(d+8u,mid);store32(d+16u,tail);copied=true;}d=static_cast<uint32_t>(d+20u);if(n){if(direct){auto*c=::ga2::g_env.ctx;c5put(c,2,c5sx(d));c5put(c,5,c5sx(n));if(copied){c5put(c,3,lo);c5put(c,4,mid);c5put(c,7,c5sx(tail));}}c5back(kAddr_Game_Copy20Count_C06229,0x44u,8u,direct);if(direct){auto*c=::ga2::g_env.ctx;d=c5lo(c,2);n=c5lo(c,5);if(copied){lo=static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[3]));mid=static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[4]));tail=c5lo(c,7);}}}}
    if(direct){auto*c=::ga2::g_env.ctx;c5put(c,2,c5sx(d));c5put(c,5,c5sx(n));if(copied){c5put(c,3,lo);c5put(c,4,mid);c5put(c,7,c5sx(tail));}c->branch_pc=hadCount?kAddr_Game_Copy20Count_C06229+0x44u:kAddr_Game_Copy20Count_C06229;c->pc=c5lo(c,31);c->in_delay_slot=false;}
}
#endif

GA2_END_DISC_NS
