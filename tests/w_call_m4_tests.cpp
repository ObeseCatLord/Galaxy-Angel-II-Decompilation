#include "ga2gen.h"
#include "test_support.h"
#include "ga2/abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t self = 0x00900000u;
        constexpr uint32_t child = 0x00b00000u;
        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        uint32_t get32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }
        uint64_t reg64(const R5900Context &ctx, unsigned n)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n]));
        }
        void set64(R5900Context &ctx, unsigned n, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[n], static_cast<int64_t>(value));
        }
        void set32(R5900Context &ctx, unsigned n, uint32_t value)
        {
            set64(ctx, n, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        }
        uint32_t gameGlobal()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x002e8fbcu;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x002ce58cu;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x002f7070u;
#else
            return 0x002ea06cu;
#endif
        }
        uint32_t initEnd()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return 0x7a0u;
#elif GA2_DISC_IS(EIGOU_1)
            return 0xe44u;
#else
            return 0xc58u;
#endif
        }
        uint32_t flagWords()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x002b68d8u;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x002d2dd8u;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x002b83d8u;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x002e0e58u;
#else
            return 0x002d3e58u;
#endif
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void testC071Wrappers()
        {
            installArena();
            ::ga2::g_env.ctx = nullptr;
            put32(gameGlobal(), self);
            std::memset(mem(self), 0xa5, 0x1000u);
            Game_InitModelColorCache_C07165();
            const uint32_t end = self + 0x7b0u;
            for (unsigned i = 0; i < 4u; ++i)
            {
                GA2T_CHECK(get32(end - i * 4u) == 1u);
                GA2T_CHECK(get32(end + 0x10u - i * 4u) == 1u);
            }
            GA2T_CHECK(get32(flagWords()) == 1u);

            put32(self + 0x7b0u, 0x12345678u);
            put32(self + 0x7c0u, 0x12345678u);
            Game_ClearModelColorCache_C07166();
            GA2T_CHECK(get32(flagWords()) == 0u);
            for (unsigned i = 0; i < 4u; ++i) {
                GA2T_CHECK(get32(self + 0x7b0u - i * 4u) == 0u);
                GA2T_CHECK(get32(self + 0x7c0u - i * 4u) == 0u);
            }

            Game_ClearModelColorRecords_C07156();
            GA2T_CHECK(get32(flagWords()) == 0u);
        }
#endif

        void testC02853()
        {
            installArena();
            ::ga2::g_env.ctx = nullptr;
            put32(gameGlobal(), self);
            std::memset(mem(self), 0x5a, 0x2000u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t link = GA2_DISC_IS(EIGOU_1) ? 0x5e0u : 0x540u;
            put32(self + link, child);
            std::memset(mem(child), 0x3c, 0x1000u);
#endif
            Game_InitModelColorRecords_C02853();
            GA2T_CHECK(get32(self + initEnd()) == 1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(get32(self + initEnd() - 33u * 4u) == 1u);
#else
            GA2T_CHECK(get32(self + initEnd() - 38u * 4u) == 1u);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(get32(self + 0x7b0u) == 1u);
            GA2T_CHECK(get32(self + 0x7c0u) == 1u);
#else
            GA2T_CHECK(get32(child + 0x468u) == 1u);
            GA2T_CHECK(get32(child + 0x468u - 0x26u * 4u) == 1u);
#endif
            GA2T_CHECK(get32(flagWords()) == 1u);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testC02854()
        {
            installArena();
            ::ga2::g_env.ctx = nullptr;
            put32(gameGlobal(), self);
            constexpr uint32_t link = GA2_DISC_IS(EIGOU_1) ? 0x5e0u : 0x540u;
            std::memset(mem(self), 0x6b, 0x2000u);
            put32(self + link, child);
            std::memset(mem(child), 0x7c, 0x1000u);
            Game_ClearModelColorRecords_C02854();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t record=0xe44u, tail=0xe54u, small=0xe64u;
#else
            constexpr uint32_t record=0xc58u, tail=0xc68u, small=0xc78u;
#endif
            for (unsigned i=0;i<=0x26u;++i) GA2T_CHECK(get32(self+record-i*4u)==0u);
            for (unsigned i=0;i<4u;++i) {
                GA2T_CHECK(get32(self+tail-i*4u)==0u);
                GA2T_CHECK(get32(self+small-i*4u)==0u);
            }
            GA2T_CHECK(get32(child+0x468u)==0u);
            GA2T_CHECK(get32(child+0x468u-0x26u*4u)==0u);
        }
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testC01447()
        {
            installArena();
            const uint32_t selfAddr = self + 0x1000u, otherAddr = child + 0x1000u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t otherOff = 0x1f8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t otherOff = 0x258u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t otherOff = 0x1f4u;
#endif
            const int64_t modes[]{0,1,2,-1,3,0,1,0x100000001ll};
            for (unsigned i=0;i<8u;++i)
            {
                auto &ctx=installContext();
                ctx=R5900Context{};
                ctx.pc=kAddr_Game_ApplySceneWord_C01447;
                ctx.branch_pc=0xdeadbeefu;
                set64(ctx,29u,0x00101000u);
                set64(ctx,31u,0x8877665544332210ull);
                set64(ctx,16u,0xabcdef0123456789ull);
                set64(ctx,4u,selfAddr); set64(ctx,5u,otherAddr); set64(ctx,6u,static_cast<uint64_t>(modes[i]));
                put32(selfAddr+0x1cu,0x10203040u+i);
                put32(selfAddr+0x24u,0xaaaaaaaa);
                put32(otherAddr+otherOff, i==3u ? 0x80000005u : 0x50607080u+i);
                Game_ApplySceneWord_C01447(gptr<void>(selfAddr),gptr<void>(otherAddr),modes[i]);
                if(modes[i]==1) GA2T_CHECK(get32(selfAddr+0x24u)==0x10203040u+i);
                else if(modes[i]==0) GA2T_CHECK(get32(selfAddr+0x24u)==get32(otherAddr+otherOff));
                else GA2T_CHECK(get32(selfAddr+0x24u)==0xaaaaaaaau);
                GA2T_CHECK(reg64(ctx,29u)==0x00101000u);
                GA2T_CHECK(reg64(ctx,31u)==0x8877665544332210ull);
                GA2T_CHECK(reg64(ctx,16u)==0xabcdef0123456789ull);
                GA2T_CHECK(reg64(ctx,4u)==otherAddr);
                GA2T_CHECK(reg64(ctx,6u)==static_cast<uint64_t>(modes[i]));
                GA2T_CHECK(::ga2::load<uint64_t>(0x00100ff0u)==0xabcdef0123456789ull);
                GA2T_CHECK(::ga2::load<uint64_t>(0x00100ff8u)==0x8877665544332210ull);
                GA2T_CHECK(ctx.pc==0x44332210u);
                GA2T_CHECK(ctx.branch_pc==kAddr_Game_ApplySceneWord_C01447+0x50u);
                GA2T_CHECK(!ctx.in_delay_slot);
                GA2T_CHECK(static_cast<uint32_t>(reg64(ctx,3u))==(modes[i]<2?1u:0u));
            }
            ::ga2::g_env.ctx=nullptr;
        }
#endif
    }

    int runWCallM4()
    {
        const int before=counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testC071Wrappers();
#endif
        testC02853();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testC02854();
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testC01447();
#endif
        return counters().failures-before;
    }
    GA2T_REGISTER(runWCallM4);
}
GA2_END_DISC_NS
