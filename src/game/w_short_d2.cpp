// Literal standalone leaves for milestone D2.
#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::field;
using ::ga2::gptr;
R5900Context *live(uint32_t pc) { auto *c=::ga2::g_env.ctx; return c && c->pc==pc ? c : nullptr; }
void put(R5900Context &c,unsigned r,uint32_t v) { ::ga2::abi::setScalarReg(c.r[r],static_cast<int64_t>(static_cast<int32_t>(v))); }
void put64(R5900Context &c,unsigned r,uint64_t v) { ::ga2::abi::setScalarReg(c.r[r],static_cast<int64_t>(v)); }
uint64_t get64(const R5900Context &c,unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
}

// orig zettai 0x00146568, mugen-1 0x001492e0, mugen-2 0x00146dd0, eigou-1 0x0014a378, eigou-2 0x00149e50; cluster C01159
// Shifts the previous pair; the zero and nonzero flags return through distinct JR delay-slot stores.
void Game_C01159(gptr<void> self, uint32_t first, uint32_t second, uint64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t x=0x40, y=0x44, xold=0x48, yold=0x4c, f=0x50;
#else
    constexpr uint32_t x=0x28, y=0x2c, xold=0x30, yold=0x34, f=0x38;
#endif
    uint32_t oldx=field<uint32_t>(self,x), oldy=field<uint32_t>(self,y);
    field<uint32_t>(self,xold)=oldx; field<uint32_t>(self,x)=first;
    field<uint32_t>(self,yold)=oldy; field<uint32_t>(self,y)=second;
    auto *c=live(kAddr_Game_C01159);
    if (!enabled)
    {
        if (c)
        {
            // BEQZ a3 with the incoming second-word store in its delay slot.
            put(*c,2,oldx); put(*c,3,oldy);
            c->branch_pc=kAddr_Game_C01159+0x14u;
            c->pc=kAddr_Game_C01159+0x30u;
            c->in_delay_slot=false;
            ::ga2::abi::spin(8u);
            // A scheduler checkpoint can replace the active context; continue from its live a0/ra.
            c=::ga2::g_env.ctx;
            if (!c) return;
            const uint32_t liveSelf=static_cast<uint32_t>(get64(*c,4));
            field<uint32_t>(gptr<void>(liveSelf),f)=0u; // JR delay slot at entry+0x30.
            c->branch_pc=kAddr_Game_C01159+0x30u;
            c->pc=static_cast<uint32_t>(get64(*c,31));
            c->in_delay_slot=false;
            return;
        }
        field<uint32_t>(self,f)=0u;
        return;
    }
    field<uint32_t>(self,f)=0xbf800000u;
    if (c)
    {
        put(*c,2,oldx); put(*c,3,oldy); put(*c,1,0xbf800000u);
        c->f[0]=-1.0f;
        c->branch_pc=kAddr_Game_C01159+0x24u;
        c->pc=static_cast<uint32_t>(get64(*c,31));
        c->in_delay_slot=false;
    }
}

// orig zettai 0x00159a58, mugen-1 0x001602e0, mugen-2 0x0015b4f8, eigou-1 0x001623b8, eigou-2 0x00160d38; cluster C01570
// Returns one on the first differing byte in the disc's original comparison order.
uint8_t Game_C01570(gptr<const char> lhs, gptr<const char> rhs)
{
    const uint8_t order[11] = {
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        0,1,9,10,2,3,4,5,6,7,8
#else
        0,1,2,3,4,5,6,7,8,0,0
#endif
    };
    constexpr unsigned n=(GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2))?11:9;
    uint32_t a2=0, v0=0, v1=0;
    auto *c=live(kAddr_Game_C01570);
    for(unsigned i=0;i<n;i++) {
        v1=static_cast<uint8_t>(field<const char>(lhs,order[i]));
        v0=static_cast<uint8_t>(field<const char>(rhs,order[i]));
        if(c) { put64(*c,3,v1); put64(*c,2,v0); if(i==0) put(*c,6,0); }
        if(v1!=v0) { a2=0; break; }
        if(i+1==n) a2=1;
    }
    if(c) { put(*c,6,a2); c->branch_pc=kAddr_Game_C01570+(GA2_DISC_IS(EIGOU_1)?0xb0u:GA2_DISC_IS(EIGOU_2)?0xb0u:0x90u); c->in_delay_slot=false; }
    return static_cast<uint8_t>(a2?0:1);
}

// orig zettai 0x001a52b0, mugen-1 0x001b2cb0, mugen-2 0x001a6d50, eigou-1 0x001b8768, eigou-2 0x001b3848; cluster C02638
// Initializes four per-disc global words.
void Game_C02638()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t a=0x2cd428,b=0x2cd420,caddr=0x2cd424,d=0x7eb6b4;
    constexpr uint32_t luiA=0x2d0000,luiD=0x7f0000,jr=0x1a52d0;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t a=0x2e9948,b=0x2e9940,caddr=0x2e9944,d=0x509224;
    constexpr uint32_t luiA=0x2f0000,luiD=0x510000,jr=0x1b2cd0;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t a=0x2cef48,b=0x2cef40,caddr=0x2cef44,d=0x7ed344;
    constexpr uint32_t luiA=0x2d0000,luiD=0x7f0000,jr=0x1a6d70;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t a=0x2f79f8,b=0x2f79f0,caddr=0x2f79f4,d=0x517aac;
    constexpr uint32_t luiA=0x2f0000,luiD=0x510000,jr=0x1b8788;
#else
    constexpr uint32_t a=0x2ea9f8,b=0x2ea9f0,caddr=0x2ea9f4,d=0x50a6a4;
    constexpr uint32_t luiA=0x2f0000,luiD=0x510000,jr=0x1b3868;
#endif
    field<uint32_t>(gptr<void>(a),0)=1; field<uint32_t>(gptr<void>(b),0)=0;
    field<uint32_t>(gptr<void>(caddr),0)=0; field<uint32_t>(gptr<void>(d),0)=0;
    if(auto *c=live(kAddr_Game_C02638)) {
        put(*c,5,luiA); put(*c,6,luiA); put(*c,3,luiA); put(*c,2,1); put(*c,4,luiD);
        c->branch_pc=jr; c->in_delay_slot=false;
    }
}


#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kModelcolGlobals=0x002e8fbcu, kModelcolOwnerOffset=0x634u;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kModelcolGlobals=0x002ea06cu, kModelcolOwnerOffset=0x634u;
#else
constexpr uint32_t kModelcolGlobals=0x002f7070u, kModelcolOwnerOffset=0x6f8u;
#endif

// orig mugen-1 0x001a2d20, eigou-1 0x001a8278, eigou-2 0x001a38a8; cluster C02388
// Selects the ModelCol cache member for the requested slot.
int32_t Game_C02388(int32_t mode)
{
    uint32_t slot, jrOffset;
    if (mode==1) { slot=0x4u; jrOffset=0x4cu; }
    else if (mode==2) { slot=0xa0u; jrOffset=0x60u; }
    else if (mode==3) { slot=0xa4u; jrOffset=0x70u; }
    else { slot=0x9cu; jrOffset=0x34u; }
    const uint32_t root=::ga2::load<uint32_t>(kModelcolGlobals);
    const uint32_t owner=::ga2::load<uint32_t>(root+kModelcolOwnerOffset);
    const uint32_t result=::ga2::load<uint32_t>(owner+slot);
    if (auto *c=live(kAddr_Game_C02388))
    {
        put(*c,3,root); put(*c,4,owner); put(*c,2,result);
        c->branch_pc=kAddr_Game_C02388+jrOffset; c->in_delay_slot=false;
    }
    return static_cast<int32_t>(result);
}

// orig mugen-1 0x001a2e10, eigou-1 0x001a8368, eigou-2 0x001a3998; cluster C02390
// Selects the secondary ModelCol cache member for the requested slot.
int32_t Game_C02390(int32_t mode)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t ownerOffset=0x664u;
#else
    constexpr uint32_t ownerOffset=0x728u;
#endif
    uint32_t slot, jrOffset;
    if (mode==1) { slot=0x180u; jrOffset=0x4cu; }
    else if (mode==2) { slot=0x190u; jrOffset=0x60u; }
    else if (mode==3) { slot=0x198u; jrOffset=0x70u; }
    else { slot=0x188u; jrOffset=0x34u; }
    const uint32_t root=::ga2::load<uint32_t>(kModelcolGlobals);
    const uint32_t owner=::ga2::load<uint32_t>(root+ownerOffset);
    const uint32_t result=::ga2::load<uint32_t>(owner+slot);
    if (auto *c=live(kAddr_Game_C02390))
    {
        put(*c,3,root); put(*c,4,owner); put(*c,2,result);
        c->branch_pc=kAddr_Game_C02390+jrOffset; c->in_delay_slot=false;
    }
    return static_cast<int32_t>(result);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001714f8, mugen-2 0x00172f98; cluster C06847
// Selects the active or next resource-cache value according to the signed half-count.
int32_t Game_C06847(gptr<void> self)
{
    int32_t count=field<int32_t>(self,0x1e4), index=field<int32_t>(self,0x1e8);
    int32_t rounded=static_cast<int32_t>(static_cast<uint32_t>(count)+static_cast<uint32_t>(count<0));
    uint32_t out=0;
    if(index==count) out=field<uint32_t>(self,0x28c);
    else if(index >= (rounded>>1)) out=field<uint32_t>(self,0x288);
    if(auto *c=live(kAddr_Game_C06847)) {
        put(*c,2,static_cast<uint32_t>(out)); put(*c,6,static_cast<uint32_t>(out)); put(*c,5,static_cast<uint32_t>(index));
        put(*c,3,static_cast<uint32_t>(rounded));
        c->branch_pc=kAddr_Game_C06847+0x30u; c->in_delay_slot=false;
    }
    return static_cast<int32_t>(out);
}
#endif
GA2_END_DISC_NS
