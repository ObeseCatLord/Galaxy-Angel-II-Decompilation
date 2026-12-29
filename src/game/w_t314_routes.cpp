// Wave 76: indexed navigation records and their links.
#include "ga2gen.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t314.h"
#include "ga2/types/CIdxRead.h"

#include <cmath>
#include <cstring>
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    using ::ga2::types::CIdxRead;
    uint64_t sx314(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
    void fmt314(uint32_t dst, uint32_t fmt, uint32_t a, uint32_t b=0u)
    {
        (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(fmt),sx314(a),sx314(b),0,0,0,0,
                                  0,0,0,0,0,0,0,0);
    }
    int32_t int314(uint32_t reader,uint32_t key)
    {
        return CIdxRead_GetIntFromKey(gptr<CIdxRead>(reader),gptr<const char>(key),0);
    }
    int32_t open314(uint32_t reader,uint32_t key)
    {
        return CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(key));
    }
    void close314(uint32_t reader) { CIdxRead_CloseSection(gptr<CIdxRead>(reader)); }
    int32_t ints314(uint32_t reader,uint32_t key,uint32_t out,int32_t count)
    {
        return CIdxRead_GetIntsFromKey(gptr<CIdxRead>(reader),gptr<const char>(key),gptr<int32_t>(out),count);
    }
    // The listing constructs each of these adjacent strings from the same address high half.
    constexpr uint32_t base389=kData_Idx389;
    constexpr uint32_t base388=base389-0x88u;
}

// orig zettai 0x1f15a0, mugen-1 0x20a9c8, mugen-2 0x1f3058, eigou-1 0x216ff0, eigou-2 0x20b728; cluster C03889
// Load the four groups of 0x60 byte records, resolve their links, and calculate link lengths.
uint32_t C03889(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x2a0u);
    const uint32_t sp=frame.addr(), reader=sp, vec=self.addr+0x1610u, name=sp+0x1e0u;
    w114::save(frame,0x240u,16u);
    w114::save(frame,0x248u,17u);
    w114::save(frame,0x250u,18u);
    w114::save(frame,0x258u,19u);
    w114::save(frame,0x260u,20u);
    w114::save(frame,0x268u,21u);
    w114::save(frame,0x270u,22u);
    w114::save(frame,0x278u,23u);
    w114::save(frame,0x280u,30); w114::save(frame,0x288u,31);
    store<float>(sp+0x290u,::ga2::g_env.ctx->f[20]);
    store<float>(sp+0x298u,::ga2::g_env.ctx->f[21]);
    store<uint32_t>(sp+0x220u,self.addr);
    CIdxRead_CIdxRead(gptr<void>(reader));
    if (!C00234(gptr<void>(reader),path,0))
    {
        CIdxRead_Delete_C00251(gptr<void>(reader),2);
        return 0;
    }
    int32_t largest=-1;
    for(uint32_t group=0;group<4;++group)
    {
        fmt314(sp+0x20u,base389,group+1);
        if(open314(reader,sp+0x20u))
        {
            const int32_t n=int314(reader,base389+8u);
            if(n>largest) largest=n;
            close314(reader);
        }
    }
    store<uint32_t>(sp+0x224u,static_cast<uint32_t>(largest));
    (void)Libc_memset(gptr<void>(sp+0x40u),0,0x60u);
    const uint32_t end=load<uint32_t>(vec+8u),begin=load<uint32_t>(vec+4u);
    const uint32_t current=(static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>5))*0xaaaaaaabu;
    const uint32_t wanted=static_cast<uint32_t>(largest)+1u;
    if(wanted<current)
    {
        const uint32_t newEnd=begin+wanted*0x60u;
        store<uint32_t>(vec+8u,end-(end-newEnd));
    }
    else
    {
        // C06602 reads the guest argument registers as well as its typed arguments.
        auto *ctx=::ga2::g_env.ctx;
        const uint32_t pc=ctx->pc;
        const uint64_t ra=w114::reg(31);
        ::ga2::abi::setIntReg(ctx,0,sx314(vec));
        ::ga2::abi::setIntReg(ctx,1,sx314(end));
        ::ga2::abi::setIntReg(ctx,2,sx314(wanted-current));
        ::ga2::abi::setIntReg(ctx,3,sx314(sp+0x40u));
        Game_VectorFillInsert96_C06602(gptr<void>(vec),sx314(end),sx314(wanted-current),gptr<const void>(sp+0x40u));
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],ra);
        ::ga2::g_env.ctx->pc=pc;
    }
    for(uint32_t i=0;i<wanted;++i)
        store<uint32_t>(load<uint32_t>(vec+4u)+i*0x60u+0x20u,0xffffffffu);

    for(uint32_t j=0;j<4;++j) store<uint32_t>(sp+0x1b0u+4u*j,0);
    for(uint32_t group=0;group<4;++group)
    {
        fmt314(sp+0x1c0u,base389,group+1);
        if(!open314(reader,sp+0x1c0u)) continue;
        const int32_t lo=int314(reader,base389+0x10u);
        const int32_t hi=int314(reader,base389+8u);
        store<uint32_t>(self.addr+0x1620u+8u*group,static_cast<uint32_t>(lo));
        store<uint32_t>(self.addr+0x1624u+8u*group,static_cast<uint32_t>(hi));
        if(lo<=hi)
        for(int32_t id=lo;;++id)
        {
            fmt314(name,base389+0x18u,static_cast<uint32_t>(id));
            const int32_t x=int314(reader,name);
            fmt314(name,base389+0x20u,static_cast<uint32_t>(id));
            const int32_t y=int314(reader,name);
            fmt314(name,base389+0x28u,static_cast<uint32_t>(id));
            uint32_t kind=static_cast<uint32_t>(int314(reader,name));
            fmt314(name,base389+0x38u,static_cast<uint32_t>(id));
            const uint32_t value=static_cast<uint32_t>(int314(reader,name));
            fmt314(name,base389+0x48u,static_cast<uint32_t>(id));
            int32_t n=ints314(reader,name,sp+0x200u,5);
            const uint32_t rec=load<uint32_t>(vec+4u)+static_cast<uint32_t>(id)*0x60u;
            store<uint32_t>(rec,group);
            store<uint32_t>(rec+0x20u,static_cast<uint32_t>(id));
            if(kind>=5u) kind=0;
            store<uint32_t>(rec+0x24u,kind);
            store<uint32_t>(rec+0x28u,value);
            uint32_t links=0;
            for(int32_t j=0;j<n;++j)
            {
                const int32_t target=static_cast<int32_t>(load<uint32_t>(sp+0x200u+4u*static_cast<uint32_t>(j)));
                if(target>=0 && target<=largest)
                    store<uint32_t>(rec+0x30u+4u*links++,load<uint32_t>(vec+4u)+static_cast<uint32_t>(target)*0x60u);
            }
            store<uint32_t>(rec+0x2cu,links);
            store<float>(rec+0x14u,static_cast<float>(group)*-20.0f);
            store<float>(rec+0x1cu,1.0f);
            store<float>(rec+0x18u,-(static_cast<float>(y)/10.0f-10.0f));
            store<float>(rec+0x10u,static_cast<float>(x)/10.0f-20.0f);
            const uint32_t bucket=static_cast<uint32_t>(static_cast<int32_t>(value)%10);
            if(kind==3u && bucket<4u)
            {
                const uint32_t n=load<uint32_t>(sp+0x1b0u+4u*bucket);
                store<uint32_t>(sp+0x1b0u+4u*bucket,n+1u);
                store<uint32_t>(sp+0xb0u+0x40u*bucket+4u*n,static_cast<uint32_t>(id));
            }
            else if(kind==4u)
                (void)Game_SetEntryValueByKey(gptr<void>(self.addr),value,static_cast<uint32_t>(id));
            if(id==hi) break;
        }
        close314(reader);
    }
    const auto record=[&](uint32_t bucket,uint32_t index) {
        const uint32_t id=load<uint32_t>(sp+0xb0u+0x40u*bucket+4u*index);
        return load<uint32_t>(vec+4u)+id*0x60u;
    };
    for(uint32_t bucket=0;bucket<4;++bucket)
    {
        const uint32_t count=load<uint32_t>(sp+0x1b0u+4u*bucket);
        for(uint32_t i=0;i<count;++i)
        {
            const uint32_t a=record(bucket,i);
            // Only matching route numbers on successive floors are connected.
            for(uint32_t j=0;j<count;++j)
            {
                const uint32_t b=record(bucket,j);
                if(load<uint32_t>(b)-load<uint32_t>(a)!=1u) continue;
                for(const uint32_t from : {a,b})
                {
                    const uint32_t n=load<uint32_t>(from+0x2cu);
                    if(static_cast<int32_t>(n)<5)
                    {
                        store<uint32_t>(from+0x2cu,n+1u);
                        store<uint32_t>(from+0x30u+4u*n,from==a?b:a);
                    }
                }
            }
        }
    }
    // Explicit links on ordinary records need distances too.
    for(uint32_t i=0;i<wanted;++i)
    {
        const uint32_t a=load<uint32_t>(vec+4u)+i*0x60u;
        const int32_t n=load<int32_t>(a+0x2cu);
        for(int32_t j=0;j<n;++j)
        {
            const uint32_t b=load<uint32_t>(a+0x30u+4u*j);
            // The last link leaves its distance in VU0 Q, even after the reader closes.
            namespace vu=::ga2::vu0;
            const auto vf4=vu::lqc2(a+0x10u);
            auto vf5=vu::lqc2(b+0x10u);
            vf5=vu::sub<vu::XYZ>(vf5,vf4,vf5);
            vf5=vu::mul<vu::XYZ>(vf5,vf5,vf5);
            vf5=vu::add<vu::X>(vf5,vf5,vu::bc<1>(vf5));
            vf5=vu::add<vu::X>(vf5,vf5,vu::bc<2>(vf5));
            vu::set(4,vf4);
            vu::set(5,vf5);
            vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
            store<float>(a+0x44u+4u*j,vu::q());
        }
    }
    CIdxRead_Delete_C00251(gptr<void>(reader),2);
    return 1;
}

// orig zettai 0x1f0f60, mugen-1 0x20a388, mugen-2 0x1f2a18, eigou-1 0x2169b0, eigou-2 0x20b0e8; cluster C03888
// Read the four banks of sixteen entries and their two kinds of optional values.
uint32_t C03888(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t sp=frame.addr(),reader=sp;
    w114::save(frame,0xa0u,16u);
    w114::save(frame,0xa8u,17u);
    w114::save(frame,0xb0u,18u);
    w114::save(frame,0xb8u,19u);
    w114::save(frame,0xc0u,20u);
    w114::save(frame,0xc8u,21u);
    w114::save(frame,0xd0u,22u);
    w114::save(frame,0xd8u,23u);
    w114::save(frame,0xe0u,30); w114::save(frame,0xe8u,31);
    store<float>(sp+0xf0u,::ga2::g_env.ctx->f[20]);
    store<uint32_t>(sp+0x70u,self.addr);
    store<uint32_t>(sp+0x74u,0); store<uint32_t>(sp+0x78u,0);
    CIdxRead_CIdxRead(gptr<void>(reader));
    if(!C00234(gptr<void>(reader),path,0))
    {
        CIdxRead_Delete_C00251(gptr<void>(reader),2);
        return 0;
    }
    if(open314(reader,base388))
    {
        store<uint32_t>(sp+0x74u,static_cast<uint32_t>(int314(reader,base388+8u)));
        store<uint32_t>(sp+0x78u,static_cast<uint32_t>(int314(reader,base388+0x10u)));
        close314(reader);
    }
    for(uint32_t bank=0;bank<4;++bank)
    {
        uint32_t last=0;
        for(uint32_t slot=0;slot<16;++slot)
        {
            const uint32_t rec=self.addr+bank*0x580u+slot*0x58u, name=sp+0x20u;
            fmt314(name,base388+0x18u,bank+1u,slot+1u);
            if(open314(reader,name))
            {
                last=slot+1u;
                const int32_t n=ints314(reader,base388+0x28u,sp+0x40u,2);
                for(uint32_t j=0;j<2;++j)
                {
                    uint32_t value=0xffffffffu;
                    if(n==2)
                    {
                        const int32_t raw=static_cast<int32_t>(load<uint32_t>(sp+0x40u+4u*j));
                        value=(static_cast<uint32_t>(raw/100)<<16)|static_cast<uint32_t>(raw%100);
                    }
                    store<uint32_t>(rec+0x1cu+4u*j,value);
                }
                store<uint32_t>(rec+0x14u,100u*bank+slot+101u);
                store<uint32_t>(rec+0x18u,static_cast<uint32_t>(int314(reader,base388+0x38u)));
                for(uint32_t k=0;k<2;++k)
                {
                    const uint32_t sub=sp+0x50u;
                    fmt314(sub,base388+0x40u,k);
                    if(!CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(sub),gptr<const char>(0))) break;
                    const uint32_t x=static_cast<uint32_t>(int314(reader,sub))+load<uint32_t>(sp+0x74u);
                    fmt314(sub,base388+0x48u,k);
                    const uint32_t y=static_cast<uint32_t>(int314(reader,sub))+load<uint32_t>(sp+0x78u);
                    fmt314(sub,base388+0x50u,k);
                    const uint32_t z=static_cast<uint32_t>(int314(reader,sub));
                    fmt314(sub,base388+0x58u,k);
                    const int32_t w=int314(reader,sub);
                    const uint32_t count=load<uint32_t>(rec+0x28u);
                    if(static_cast<int32_t>(count)<2)
                    {
                        const uint32_t dst=rec+0x2cu+16u*count;
                        store<float>(dst,static_cast<float>(static_cast<int32_t>(x)));
                        store<float>(dst+4u,static_cast<float>(static_cast<int32_t>(y)));
                        store<float>(dst+8u,static_cast<float>(static_cast<int32_t>(z)));
                        store<float>(dst+12u,static_cast<float>(w));
                        store<uint32_t>(rec+0x28u,count+1u);
                    }
                }
                for(uint32_t k=0;k<1;++k)
                {
                    const uint32_t sub=sp+0x60u;
                    fmt314(sub,base388+0x60u,k);
                    if(!CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(sub),gptr<const char>(0))) break;
                    uint32_t values[5]{};
                    for(uint32_t j=0;j<5;++j)
                    {
                        fmt314(sub,base388+0x60u+8u*j,k);
                        values[j]=static_cast<uint32_t>(int314(reader,sub));
                    }
                    const uint32_t count=load<uint32_t>(rec+0x4cu);
                    if(static_cast<int32_t>(count)<=0)
                    {
                        float rad; const uint32_t bits=0x3c8efa34u;
                        std::memcpy(&rad,&bits,4);
                        const float a=static_cast<float>(static_cast<int32_t>(values[0]+load<uint32_t>(sp+0x74u)));
                        const float b=static_cast<float>(static_cast<int32_t>(values[1]+load<uint32_t>(sp+0x78u)));
                        const uint32_t dst=rec+0x50u+20u*count;
                        store<float>(dst,a);
                        store<float>(dst+4u,b);
                        store<uint32_t>(rec+0x4cu,count+1u);
                        store<float>(dst+8u,static_cast<float>(static_cast<int32_t>(values[2])));
                        store<float>(dst+12u,static_cast<float>(static_cast<int32_t>(values[3]))*rad);
                        store<float>(dst+16u,static_cast<float>(static_cast<int32_t>(values[4]))*rad);
                    }
                }
                close314(reader);
            }
            store<uint32_t>(rec+0x24u,0xffffffffu);
        }
        store<uint32_t>(self.addr+4u*bank,last);
    }
    CIdxRead_Delete_C00251(gptr<void>(reader),2);
    return 1;
}
GA2_END_DISC_NS
