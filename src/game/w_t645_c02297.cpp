#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
constexpr uint32_t kOwnerRoot645[5] = {0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
constexpr uint32_t kTwoPi645 = 0x40c90fdau;
constexpr uint32_t kRandScale645 = 0x4effffffu;
constexpr uint32_t kPi645 = 0x40490fdau;
constexpr uint32_t kAfterCreate645[5] = {0x00189b08u,0x00197138u,0x0018b5a8u,0x0019c7e8u,0x00197c98u};
}

// orig zettai 0x189a98, mugen-1 0x1970c8, mugen-2 0x18b538, eigou-1 0x19c778, eigou-2 0x197c28; cluster C02297
// Creates a model from path, installs translation and random Euler angles, builds its scaled rotation matrix, and marks large scale.
void C02297(gptr<void> self, gptr<const char> path, float x, float y, float z, float scale)
{
    const uint64_t callerRa = w114::reg(w114::kRa);
    const float f20 = ::ga2::g_env.ctx->f[20];
    const float f21 = ::ga2::g_env.ctx->f[21];
    const float f22 = ::ga2::g_env.ctx->f[22];
    const float f23 = ::ga2::g_env.ctx->f[23];
    const float f24 = ::ga2::g_env.ctx->f[24];
    const float f25 = ::ga2::g_env.ctx->f[25];
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame,0x00u,w114::kS0);
        w114::save(frame,0x08u,w114::kS1);
        w114::save(frame,0x10u,w114::kRa);
        ::ga2::store<uint32_t>(frame.addr()+0x18u,::ga2::bitsOfFloat(f20));
        ::ga2::store<uint32_t>(frame.addr()+0x20u,::ga2::bitsOfFloat(f21));
        ::ga2::store<uint32_t>(frame.addr()+0x28u,::ga2::bitsOfFloat(f22));
        ::ga2::store<uint32_t>(frame.addr()+0x30u,::ga2::bitsOfFloat(f23));
        ::ga2::store<uint32_t>(frame.addr()+0x38u,::ga2::bitsOfFloat(f24));
        ::ga2::store<uint32_t>(frame.addr()+0x40u,::ga2::bitsOfFloat(f25));

        const gptr<void> modelSlot(self.addr+0x60u);
        ::ga2::store<uint32_t>(modelSlot.addr,0u);
        const uint32_t owner=::ga2::load<uint32_t>(::ga2::load<uint32_t>(kOwnerRoot645[GA2_DISC])+4u);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],kAfterCreate645[GA2_DISC]);
        const uint32_t model=C00419(gptr<void>(owner),path,0u).addr;
        ::ga2::store<uint32_t>(modelSlot.addr,model);
        ::ga2::store<uint32_t>(model+0x7cu,0x3f800000u);
        ::ga2::store<float>(model+0x70u,x);
        ::ga2::store<float>(model+0x74u,y);
        ::ga2::store<float>(model+0x78u,z);
        ::ga2::store<uint32_t>(model+0x64u,0u);
        ::ga2::store<uint32_t>(model+0x68u,0u);

        const float angles[3] = {
            ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())) * ::ga2::floatFromBits(kTwoPi645), ::ga2::floatFromBits(kRandScale645)) - ::ga2::floatFromBits(kPi645),
            ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())) * ::ga2::floatFromBits(kTwoPi645), ::ga2::floatFromBits(kRandScale645)) - ::ga2::floatFromBits(kPi645),
            ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())) * ::ga2::floatFromBits(kTwoPi645), ::ga2::floatFromBits(kRandScale645)) - ::ga2::floatFromBits(kPi645)};
        ::ga2::store<float>(model+0x80u,angles[0]);
        ::ga2::store<float>(model+0x84u,angles[1]);
        ::ga2::store<uint32_t>(model+0xdcu,1u);
        ::ga2::store<float>(model+0x88u,angles[2]);

        const uint32_t matrix=model+0x90u;
        for (uint32_t i=0;i<16u;++i)
            ::ga2::store<uint32_t>(matrix+i*4u, (i==0u||i==5u||i==10u||i==15u)?0x3f800000u:0u);
        ::ga2::store<float>(matrix,::ga2::load<float>(matrix)*scale);
        ::ga2::store<float>(matrix+0x14u,::ga2::load<float>(matrix+0x14u)*scale);
        ::ga2::store<float>(matrix+0x28u,::ga2::load<float>(matrix+0x28u)*scale);
        sceVu0RotMatrix(gptr<float>(matrix),gptr<float>(matrix),gptr<float>(model+0x80u));
        sceVu0TransMatrix(gptr<float>(matrix),gptr<float>(matrix),gptr<float>(model+0x70u));
        if (scale>3.0f)
            ::ga2::store<uint32_t>(model+0xe8u,1u);
    }
    ::ga2::g_env.ctx->f[20]=f20; ::ga2::g_env.ctx->f[21]=f21; ::ga2::g_env.ctx->f[22]=f22;
    ::ga2::g_env.ctx->f[23]=f23; ::ga2::g_env.ctx->f[24]=f24; ::ga2::g_env.ctx->f[25]=f25;
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],callerRa);
}
GA2_END_DISC_NS
