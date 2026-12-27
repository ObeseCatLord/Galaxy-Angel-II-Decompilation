// Wave 76: condition records and their fixed strings.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    using ::ga2::types::CIdxRead;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t keys=GA2_DISC_IS(ZETTAI) ? 0x2e62a8u : 0x2e7f48u;
    constexpr uint32_t stride=0xdcu, fsA=0x54u,fsB=0x84u,fsC=0xacu,header=0x30u,vecOffset=0x58u,slots=5u;
    constexpr uint32_t frameSize=0x1f0u,saves=0x1a0u;
#else
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t keys=0x303a38u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t keys=0x312288u;
#else
    constexpr uint32_t keys=0x304ec8u;
#endif
    constexpr uint32_t fsA=0x60u,fsB=0x90u,header=0x34u,vecOffset=0x5cu,slots=6u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t stride=0xecu,fsC=0xbcu;
#else
    constexpr uint32_t stride=0xe8u,fsC=0xb8u;
#endif
    constexpr uint32_t frameSize=0x200u,saves=0x1b0u;
#endif
    uint64_t wide314(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
    int32_t get4105(uint32_t r,uint32_t key,int32_t def=0)
    {
        return CIdxRead_GetIntFromKey(gptr<CIdxRead>(r),gptr<const char>(key),def);
    }
    uint32_t str4105(uint32_t r,uint32_t key,uint32_t def=0)
    {
        return CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(r),gptr<const char>(key),gptr<const char>(def)).addr;
    }
    void copy4105(uint32_t dst,uint32_t src)
    {
        if(!src) { store<uint16_t>(dst+0x20u,0); store<uint8_t>(dst,0); return; }
        const uint32_t n=Libc_strlen(gptr<const char>(src));
        const uint16_t len=static_cast<uint16_t>(n<31u?n:30u);
        store<uint16_t>(dst+0x20u,len);
        (void)Libc_memcpy(gptr<void>(dst),gptr<const void>(src),len);
        store<uint8_t>(dst+len,0);
    }
    void fmt4105(uint32_t dst,uint32_t key,uint32_t i)
    {
        (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(key),wide314(i),0,0,0,0,0,
                                  0,0,0,0,0,0,0,0);
    }
}

// orig zettai 0x200920, mugen-1 0x21a040, mugen-2 0x2023c8, eigou-1 0x226c58, eigou-2 0x21b0b0; cluster C04105
// Read the header, integer slots and condition records into the owner's vector.
uint32_t C04105(gptr<void> self,gptr<const char> path)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x1f0u);
#else
    ::ga2::GuestFrame frame(0x200u);
#endif
    const uint32_t sp=frame.addr(),r=sp,vec=self.addr+vecOffset,record=sp+0x40u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    w114::save(frame,0x1a0u,16u);
    w114::save(frame,0x1a8u,17u);
    w114::save(frame,0x1b0u,18u);
    w114::save(frame,0x1b8u,19u);
    w114::save(frame,0x1c0u,20u);
    w114::save(frame,0x1c8u,21u);
    w114::save(frame,0x1d0u,22u);
    w114::save(frame,0x1d8u,23u);
#else
    w114::save(frame,0x1b0u,16u);
    w114::save(frame,0x1b8u,17u);
    w114::save(frame,0x1c0u,18u);
    w114::save(frame,0x1c8u,19u);
    w114::save(frame,0x1d0u,20u);
    w114::save(frame,0x1d8u,21u);
    w114::save(frame,0x1e0u,22u);
    w114::save(frame,0x1e8u,23u);
#endif
    w114::save(frame,saves+0x40u,30); w114::save(frame,saves+0x48u,31);
    CIdxRead_CIdxRead(gptr<void>(r));
    if(!C00234(gptr<void>(r),path,1))
    {
        CIdxRead_Delete_C00251(gptr<void>(r),2);
        return 0;
    }
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(r),gptr<const char>(keys));
    store<uint32_t>(self.addr,static_cast<uint32_t>(get4105(r,keys+8u)));
    store<uint32_t>(self.addr+header-4u,static_cast<uint32_t>(get4105(r,keys+0x10u,-1)));
    copy4105(self.addr+header,str4105(r,keys+0x18u));
    store<uint32_t>(self.addr+header-0x10u,static_cast<uint32_t>(get4105(r,keys+0x20u)));
    store<uint32_t>(self.addr+header-0x14u,static_cast<uint32_t>(get4105(r,keys+0x28u)));
    store<uint32_t>(self.addr+header-0x0cu,static_cast<uint32_t>(get4105(r,keys+0x38u)));
    const uint32_t maskText=str4105(r,keys+0x48u,keys+0x50u);
    uint32_t mask=0;
    if(maskText)
        for(uint32_t p=maskText;load<uint8_t>(p);++p)
        {
            const uint32_t digit=static_cast<uint32_t>(load<uint8_t>(p))-static_cast<uint32_t>('1');
            if(digit<9u) mask|=1u<<digit;
        }
    store<uint32_t>(self.addr+header-8u,mask);
    CIdxRead_CloseSection(gptr<CIdxRead>(r));
    if(CIdxRead_OpenSection(gptr<CIdxRead>(r),gptr<const char>(keys+0x58u)))
    {
        uint32_t n=0;
        for(;n<slots;++n)
        {
            const int32_t v=CIdxRead_GetIntFromIdx(gptr<CIdxRead>(r),static_cast<int32_t>(n),-1);
            store<uint32_t>(self.addr+8u+4u*n,static_cast<uint32_t>(v));
            if(v<0) break;
        }
        store<uint32_t>(self.addr+4u,n);
        CIdxRead_CloseSection(gptr<CIdxRead>(r));
    }
    uint32_t count=0;
    for(;;)
    {
        fmt4105(sp+0x20u,keys+0x60u,count);
        if(!CIdxRead_OpenSection(gptr<CIdxRead>(r),gptr<const char>(sp+0x20u))) break;
        ++count;
        CIdxRead_CloseSection(gptr<CIdxRead>(r));
    }
    const uint32_t fs[]{fsA,fsB,fsC};
    for(uint32_t off:fs) Common_FixString30_Init(gptr<void>(record+off));
    const uint32_t end=load<uint32_t>(vec+8u),begin=load<uint32_t>(vec+4u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr unsigned shift=2; constexpr uint32_t inv=0x586fb587u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr unsigned shift=2; constexpr uint32_t inv=0xa08ad8f3u;
#else
    constexpr unsigned shift=3; constexpr uint32_t inv=0x4f72c235u;
#endif
    const uint32_t current=static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>shift)*inv;
    if(count<current)
    {
        const uint32_t newEnd=begin+count*stride;
        for(uint32_t p=newEnd;p!=end;p+=stride)
        {
            C06529(gptr<void>(p+fsC),2); C06529(gptr<void>(p+fsB),2); C06529(gptr<void>(p+fsA),2);
        }
        store<uint32_t>(vec+8u,load<uint32_t>(vec+8u)-(end-newEnd));
    }
    else
    {
        auto *ctx=::ga2::g_env.ctx;
        const uint32_t pc=ctx->pc,branch=ctx->branch_pc;
        const bool slot=ctx->in_delay_slot;
        const uint64_t ra=w114::reg(31);
        ::ga2::abi::setIntReg(ctx,0,wide314(vec));
        ::ga2::abi::setIntReg(ctx,1,wide314(end));
        ::ga2::abi::setIntReg(ctx,2,wide314(count-current));
        ::ga2::abi::setIntReg(ctx,3,wide314(record));
        Game_TTItemFillInsert_C06629(gptr<void>(vec),gptr<void>(end),wide314(count-current),gptr<const void>(record));
        ctx=::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[31],ra);
        ctx->pc=pc; ctx->branch_pc=branch; ctx->in_delay_slot=slot;
    }
    for(uint32_t off:fs) C06529(gptr<void>(record+off),2);
    for(uint32_t i=0;i<count;++i)
    {
        fmt4105(sp+0x20u,keys+0x60u,i);
        (void)CIdxRead_OpenSection(gptr<CIdxRead>(r),gptr<const char>(sp+0x20u));
        const uint32_t p=load<uint32_t>(vec+4u)+i*stride;
        (void)CIdxRead_GetIntsFromKey(gptr<CIdxRead>(r),gptr<const char>(keys+8u),gptr<int32_t>(sp+0x130u),2);
        // The vector owns the first word. Section fields start at +4.
        store<uint32_t>(p+4u,load<uint32_t>(sp+0x130u));
        store<uint32_t>(p+8u,load<uint32_t>(sp+0x134u));
        store<uint32_t>(p+0x0cu,static_cast<uint32_t>(get4105(r,keys+0x70u)));
        store<uint32_t>(p+0x10u,0);
        for(uint32_t j=0;j<slots;++j) store<uint16_t>(p+0x14u+j*0x0cu,0xffffu);
        for(uint32_t j=0;j<slots;++j)
        {
            const uint32_t name=sp+frameSize-0xb0u;
            const uint32_t pair=name+0x20u;
            const uint32_t dst=p+0x14u+j*0x0cu;
            fmt4105(name,keys+0x78u,j);
            const int32_t n=CIdxRead_GetIntsFromKey(gptr<CIdxRead>(r),gptr<const char>(name),gptr<int32_t>(pair),2);
            if(n!=2) break;
            store<uint16_t>(dst,load<uint16_t>(pair));
            store<uint16_t>(dst+2u,load<uint16_t>(pair+4u));
            store<uint32_t>(p+0x10u,load<uint32_t>(p+0x10u)+1u);
            for(uint32_t k=0;k<2u;++k) {
                fmt4105(name,keys+0x88u+k*0x10u,j);
                (void)CIdxRead_GetIntsFromKey(gptr<CIdxRead>(r),gptr<const char>(name),gptr<int32_t>(pair+0x10u),2);
                store<uint16_t>(dst+4u+k*4u,load<uint16_t>(pair+0x10u));
                store<uint16_t>(dst+6u+k*4u,load<uint16_t>(pair+0x14u));
            }
        }
        const auto parse=[&](uint32_t key) {
            return Game_ParseConditionChain_C04109(self,gptr<char>(str4105(r,key))).addr;
        };
        store<uint32_t>(p+fsA-4u,parse(keys+0xa8u));
        copy4105(p+fsA,str4105(r,keys+0xb0u));
        store<uint32_t>(p+fsA+0x28u,static_cast<uint32_t>(get4105(r,keys+0xb8u)));
        store<uint32_t>(p+fsB-4u,parse(keys+0xc0u));
        copy4105(p+fsB,str4105(r,keys+0xc8u));
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(p+fsC-4u,parse(keys+0xd0u));
        copy4105(p+fsC,str4105(r,keys+0xd8u));
        store<uint32_t>(p+stride-8u,static_cast<uint32_t>(get4105(r,keys+0xe0u)));
        store<uint32_t>(p+stride-4u,parse(keys+0xe8u));
#else
        copy4105(p+fsC,str4105(r,keys+0xd0u));
        store<uint32_t>(p+stride-8u,static_cast<uint32_t>(get4105(r,keys+0xd8u)));
        store<uint32_t>(p+stride-4u,parse(keys+0xe0u));
#endif
        CIdxRead_CloseSection(gptr<CIdxRead>(r));
    }
    CIdxRead_Delete_C00251(gptr<void>(r),2);
    return 1;
}
GA2_END_DISC_NS
