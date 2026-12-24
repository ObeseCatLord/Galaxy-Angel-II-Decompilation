// Model and effect creation from a transformed point or matrix (the three later discs).
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t root322=0x2d2b40u, sys322=0x2e8fbcu, firstType=0x33u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t root322=0x2e0bc0u, sys322=0x2f7070u, firstType=0x3du;
#else
    constexpr uint32_t root322=0x2d3bc0u, sys322=0x2ea06cu, firstType=0x33u;
#endif
    uint64_t sx322(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void save322(const ::ga2::GuestFrame &f, uint32_t off, unsigned reg)
    {
        store<uint32_t>(f.addr()+off,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[reg]));
    }
    void saveRandom322(const ::ga2::GuestFrame &f)
    {
        for (unsigned i=0;i<4;++i) {
            w114::save(f,0x10u+8u*i,16u+i);
            save322(f,0x38u+8u*i,20u+i);
        }
        w114::save(f,0x30u,31u);
    }
    void randomPoint322(const ::ga2::GuestFrame &f,uint32_t config,uint32_t source,uint32_t zOffset)
    {
        const float scale=load<float>(source+0x1cu), z=load<float>(source+zOffset);
        const float half=scale*0.5f, divisor=::ga2::floatFromBits(0x4effffffu);
        const float x=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),divisor)*scale-half;
        store<float>(f.addr(),x);
        const float y=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),divisor)*scale-half;
        store<float>(f.addr()+4u,y); store<float>(f.addr()+8u,z); store<uint32_t>(f.addr()+12u,0u);
        namespace vu=::ga2::vu0;
        const uint32_t m=load<uint32_t>(config+4u);
        const auto a=vu::lqc2(m), b=vu::lqc2(m+16u), c=vu::lqc2(m+32u), d=vu::lqc2(m+48u);
        const auto v=vu::lqc2(f.addr());
        auto acc=vu::mula<vu::XYZW>(vu::acc(),a,vu::bc<0>(v));
        acc=vu::madda<vu::XYZW>(acc,b,vu::bc<1>(v));
        acc=vu::madda<vu::XYZW>(acc,c,vu::bc<2>(v));
        const auto result=vu::madd<vu::XYZW>(vu::reg(9),acc,d,vu::bc<3>(v));
        vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d); vu::set(8,v); vu::set(9,result); vu::setAcc(acc);
        vu::sqc2(f.addr(),result);
    }
    void clone322(uint32_t tag,uint32_t config)
    {
        (void)Game_NewIndexedCloneSprite_C02404(static_cast<int32_t>(tag),sx322(load<uint32_t>(config+4u)),
                                                1u,0u,0.f,0.f,0.f);
    }
    void finish322(uint32_t self,uint32_t voice,uint32_t group)
    {
        const uint32_t target=self+0x190u;
        const uint32_t root=load<uint32_t>(root322), sys=load<uint32_t>(sys322);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t index=load<uint32_t>(sys+0x4f0u);
#else
        const uint32_t index=load<uint32_t>(sys+0x450u);
#endif
        const uint32_t item=load<uint32_t>(load<uint32_t>(root+0xcu)+4u*index);
        Game_QueueModelPair_C01837(gptr<void>(item),static_cast<int32_t>(group),sx322(target));
        Game_UpdateVoiceReference_C01873(gptr<void>(voice),sx322(target));
    }
}

// orig mugen-1 0x18b5b0, eigou-1 0x190c48, eigou-2 0x18c0d0; cluster C02158
// Transform a randomized point, create the model and sprite in the order selected by the jump table.
void Game_CreateRandomPointModel_C02158(gptr<void> self,gptr<void> config,gptr<void> source)
{
    ::ga2::GuestFrame f(0x60u); saveRandom322(f);
    randomPoint322(f,config.addr,source.addr,0x18u);
    const uint32_t type=load<uint32_t>(self.addr+0x168u);
    const uint32_t slot=type-firstType;
    auto model=[&](int64_t index) {
        const uint32_t m=load<uint32_t>(config.addr+4u);
        (void)Game_CreateModelAtValues_C03028(source,self,index,
            load<float>(m+0x30u),load<float>(m+0x34u),load<float>(m+0x38u),
            load<float>(f.addr()),load<float>(f.addr()+4u),load<float>(f.addr()+8u));
    };
    // ELF tables: 33..38 (3d..42 on eigou-1) -> default, default, default, model first, sprite first, default.
    if (slot==3u) { model(0x34); clone322(0x36u,config.addr); }
    else { clone322(slot==4u?0x2cu:0x2au,config.addr); model(-1); }
    finish322(self.addr,load<uint32_t>(source.addr+0x30u),9u);
}

// orig mugen-1 0x18b000, eigou-1 0x190698, eigou-2 0x18bb20; cluster C02153
// Create a vector task from the transformed point, then the sprite and voice reference.
void Game_CreateRandomPointVector_C02153(gptr<void> self,gptr<void> config,gptr<void> source)
{
    ::ga2::GuestFrame f(0x60u); saveRandom322(f);
    randomPoint322(f,config.addr,source.addr,0x14u);
    const uint32_t m=load<uint32_t>(config.addr+4u);
    (void)Game_CreateVectorTask_C02994(source.addr,self.addr,
        load<float>(m+0x30u),load<float>(m+0x34u),load<float>(m+0x38u),
        load<float>(f.addr()),load<float>(f.addr()+4u),load<float>(f.addr()+8u));
    clone322(0x2au,config.addr);
    finish322(self.addr,load<uint32_t>(source.addr+0x20u),9u);
}

// orig mugen-1 0x18b188, eigou-1 0x190820, eigou-2 0x18bca8; cluster C02154
// Create a matrix task and its sprite, then queue the pair.
void Game_CreateMatrixAndSprite_C02154(gptr<void> self,gptr<void> config,gptr<void> source)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,16u,18u); w114::save(f,24u,31u);
    (void)Game_CreateMatrixTask_C03001(source,self.addr,::ga2::gptr<void>(load<uint32_t>(config.addr+4u)));
    clone322(0x31u,config.addr);
    finish322(self.addr,load<uint32_t>(source.addr+0x14u),11u);
}

// orig mugen-1 0x18b818, eigou-1 0x190eb0, eigou-2 0x18c338; cluster C02159
// Create the owned effect with the supplied matrix, then its sprite.
void Game_CreateOwnedAndSprite_C02159(gptr<void> self,gptr<void> config,gptr<void> source)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,16u,18u); w114::save(f,24u,31u);
    (void)Game_NewOwnedEffect_C03034(source,self,::ga2::gptr<float>(load<uint32_t>(config.addr+4u)));
    clone322(0x31u,config.addr);
    finish322(self.addr,load<uint32_t>(source.addr+0x28u),11u);
}
#endif
GA2_END_DISC_NS
