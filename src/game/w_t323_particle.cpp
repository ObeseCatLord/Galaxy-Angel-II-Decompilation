#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace
{
    constexpr uint32_t particleKeys323[]{0x2e4ee8,0x3025b8,0x2e6b88,0x310d30,0x3039e8};
}

// orig zettai 0x1db768, mugen-1 0x1f3e08, mugen-2 0x1dd210, eigou-1 0x1fe140, eigou-2 0x1f49e8; cluster C03523
// Read particle position, colors, curves and texture from the open index section.
void Game_LoadParticleParameters_C03523(gptr<CIdxRead> reader,gptr<void> self)
{
    ::ga2::GuestFrame f(0x90);
    for(unsigned i=0;i<8;++i) w114::save(f,0x30+8*i,16+i);
    w114::save(f,0x70,30); w114::save(f,0x78,31);
    store<uint32_t>(f.addr()+0x80,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    struct Restore { uint32_t p; ~Restore() { ::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(p)); } } restore{f.addr()+0x80};
    const uint32_t k=particleKeys323[GA2_DISC], p=self.addr;
    (void)CIdxRead_GetFloatsFromKey_C00266(reader,gptr<const char>(k),f.ptr<float>(0),3);
    store<uint16_t>(p+0x90,0);
    for(unsigned i=0;i<3;++i) store<uint32_t>(p+4*i,load<uint32_t>(f.addr()+4*i));
    auto fmt=[&](uint32_t key,uint32_t i) {
        (void)Libc_sprintf_C05663(f.ptr<char>(0x10),gptr<const char>(key),i,0,0,0,0,0,0,0,0,0,0,0,0,0);
    };
    auto fl=[&](uint32_t key) { return CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(key),0.0f); };
    const float scale=::ga2::floatFromBits(0x3b808080);
    ::ga2::g_env.ctx->f[20]=scale;
    for(uint32_t i=0;i<4;++i) {
        fmt(k+8,i);
        if(CIdxRead_GetIntsFromKey(reader,f.ptr<const char>(0x10),f.ptr<int32_t>(0x20),4)!=4) break;
        for(unsigned j=0;j<4;++j)
            store<float>(p+0x10+i*0x10+j*4,static_cast<float>(load<int32_t>(f.addr()+0x20+4*j))*scale);
        fmt(k+0x10,i);
        store<float>(p+0x70+i*4,fl(f.addr()+0x10));
        store<uint16_t>(p+0x90,static_cast<uint16_t>(load<uint16_t>(p+0x90)+1));
    }
    store<uint16_t>(p+0x92,0);
    for(uint32_t i=0;i<4;++i) {
        fmt(k+0x20,i);
        if(CIdxRead_GetFloatsFromKey_C00266(reader,f.ptr<const char>(0x10),f.ptr<float>(0),2)!=2) break;
        store<uint32_t>(p+0x50+i*8,load<uint32_t>(f.addr()));
        store<uint32_t>(p+0x54+i*8,load<uint32_t>(f.addr()+4));
        fmt(k+0x28,i);
        store<float>(p+0x80+i*4,fl(f.addr()+0x10));
        store<uint16_t>(p+0x92,static_cast<uint16_t>(load<uint16_t>(p+0x92)+1));
    }
    ::ga2::g_env.ctx->f[20]=0;
    store<float>(p+0x94,fl(k+0x38));
    float v=fl(k+0x40); store<float>(p+0x98,v*v);
    store<float>(p+0x9c,fl(k+0x48));
    store<float>(p+0xa0,fl(k+0x50));
    store<float>(p+0xa4,fl(k+0x60));
    v=fl(k+0x70); store<float>(p+0xa8,v-load<float>(p+0xa4));
    const auto name=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k+0x80),gptr<const char>(0));
    store<uint32_t>(p+0xac,C00191(name,0).addr);
}
GA2_END_DISC_NS
