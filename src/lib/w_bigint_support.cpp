#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
void Libgcc_Divdf3GuestEffects();
namespace
{
    uint64_t signedWord(uint32_t x)
    { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    uint64_t read(const R5900Context &c,unsigned r)
    { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
    uint32_t word(const R5900Context &c,unsigned r)
    { return static_cast<uint32_t>(read(c,r)); }
    void put(R5900Context &c,unsigned r,uint64_t x)
    { ::ga2::abi::setScalarReg(c.r[r],x); }
    void putWord(R5900Context &c,unsigned r,uint32_t x)
    { put(c,r,signedWord(x)); }
    void writeScalar(__m128i &reg,uint64_t value)
    { reg=_mm_unpacklo_epi64(_mm_cvtsi64_si128(value),_mm_srli_si128(reg,8)); }
    void finishBits(R5900Context &c,uint32_t entry,uint32_t branch,uint32_t result)
    {
        putWord(c,2u,result); c.branch_pc=entry+branch;
        c.pc=word(c,31u); c.in_delay_slot=false;
    }
    struct Normalized { uint64_t bits; uint32_t next; };
    Normalized normalize(uint32_t first,uint32_t top,uint32_t w,unsigned zeros)
    {
        const uint32_t next=first<top?::ga2::load<uint32_t>(top-4u):0u;
        uint32_t high,low;
        if(zeros<11u)
        { high=w>>(11u-zeros); low=(w<<(zeros+21u))|(next>>(11u-zeros)); }
        else if(zeros==11u) { high=w; low=next; }
        else
        {
            const unsigned shift=zeros-11u;
            const uint32_t third=first<top&&first<top-4u?::ga2::load<uint32_t>(top-8u):0u;
            high=(w<<shift)|(next>>(32u-shift));
            low=(next<<shift)|(third>>(32u-shift));
        }
        return {(static_cast<uint64_t>(high|0x3ff00000u)<<32u)|low,next};
    }
    int32_t hi0bitsGuest(uint32_t x)
    {
        constexpr uint32_t entry=kAddr_Libc_hi0bits;
        auto *c=::ga2::g_env.ctx;
        uint64_t value=read(*c,4u); uint32_t count=0;
        constexpr uint32_t masks[]{0xffff0000u,0xff000000u,0xf0000000u,0xc0000000u};
        constexpr unsigned shifts[]{16u,8u,4u,2u};
        for(unsigned i=0;i<4u;++i)
            if(!(value&signedWord(masks[i]))) { count+=shifts[i]; value=signedWord(static_cast<uint32_t>(value)<<shifts[i]); }
        const bool final=static_cast<int64_t>(value)>=0;
        uint32_t result=count;
        if(final)
        {
            const uint64_t bit=value&0x40000000u; ++count; result=bit?count:32u;
            writeScalar(c->r[3],bit);
        }
        writeScalar(c->r[4],value); writeScalar(c->r[5],count);
        finishBits(*c,entry,final?0x6cu:0x58u,result);
        (void)x;
        return static_cast<int32_t>(result);
    }
    int32_t lo0bitsGuest()
    {
        constexpr uint32_t entry=kAddr_Libc_lo0bits;
        auto *c=::ga2::g_env.ctx;
        const uint32_t p=word(*c,4u); uint32_t x=::ga2::load<uint32_t>(p);
        if(x&7u)
        {
            writeScalar(c->r[5],signedWord(x));
            if(x&1u) { writeScalar(c->r[3],1u); finishBits(*c,entry,0x10u,0u); return 0; }
            const uint32_t shift=(x&2u)?1u:2u, shifted=x>>shift;
            ::ga2::store<uint32_t>(p,shifted); writeScalar(c->r[3],shifted);
            finishBits(*c,entry,shift==1u?0x28u:0x38u,shift); return static_cast<int32_t>(shift);
        }
        uint32_t count=0;
        constexpr uint32_t masks[]{0xffffu,0xffu,0xfu,3u};
        constexpr unsigned shifts[]{16u,8u,4u,2u};
        for(unsigned i=0;i<4u;++i) if(!(x&masks[i])) { count+=shifts[i]; x>>=shifts[i]; }
        const bool final=!(x&1u);
        if(final) { ++count; x>>=1u; }
        if(x) ::ga2::store<uint32_t>(p,x);
        const uint32_t result=x?count:32u;
        writeScalar(c->r[3],count); writeScalar(c->r[5],signedWord(x));
        finishBits(*c,entry,final?0xa4u:0x94u,result);
        return static_cast<int32_t>(result);
    }
    uint64_t ulpBitsGuest(uint64_t value)
    {
        auto *c=::ga2::g_env.ctx;
        constexpr uint64_t highMask=0xffffffff00000000ull;
        const uint32_t high=static_cast<uint32_t>(value>>32u);
        const int32_t scaled=static_cast<int32_t>((high&0x7ff00000u)+0xfcc00000u);
        const uint64_t shifted=static_cast<uint64_t>(static_cast<uint32_t>(scaled))<<32u;
        uint64_t bits,a0,a2=shifted; uint32_t branch;
        if(scaled>0) { bits=shifted; a0=signedWord(static_cast<uint32_t>(scaled)); branch=0x38u; }
        else
        {
            const unsigned denormal=static_cast<unsigned>(-scaled)>>20u;
            if(denormal<20u) { bits=static_cast<uint64_t>(0x80000u>>denormal)<<32u; a0=denormal; branch=0x74u; }
            else
            {
                const unsigned lowShift=denormal-20u;
                bits=lowShift<31u?(1ull<<(31u-lowShift)):1u; a0=lowShift; a2=~static_cast<uint64_t>(lowShift);
                branch=lowShift<31u?0x9cu:0x90u;
            }
        }
        writeScalar(c->r[2],bits); writeScalar(c->r[3],highMask); writeScalar(c->r[4],a0);
        writeScalar(c->r[5],bits); writeScalar(c->r[6],a2);
        c->branch_pc=kAddr_Libc_ulp+branch; c->pc=word(*c,31u); c->in_delay_slot=false;
        return bits;
    }
}

// Adapter for the already guest-aware C05643 implementation; keeps its logic single-sourced.
void Libc_MemsetGuestEffects()
{
    auto *c=::ga2::g_env.ctx;
    (void)Libc_memset(::ga2::gptr<void>(word(*c,4u)),static_cast<int32_t>(read(*c,5u)),word(*c,6u));
}

void Libc_Hi0bitsGuestEffects(uint32_t x) { (void)hi0bitsGuest(x); }
void Libc_Lo0bitsGuestEffects() { (void)lo0bitsGuest(); }

void Libc_UlpGuestEffects()
{ (void)ulpBitsGuest(read(*::ga2::g_env.ctx,4u)); }

void Libc_B2dGuestEffects()
{
    constexpr uint32_t entry=kAddr_Libc_b2d;
    auto *c=::ga2::g_env.ctx;
    const uint32_t a=word(*c,4u),out=word(*c,5u),frame=word(*c,29u)-0x30u;
    putWord(*c,29u,frame);
    for(unsigned r=16u;r<=20u;++r) ::ga2::store<uint64_t>(frame+(r-16u)*8u,read(*c,r));
    ::ga2::store<uint64_t>(frame+0x28u,read(*c,31u));
    const uint32_t first=a+0x14u,offset=::ga2::load<uint32_t>(a+0x10u)<<2u,top=first+offset-4u;
    const uint32_t topWord=::ga2::load<uint32_t>(top);
    putWord(*c,2u,offset); putWord(*c,4u,topWord); put(*c,16u,read(*c,5u));
    putWord(*c,18u,top); putWord(*c,19u,topWord); putWord(*c,20u,first); putWord(*c,31u,entry+0x40u);
    c->pc=kAddr_Libc_hi0bits; c->branch_pc=entry+0x38u; c->in_delay_slot=false;
    ::ga2::abi::spin(8u); c=::ga2::g_env.ctx;
    const unsigned zeros=static_cast<unsigned>(hi0bitsGuest(topWord)); c=::ga2::g_env.ctx;
    ::ga2::store<uint32_t>(out,32u-zeros);
    const Normalized n=normalize(first,top,topWord,zeros);
    put(*c,2u,n.bits); put(*c,3u,static_cast<uint32_t>(n.bits)); put(*c,4u,0xffffffff00000000ull);
    putWord(*c,6u,zeros<11u?zeros:zeros-11u);
    if(zeros>=11u) putWord(*c,7u,n.next);
    if(zeros>11u) putWord(*c,5u,0x3ff00000u);
    for(unsigned r=16u;r<=20u;++r) put(*c,r,::ga2::load<uint64_t>(frame+(r-16u)*8u));
    put(*c,31u,::ga2::load<uint64_t>(frame+0x28u)); putWord(*c,29u,frame+0x30u);
    c->pc=word(*c,31u); c->branch_pc=entry+0x190u; c->in_delay_slot=false;
}

void Libc_RatioGuestEffects()
{
    constexpr uint32_t entry=kAddr_Libc_ratio;
    auto *c=::ga2::g_env.ctx;
    const uint32_t frame=word(*c,29u)-0x30u;
    putWord(*c,29u,frame);
    for(unsigned r=16u;r<=18u;++r) ::ga2::store<uint64_t>(frame+0x10u+(r-16u)*8u,read(*c,r));
    ::ga2::store<uint64_t>(frame+0x28u,read(*c,31u));
    put(*c,17u,read(*c,5u)); putWord(*c,5u,frame); put(*c,16u,read(*c,4u)); putWord(*c,31u,entry+0x24u);
    c->pc=kAddr_Libc_b2d; c->branch_pc=entry+0x1cu; c->in_delay_slot=false; ::ga2::abi::spin(8u);
    Libc_B2dGuestEffects();
    c=::ga2::g_env.ctx;
    putWord(*c,5u,frame+4u); put(*c,4u,read(*c,17u)); put(*c,18u,read(*c,2u)); putWord(*c,31u,entry+0x34u);
    c->pc=kAddr_Libc_b2d; c->branch_pc=entry+0x2cu; c->in_delay_slot=false; ::ga2::abi::spin(8u);
    Libc_B2dGuestEffects();
    c=::ga2::g_env.ctx;
    uint64_t numerator=read(*c,18u),denominator=read(*c,2u);
    const uint32_t left=::ga2::load<uint32_t>(word(*c,16u)+0x10u),right=::ga2::load<uint32_t>(word(*c,17u)+0x10u);
    const uint32_t scale=::ga2::load<uint32_t>(frame)-::ga2::load<uint32_t>(frame+4u)+((left-right)<<5u);
    const uint32_t shift=scale<<20u,rightHigh=static_cast<uint32_t>(denominator>>32u),scaledRight=rightHigh-shift;
    put(*c,2u,0xffffffffull); putWord(*c,6u,right); putWord(*c,7u,rightHigh);
    if(static_cast<int32_t>(scale)>0)
    {
        numerator=(numerator&0xffffffffull)|(static_cast<uint64_t>(static_cast<uint32_t>(numerator>>32u)+shift)<<32u);
        putWord(*c,3u,scaledRight); c->branch_pc=entry+0x84u;
    }
    else
    {
        denominator=(denominator&0xffffffffull)|(static_cast<uint64_t>(scaledRight)<<32u);
        put(*c,3u,static_cast<uint64_t>(scaledRight)<<32u); c->branch_pc=entry+0x70u;
    }
    put(*c,18u,numerator); put(*c,8u,denominator); put(*c,4u,numerator); put(*c,5u,denominator); putWord(*c,31u,entry+0xb4u);
    c->pc=kAddr_Libgcc_divdf3; c->in_delay_slot=false; ::ga2::abi::spin(8u); Libgcc_Divdf3GuestEffects();
    c=::ga2::g_env.ctx;
    for(unsigned r=16u;r<=18u;++r) put(*c,r,::ga2::load<uint64_t>(frame+0x10u+(r-16u)*8u));
    put(*c,31u,::ga2::load<uint64_t>(frame+0x28u)); putWord(*c,29u,frame+0x30u);
    c->branch_pc=entry+0xc4u; c->pc=word(*c,31u); c->in_delay_slot=false;
}

// The typed free-list operation changes memory. Its callers also inherit the three scratch registers.
void Libc_BfreeGuestEffects()
{
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t reent = word(ctx, 4u);
    const uint32_t node = word(ctx, 5u);
    if (node != 0u)
    {
        const uint32_t heads = ::ga2::load<uint32_t>(reent + 0x4cu);
        const uint32_t slot = heads + (::ga2::load<uint32_t>(node + 4u) << 2u);
        const uint32_t old = ::ga2::load<uint32_t>(slot);
        Libc_Bfree(::ga2::gptr<void>(reent), ::ga2::gptr<uint32_t>(node));
        putWord(ctx, 2u, slot);
        putWord(ctx, 3u, old);
        putWord(ctx, 4u, heads);
    }
    ctx.pc = word(ctx, 31u);
    ctx.in_delay_slot = false;
}

GA2_END_DISC_NS
