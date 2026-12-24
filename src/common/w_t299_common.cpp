// t299: file loading and Scream bank lifecycle.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"
#include "ga2/assert_trap.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t heap299[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
    constexpr uint32_t file299[]{0x2da1c0,0x2f69d0,0x2dbd40,0x304c50,0x2f7ad0};
    constexpr uint32_t bank299[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
    uint64_t sx299(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void save299(const ::ga2::GuestFrame &f,uint32_t off,unsigned n,uint32_t ra)
    {
        for(unsigned i=0;i<n;++i) w114::save(f,off+8u*i,16u+i);
        w114::save(f,ra,w114::kRa);
    }
}

// orig zettai 0x11b238, mugen-1 0x11b450, mugen-2 0x11b2b8, eigou-1 0x11b450, eigou-2 0x11b450; cluster C00515
// Allocate and synchronously load the named file, or return zero for a nonpositive size.
gptr<void> C00515(gptr<const char> path)
{
    ::ga2::GuestFrame f(0x20);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,31);
    const int32_t size=C00153(path);
    if(size<=0) return gptr<void>(0u);
    const uint32_t plus=static_cast<uint32_t>(size)+0x3fu;
    const uint32_t biased=static_cast<int32_t>(plus)<0 ? static_cast<uint32_t>(size)+0x7eu : plus;
    const uint32_t capacity=(static_cast<uint32_t>(static_cast<int32_t>(biased)>>6))<<6;
    const uint32_t file=file299[GA2_DISC];
    const auto data=C00022(gptr<void>(heap299[GA2_DISC]),capacity,0x40,gptr<const char>(file-8),gptr<const char>(file),0x48);
    (void)Common_StartFileLoad_C00157(path,data.addr,sx299(static_cast<uint32_t>(size)),0,0);
    Common_StepFileRequest_C00155(); Common_WaitFileRequests_C00163();
    return data;
}

// orig zettai 0x12d320, mugen-1 0x12db98, mugen-2 0x12d9e0, eigou-1 0x12dcf8, eigou-2 0x12db98; cluster C00786
// Clear the bank vector and insert count copies of the empty entry template.
void C00786(gptr<void> self,uint64_t count)
{
    ::ga2::GuestFrame f(0x150); save299(f,0x140,1,0x148);
    const uint32_t p=f.addr(), obj=self.addr;
    store<uint32_t>(obj+0xc,0); store<uint32_t>(p+0x10,0);
    store<uint32_t>(obj+4,0); store<uint32_t>(obj+8,0);
    store<uint32_t>(p+0x20,0xffffffffu); store<uint32_t>(p+0x14,0);
    store<uint32_t>(p+0x1c,0); store<uint32_t>(p+0x24,0);
    store<uint32_t>(p+0x28,0); store<uint8_t>(p+0x2c,0); store<uint8_t>(p+0xac,0);
    Common_VectorFillInsert11C_C06196(self,0,count,gptr<const void>(p+0x10));
    for(;;)
    {
        const uint32_t state=load<uint32_t>(p+0x10);
        if(state==1 || state==2 || state==4)
        {
            Common_StepFileRequest_C00155(); Common_WaitFileRequests_C00163();
            (void)Sce_ScreamPollCallbacks_C05375(); ::ga2::abi::spin(8u);
            continue;
        }
        const uint32_t value=load<uint32_t>(p+0x14);
        if(value) (void)Sce_ScreamCommand4_C05390(value);
        const uint32_t buffer=load<uint32_t>(p+0x24);
        if(buffer) { (void)C00062(gptr<void>(buffer)); store<uint32_t>(p+0x24,0); }
        break;
    }
}

// orig zettai 0x12d638, mugen-1 0x12deb0, mugen-2 0x12dcf8, eigou-1 0x12e010, eigou-2 0x12deb0; cluster C00789
// Wait for a bank entry, release its sound and buffer, then optionally release the entry.
void C00789(gptr<void> entry,uint64_t flags)
{
    {
        ::ga2::GuestFrame f(0x20);
        w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,31);
        const uint32_t p=entry.addr;
        C00798(entry);
        const uint32_t value=load<uint32_t>(p+4);
        if(value) (void)Sce_ScreamCommand4_C05390(value);
        const uint32_t buffer=load<uint32_t>(p+0x14);
        if(buffer) { (void)C00062(gptr<void>(buffer)); store<uint32_t>(p+0x14,0); }
    }
    if(flags&1u) (void)C00060(entry);
}

// orig zettai 0x12db90, mugen-1 0x12e408, mugen-2 0x12e250, eigou-1 0x12e568, eigou-2 0x12e408; cluster C00802
// Release the global Scream bank with both flags and clear its pointer.
void C00802()
{
    ::ga2::GuestFrame f(0x10); save299(f,0,1,8);
    const uint32_t slot=bank299[GA2_DISC], bank=load<uint32_t>(slot);
    if(bank) Common_ReleaseScreamBank_C00787(gptr<void>(bank),3);
    store<uint32_t>(slot,0);
}

// orig zettai 0x122cd8, mugen-1 0x122ef0, mugen-2 0x122d58, eigou-1 0x122ef0, eigou-2 0x122ef0; cluster C00627
// Poll the two pad ports and update the packet, button and timing histories.
void C00627()
{
    ::ga2::GuestFrame f(0xa0);
    for (uint32_t r=0;r<8;++r) w114::save(f,0x50+8*r,16+r);
    w114::save(f,0x90,30); w114::save(f,0x98,31);
    constexpr uint32_t state[]{0x7e93b8,0x506ef8,0x7eb038,0x515778,0x508378};
    constexpr uint32_t maps[]{0x2b6850,0x2d2d50,0x2b8350,0x2e0dd0,0x2d3dd0};
    const uint32_t g=state[GA2_DISC], m=maps[GA2_DISC];
    auto rd=[](uint32_t p) { return load<uint32_t>(p); };
    auto wr=[](uint32_t p,uint32_t v) { store<uint32_t>(p,v); };
    auto clear=[](uint32_t p) { store<uint32_t>(p,0); store<uint32_t>(p+4,0); store<uint32_t>(p+8,0); };
    auto remainder=[](uint32_t x,uint32_t y,uint32_t pc) -> uint32_t {
        const int32_t a=static_cast<int32_t>(x), b=static_cast<int32_t>(y);
        if(!b) { trap::breakAt(pc,pc-4); return x; }
        if(a==INT32_MIN && b==-1) return 0;
        return static_cast<uint32_t>(a%b);
    };
    for(uint32_t i=0;i<2;++i)
    {
        const uint32_t w=i*4, k=i*12, packet=g-0xe8+i*0x20;
        const uint32_t first=g-0x30+k, second=g+0x18+k, third=g+k;
        wr(m-8+w,rd(m+w));
        wr(m+0x10+w,rd(m+0x18+w));
        const uint32_t ptr=Axl_PollPadSlot_C05007(i,0).addr;
        bool valid=ptr && load<uint8_t>(ptr)==0 && (load<uint8_t>(ptr+1)&0xf0)==0x70;
        if(valid)
        {
            uint64_t words[4];
            for(uint32_t n=0;n<4;++n) words[n]=load<uint64_t>(ptr+8*n);
            for(uint32_t n=0;n<4;++n) store<uint64_t>(packet+8*n,words[n]);
            uint32_t mask=(uint32_t(load<uint8_t>(packet+2))<<8)|load<uint8_t>(packet+3);
            wr(m+w,mask);
            constexpr uint32_t high[]{0x10000,0x80000,0x100000,0x800000};
            constexpr uint32_t low[]{0x40000,0x20000,0x400000,0x200000};
            for(uint32_t n=0;n<4;++n)
            {
                const uint32_t axis=load<uint8_t>(packet+7-n);
                if(axis>=0x40) mask|=high[n];
                if(axis<0xc1) mask|=low[n];
                wr(m+w,mask);
            }
            constexpr uint32_t pairs[]{0x5000,0xa000,0x50000,0xa0000,0x500000,0xa00000};
            constexpr uint32_t left[]{0x1000,0x2000,0x10000,0x20000,0x100000,0x200000};
            constexpr uint32_t right[]{0x4000,0x8000,0x40000,0x80000,0x400000,0x800000};
            for(uint32_t n=0;n<6;n++)
                if(!(mask & (left[n]|right[n]))) { mask|=pairs[n]; wr(m+w,mask); }
            if(!rd(m+0x88+w)) wr(m+w,0xffffffffu);
            const uint32_t current=rd(m+w), intersection=current & rd(m+8+w);
            wr(m+0x18+w,intersection);
            // Each stage advances its count and phase only after its input stays stable.
            auto advance=[&](uint32_t group,uint32_t output,uint32_t input,uint32_t prior,
                             uint32_t thresholds,uint32_t extraOffset,uint32_t limit,uint32_t pc,unsigned stage, uint32_t divisorIndex)
            {
                const uint32_t divisor=rd(m+thresholds+divisorIndex*4);
                const uint32_t rem=remainder(input,divisor,pc);
                const uint32_t count=rd(group)+1;
                wr(group,count);
                const int32_t threshold=static_cast<int32_t>(rd(m+thresholds+rd(group+4)*4));
                wr(output,rem ? 0xffffffffu : prior);
                if(threshold<(stage==4?1:2) || static_cast<int32_t>(count)<threshold) return;
                const uint32_t extra=rd(group+8)+1;
                wr(group+8,extra);
                const int32_t next=static_cast<int32_t>(rd(m+thresholds+rd(group+4)*4+extraOffset));
                if(static_cast<int32_t>(extra)<next) return;
                const uint32_t idx=rd(group+4);
                if(stage==2) { if(!idx) wr(group+4,1); }
                else if(stage==1 ? idx<limit : static_cast<int32_t>(idx)<static_cast<int32_t>(limit)) wr(group+4,idx+1);
                wr(group+8,0);
            };
            if((rd(m+0x10+w)&0xfff000)!=(intersection&0xfff000))
            {
                clear(first); wr(g-0x68+w,0xffffffffu);
            }
            else advance(first,g-0x68+w,current,intersection,0x20,8,3,kAddr_C00627+0x3f4,1,rd(first+4));
            if((rd(m+0x10+w)&0xfff)!=(rd(m+0x18+w)&0xfff))
            {
                clear(second); wr(g-0x38+w,0xffffffffu);
            }
            else advance(second,g-0x38+w,rd(second),rd(m+0x18+w),0x70,8,5,kAddr_C00627+0x4ec,2,rd(second+4));
            const uint32_t middle=g-0x18+k;
            if(rd(m+0x10+w)!=rd(m+0x18+w))
            {
                clear(middle); wr(g-0x58+w,0xffffffffu);
            }
            else advance(middle,g-0x58+w,rd(middle),rd(m+0x18+w),0x20,0x10,5,
                         kAddr_C00627+0x5dc,3,rd(middle+4));
            if(rd(m+0x10+w)!=rd(m+0x18+w))
            {
                wr(g-0x48+w,0xffffffffu); wr(g+8+k,0); wr(g-0x34+k,0); wr(third,0);
            }
            else advance(third,g-0x48+w,rd(third),rd(m+0x18+w),0x40,0x18,5,
                         kAddr_C00627+0x6c8,4,rd(g-0x34+k));
        }
        wr(m+0x80+w,Axl_TestSlotValuePositive(i,0));
        if(!valid)
        {
            for(uint32_t n=0;n<4;++n) store<uint8_t>(packet+n,0xff);
            (void)Libc_memset(gptr<void>(packet+4),0x80,4);
            (void)Libc_memset(gptr<void>(packet+8),0,0x18);
            wr(first+8,0); wr(g+8+k,0);
            wr(m-8+w,0xffffffffu); wr(m+8+w,0xffffffffu); wr(m+0x80+w,0);
            clear(second); clear(first); clear(g-0x18+k); wr(third,0); clear(second);
            wr(g-0x68+w,0xffffffffu); wr(g-0x58+w,0xffffffffu);
            wr(g-0x48+w,0xffffffffu); wr(g-0x38+w,0xffffffffu);
            wr(m+w,0xffffffffu); wr(m+0x10+w,0xffffffffu); wr(m+0x18+w,0xffffffffu);
        }
    }
}
GA2_END_DISC_NS
