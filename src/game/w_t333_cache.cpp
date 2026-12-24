// t333: parse the cached image record chunks into the destination.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1d13c8, mugen-1 0x1e8ed8, mugen-2 0x1d2e68, eigou-1 0x1f2e90, eigou-2 0x1e9ab8; cluster C03306
// Join the two names in reverse argument order and populate the image record from its chunks.
uint64_t Game_LoadImageRecord_C03306(gptr<void> self, gptr<const char> first, gptr<const char> second)
{
    ::ga2::GuestFrame f(0xe0u);
    w114::save(f,0xb8u,21u); w114::save(f,0x98u,17u); w114::save(f,0xa0u,18u);
    w114::save(f,0x90u,16u); w114::save(f,0xa8u,19u); w114::save(f,0xb0u,20u);
    w114::save(f,0xc0u,22u); w114::save(f,0xc8u,23u); w114::save(f,0xd0u,30u); w114::save(f,0xd8u,31u);
    const uint32_t n1=Libc_strlen(first), n2=Libc_strlen(second), n=n1+n2;
    if(n>=0x80u) return 0u;
    (void)Libc_memcpy(gptr<void>(f.addr()),gptr<const void>(second.addr),n2);
    (void)Libc_memcpy(gptr<void>(f.addr()+n2),gptr<const void>(first.addr),n1);
    store<uint8_t>(f.addr()+n,0u);
    constexpr uint32_t heaps[]={0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
    constexpr uint32_t allocHeaps[]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    const uint32_t p=Game_CopyCacheEntry_C03250(gptr<uint32_t>(load<uint32_t>(heaps[GA2_DISC])),0,
        gptr<const char>(f.addr()),0u,gptr<void>(allocHeaps[GA2_DISC]),0u).addr;
    if(!p) return 0u;
    const uint32_t s=self.addr;

#if GA2_FAMILY_IS(A)
    constexpr uint32_t pairs=0x14u, limits=0x34u, one=0x38u, two=0x50u, rate=0x98u;
#else
    constexpr uint32_t pairs=0x20u, limits=0x40u, one=0x44u, two=0x5cu, rate=0xa4u;
#endif
    (void)Libc_memset(gptr<void>(s+pairs),0,0x20u);
    store<uint32_t>(s+pairs,0x40u);
    store<uint32_t>(s+pairs+0xcu,static_cast<uint32_t>(-0x12c));
    store<uint32_t>(s+pairs+0x14u,static_cast<uint32_t>(-0x170));
    store<uint32_t>(s+pairs+0x18u,0x20u);
    store<uint32_t>(s+pairs+0x1cu,static_cast<uint32_t>(-0x150));
    store<uint32_t>(s+pairs+4u,static_cast<uint32_t>(-0x12c));
    store<uint32_t>(s+pairs+8u,static_cast<uint32_t>(-0x40));
    store<uint32_t>(s+pairs+0x10u,0u);
#if !GA2_FAMILY_IS(A)
    // The second clear follows the header stores.
    (void)Libc_memset(gptr<void>(s+0x5cu),0,0x48u);
#else
    (void)Libc_memset(gptr<void>(s+0x50u),0,0x48u);
#endif
    store<uint32_t>(s+4u,p);
    store<uint32_t>(s+0xcu,load<uint32_t>(p+0x10u));
    store<uint16_t>(s+limits,load<uint16_t>(p+0xcu));
    store<uint32_t>(s+0x10u,load<uint32_t>(p+0x14u));
    store<uint16_t>(s+limits+2u,load<uint16_t>(p+0xeu));
    const uint32_t end=p+load<uint32_t>(p+8u);
    uint32_t cur=p+0x20u, count1=0u,count2=0u;
    constexpr uint32_t names[]={0x2e4ab0u,0x302180u,0x2e6750u,0x3108f8u,0x3035b0u};
    while(cur<end)
    {
        const uint32_t tag=load<uint32_t>(cur), size=load<uint32_t>(cur+4u);
        if(tag==0x4e494f50u)
        {
            const uint32_t count=load<uint32_t>(cur+8u);
            uint32_t q=cur+0xcu;
            for(uint32_t i=0;i<count;++i,q+=0xcu)
            {
                const uint32_t idx=load<uint32_t>(q);
                if(idx<4u)
                {
                    store<uint32_t>(s+pairs+8u*idx,load<uint32_t>(q+4u));
                    store<uint32_t>(s+pairs+8u*idx+4u,load<uint32_t>(q+8u));
                }
            }
        }
        else if(tag==0x47414d49u)
        {
            const uint32_t type=load<uint32_t>(cur+8u);
            if(type<3u)
            {
                for(uint32_t i=0;i<3u;++i)
                    store<uint32_t>(f.addr()+0x80u+4u*i,load<uint32_t>(names[GA2_DISC]+4u*i));
                const uint32_t tex=AxlTexCreateFromAGI(gptr<void>(cur+load<uint32_t>(cur+0x14u)),
                    load<uint32_t>(f.addr()+0x80u+4u*type),0u,0u).addr;
                if(type==0u)
                {
                    if(!load<uint32_t>(s+8u)) store<uint32_t>(s+8u,tex);
                }
                else
                {
                    uint32_t &count=type==1u?count1:count2;
                    const int16_t cap=load<int16_t>(s+limits+(type==1u?0u:2u));
                    if(static_cast<int32_t>(count)<cap)
                    {
                        const uint32_t dest=s+(type==1u?one:two)+12u*count;
                        store<uint32_t>(dest,tex);
                        store<uint32_t>(dest+4u,load<uint32_t>(cur+0xcu));
                        store<uint32_t>(dest+8u,load<uint32_t>(cur+0x10u));
                        ++count;
                    }
                }
            }
        }
#if !GA2_FAMILY_IS(A)
        else if(tag==0x444e4957u)
        {
            store<uint32_t>(s+0x14u,load<uint32_t>(cur+8u));
            store<uint32_t>(s+0x18u,load<uint32_t>(cur+12u));
            store<float>(s+0x1cu,::ga2::fdivS(static_cast<float>(load<int32_t>(cur+16u)),100.0f));
        }
#endif
        cur+=size;
    }
    const float random=static_cast<float>(static_cast<int32_t>(Axl_NextRandomFromGlobalState()));
    store<uint32_t>(s+rate+8u,0u);
    store<uint32_t>(s+rate+4u,0u);
    store<float>(s+rate,-3.0f-random*::ga2::floatFromBits(0x30000000u));
    return 1u;
}
GA2_END_DISC_NS
