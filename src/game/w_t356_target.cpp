// Scene target requests and directional tests.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

#if GA2_FAMILY_IS(A)
constexpr uint32_t position356=0x180, direction356=0x190, speed356=0x1a8, anchor356=0x2fc, enabled356=0x364;
constexpr uint32_t timer356=0x1e8, active356=0x338, list356=0x9b0, claimFlag356=0x9c0, clearFlag356=0x9c4;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t position356=0x190, direction356=0x1a0, speed356=0x1b8, anchor356=0x360, enabled356=0x3ec;
constexpr uint32_t timer356=0x228, active356=0x398, list356=0xba0, claimFlag356=0xbb0, clearFlag356=0xbb4;
#else
constexpr uint32_t position356=0x190, direction356=0x1a0, speed356=0x1b8, anchor356=0x340, enabled356=0x3bc;
constexpr uint32_t timer356=0x21c, active356=0x378, list356=0xaa0, claimFlag356=0xab0, clearFlag356=0xab4;
#endif
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t limits356=0x2ccfd0, clear356=0x2cd120, window356=0x2cd128, cone356=0x2cd134, turn356=0x2cd8e8;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t limits356=0x2e9558, clear356=0x2e96a8, window356=0x2e96b0, cone356=0x2e96bc, turn356=0x2e9ee8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t limits356=0x2ceaf0, clear356=0x2cec40, window356=0x2cec48, cone356=0x2cec54, turn356=0x2cf408;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t limits356=0x2f7608, clear356=0x2f7758, window356=0x2f7760, cone356=0x2f776c, turn356=0x2f7fd8;
#else
constexpr uint32_t limits356=0x2ea608, clear356=0x2ea758, window356=0x2ea760, cone356=0x2ea76c, turn356=0x2eaf98;
#endif

void claim356(gptr<void> object, uint64_t value)
{
#if GA2_FAMILY_IS(A)
    Game_ClaimCurrentSceneRecord_C06848(object,value);
#else
    C01941(object,value);
#endif
}

struct Floats356 {
    uint32_t frame, offset, count;
    Floats356(const ::ga2::GuestFrame &f,uint32_t off,uint32_t n)
        : frame(f.addr()), offset(off), count(n) {
        for(uint32_t i=0;i<count;++i)
            store<uint32_t>(frame+offset+8*i,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20+i]));
    }
    ~Floats356() {
        for(uint32_t i=0;i<count;++i)
            ::ga2::g_env.ctx->f[20+i]=std::bit_cast<float>(load<uint32_t>(frame+offset+8*i));
    }
};

float dotDirection356(vu::Vec delta, uint32_t direction, uint32_t unit)
{
    vu::set(4,delta);
    vu::Vec length=t35vu::squaredLength(vu::reg(5),delta);
    vu::Vec normal=vu::reg(6);
    t35vu::normalise(delta,length,normal);
    vu::set(5,length);
    vu::set(6,normal);
    vu::sqc2(unit,normal);
    vu::Vec a=vu::lqc2(unit);
    const vu::Vec b=vu::lqc2(direction);
    a=vu::mul<vu::XYZ>(a,a,b);
    a=vu::add<vu::X>(a,a,vu::bc<1>(a));
    a=vu::add<vu::X>(a,a,vu::bc<2>(a));
    vu::set(4,a); vu::set(5,b);
    float dot=vu::lane<vu::x>(a);
    if(dot < -1.0f) dot=-1.0f;
    else if(1.0f < dot) dot=1.0f;
    return dot;
}
}

// orig zettai 0x1798c0, mugen-1 0x1845b8, mugen-2 0x17b360, eigou-1 0x1884d8, eigou-2 0x1850d8; cluster C02047
int32_t C02047(gptr<void> self, int64_t force)
{
    ::ga2::GuestFrame frame(0xc0);
    w114::save(frame,0x80,16); w114::save(frame,0x88,17);
    w114::save(frame,0x90,18); w114::save(frame,0x98,19);
    w114::save(frame,0xa0,20); w114::save(frame,0xa8,21);
    w114::save(frame,0xb0,31);
    const uint32_t s=self.addr, target=load<uint32_t>(s+anchor356);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t health=0x1d0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t health=0x208;
#else
    constexpr uint32_t health=0x204;
#endif
    if(!target || !load<uint32_t>(target+enabled356) || load<int32_t>(target+health)<=0)
        return 0;
#if GA2_FAMILY_IS(A)
    if(!Game_CheckRange168Transition(self,load<int32_t>(target+0x168))) return 0;
#else
    if(!Game_IsSlotFlagA(self,load<int32_t>(target+0x168))) return 0;
#endif
    const vu::Vec origin=vu::lqc2(s+position356);
    const vu::Vec other=vu::lqc2(target+position356);
    vu::Vec distance=vu::sub<vu::XYZ>(vu::reg(5),origin,other);
    distance=t35vu::squaredLength(distance,distance);
    vu::set(4,origin); vu::set(5,distance);
    const float squared=vu::lane<vu::x>(distance);
    if(!force) {
        const float lower=load<float>(limits356+0xc);
        if(squared < lower*lower) return 0;
        const float upper=load<float>(limits356+8);
        if(upper*upper < squared) return 0;
    }
    store<uint32_t>(s+timer356,0);
    store<uint32_t>(s+active356,1);
    store<uint32_t>(clear356,0);
    claim356(self,0x1b);
    const int32_t count=Game_CollectNearbyEntities_C02046(self,gptr<uint32_t>(frame.addr()),32);
    uint32_t index=0;
    for(;;) {
        const uint32_t begin=load<uint32_t>(s+list356+4);
        const uint32_t end=load<uint32_t>(s+list356+8);
        const int32_t length=std::bit_cast<int32_t>(end-begin)>>2;
        if(index>=static_cast<uint32_t>(length)) break;
        const uint32_t entry=load<uint32_t>(begin+4*index);
        if(entry) {
            const uint32_t limit=load<uint32_t>(limits356);
            float dt=0.0f;
            uint32_t chosen=target;
            if(index>=limit) {
                if(!count) __builtin_trap();
                const uint32_t delta=index-limit;
                const float ticks=(delta&0x80000000u)
                    ? static_cast<float>((delta>>1)|(delta&1u))*2.0f : static_cast<float>(delta);
                dt=load<float>(limits356+0x20)*ticks;
                chosen=load<uint32_t>(frame.addr()+4*(delta%static_cast<uint32_t>(count)));
            }
            Game_RequestOffsetState_C02031(dt,gptr<void>(entry),chosen);
        }
        ++index;
    }
    return 1;
}

// orig zettai 0x17ac68, mugen-1 0x185978, mugen-2 0x17c708, eigou-1 0x189898, eigou-2 0x186498; cluster C02071
void C02071(float time, float dt, gptr<void> target, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0x30,16); w114::save(frame,0x38,17); w114::save(frame,0x40,31);
    Floats356 saved(frame,0x48,2);
    ::ga2::g_env.ctx->f[21]=dt;
    if(!(time<=load<float>(window356)) || !(load<float>(window356+4)<=time)) return;
    const uint32_t s=self.addr, t=target.addr, pos=s+position356, sp=frame.addr();
    const float speed=load<float>(s+speed356);
    ::ga2::g_env.ctx->f[20]=speed;
    Libc_memset(gptr<void>(sp),0,16);
    for(unsigned i=0;i<4;++i) store<uint32_t>(sp+4*i,load<uint32_t>(pos+4*i));
    const float x=load<float>(pos)+load<float>(pos+0x10)*speed*dt;
    const float y=load<float>(pos+4)+load<float>(pos+0x14)*speed*dt;
    const float z=load<float>(pos+8)+load<float>(pos+0x18)*speed*dt;
    store<float>(sp,x); store<float>(sp+4,y); store<float>(sp+8,z);
    Libc_memset(gptr<void>(sp+0x20),0,16);
    const vu::Vec delta=vu::sub<vu::XYZ>(vu::lqc2(sp),vu::lqc2(sp),vu::lqc2(t+position356));
    vu::sqc2(sp+0x20,delta);
    const float dot=dotDirection356(vu::lqc2(sp+0x20),t+direction356,sp+0x10);
    ::ga2::g_env.ctx->f[20]=dot;
    const float threshold=Libc_cosf(load<float>(cone356)*::ga2::floatFromBits(0x3c8efa34u));
    if(threshold<=dot) {
        store<uint32_t>(t+clearFlag356,0);
        store<uint32_t>(t+claimFlag356,1);
        claim356(target,0x1b);
    }
}

// orig zettai 0x1c7c30, mugen-1 0x1cc2d0, mugen-2 0x1c96d0, eigou-1 0x1d3950, eigou-2 0x1cce68; cluster C03045
void C03045(float time, gptr<void> target, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0x30,16); w114::save(frame,0x38,17);
    w114::save(frame,0x40,18); w114::save(frame,0x48,31);
    Floats356 saved(frame,0x50,1);
    if(!(time<=load<float>(turn356)) || !(load<float>(turn356+4)<=time)) return;
    const uint32_t sp=frame.addr(), t=target.addr;
    Libc_memset(gptr<void>(sp),0,16);
    for(unsigned i=0;i<4;++i) store<uint32_t>(sp+4*i,load<uint32_t>(self.addr+position356+4*i));
    Libc_memset(gptr<void>(sp+0x20),0,16);
    const uint32_t anchor=load<uint32_t>(t+0x48);
    const vu::Vec delta=vu::sub<vu::XYZ>(vu::lqc2(sp),vu::lqc2(sp),vu::lqc2(anchor+position356));
    vu::sqc2(sp+0x20,delta);
    const float dot=dotDirection356(vu::lqc2(sp+0x20),anchor+direction356,sp+0x10);
    ::ga2::g_env.ctx->f[20]=dot;
    const float threshold=Libc_cosf(::ga2::floatFromBits(0x3e860a90u));
    if(threshold<=dot) {
        const uint32_t current=load<uint32_t>(t+0x48);
        store<uint32_t>(t+0x4c,self.addr); store<uint32_t>(t+0xa0,1);
        store<uint32_t>(current+active356,1); store<uint32_t>(current+timer356,0);
        claim356(gptr<void>(current),0x1b);
    }
}

// orig zettai 0x170050, mugen-2 0x171af0; cluster C06843
// Advance the two scene progress states against their respective health and time fractions.
#if GA2_FAMILY_IS(A)
namespace {
int category356(uint32_t object)
{
    const uint32_t id=load<uint32_t>(object+0x168);
    if(id==0) return 0;
    if(id-1<5) return 1;
    if(id-10<40) return 10;
    if(id==50) return 50;
    if(id-51<6) return 51;
    if(id-60<10) return 60;
    if(id-70<10) return 70;
    return -1;
}
bool blocked356(uint32_t object)
{
    return load<uint32_t>(object+0x2f4)==6 && load<uint32_t>(object+0x994)!=0;
}
float fraction356(int32_t numerator,int32_t denominator)
{
    return ::ga2::fdivS(static_cast<float>(numerator),static_cast<float>(denominator));
}
}
void C06843(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    const uint32_t s=self.addr;
    const float low=::ga2::floatFromBits(0x3dccccccu);
    const float middle=::ga2::floatFromBits(0x3e999999u);
    const float ratio=fraction356(load<int32_t>(s+0x1d0),load<int32_t>(s+0x1cc));
    if(0.5f<ratio) store<uint32_t>(s+0x268,0);
    const int32_t state=load<int32_t>(s+0x268);
    if(state==0) {
        if(ratio<=low) store<uint32_t>(s+0x268,2);
        else if(ratio<=middle) store<uint32_t>(s+0x268,1);
        else if(ratio<=0.5f &&
                middle<=fraction356(load<int32_t>(s+0x1dc),load<int32_t>(s+0x1d8))) {
            const int category=category356(s);
            if(category==0 || category==50 || !blocked356(s)) {
                claim356(self,2);
                store<uint32_t>(s+0x268,load<uint32_t>(s+0x268)+1);
            }
        }
    } else if(state==1) {
        if(ratio<=low) store<uint32_t>(s+0x268,2);
        else if(ratio<=middle) {
            const int category=category356(s);
            if(category==0 || category==50 || !blocked356(s)) {
                claim356(self,3);
                store<uint32_t>(s+0x268,load<uint32_t>(s+0x268)+1);
            } else store<uint32_t>(s+0x268,2);
        }
    } else if(state==2 && ratio<=low) {
        const int category=category356(s);
        if(category==0 || category==50 || !blocked356(s)) {
            claim356(self,4);
            store<uint32_t>(s+0x268,load<uint32_t>(s+0x268)+1);
        } else store<uint32_t>(s+0x268,3);
    }

    const float remaining=fraction356(load<int32_t>(s+0x1dc),load<int32_t>(s+0x1d8));
    if(0.5f<remaining) store<uint32_t>(s+0x26c,0);
    const int32_t second=load<int32_t>(s+0x26c);
    if(second==0) {
        if(!(remaining<=0.5f)) return;
        if(remaining<middle) {
            store<uint32_t>(s+0x26c,1);
            return;
        }
        const int category=category356(s);
        if(category!=0 && category!=50 && load<uint32_t>(s+0x2f4)==6) return;
        claim356(self,7);
        store<uint32_t>(s+0x26c,load<uint32_t>(s+0x26c)+1);
        return;
    } else if(second==1) {
        if(!(remaining<=middle)) return;
        const int category=category356(s);
        if(category==0 || category==50 || load<uint32_t>(s+0x2f4)!=6) claim356(self,8);
        store<uint32_t>(s+0x26c,load<uint32_t>(s+0x26c)+1);
        return;
    } else if(second==2) {
        if(!(remaining<=low)) return;
        const int category=category356(s);
        if(category==0 || category==50 || load<uint32_t>(s+0x2f4)!=6) claim356(self,9);
        store<uint32_t>(s+0x26c,load<uint32_t>(s+0x26c)+1);
    } else if(second!=3) return;
    if(load<uint32_t>(s+0x1dc)==0) {
        claim356(self,10);
        store<uint32_t>(s+0x26c,load<uint32_t>(s+0x26c)+1);
    }
}
#endif
GA2_END_DISC_NS
