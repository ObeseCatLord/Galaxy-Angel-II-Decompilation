// Range gated scene emitters. The two layouts share the selection and geometry rules.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include <bit>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
constexpr uint32_t systems365[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t flags365[]{0x2cd36c,0x2e98a4,0x2cee8c,0x2f7954,0x2ea954};
constexpr uint32_t roots365[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr float randomMax365=std::bit_cast<float>(0x4effffffu);
constexpr float cone365=std::bit_cast<float>(0x3f733333u);
uint32_t word365(uint32_t p) { return load<uint32_t>(p); }
float real365(uint32_t p) { return load<float>(p); }
gptr<void> ptr365(uint32_t p) { return gptr<void>(p); }
uint64_t signedAddress365(uint32_t p)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(p)));
}
float draw365()
{
    return ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),randomMax365);
}
void transform365(uint32_t out,uint32_t matrix)
{
    const auto x=vu::lqc2(matrix), y=vu::lqc2(matrix+16), z=vu::lqc2(matrix+32);
    const auto w=vu::lqc2(matrix+48), v=vu::lqc2(out);
    auto acc=vu::mula<vu::XYZW>(vu::acc(),x,vu::bc<0>(v));
    acc=vu::madda<vu::XYZW>(acc,y,vu::bc<1>(v));
    acc=vu::madda<vu::XYZW>(acc,z,vu::bc<2>(v));
    const auto result=vu::madd<vu::XYZW>(vu::reg(9),acc,w,vu::bc<3>(v));
    vu::set(4,x); vu::set(5,y); vu::set(6,z); vu::set(7,w);
    vu::set(8,v); vu::setAcc(acc); vu::set(9,result);
    vu::sqc2(out,result);
}
float normalize365(uint32_t out,uint32_t from)
{
    const auto v=vu::lqc2(from);
    vu::set(4,v);
    vu::set(5,vu::mul<vu::XYZ>(vu::reg(5),v,v));
    vu::set(5,vu::add<vu::X>(vu::reg(5),vu::reg(5),vu::bc<1>(vu::reg(5))));
    vu::set(5,vu::add<vu::X>(vu::reg(5),vu::reg(5),vu::bc<2>(vu::reg(5))));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5))));
    const float length=vu::q();
    vu::set(5,vu::blend<vu::X>(vu::reg(5),_mm_add_ps(vu::reg(0),_mm_set1_ps(length))));
    vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0)),vu::lane<vu::x>(vu::reg(5))));
    vu::set(6,vu::sub<vu::XYZW>(vu::reg(6),vu::reg(0),vu::reg(0)));
    vu::set(6,vu::mulq<vu::XYZ>(vu::reg(6),v,vu::q()));
    vu::sqc2(out,vu::reg(6));
    return length;
}
float dot365(uint32_t a,uint32_t b)
{
    vu::set(4,vu::lqc2(a)); vu::set(5,vu::lqc2(b));
    vu::set(4,vu::mul<vu::XYZ>(vu::reg(4),vu::reg(4),vu::reg(5)));
    vu::set(4,vu::add<vu::X>(vu::reg(4),vu::reg(4),vu::bc<1>(vu::reg(4))));
    vu::set(4,vu::add<vu::X>(vu::reg(4),vu::reg(4),vu::bc<2>(vu::reg(4))));
    ::ga2::setGpr128(25,vu::qmfc2(vu::reg(4)));
    return vu::lane<vu::x>(vu::reg(4));
}
void difference365(uint32_t out,uint32_t position,uint32_t matrix,float w)
{
    for(unsigned i=0;i<3;++i) store<float>(out+4*i,real365(position+4*i)-real365(matrix+0x30+4*i));
    store<float>(out+12,w);
}
struct Frame365 {
    ::ga2::GuestFrame frame{0xe0};
    Frame365()
    {
        for(unsigned i=0;i<7;++i) w114::save(frame,0x80+8*i,16+i);
        w114::save(frame,0xb8,31);
        for(unsigned i=0;i<4;++i)
            store<uint32_t>(frame.addr()+0xc0+8*i,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20+i]));
    }
    ~Frame365()
    {
        auto *ctx=::ga2::g_env.ctx;
        for(unsigned i=0;i<7;++i)
            ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(frame.addr()+0x80+8*i));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(frame.addr()+0xb8));
        for(unsigned i=0;i<4;++i)
            ctx->f[20+i]=std::bit_cast<float>(load<uint32_t>(frame.addr()+0xc0+8*i));
    }
};
void finish365(uint32_t system,uint32_t owner,unsigned group)
{
#if GA2_FAMILY_IS(A)
    const uint32_t index=Game_GetWord448(ptr365(system));
#else
    const uint32_t index=word365(system+(GA2_DISC_IS(EIGOU_1)?0x4f0:0x450));
#endif
    const uint32_t list=word365(word365(roots365[GA2_DISC])+0xc);
    const uint32_t item=word365(list+4*index);
    const uint32_t pos=owner+(GA2_FAMILY_IS(A)?0x180:0x190);
    Game_QueueModelPair_C01837(ptr365(item),static_cast<int32_t>(group),signedAddress365(pos));

}
void emit365(uint32_t owner)
{
    Frame365 saved;
    const uint32_t scratch=saved.frame.addr();
    constexpr bool a=GA2_FAMILY_IS(A);
    constexpr bool c=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t active=a?0xc0:0xbc, timer=active+4, pos=a?0x180:0x190;
    constexpr uint32_t childOffset=a?0x2fc:c?0x360:0x340;
    constexpr uint32_t alive=a?0x364:c?0x3ec:0x3bc;
    const uint32_t flag=word365(flags365[GA2_DISC]);
    const uint32_t config=owner+(flag?0x114:0xec);
    if (!word365(owner+active) || !(real365(config+0x18)<=real365(owner+timer))) return;
    const auto reset=[&] { store<uint32_t>(owner+timer,0); };
    const uint32_t parent=word365(owner);
    if (!word365(parent+0x60)) { reset(); return; }
    const float chance=real365(config+0x1c);
    if (chance!=1.f && (chance==0.f || !(draw365()<=chance))) { reset(); return; }
    const uint32_t target=word365(parent+0x58);
    if (!target || !word365(target+alive)) { reset(); return; }
    const uint32_t child=word365(target+childOffset);
    if (!child || !word365(child+alive)) { reset(); return; }
    const uint32_t system=word365(systems365[GA2_DISC]);
    constexpr uint32_t bankOffset=a?0x7f0:c?0xe94:0xca8;
    constexpr uint32_t stride=a?0x48:c?0x94:0x8c;
    const uint32_t bank=word365(system+bankOffset)+word365(owner+(a?0xac:0xa8))*stride;
    const uint32_t mode=word365(bank+4);
    if (mode==0 || mode>=5) { reset(); return; }
    const uint32_t alternate=mode==1?(c?0x20:0x1c):
        mode==2?(c?0x18:a?0x18:0x14):
        mode==3?(c?0x28:a?0x20:0x24):(c?0x1c:0x18);
    const uint32_t params=bank+(a?8:12)+(flag?alternate:0);
    const uint32_t matrix=word365(owner+0xe0);
    const uint32_t position=child+pos;
    difference365(scratch,position,matrix,0.f);
    const float dx=real365(scratch),dy=real365(scratch+4),dz=real365(scratch+8);
    const float distance=dx*dx+dy*dy+dz*dz;
    const float lo=real365(params+8),hi=real365(params+4);
    if (!(lo*lo<=distance && distance<=hi*hi)) { reset(); return; }

    if (mode==1) {
        const float scale=real365(params+(draw365()<=real365(config+0x24)?0x18:0x14));
        store<float>(scratch,draw365()*scale-scale*0.5f);
        store<float>(scratch+4,draw365()*scale-scale*0.5f);
        store<float>(scratch+8,real365(params+0xc)); store<uint32_t>(scratch+12,0);
        transform365(scratch,matrix);
        if (draw365()<=real365(config+0x20)) {
            const int32_t index=static_cast<int32_t>(word365(system+(c?0x5fc:a?0x544:0x554)));
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1)
            const uint32_t selected=Game_GetTableWord174(ptr365(system),index);
#else
            const uint32_t selected=Game_GetTableWord178(ptr365(system),index);
#endif
            difference365(scratch+0x20,selected+pos,matrix,1.f);
            normalize365(scratch+0x20,scratch+0x20);
            normalize365(scratch+0x30,scratch);
            if (cone365<=dot365(scratch+0x20,scratch+0x30)) {
                for(unsigned i=0;i<3;++i)
                    store<float>(scratch+4*i,real365(scratch+0x20+4*i)*real365(params+0xc));
            }
        }
#if GA2_FAMILY_IS(A)
        (void)Game_CreateEffectTaskA_C06950(bank,target,real365(matrix+0x30),real365(matrix+0x34),real365(matrix+0x38),
                                               real365(scratch),real365(scratch+4),real365(scratch+8));
        (void)Game_CreateIndexedModelTask_C06979(47,ptr365(matrix),0.f);
        Game_UpdateModelVoice_C06833(ptr365(0x18),signedAddress365(matrix+0x30));
#else
        (void)Game_CreateEffectTaskB_C02361(bank,target,real365(matrix+0x30),real365(matrix+0x34),real365(matrix+0x38),
                                               real365(scratch),real365(scratch+4),real365(scratch+8));
        (void)Game_NewIndexedCloneSprite_C02404(42,signedAddress365(matrix),1,0,0.f,0.f,0.f);
        Game_UpdateVoiceReference_C01873(ptr365(0x18),signedAddress365(matrix+0x30));
#endif
        finish365(system,owner,a?15:16);
    } else if (mode==2) {
#if GA2_FAMILY_IS(A)
        (void)Game_CreatePositionVoiceA_C06957(ptr365(bank),target,ptr365(owner),ptr365(matrix),real365(config+0x20));
#else
        (void)Game_CreatePositionVoice_C02368(ptr365(bank),target,ptr365(owner),ptr365(matrix),real365(config+0x20));
#endif
        finish365(system,owner,a?17:18);
    } else if (mode==3) {
        store<uint32_t>(scratch,0); store<uint32_t>(scratch+4,0);
        store<float>(scratch+8,real365(params+0x10)); store<uint32_t>(scratch+12,0);
        transform365(scratch,matrix);
#if GA2_FAMILY_IS(A)
        (void)Game_CreateRandomVoice_C06962(ptr365(bank),target,ptr365(owner),1,
            real365(matrix+0x30),real365(matrix+0x34),real365(matrix+0x38),real365(scratch),real365(scratch+4),real365(scratch+8));
#else
        (void)Game_CreateGroupEffect_C02373(real365(matrix+0x30),real365(matrix+0x34),real365(matrix+0x38),
            real365(scratch),real365(scratch+4),real365(scratch+8),ptr365(bank),ptr365(target),owner,1);
#endif
        finish365(system,owner,a?16:17);
    } else {
#if GA2_FAMILY_IS(A)
        (void)Game_CreatePositionModelA_C06970(ptr365(bank),target,ptr365(owner),ptr365(matrix),
                                               real365(config+0x20),real365(parent+0xb8));
#else
        (void)Game_CreatePositionModel_C02394(ptr365(bank),target,ptr365(owner),ptr365(matrix),
                                               real365(config+0x20),real365(parent+0xbc));
#endif
        finish365(system,owner,a?17:18);
    }
    reset();
}
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x18c8f0, mugen-2 0x18e390; cluster C06944
// Emit a configured scene effect after its range and chance checks.
void C06944(gptr<void> self) { emit365(self.addr); }
#else
// orig mugen-1 0x199e58, eigou-1 0x19f5b8, eigou-2 0x19a9e0; cluster C02327
// Emit a configured scene effect using the later task layout.
void C02327(gptr<void> self) { emit365(self.addr); }
#endif
GA2_END_DISC_NS
