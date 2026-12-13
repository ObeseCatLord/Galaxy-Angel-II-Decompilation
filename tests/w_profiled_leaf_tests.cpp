#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t32.h"
#include "test_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::ga2test;
        using ::ga2::gptr;
        constexpr uint32_t obj = 0xc10000, src = obj + 0x400, dst = obj + 0x800;
        void checkRecords()
        {
            const gptr<void> self(obj);
            auto word = [](uint32_t p) -> uint32_t & { return ::ga2::at<uint32_t>(p); };
            std::memset(mem(obj), 0xa5, 0x50);
            GA2T_CHECK(Common_InitLinkedRecord_C04526(self, 11, 17).addr == obj + 16);
            GA2T_CHECK(word(obj + 8) == 2 && word(obj + 12) == 32);
            GA2T_CHECK(word(obj + 16) == obj + 16 && word(obj + 20) == obj + 16);
            GA2T_CHECK(!word(obj + 24) && word(obj + 28) == obj && word(obj + 32) == obj);
            GA2T_CHECK(word(obj + 40) == 11 && word(obj + 44) == 17 && word(obj + 48) == 11 && word(obj + 52) == 11);
            GA2T_CHECK(!word(obj + 56) && !word(obj + 60) && !word(obj + 64) && word(obj + 68) == 0xa5a5a5a5);
            Unknown_StoreTwoWords_C04527(self, 19, 23);
            GA2T_CHECK(word(obj + 60) == 19 && word(obj + 64) == 23);
            word(obj) = src;
            for (uint32_t v : {0u, 0x80000c00u, 0x12345678u, 0xffffffffu})
            {
                word(src) = v;
                Common_SetIndirectFlag_C04566(self);
                GA2T_CHECK(word(src) == ((v & ~0xc00u) | 128u));
                const auto p = Game_InitStaticRecord_C05829(v).addr;
                GA2T_CHECK(p == kData_Obj_8304c0 && word(p) == v && word(p + 4) == 0);
                GA2T_CHECK(word(p + 8) == p + 16 && word(p + 12) == p + 16);
                GA2T_CHECK(static_cast<uint32_t>(Game_Multiply184_C04432(static_cast<int32_t>(v))) == v * 184u);
            }
            constexpr uint32_t addresses[]{0x2cfc40, 0x2ec240, 0x2d1740, 0x2fa340, 0x2ed300};
            GA2T_CHECK(Game_AddressConstant_C05120().addr == addresses[GA2_DISC]);
            constexpr uint32_t event[]{0x7eb9e8, 0x509508, 0x7ed678, 0x517d98, 0x50a988};
            const auto p = event[GA2_DISC];
            const int base = static_cast<int>((p + 0x8000u) & 0xffff0000u);
            word(p) = 7;
            GA2T_CHECK(Unknown_ClearWordOnEvent1FFFF_C04210(1, -1) == 1 && word(p) == 7);
            GA2T_CHECK(Unknown_ClearWordOnEvent1FFFF_C04210(0, 65535) == base && word(p) == 7);
            GA2T_CHECK(Unknown_ClearWordOnEvent1FFFF_C04210(1, 65535) == base && word(p) == 0);
            constexpr uint32_t bits[]{0x42470a3d, 0x42480000, 0x426f47ae, 0x426fc28f};
            for (unsigned i = 0; i < 4; ++i)
            {
                Common_SetGlobalFloats_C04571(uint64_t(i >> 1) << 32, uint64_t(i & 1) << 32);
                GA2T_CHECK(word(kData_Word_2ceeec) == (i < 2 ? 0x3d09u : 0x3d76u));
                GA2T_CHECK(word(kData_Word_2ceef0) == bits[i]);
            }
            auto &ctx = installContext();
            ctx.r[2] = _mm_set_epi64x(9, 77);
            ReturnImmediately_C06156();
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == 77);
            ReturnImmediately_C06158();
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == 77);
        }

        void checkCopies()
        {
            for (unsigned i = 0; i < 300; ++i)
                mem(src)[i] = static_cast<uint8_t>(i * 31u + 9u);
            for (uint32_t width : {4u, 8u, 96u, 256u, 284u})
                for (uint32_t count : {0u, 1u, 3u})
                    for (uint32_t shift : {0u, 4u})
                    {
                        const auto to = dst + shift;
                        std::memset(mem(dst - 1), 0xa5, 900);
                        const auto end = to + count * width;
                        switch (width)
                        {
                        case 4: GA2T_CHECK(Game_CopyWords_C06566(to, count, src) == end); break;
                        case 8: GA2T_CHECK(Game_CopyRepeated8_C06533(to, count, src) == end); break;
                        case 96: Game_UninitCopy60_C06605(to, count, src); break;
                        case 256: Game_UninitCopy100_C06569(to, count, src); break;
                        case 284: GA2T_CHECK(Common_UninitCopy11C_C06199(to, count, src) == end); break;
                        }
                        for (unsigned i = 0; i < count; ++i)
                            GA2T_CHECK(std::memcmp(mem(to + i * width), mem(src), width) == 0);
                        GA2T_CHECK(*mem(to - 1) == 0xa5 && *mem(end) == 0xa5);
                    }
            GA2T_CHECK(Common_Copy8Until_C06078(src, src, dst) == dst);
            GA2T_CHECK(Common_Copy8Until_C06078(src, src + 24, dst) == dst + 24);
            GA2T_CHECK(std::memcmp(mem(src), mem(dst), 24) == 0);
            GA2T_CHECK(Common_Copy8Until_C06078(src, src + 8, 0) == 8);
            GA2T_CHECK(Game_CopyRepeated8_C06533(0, 1, src) == 8);
        }
    }
    int runProfiledLeafChecks()
    {
        ::ga2test::installArena();
        auto *saved = ::ga2::g_env.ctx;
        ::ga2::g_env.ctx = nullptr;
        checkRecords();
        ::ga2::g_env.ctx = nullptr;
        checkCopies();
        ::ga2::g_env.ctx = saved;
        return 0;
    }
    GA2T_REGISTER(runProfiledLeafChecks);
}
GA2_END_DISC_NS
