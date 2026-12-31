#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t1.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
gptr<void> p275(uint32_t p) { return gptr<void>(p); }
void save275(const ::ga2::GuestFrame &f, uint32_t off, unsigned reg) {
    w114::save(f,off,reg);
}
}

// orig zettai 0x157d08, mugen-1 0x15e0c8, mugen-2 0x1597a0, eigou-1 0x160128, eigou-2 0x15eaf8; cluster C01496
// Select the first matching group reference, or -1, and update the references.
void Game_FindGroupReference_C01496(gptr<void> self, int64_t id)
{
    ::ga2::GuestFrame f(0x10u);
    save275(f,0,w114::kRa);
    int32_t index=-1;
    if(id>=0) {
        const int32_t count=load<int32_t>(self.addr+0x50u);
        for(int32_t i=0;i<count;++i) {
            if(static_cast<int64_t>(load<int32_t>(self.addr+0x54u+static_cast<uint32_t>(i)*4u))==id) {
                index=i; break;
            }
        }
    }
#if GA2_FAMILY_IS(A)
    store<int32_t>(self.addr+0xa4u,index);
    Game_UpdateGroupReferences_C06775(self);
#else
    store<int32_t>(self.addr+0x194u,index);
    Game_UpdateGroupReferences_C01474(self);
#endif
}

// orig zettai 0x178a10, mugen-1 0x183788, mugen-2 0x17a4b0, eigou-1 0x1876a8, eigou-2 0x1842a8; cluster C02027
// Create and attach the shot once. The constructor reads the parameter block on the guest stack.
void Game_CreateOffsetShot_C02027(gptr<void> self)
{
    ::ga2::GuestFrame f(0x60u);
    save275(f,0x40u,w114::kS0); save275(f,0x48u,w114::kS1);
    save275(f,0x50u,w114::kS2); save275(f,0x58u,w114::kRa);
    if(load<uint32_t>(self.addr+0x5cu)) return;
    const uint32_t sp=f.addr();
    const uint32_t words[]={0x41700000u,0u,0xe6u,0xffu,1u,1u,0x10u,8u,
                            0x3d4cccccu,0u,3u,0x447a0000u,0x42480000u};
    for(uint32_t i=0;i<13u;++i) store<uint32_t>(sp+i*4u,words[i]);
#if !GA2_FAMILY_IS(A)
    store<uint32_t>(sp+0x34u,1u);
#endif
    const auto shot=C00059(
#if GA2_FAMILY_IS(A)
        0x240u
#else
        0x270u
#endif
    );
    Game_ConstructShotObject_C01900(shot,gptr<const void>(sp),self.addr+0x70u,0u);
    store<uint32_t>(self.addr+0x5cu,shot.addr);
    Game_ResetMatrixBuffers(shot);
    store<float>(shot.addr+
#if GA2_FAMILY_IS(A)
        0x218u
#else
        0x228u
#endif
        ,1.0f);
    Game_SetMatrixWithParent(shot,p275(self.addr+0x70u),0.0f);
    (void)Game_CreateVoiceObject_C01866(p275(0x2fu),self.addr+0xa0u,shot);
}

namespace {
struct Layout275 {
    uint32_t vt, vt2, vt3, count, root, game, record;
    uint32_t h45,h98,h70,h66,h84,h38,draw45,draw98,draw70,draw66,draw38;
};
#if GA2_DISC_IS(ZETTAI)
constexpr Layout275 l275={0x2d4e90,0x2d4eb8,0x2d4ed0,0x2bceb8,0x2b6640,0x2cca6c,0x2d3f28,
 0x19a928,0x19d978,0x19b068,0,0,0,0x19a300,0x19dac0,0x19b260,0,0};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Layout275 l275={0x2f1588,0x2f15b0,0x2f15c8,0x2d93b8,0x2d2b40,0x2e8fbc,0x2f0528,
 0x1a8650,0x1ab6e0,0,0x1cd3a0,0,0x1932a8,0x1a8040,0x1ab828,0,0x1cd910,0x193580};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Layout275 l275={0x2d69d8,0x2d6a00,0x2d6a18,0x2be9b8,0x2b8140,0x2ce58c,0x2d5a28,
 0x19c3c8,0x19f418,0x19cb08,0,0,0,0x19bda0,0x19f560,0x19cd00,0,0};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Layout275 l275={0x2ff718,0x2ff740,0x2ff758,0x2e7438,0x2e0bc0,0x2f7070,0x2fe628,
 0x1adbf0,0x1b0c80,0,0x1d4a20,0x1e7df8,0x198938,0x1ad5e0,0x1b0dc8,0,0x1d4fb0,0x198c20};
#else
constexpr Layout275 l275={0x2f2648,0x2f2670,0x2f2688,0x2da460,0x2d3bc0,0x2ea06c,0x2f15e8,
 0x1a91d8,0x1ac268,0,0x1cdf38,0,0x193e08,0x1a8bc8,0x1ac3b0,0,0x1ce4a8,0x1940e0};
#endif
uint32_t release275(uint32_t h)
{
#if GA2_DISC_IS(ZETTAI)
    if(h==l275.h45) return 0x19a6c0u;
    if(h==l275.h98) return 0x19dbf0u;
    return 0x19b3a8u;
#elif GA2_DISC_IS(MUGEN_1)
    if(h==l275.h45) return 0x1a83e8u;
    if(h==l275.h98) return 0x1ab958u;
    if(h==l275.h66) return 0x1ce8a8u;
    return 0x193fd8u;
#elif GA2_DISC_IS(MUGEN_2)
    if(h==l275.h45) return 0x19c160u;
    if(h==l275.h98) return 0x19f690u;
    return 0x19ce48u;
#elif GA2_DISC_IS(EIGOU_1)
    if(h==l275.h45) return 0x1ad988u;
    if(h==l275.h98) return 0x1b0ef8u;
    if(h==l275.h66) return 0x1d5f58u;
    if(h==l275.h84) return 0x1e9a78u;
    return 0x199678u;
#else
    if(h==l275.h45) return 0x1a8f70u;
    if(h==l275.h98) return 0x1ac4e0u;
    if(h==l275.h66) return 0x1cf440u;
    return 0x194b38u;
#endif
}
uint32_t base275(uint32_t handler, uint32_t group=0x82u)
{
    const uint32_t o=C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(p275(o),group,handler,0u);
    store<uint32_t>(o+8u,l275.vt); store<uint32_t>(o+0x2cu,l275.vt2);
    store<uint32_t>(o+0x24u,l275.vt3);
    store<uint32_t>(l275.count,load<uint32_t>(l275.count)+1u);
    store<uint32_t>(o+0x50u,release275(handler));
    const uint32_t r=C00059(0x28u).addr;
    for(uint32_t i=0;i<0x28u;i+=4u) store<uint32_t>(r+i,0u);
    store<uint32_t>(r,3u); store<uint32_t>(r+0x1cu,l275.record);
    store<uint32_t>(o+0x60u,r);
    C00422(p275(load<uint32_t>(load<uint32_t>(l275.root)+4u)),r);
    return o;
}
void copyQ275(uint32_t dst,uint32_t src)
{
    ::ga2::store128(dst,::ga2::load128(src));
}
void arm275(uint32_t o,uint32_t draw)
{
    const uint32_t r=load<uint32_t>(o+0x60u);
    store<uint32_t>(r+0x10u,1u); store<uint32_t>(r+0x18u,1u);
    store<uint32_t>(r+0x20u,draw); store<uint32_t>(r+0x24u,o);
}
void frame275(const ::ga2::GuestFrame &f, uint32_t n, uint32_t ra)
{
    const unsigned regs[]={w114::kS0,w114::kS1,w114::kS2,w114::kS3,w114::kS4,w114::kS5,w114::kS0+6,w114::kS0+7};
    for(uint32_t i=0;i<n;++i) save275(f,i*8u,regs[i]);
    save275(f,ra,w114::kRa);
}
void saveF275(const ::ga2::GuestFrame &f,uint32_t off,unsigned reg)
{
    store<float>(f.addr()+off,::ga2::g_env.ctx->f[reg]);
}
uint32_t clone275(uint32_t offset)
{
    const uint32_t game=load<uint32_t>(l275.game);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t table=0x728u,pools=0x734u;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t table=0x5b4u,pools=0x5c0u;
#else
    constexpr uint32_t table=0x664u,pools=0x670u;
#endif
    return Common_CloneModel_C00641(p275(game+pools),p275(load<uint32_t>(load<uint32_t>(game+table)+offset))).addr;
}
void voice275(uint32_t code,uint32_t arg)
{
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(p275(code),arg);
#else
    Game_UpdateVoiceReference_C01873(p275(code),arg);
#endif
}
}

// orig zettai 0x19a730, mugen-1 0x1a8458, mugen-2 0x19c1d0, eigou-1 0x1ad9f8, eigou-2 0x1a8fe0; cluster C02445
// Create an indexed model task with a position quadword.
gptr<void> Game_CreateIndexedModelTask_C02445(gptr<void> matrix,int64_t index)
{
    ::ga2::GuestFrame f(0x40u); save275(f,0x0u,w114::kS0+0u); save275(f,0x8u,w114::kS0+1u); save275(f,0x10u,w114::kS0+2u); save275(f,0x18u,w114::kS0+3u); save275(f,0x20u,w114::kS0+4u); save275(f,0x28u,w114::kRa); saveF275(f,0x30u,20);
    const uint32_t o=base275(l275.h45), r=load<uint32_t>(o+0x60u);
    arm275(o,l275.draw45); copyQ275(o+0x70u,matrix.addr);
    const uint32_t model=clone275(static_cast<uint32_t>(index)*4u);
    store<uint32_t>(o+0x64u,model);
    if(!model) { Common_QueueTreeOfWord30_C00090(p275(o)); return p275(o); }
    Axl_SetFloat_4(p275(load<uint32_t>(model+4u)),0.0f);
    Axl_SetWord_0(p275(load<uint32_t>(model+4u)),1u);
    copyQ275(load<uint32_t>(o+0x64u)+0x40u,o+0x70u);
    EffectModelAnimUpdate(p275(load<uint32_t>(o+0x64u)),0.0f);
    Common_UpdateObjectFrames(p275(load<uint32_t>(o+0x64u)));
    voice275(0x44u,o+0x70u);
    (void)r;
    return p275(o);
}

// orig zettai 0x19dc60, mugen-1 0x1ab9c8, mugen-2 0x19f700, eigou-1 0x1b0f68, eigou-2 0x1ac550; cluster C02498
// Create the fixed descriptor task and initialize its animation time.
gptr<void> Game_CreateFixedModelTask_C02498(gptr<void> matrix)
{
    ::ga2::GuestFrame f(0x30u); save275(f,0x0u,w114::kS0+0u); save275(f,0x8u,w114::kS0+1u); save275(f,0x10u,w114::kS0+2u); save275(f,0x18u,w114::kS0+3u); save275(f,0x20u,w114::kRa); saveF275(f,0x28u,20);
    const uint32_t o=base275(l275.h98);
    arm275(o,l275.draw98);
    const uint32_t model=clone275(0xd4u);
    store<uint32_t>(o+0x64u,model);
    if(!model) { Common_QueueTreeOfWord30_C00090(p275(o)); return p275(o); }
    Axl_SetFloat_4(p275(load<uint32_t>(model+4u)),0.0f);
    Axl_SetWord_0(p275(load<uint32_t>(model+4u)),1u);
    store<uint32_t>(o+0x68u,matrix.addr);
#if GA2_FAMILY_IS(A)
    const float t=Game_GetFloatByRange168(matrix);
#else
    const float t=Game_GetFloatByState16C(matrix);
#endif
    store<float>(o+0x70u,0.0f); store<float>(o+0x6cu,t/100.0f);
    voice275(0x63u,0u);
    Game_UpdateModelTask_C02495(p275(o),0.0f);
    return p275(o);
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x19b428, mugen-2 0x19cec8; cluster C07010
// Create a model task for one of five descriptors, optionally adding a source position.
gptr<void> Game_CreateModelTask_C07010(gptr<void> matrix,int64_t index,gptr<void> source)
{
    ::ga2::GuestFrame f(0x50u); save275(f,0x0u,w114::kS0+0u); save275(f,0x8u,w114::kS0+1u); save275(f,0x10u,w114::kS0+2u); save275(f,0x18u,w114::kS0+3u); save275(f,0x20u,w114::kS0+4u); save275(f,0x28u,w114::kS0+5u); save275(f,0x30u,w114::kS0+6u); save275(f,0x38u,w114::kRa); saveF275(f,0x40u,20);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t counter=0x2cd3a8u;
#else
    constexpr uint32_t counter=0x2ceec8u;
#endif
    if(static_cast<int32_t>(load<uint32_t>(counter))>=100) return p275(0);
    const uint32_t o=base275(l275.h70,0x87u);
    arm275(o,l275.draw70);
    const uint32_t src=source.addr && load<uint32_t>(source.addr+0x364u) ? source.addr : 0u;
    store<uint32_t>(o+0x80u,src);
    copyQ275(o+0x70u,matrix.addr);
    store<float>(o+0x7cu,1.0f);
    static constexpr uint32_t offsets[]={0x7cu,0x80u,0x84u,0x88u,0x110u,0x8cu};
    const uint32_t n=static_cast<uint32_t>(index)-1u;
    const uint32_t model=clone275(offsets[n<5u ? n : 5u]);
    store<uint32_t>(o+0x64u,model);
    // The source test's delay slot stores the index even without a source object.
    store<uint32_t>(o+0x84u,static_cast<uint32_t>(index));
    if(!model) { Common_QueueTreeOfWord30_C00090(p275(o)); return p275(o); }
    if(src) {
        namespace vu=::ga2::vu0;
        // VADD.xyz vf4,vf4,vf5 keeps the source position in vf4.w.
        const auto position=vu::lqc2(src+0x180u);
        vu::sqc2(model+0x40u,vu::add<vu::XYZ>(position,position,vu::lqc2(o+0x70u)));
    } else copyQ275(model+0x40u,o+0x70u);
    Axl_SetFloat_4(p275(load<uint32_t>(model+4u)),0.0f);
    Axl_SetWord_0(p275(load<uint32_t>(load<uint32_t>(o+0x64u)+4u)),1u);
    EffectModelAnimUpdate(p275(load<uint32_t>(o+0x64u)),0.0f);
    Common_UpdateObjectFrames(p275(load<uint32_t>(o+0x64u)));
    voice275(0x46u,o+0x70u);
    store<uint32_t>(counter,load<uint32_t>(counter)+1u);
    return p275(o);
}
#endif

#if !GA2_FAMILY_IS(A)
namespace {
void identity275(uint32_t dst)
{
    namespace vu=::ga2::vu0;
    const auto z=vu::reg(0);
    auto x=vu::sub<vu::XYZW>(vu::reg(4),z,z);
    x=vu::add<vu::W>(x,x,z);
    const auto y=vu::mr32<vu::XYZW>(vu::reg(5),x);
    const auto zz=vu::mr32<vu::XYZW>(vu::reg(6),y);
    const auto w=vu::mr32<vu::XYZW>(vu::reg(7),zz);
    vu::sqc2(dst,x); vu::sqc2(dst+16,y); vu::sqc2(dst+32,zz); vu::sqc2(dst+48,w);
    vu::set(4,x); vu::set(5,y); vu::set(6,zz); vu::set(7,w);
}
}
// orig mugen-1 0x1ce938, eigou-1 0x1d5fe8, eigou-2 0x1cf4d0; cluster C03066
// Construct a task with transformed coordinates and two initialized word arrays.
gptr<void> Game_CreateTransformedTask_C03066(gptr<void> parent,uint64_t word,gptr<void> matrix,
                                            int64_t index,int64_t tag)
{
    ::ga2::GuestFrame f(0x70u);
    save275(f,0x20u,w114::kS0+0u); save275(f,0x28u,w114::kS0+1u); save275(f,0x30u,w114::kS0+2u); save275(f,0x38u,w114::kS0+3u); save275(f,0x40u,w114::kS0+4u); save275(f,0x48u,w114::kS0+5u); save275(f,0x50u,w114::kS0+6u); save275(f,0x58u,w114::kS0+7u);
    save275(f,0x60u,w114::kRa); saveF275(f,0x68u,20);
    const uint32_t o=base275(l275.h66), r=load<uint32_t>(o+0x60u);
    store<uint32_t>(r+0x20u,l275.draw66); store<uint32_t>(r+0x24u,o);
    const uint32_t src=matrix.addr, sp=f.addr();
    for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+i*4u,load<uint32_t>(src+0x30u+i*4u));
    store<uint32_t>(sp+0xcu,0x3f800000u);
    store<uint32_t>(sp+0x10u,0u); store<uint32_t>(sp+0x14u,0u);
    store<uint32_t>(sp+0x18u,load<uint32_t>(parent.addr+0x0cu)); store<uint32_t>(sp+0x1cu,0u);
    {
        namespace vu=::ga2::vu0;
        auto v=vu::lqc2(sp+16);
        auto acc=vu::mula<vu::XYZW>(vu::reg(0),vu::lqc2(src),vu::bc<vu::x>(v));
        acc=vu::madda<vu::XYZW>(acc,vu::lqc2(src+16),vu::bc<vu::y>(v));
        acc=vu::madda<vu::XYZW>(acc,vu::lqc2(src+32),vu::bc<vu::z>(v));
        vu::setAcc(acc);
        auto out=vu::madd<vu::XYZW>(vu::reg(9),acc,vu::lqc2(src+48),vu::bc<vu::w>(v));
        const auto input=vu::lqc2(sp);
        const auto result=vu::add<vu::XYZ>(out,out,input);
        vu::set(4,result); vu::set(5,input); vu::set(6,vu::lqc2(src+32));
        vu::set(7,vu::lqc2(src+48)); vu::set(8,v); vu::set(9,out);
        vu::sqc2(sp+16,result);
    }
    store<uint32_t>(o+0x64u,parent.addr);
    store<uint32_t>(o+0x68u,load<uint32_t>(sp));
    store<uint32_t>(o+0x6cu,load<uint32_t>(sp+4));
    store<uint32_t>(o+0x70u,load<uint32_t>(sp+8));
    store<uint32_t>(o+0x74u,load<uint32_t>(sp+0x10u));
    store<uint32_t>(o+0x78u,load<uint32_t>(sp+0x14u)); store<uint32_t>(o+0x7cu,load<uint32_t>(sp+0x18u));
    store<uint32_t>(o+0x88u,matrix.addr);
    store<uint32_t>(o+0x80u,static_cast<uint32_t>(word));
    store<uint32_t>(o+0x84u,load<uint32_t>(parent.addr+0x18u));
    #if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t bytes=0x190u, count=0x64u, tableOff=0x6f8u, timeOff=0x21cu;
#else
    constexpr uint32_t bytes=0x140u, count=0x50u, tableOff=0x634u, timeOff=0x210u;
#endif
    const uint32_t a=C00061(bytes).addr, b=C00061(bytes).addr;
    store<uint32_t>(o+0x8cu,a); store<uint32_t>(o+0x90u,b);
    for(uint32_t i=0;i<count;++i) { store<uint32_t>(a+i*4u,1u); store<uint32_t>(b+i*4u,0u); }
    store<uint32_t>(o+0x98u,0u);
    #if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t wordAddr=0x517be0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t wordAddr=0x509358u;
#else
    constexpr uint32_t wordAddr=0x50a7d8u;
#endif
    store<uint32_t>(o+0x94u,load<uint32_t>(wordAddr));
    store<uint32_t>(o+0xa0u,0u); store<uint32_t>(o+0xa4u,0u);
    ::ga2::vu0::sqc2(o+0xa8u,::ga2::vu0::reg(0));
    const uint32_t game=load<uint32_t>(l275.game);
    const uint32_t desc=load<uint32_t>(game+tableOff);
    const uint32_t d=load<uint32_t>(desc+static_cast<uint32_t>(index)*4u);
    const uint32_t e=load<uint32_t>(desc+static_cast<uint32_t>(tag)*4u);
    store<uint32_t>(o+0xb0u,d); store<uint32_t>(o+0xb4u,e);
    Game_UpdateVoiceReference_C01873(p275(load<uint32_t>(parent.addr+0x28u)),static_cast<uint32_t>(word)+0x190u);
    const uint32_t w=static_cast<uint32_t>(word);
    const uint32_t end=load<uint32_t>(w+timeOff)-load<uint32_t>(parent.addr+0x1cu);
    store<uint32_t>(w+timeOff,end);
    store<uint32_t>(r+0x18u,1u); store<uint32_t>(r+0x10u,1u); store<uint32_t>(r+0x14u,0u);
    return p275(o);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1e9cb8; cluster C03184
// Create two indexed clones and initialize their matrices.
gptr<void> Game_CreatePairTask_C03184(gptr<void> parent,gptr<void> other,int64_t index)
{
    ::ga2::GuestFrame f(0x60u);
    save275(f,0x10u,w114::kS0+0u); save275(f,0x18u,w114::kS0+1u); save275(f,0x20u,w114::kS0+2u); save275(f,0x28u,w114::kS0+3u); save275(f,0x30u,w114::kS0+4u); save275(f,0x38u,w114::kS0+5u); save275(f,0x40u,w114::kS0+6u);
    save275(f,0x48u,w114::kRa); saveF275(f,0x50u,20);
    const uint32_t o=base275(l275.h84);
    store<uint32_t>(other.addr+0x228u,0u); store<uint32_t>(other.addr+0x398u,1u);
    const uint32_t src=static_cast<uint32_t>(index);
    for(uint32_t i=0;i<3;++i) {
        const uint32_t v=load<uint32_t>(src+0x30u+i*4u);
        store<uint32_t>(o+0x70u+i*4u,v);
    }
    store<uint32_t>(o+0x70u,load<uint32_t>(src+0x30u));
    store<uint32_t>(o+0x74u,load<uint32_t>(src+0x34u));
    store<uint32_t>(o+0x78u,load<uint32_t>(src+0x38u));
    store<uint32_t>(o+0x7cu,load<uint32_t>(src+0x30u));
    store<uint32_t>(o+0x80u,load<uint32_t>(src+0x34u));
    store<uint32_t>(o+0x84u,load<uint32_t>(src+0x38u));
    store<uint32_t>(o+0x84u,parent.addr);
    store<uint32_t>(o+0x90u,other.addr); store<uint32_t>(o+0x94u,src);
    store<uint32_t>(o+0x9cu,0u); store<uint32_t>(o+0xa8u,0u); store<uint32_t>(o+0xacu,0u);
    ::ga2::vu0::sqc2(o+0xa0u,::ga2::vu0::reg(0));
    const uint32_t game=load<uint32_t>(l275.game);
    const uint32_t table=load<uint32_t>(game+0x728u);
    const uint32_t a=Common_CloneModel_C00641(p275(game+0x734u),p275(load<uint32_t>(table+0x1c4u))).addr;
    store<uint32_t>(o+0x68u,a);
    Axl_SetFloat_4(p275(load<uint32_t>(a+4u)),0.f); Axl_SetWord_0(p275(load<uint32_t>(a+4u)),1u);
    const uint32_t b=Common_CloneModel_C00641(p275(game+0x734u),p275(load<uint32_t>(table+0x1c8u))).addr;
    store<uint32_t>(o+0x6cu,b);
    Axl_SetFloat_4(p275(load<uint32_t>(b+4u)),0.f); Axl_SetWord_0(p275(load<uint32_t>(b+4u)),1u);
    identity275(a+0x10u); identity275(b+0x10u); identity275(o+0xd0u);
    store<uint32_t>(o+0xa0u,2u);
    const uint32_t shared=load<uint32_t>(0x517c78u);
    for(unsigned i=0;i<4;++i) store<uint32_t>(o+0xc0u+i*4u,shared);
    const auto c=Game_NewIndexedCloneSprite_C02404(0x70,src,1u,0u,0.f,0.f,0.f);
    for(unsigned i=0;i<3;++i) store<uint32_t>(f.addr()+4u*i,load<uint32_t>(o+0x70u+4u*i));
    store<uint32_t>(f.addr()+0xcu,0x3f800000u);
    (void)Game_CreateVoiceObject_C01866(p275(0x9eu),f.addr(),c);
    arm275(o,0x1e89a8u);
    store<uint32_t>(o+0x110u,1u);
    (void)parent;
    return p275(o);
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x193ac8, eigou-1 0x199168, eigou-2 0x194628; cluster C02238
// Copy source coordinates and the six floating arguments into a parameter task.
gptr<void> Game_CreateParamTask_C02238(gptr<void> parent,gptr<void> source,uint64_t tag)
{
    ::ga2::GuestFrame f(0x80u);
    save275(f,0x10u,w114::kS0+0u); save275(f,0x18u,w114::kS0+1u); save275(f,0x20u,w114::kS0+2u); save275(f,0x28u,w114::kS0+3u); save275(f,0x30u,w114::kS0+4u);
    save275(f,0x38u,w114::kRa);
    float vals[6];
    saveF275(f,0x48u,21u); saveF275(f,0x50u,22u); saveF275(f,0x58u,23u); saveF275(f,0x60u,24u); saveF275(f,0x68u,25u); saveF275(f,0x70u,26u);
    for(unsigned i=0;i<6;++i) vals[i]=::ga2::g_env.ctx->f[12u+i];
    saveF275(f,0x40u,20);
    const uint32_t o=base275(l275.h38,0x8du), r=load<uint32_t>(o+0x60u);
    store<uint32_t>(r+0x20u,l275.draw38); store<uint32_t>(r+0x24u,o);
    for(uint32_t i=0;i<3;++i) {
        store<float>(o+0x64u+i*4u,vals[i]);
        store<float>(o+0x70u+i*4u,vals[i]);
        store<float>(o+0x7cu+i*4u,vals[i+3]);
        store<float>(f.addr()+i*4u,vals[i]);
    }
    store<uint32_t>(f.addr()+0x0cu,0x3f800000u);
    store<float>(o+0x88u,0.f);
    const int32_t n=load<int32_t>(source.addr+0x2cu);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t timeOff=0x21cu, factorOff=0x2e0u;
#else
    constexpr uint32_t timeOff=0x210u, factorOff=0x2ccu;
#endif
    const float t=static_cast<float>(n)*load<float>(parent.addr+factorOff);
    (void)tag;
    store<uint32_t>(o+0x90u,source.addr); store<uint32_t>(o+0x8cu,parent.addr);
    store<uint32_t>(parent.addr+timeOff,load<uint32_t>(parent.addr+timeOff)-static_cast<uint32_t>(::ga2::cvtWS(t)));
    store<uint32_t>(r+0x18u,1u); store<uint32_t>(r+0x10u,1u); store<uint32_t>(r+0x14u,0u);
    Game_UpdateVoiceReference_C01873(p275(load<uint32_t>(source.addr+0x58u)),f.addr());
    return p275(o);
}
#endif
GA2_END_DISC_NS
