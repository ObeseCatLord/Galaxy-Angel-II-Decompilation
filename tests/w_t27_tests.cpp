// Art-free synthetic coverage for the t27 leaf handlers; expected results follow the audited instruction words.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t27.h"
#include "test_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kObj = 0x00900000u;
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }

        void testEvents()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr int32_t base = 0x007f0000;
#else
            constexpr int32_t base = 0x00510000;
#endif
            struct Row { uint32_t address; int32_t (*fn)(int64_t,int64_t); };
            const Row rows[] = {
                {kData_Word_C04009_t27, Game_ClearWordByArgs_C04009}, {kData_Word_C04054_t27, Game_ClearWordByArgs_C04054},
                {kData_Word_C04070_t27, Game_ClearWordByArgs_C04070}, {kData_Word_C04078_t27, Game_ClearWordByArgs_C04078},
                {kData_Word_C04080_t27, Game_ClearWordByArgs_C04080}, {kData_Word_C04094_t27, Game_ClearWordByArgs_C04094},
                {kData_Word_C04117_t27, Game_ClearWordByArgs_C04117}, {kData_Word_C04132_t27, Game_ClearWordByArgs_C04132},
                {kData_Word_C04154_t27, Game_ClearWordByArgs_C04154}, {kData_Word_C04167_t27, Game_ClearWordByArgs_C04167}};
            for (const auto& row : rows)
            {
                installArena(); W32(row.address, 0x12345678u);
                GA2T_CHECK(row.fn(1, 0xfffe) == 1 && R32(row.address) == 0x12345678u);
                GA2T_CHECK(row.fn(2, 0xffff) == base && R32(row.address) == 0x12345678u);
                GA2T_CHECK(row.fn(1, 0xffff) == base && R32(row.address) == 0u);
                W32(row.address, 0xabcdef01u);
                GA2T_CHECK(row.fn(0x100000001ll, 0x10000ffffll) == 1 && R32(row.address) == 0xabcdef01u);
                GA2T_CHECK(row.fn(0x100000001ll, 0xffff) == base && R32(row.address) == 0xabcdef01u);
            }
        }

        void testHandlers()
        {
            installArena();
            Game_UpdateKeyedValues_C01450(gptr<void>(kObj), 5, 7, 0x11112222u);
            GA2T_CHECK(R32(kObj+0x10)==5 && R32(kObj+0x18)==7 && R32(kObj+0x1c)==0x11112222u);
            W32(kObj+0x10,5); W32(kObj+0x18,7); W32(kObj+0x1c,0x33333333u);
            Game_UpdateKeyedValues_C01450(gptr<void>(kObj),5,7,0x99999999u);
            GA2T_CHECK(R32(kObj+0x1c)==0x33333333u);
            W32(kObj+0x1c,0x33333333u); W32(kObj+0x10,4); W32(kObj+0x0c,5); W32(kObj+0x14,7);
            Game_UpdateKeyedValues_C01450(gptr<void>(kObj),5,7,0x55555555u);
            GA2T_CHECK(R32(kObj+0x10)==4 && R32(kObj+0x1c)==0x33333333u);
            W32(kObj+0x10,9); W32(kObj+0x18,12);
            Game_UpdateKeyedValues_C01450(gptr<void>(kObj),5,7,0x55555555u);
            GA2T_CHECK(R32(kObj+0x10)==5 && R32(kObj+0x18)==7 && R32(kObj+0x1c)==0x55555555u);
            Game_UpdateKeyedValues_C01450(gptr<void>(kObj),0x100000005ll,0x200000007ll,0x77777777u);
            GA2T_CHECK(R32(kObj+0x10)==5 && R32(kObj+0x18)==7 && R32(kObj+0x1c)==0x77777777u);
            W32(kObj+0x10,5); W32(kObj+0x18,7); W32(kObj+0x0c,5); W32(kObj+0x14,7);
            Game_UpdateKeyedValues_C01450(gptr<void>(kObj),5,0x200000007ll,0x88888888u);
            GA2T_CHECK(R32(kObj+0x10)==5 && R32(kObj+0x18)==7 && R32(kObj+0x1c)==0x88888888u);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            Game_SetScaledWordAt3D0_C01503(gptr<void>(kObj),-1,0xaabbccddu);
            GA2T_CHECK(R32(kObj+0x3cc)==0xaabbccddu);
            Game_SetScaledWordAt3D0_C01503(gptr<void>(kObj),0,0x11223344u);
            Game_SetScaledWordAt3D0_C01503(gptr<void>(kObj),3,0x55667788u);
            Game_SetScaledWordAt3D0_C01503(gptr<void>(kObj),0x40000000,0xdeadbeefu);
            GA2T_CHECK(R32(kObj+0x3d0)==0xdeadbeefu && R32(kObj+0x3dc)==0x55667788u);
#endif
            GA2T_CHECK(Game_ReturnArg0_C01605(0xfedcba9876543210ull)==0xfedcba9876543210ull);
            GA2T_CHECK(Game_Add100_C01608(0x7fffffff)==static_cast<int32_t>(0x800000ffu));
            GA2T_CHECK(Game_Add100_C01608(-256)==0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t off=0x7a0, count=34;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t off=0xe44, count=39;
#else
            constexpr uint32_t off=0xc58, count=39;
#endif
            fill(kObj+off-4*count, count*4+8, 0xa5);
            Game_InitWordBlock_C01743(gptr<void>(kObj));
            for(uint32_t i=0;i<count;i++) GA2T_CHECK(R32(kObj+off-4*i)==1);
            GA2T_CHECK(R32(kObj+off+4)==0xa5a5a5a5u && R32(kObj+off-4*count)==0xa5a5a5a5u);

            W32(kData_GamePtr_2cca6c_t27,kObj); W32(kObj+0x6f8,0xdeadbeefu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // per-disc pointed-object field offsets
            const uint32_t fieldOff=0x6f8;
#elif GA2_DISC_IS(EIGOU_1)
            const uint32_t fieldOff=0xd88;
#else
            const uint32_t fieldOff=0xb9c;
#endif
            W32(kObj+fieldOff,0xdeadbeefu);
            Game_SetObjectWord_C02905();
            GA2T_CHECK(R32(kObj+fieldOff)==1);
            Game_ClearObjectWord_C02906();
            GA2T_CHECK(R32(kObj+fieldOff)==0);
            {
                auto &ctx = installContext();
                ctx.pc = kAddr_Game_ClearObjectWord_C02906;
                W32(kData_GamePtr_2cca6c_t27, kObj);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t fieldOff = 0x6f8;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t fieldOff = 0xd88;
#else
                constexpr uint32_t fieldOff = 0xb9c;
#endif
                fill(kObj + fieldOff - 4, 12, 0xa5);
                Game_ClearObjectWord_C02906();
                GA2T_CHECK(R32(kObj + fieldOff) == 0);
                GA2T_CHECK(R32(kObj + fieldOff - 4) == 0xa5a5a5a5 && R32(kObj + fieldOff + 4) == 0xa5a5a5a5);
                GA2T_CHECK(ctx.branch_pc == kAddr_Game_ClearObjectWord_C02906 + 0xcu);
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == kObj);
                ctx.pc = 0;
            }
            fill(kObj,0x20,0xaa); Game_ClearThreeWords_C03262(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj+0xc)==0 && R32(kObj+4)==0 && R32(kObj+8)==0 && R32(kObj+0x10)==0xaaaaaaaa);
            GA2T_CHECK(Game_Return32_C03402()==0x20 && Game_Return32_C03494()==0x110 && Game_Return32_C03554()==0xc4 && Game_Return32_C03570()==0x244 && Game_Return32_C04148()==0x50);
            W32(kObj,0); Game_StoreLowWord64_C03782(gptr<void>(kObj),0xabcdef0198765432ull);
            GA2T_CHECK(R32(kObj)==0x98765432u && R32(kObj+4)==0);
            W32(kObj+0x124,0xabcdef01u); Game_StoreWord120_C03874(gptr<void>(kObj),0x12345678u);
            GA2T_CHECK(R32(kObj+0x120)==0x12345678u && R32(kObj+0x124)==0xabcdef01u);
        }
    }
    int runWT27Tests() { testHandlers(); testEvents(); return 0; }
    GA2T_REGISTER(runWT27Tests);
}
GA2_END_DISC_NS
