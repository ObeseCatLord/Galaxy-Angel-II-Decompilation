#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    int64_t sw(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }
    uint32_t gw(R5900Context *c, unsigned n) { return static_cast<uint32_t>(_mm_cvtsi128_si32(c->r[n])); }
    void sr(R5900Context *c, unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(c->r[n], v); }
    void s32(R5900Context *c, unsigned n, uint32_t v) { sr(c,n,sw(v)); }
    R5900Context *atEntry(uint32_t pc)
    {
        auto *c=::ga2::g_env.ctx;
        return c && c->pc==pc ? c : nullptr;
    }
    void ret(R5900Context *c, uint32_t branch)
    {
        if (c) { c->branch_pc=branch; c->in_delay_slot=false; }
    }
    void fillDescending(uint32_t entry, uint32_t start, uint32_t initial, bool one, uint32_t branchOffset, uint32_t loopOffset)
    {
        auto *c=atEntry(entry);
        if(!c) { for(uint32_t i=0;i<initial+1u;i++) ::ga2::store<uint32_t>(start-i*4u,one?1u:0u); return; }
        s32(c,4,start); s32(c,2,initial); if(one) s32(c,3,1u);
        for(;;) {
            c=::ga2::g_env.ctx;
            s32(c,2,gw(c,2)-1u);
            ::ga2::store<uint32_t>(gw(c,4),one?gw(c,3):0u);
            s32(c,4,gw(c,4)-4u);
            c->branch_pc=entry+branchOffset; c->in_delay_slot=false;
            if(static_cast<int32_t>(gw(c,2))<0) break;
            c->pc=entry+loopOffset;
            ::ga2::abi::spin(32u);
            c=::ga2::g_env.ctx;
        }
    }
}

// orig mugen-1 0x15e268, eigou-1 0x1602c8, eigou-2 0x15ec98; cluster C01505
// Sets the 39 words in the descending block, including the JR delay-slot pointer update.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void ShortC1_C01505(gptr<void> self)
{
    fillDescending(kAddr_ShortC1_C01505,self.addr+0x468u,0x26u,true,0x24u,0x10u);
}
#endif

// orig mugen-1 0x15e2a0, eigou-1 0x160300, eigou-2 0x15ecd0; cluster C01506
// Clears the same descending 39-word block.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void ShortC1_C01506(gptr<void> self)
{
    fillDescending(kAddr_ShortC1_C01506,self.addr+0x468u,0x26u,false,0x1cu,0x08u);
}
#endif

// orig mugen-1 0x15f938, eigou-1 0x1619b8, eigou-2 0x160370; cluster C01553
// Scales and rounds the float as the COP1 sequence does, then stores the signed word.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void ShortC1_C01553(uint32_t guestBase, float value)
{
    constexpr uint32_t offset=GA2_DISC_IS(EIGOU_1) ? 0x5144u : (GA2_DISC_IS(EIGOU_2) ? 0x6254u : 0x6258u);
    const float scaled=value*10.0f;
    const float rounded=scaled>=0.0f ? scaled+0.5f : scaled-0.5f;
    const int32_t result=::ga2::cvtWS(rounded);
    ::ga2::at<int32_t>(0x10000u+guestBase-offset)=result;
    if(auto*c=atEntry(kAddr_ShortC1_C01553)) {
        c->f[1]=10.0f; c->f[0]=0.0f; c->f[12]=scaled;
        c->fcr31=(scaled>=0.0f)?(c->fcr31|0x800000u):(c->fcr31&~0x800000u);
        s32(c,1,0x41200000u); c->f[0]=scaled>=0.0f?rounded:(scaled-0.5f);
        c->f[1]=::ga2::floatFromBits(static_cast<uint32_t>(result));
        s32(c,2,static_cast<uint32_t>(result)); s32(c,1,guestBase+0x10000u);
        if(scaled>=0.0f) ret(c,kAddr_ShortC1_C01553+0x24u);
    }
}
#endif

// orig zettai 0x165f18, mugen-1 0x170518, mugen-2 0x1679b8, eigou-1 0x1741e8, eigou-2 0x171038; cluster C01752
// Clears four descending words, retaining the loop counter and final pointer.
void ShortC1_C01752(gptr<void> self)
{
    constexpr uint32_t off=GA2_DISC_IS(EIGOU_1)?0xe64u:(GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_2)?0xc78u:0x7c0u);
    fillDescending(kAddr_ShortC1_C01752,self.addr+off,3u,false,0x1cu,0x08u);
}

// orig zettai 0x189a50, mugen-1 0x197080, mugen-2 0x18b4f0, eigou-1 0x19c730, eigou-2 0x197be0; cluster C02292
// Stores f13 then f12 to the two adjacent words at object+0x78 and object+0x74.
void ShortC1_C02292(float first, float second, gptr<void> target)
{
    field<float>(target,0x78u)=second; field<float>(target,0x74u)=first;
    if(auto*c=atEntry(kAddr_ShortC1_C02292)) { s32(c,4,target.addr+0x60u); ret(c,kAddr_ShortC1_C02292+8u); }
}

// orig zettai 0x1be250, mugen-1 0x1c1400, mugen-2 0x1bfcf0, eigou-1 0x1c8678, eigou-2 0x1c1f98; cluster C02895
// Sets the selected global model's state word at +0x170.
int32_t ShortC1_C02895()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t global=0x2cca6cu, linkOff=0x828u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t global=0x2e8fbcu, linkOff=0xce0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t global=0x2ce58cu, linkOff=0x828u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t global=0x2f7070u, linkOff=0xeccu;
#else
    constexpr uint32_t global=0x2ea06cu, linkOff=0xce0u;
#endif
    const uint32_t root=::ga2::load<uint32_t>(global), obj=::ga2::load<uint32_t>(root+linkOff);
    ::ga2::store<uint32_t>(obj+0x170u,1u);
    if(auto*c=atEntry(kAddr_ShortC1_C02895)) { s32(c,4,root); s32(c,5,1); s32(c,2,0); s32(c,3,obj); ret(c,kAddr_ShortC1_C02895+0x14u); }
    return 0;
}

// orig zettai 0x1e3f28, mugen-1 0x1fc548, mugen-2 0x1e59d0, eigou-1 0x206d80, eigou-2 0x1fd128; cluster C03655
// Updates the animation interval and selects either the immediate or preserved endpoint pair.
void ShortC1_C03655(gptr<void> self, uint32_t index, uint32_t selector, float value)
{
    const float delta=value-field<float>(self,0xccu); const float step=static_cast<float>(static_cast<int32_t>(index*22u))+10.0f;
    field<float>(self,0xb0u)=delta; field<float>(self,0xbcu)=step;
    if(selector) { field<float>(self,0xc0u)=step; field<float>(self,0xb4u)=delta; field<float>(self,0xacu)=delta; field<float>(self,0xb8u)=step; }
    else { field<float>(self,0xb4u)=field<float>(self,0xacu); field<float>(self,0xc0u)=field<float>(self,0xb8u); }
    if(auto*c=atEntry(kAddr_ShortC1_C03655)) {
        c->f[12]=delta; c->f[1]=10.0f; s32(c,1,0x41200000u); s32(c,4,self.addr); s32(c,2,index*22u);
        if(selector) { c->f[0]=step; ret(c,kAddr_ShortC1_C03655+0x48u); }
        else { c->f[1]=field<float>(self,0xacu); c->f[0]=field<float>(self,0xb8u); ret(c,kAddr_ShortC1_C03655+0x5cu); }
    }
}

// orig zettai 0x28b558, mugen-1 0x2a77e8, mugen-2 0x28d068, eigou-1 0x2b5698, eigou-2 0x2a8868; cluster C06396
// Returns the object-relative vtable value with the stock signed word addition.
int32_t ShortC1_C06396(gptr<void> self)
{
    const uint32_t value=field<uint32_t>(self,4u)+0xd8u;
    if(auto*c=atEntry(kAddr_ShortC1_C06396)) { s32(c,2,value); ret(c,kAddr_ShortC1_C06396+4u); }
    return static_cast<int32_t>(value);
}

// orig zettai 0x1f50f8, mugen-1 0x20e538, mugen-2 0x1f6bb0, eigou-1 0x21ab60, eigou-2 0x20f298; cluster C03921
// Applies the four VU0 multiply-accumulate instructions, stores vf9 through the guest stack, and returns its z lane.
void ShortC1_C03921(gptr<void> object, gptr<void> matrix)
{
    auto*c=::ga2::g_env.ctx;
    const uint32_t sp=gw(c,29)-0x10u, v=object.addr+0x30u;
    s32(c,29,sp); s32(c,2,v);
    auto vf4=::ga2::vu0::lqc2(matrix.addr+0x00u), vf5=::ga2::vu0::lqc2(matrix.addr+0x10u);
    auto vf6=::ga2::vu0::lqc2(matrix.addr+0x20u), vf7=::ga2::vu0::lqc2(matrix.addr+0x30u);
    auto vf8=::ga2::vu0::lqc2(v);
    auto acc=::ga2::vu0::mula<::ga2::vu0::XYZW>(::ga2::vu0::acc(),vf4,::ga2::vu0::bc<::ga2::vu0::x>(vf8));
    acc=::ga2::vu0::madda<::ga2::vu0::XYZW>(acc,vf5,::ga2::vu0::bc<::ga2::vu0::y>(vf8));
    acc=::ga2::vu0::madda<::ga2::vu0::XYZW>(acc,vf6,::ga2::vu0::bc<::ga2::vu0::z>(vf8));
    auto vf9=::ga2::vu0::madd<::ga2::vu0::XYZW>(::ga2::vu0::reg(9),acc,vf7,::ga2::vu0::bc<::ga2::vu0::w>(vf8));
    ::ga2::vu0::set(4,vf4); ::ga2::vu0::set(5,vf5); ::ga2::vu0::set(6,vf6); ::ga2::vu0::set(7,vf7); ::ga2::vu0::set(8,vf8); ::ga2::vu0::set(9,vf9); ::ga2::vu0::setAcc(acc);
    ::ga2::vu0::sqc2(sp,vf9);
    const float z=::ga2::vu0::lane<::ga2::vu0::z>(vf9); c->f[0]=z; ::ga2::store<float>(object.addr+0x120u,z);
    s32(c,29,sp+0x10u); ret(c,kAddr_ShortC1_C03921+0x38u);
}

GA2_END_DISC_NS
