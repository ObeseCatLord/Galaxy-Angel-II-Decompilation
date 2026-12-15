// Synthetic access, return, and direct-entry checks for the D5 leaf accessors.
#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>
#include <bit>
#include <array>
#include <cstring>
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
namespace
{
uint64_t reg(const R5900Context &ctx, unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n])); }
R5900Context &enter(uint32_t pc)
{
    auto &ctx = installContext();
    ctx.pc = pc;
    ctx.branch_pc = 0xdeadbeefu;
    ctx.in_delay_slot = true;
    ::ga2::abi::setScalarReg(ctx.r[31], 0x00123450u);
    return ctx;
}
void returned(const R5900Context &ctx, uint32_t entry)
{
    GA2T_CHECK(ctx.branch_pc == entry);
    GA2T_CHECK(ctx.pc == 0x00123450u);
    GA2T_CHECK(!ctx.in_delay_slot);
}
}
int runShortD5Tests()
{
    const int before = counters().failures;
    installArena();
    const auto previousEnv = ::ga2::g_env;
    PS2Runtime runtime;
    runtime.eeScheduler().reset(::ga2::g_arena, installContext());
    ::ga2::g_env.runtime = &runtime;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t object = 0x00110000u;
    for (uint32_t i=0;i<8;i++)
    {
        const uint32_t value = i==0 ? 0u : (0x80000000u + i*0x10203u);
        ::ga2::store<uint32_t>(object+0x160u,value);
        auto &ctx=enter(kAddr_Game_GetWord160_C07274);
        GA2T_CHECK(Game_GetWord160_C07274(::ga2::gptr<void>(object))==value);
        GA2T_CHECK(reg(ctx,2)==static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        returned(ctx,kAddr_Game_GetWord160_C07274);
    }
    for (uint32_t i=0;i<8;i++)
    {
        const uint32_t value = i*0x10204081u;
        auto &ctx=enter(kAddr_Game_SetWord6F4_C07275);
        Game_SetWord6F4_C07275(::ga2::gptr<void>(object),value);
        GA2T_CHECK(::ga2::load<uint32_t>(object+0x6f4u)==value);
        returned(ctx,kAddr_Game_SetWord6F4_C07275);
    }
    for (uint32_t i=0;i<8;i++)
    {
        const uint32_t bits = i==0 ? 0u : (0x3f000000u+i*0x10000u);
        ::ga2::store<uint32_t>(object+0xae8u,bits);
        auto &ctx=enter(kAddr_Game_GetFloatAE8_C07279);
        GA2T_CHECK(Game_GetFloatAE8_C07279(::ga2::gptr<void>(object))==std::bit_cast<float>(bits));
        GA2T_CHECK(ctx.f[0]==std::bit_cast<float>(bits));
        returned(ctx,kAddr_Game_GetFloatAE8_C07279);
    }
#endif

    // Eight signed LEB128 shapes, including the positive and negative boundaries and a five-byte value.
    {
        constexpr uint32_t input=0x00118000u, output=0x00118100u;
        const std::array<std::array<uint8_t,5>,8> bytes{{
            {{0x00,0,0,0,0}}, {{0x7f,0,0,0,0}}, {{0x3f,0,0,0,0}}, {{0x40,0,0,0,0}},
            {{0x80,0x01,0,0,0}}, {{0xff,0x7f,0,0,0}}, {{0x80,0x7e,0,0,0}},
            {{0xff,0xff,0xff,0xff,0x07}}
        }};
        const std::array<uint32_t,8> lengths{{1,1,1,1,2,2,2,5}};
        const std::array<uint32_t,8> expected{{0,0xffffffffu,63,0xffffffc0u,128,0xffffffffu,0xffffff00u,0x7fffffffu}};
        for (unsigned i=0;i<8;i++)
        {
            for (unsigned j=0;j<5;j++) ::ga2::store<uint8_t>(input+j,bytes[i][j]);
            ::ga2::store<uint32_t>(output,0xdeadbeefu);
            auto &ctx=enter(kAddr_Common_DecodeSleb128_C05553);
            ::ga2::abi::setScalarReg(ctx.r[4],0xfedcba9800118000ull);
            ::ga2::abi::setScalarReg(ctx.r[5],0xabcdef0100118100ull);
            const auto end=Common_DecodeSleb128_C05553(::ga2::gptr<const uint8_t>(input),::ga2::gptr<uint32_t>(output));
            GA2T_CHECK(end.addr==input+lengths[i]);
            GA2T_CHECK(::ga2::load<uint32_t>(output)==expected[i]);
            GA2T_CHECK(reg(ctx,2)==static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(input+lengths[i]))));
            GA2T_CHECK(reg(ctx,4)==static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(input+lengths[i]))));
            GA2T_CHECK(reg(ctx,5)==0xabcdef0100118100ull);
            GA2T_CHECK(reg(ctx,7)==lengths[i]*7u);
            GA2T_CHECK(reg(ctx,8)==static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(expected[i]))));
            GA2T_CHECK(ctx.branch_pc==kAddr_Common_DecodeSleb128_C05553+0x50u && ctx.pc==0x00123450u && !ctx.in_delay_slot);
        }
    }

    // C04215 has distinct 0x38-byte (Zettai/Mugen-2) and 0x40-byte record layouts.
    {
        constexpr uint32_t object=0x00130000u, records=0x00134000u;
        for (unsigned i=0;i<8;i++)
        {
            const bool disabled=i==0;
            const bool full=(i==1 || i==6);
            const uint32_t count=full?3u:(i==7?2u:0u), capacity=3u;
            const uint64_t marker=disabled?0ull:((i==7?0x100000000ull:0ull) | (0x80000001u+i*17u));
            const uint32_t payload=0x12340000u+i;
            ::ga2::store<uint32_t>(object+0x58u,records);
            ::ga2::store<uint32_t>(object+0x5cu,capacity);
            ::ga2::store<uint32_t>(object+0x60u,count);
            for(unsigned j=0;j<0x50;j+=4) ::ga2::store<uint32_t>(records+j,0xccccccccu);
            auto &ctx=enter(kAddr_Game_AppendStaffrollAxlRecord_C04215);
            const uint64_t objectRaw=0xfeedface00000000ull|object;
            const uint64_t payloadRaw=0xabcdef0100000000ull|payload;
            ::ga2::abi::setScalarReg(ctx.r[4],objectRaw);
            ::ga2::abi::setScalarReg(ctx.r[5],marker);
            ::ga2::abi::setScalarReg(ctx.r[6],payloadRaw);
            ::ga2::abi::setScalarReg(ctx.r[2],0x1234567800000002ull);
            ::ga2::abi::setScalarReg(ctx.r[9],0xabcdef0123456789ull);
            std::array<float,7> fs{{float(i+1),float(i+2),float(i+3),float(i+4),float(i+5),float(i+6),float(i+7)}};
            for(unsigned j=0;j<7;j++) ctx.f[12+j]=fs[j];
            Game_AppendStaffrollAxlRecord_C04215(::ga2::gptr<void>(object),marker,payload,
                                                  fs[0],fs[1],fs[2],fs[3],fs[4],fs[5],fs[6]);
            const bool appended=!disabled&&!full;
            GA2T_CHECK(::ga2::load<uint32_t>(object+0x60u)==count+(appended?1u:0u));
            if (appended)
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                const uint32_t off=count*56u;
                GA2T_CHECK(::ga2::load<uint32_t>(records+off)==static_cast<uint32_t>(marker));
                GA2T_CHECK(::ga2::load<uint32_t>(records+off+8u)==payload);
                GA2T_CHECK(::ga2::load<float>(records+off+4u)==fs[0]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x28u)==fs[1]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x2cu)==fs[2]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x30u)==fs[3]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x34u)==fs[4]);
#else
                const uint32_t off=count*64u;
                GA2T_CHECK(::ga2::load<uint32_t>(records+off)==static_cast<uint32_t>(marker));
                GA2T_CHECK(::ga2::load<uint32_t>(records+off+8u)==payload);
                GA2T_CHECK(::ga2::load<float>(records+off+4u)==fs[0]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x28u)==fs[1]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x2cu)==fs[2]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x30u)==fs[3]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x34u)==fs[4]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x38u)==fs[5]);
                GA2T_CHECK(::ga2::load<float>(records+off+0x3cu)==fs[6]);
#endif
            }
            uint32_t branchOffset=0x5cu;
            if (disabled)
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                branchOffset=4u;
#else
                branchOffset=0u;
#endif
                GA2T_CHECK(reg(ctx,2)==0x1234567800000002ull);
            }
            else
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                branchOffset=0x18u;
                if (full) GA2T_CHECK(reg(ctx,5)==0x15u); // delay-slot subu: (count<<3)-count.
#else
                branchOffset=0x10u;
                if (full) GA2T_CHECK(reg(ctx,8)==192u); // delay-slot sll: count<<6.
#endif
            }
            GA2T_CHECK(ctx.branch_pc==kAddr_Game_AppendStaffrollAxlRecord_C04215+branchOffset);
            GA2T_CHECK(ctx.pc==0x00123450u && !ctx.in_delay_slot);
            GA2T_CHECK(reg(ctx,9)==0xabcdef0123456789ull);
            GA2T_CHECK(reg(ctx,7)==objectRaw);
            if (appended)
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                GA2T_CHECK(reg(ctx,8)==marker);
#else
                GA2T_CHECK(reg(ctx,5)==marker);
#endif
                GA2T_CHECK(reg(ctx,6)==payloadRaw);
            }
            if (!appended) GA2T_CHECK(::ga2::load<uint32_t>(records)==0xccccccccu);
            for(unsigned j=0;j<7;j++) GA2T_CHECK(ctx.f[12+j]==fs[j]);
        }
    }
    ::ga2::g_env=previousEnv;
    GA2T_CHECK(counters().failures==before);
    return 0;
}
GA2T_REGISTER(runShortD5Tests);
}
GA2_END_DISC_NS
