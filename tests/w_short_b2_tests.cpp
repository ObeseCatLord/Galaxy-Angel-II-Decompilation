// Art-free branch and memory checks for the milestone-b2 standalone leaves.
#include "ga2gen.h"
#include "ga2/field.h"
#include "test_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::field;
    using ::ga2::gptr;
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t obj = 0x00800000u;
        void run()
        {
            auto before = counters().failures;
            installArena();
            auto &ctx = installContext();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            uint32_t flagoff;
#if GA2_DISC_IS(EIGOU_1)
            flagoff = 0xc60;
#else
            flagoff = 0xb60;
#endif
            field<uint32_t>(gptr<void>(obj), flagoff) = 0xa5a50000u;
            ctx.pc = kAddr_Game_C01984;
            Game_C01984(gptr<void>(obj), 1);
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), flagoff) == 0xa5a50001u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01984 + 0x0cu);
            ctx.pc = kAddr_Game_C01984;
            Game_C01984(gptr<void>(obj), 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), flagoff) == 0xa5a50000u);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == -2);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01984 + 0x20u);
            ctx.pc = kAddr_Game_C01986;
            Game_C01986(gptr<void>(obj), 0);
            GA2T_CHECK((field<uint32_t>(gptr<void>(obj), flagoff) & 2u) == 0);
            ctx.pc = kAddr_Game_C01988;
            Game_C01988(gptr<void>(obj), 1);
            GA2T_CHECK((field<uint32_t>(gptr<void>(obj), flagoff) & 4u) != 0);
            ctx.pc = kAddr_Game_C01990;
            Game_C01990(gptr<void>(obj), 0);
            GA2T_CHECK((field<uint32_t>(gptr<void>(obj), flagoff) & 8u) == 0);
            ctx.pc = kAddr_Game_C01992;
            Game_C01992(gptr<void>(obj), 1);
            GA2T_CHECK((field<uint32_t>(gptr<void>(obj), flagoff) & 0x10u) != 0);
            ctx.pc = kAddr_Game_C01994;
            Game_C01994(gptr<void>(obj), 0);
            GA2T_CHECK((field<uint32_t>(gptr<void>(obj), flagoff) & 0x20u) == 0);
            ctx.pc = kAddr_Game_C01996;
            Game_C01996(gptr<void>(obj), 1);
            GA2T_CHECK((field<uint32_t>(gptr<void>(obj), flagoff) & 0x40u) != 0);
#endif
#if GA2_DISC_IS(EIGOU_1)
            field<uint32_t>(gptr<void>(obj), 0) = 0x120u;
            ctx.pc = kAddr_Game_C03322;
            Game_C03322(gptr<void>(obj), 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), 0) == 0x100u);
            ctx.pc = kAddr_Game_C03322;
            Game_C03322(gptr<void>(obj), 1);
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), 0) == 0x120u);
#endif
            uint32_t flag = 0, fltoff = 0;
#if GA2_DISC_IS(EIGOU_1)
            flag = 0x1c0;
            fltoff = 0x1bc;
#else
            flag = 0x1a8;
            fltoff = 0x1a4;
#endif
            field<uint32_t>(gptr<void>(obj), flag) = 1;
            ctx.pc = kAddr_Game_C03296;
            GA2T_CHECK(Game_C03296(gptr<void>(obj)) == 0);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03296 + 4u);
            field<uint32_t>(gptr<void>(obj), flag) = 0;
            field<float>(gptr<void>(obj), fltoff) = -1.0f;
            ctx.pc = kAddr_Game_C03296;
            GA2T_CHECK(Game_C03296(gptr<void>(obj)) == 1);
            GA2T_CHECK((ctx.fcr31 & 0x800000u) != 0);
            field<float>(gptr<void>(obj), fltoff) = 0.0f;
            ctx.pc = kAddr_Game_C03296;
            GA2T_CHECK(Game_C03296(gptr<void>(obj)) == 0);
            GA2T_CHECK((ctx.fcr31 & 0x800000u) == 0);
            field<float>(gptr<void>(obj), fltoff) = 1.0f;
            ctx.pc = kAddr_Game_C03296;
            GA2T_CHECK(Game_C03296(gptr<void>(obj)) == 0);
            GA2T_CHECK((ctx.fcr31 & 0x800000u) == 0);
            uint32_t record = 0x00810000u;
            ctx.f[12] = 2.5f;
            ctx.f[13] = -3.0f;
            ctx.pc = kAddr_Game_C03502;
            Game_C03502(gptr<void>(record), 0x55667788u, 0x11223344u, 0x99aabbccu, 2.5f, -3.0f);
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0) == 0x55667788u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 4) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 8) == 0x99aabbccu);
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0xc) == 0x40200000u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0x10) == 0xc0400000u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0x14) == 0x11223344u);
            GA2T_CHECK(ctx.f[12] == 2.5f && ctx.f[13] == -3.0f);
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0x18) == 0x2d5e78u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0x18) == 0x2f2690u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0x18) == 0x2d79c0u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0x18) == 0x3008d0u);
#else
            GA2T_CHECK(field<uint32_t>(gptr<void>(record), 0x18) == 0x2f3750u);
#endif
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03502 + 0x20u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t ixoff = 0x9c, table = 0x65e;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t ixoff = 0xc4, table = 0x686;
#else
            constexpr uint32_t ixoff = 0x98, table = 0x65a;
#endif
            field<int32_t>(gptr<void>(obj), ixoff) = 1;
            field<int32_t>(gptr<void>(obj), ixoff + 4) = 3;
            field<int16_t>(gptr<void>(obj), table + 2) = static_cast<int16_t>(-123);
            ctx.pc = kAddr_Game_C03619;
            GA2T_CHECK(Game_C03619(gptr<void>(obj)) == -123);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == obj + 2u);
            field<int32_t>(gptr<void>(obj), ixoff) = 3;
            ctx.pc = kAddr_Game_C03619;
            GA2T_CHECK(Game_C03619(gptr<void>(obj)) == -1);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 6);
            field<int32_t>(gptr<void>(obj), ixoff) = -1;
            ctx.pc = kAddr_Game_C03619;
            GA2T_CHECK(Game_C03619(gptr<void>(obj)) == -1);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03619 + 4u);
            field<int32_t>(gptr<void>(obj), 0x4c) = 1;
            ctx.pc = kAddr_Game_C03656;
            GA2T_CHECK(Game_C03656(gptr<void>(obj)) == 1);
            field<int32_t>(gptr<void>(obj), 0x4c) = 6;
            ctx.pc = kAddr_Game_C03656;
            GA2T_CHECK(Game_C03656(gptr<void>(obj)) == 1);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03656 + 0x0cu);
            field<int32_t>(gptr<void>(obj), 0x4c) = 1;
            ctx.pc = kAddr_Game_C03656;
            GA2T_CHECK(Game_C03656(gptr<void>(obj)) == 1);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03656 + 0x18u);
            field<int32_t>(gptr<void>(obj), 0x4c) = 0;
            ctx.pc = kAddr_Game_C03656;
            GA2T_CHECK(Game_C03656(gptr<void>(obj)) == 0);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 1);
#if !GA2_DISC_IS(EIGOU_1)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t state = 0x9c, lo = 0x80, hi = 0x84;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t state = 0x94, lo = 0x7c, hi = 0x80;
#else
            constexpr uint32_t state = 0x98, lo = 0x80, hi = 0x84;
#endif
            field<int32_t>(gptr<void>(obj), state) = 1;
            ctx.pc = kAddr_Game_C06751;
            Game_C06751(gptr<void>(obj));
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), lo) == 3 && field<uint32_t>(gptr<void>(obj), hi) == 0);
            field<int32_t>(gptr<void>(obj), state) = 0;
            ctx.pc = kAddr_Game_C06751;
            Game_C06751(gptr<void>(obj));
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), lo) == 0 && field<uint32_t>(gptr<void>(obj), hi) == 2);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            field<uint32_t>(gptr<void>(0x2e9ad8u), 0) = 1;
#if GA2_DISC_IS(EIGOU_1)
            field<uint32_t>(gptr<void>(0x2f7b88u), 0) = 1;
#elif GA2_DISC_IS(EIGOU_2)
            field<uint32_t>(gptr<void>(0x2eab88u), 0) = 1;
#endif
            ctx.pc = kAddr_Game_C02732;
            GA2T_CHECK(Game_C02732(gptr<void>(obj)) == 1);
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), 0x190) == 4);
#if GA2_DISC_IS(EIGOU_1)
            field<uint32_t>(gptr<void>(0x2f7b88u), 0) = 0;
#elif GA2_DISC_IS(EIGOU_2)
            field<uint32_t>(gptr<void>(0x2eab88u), 0) = 0;
#else
            field<uint32_t>(gptr<void>(0x2e9ad8u), 0) = 0;
#endif
            ctx.pc = kAddr_Game_C02732;
            GA2T_CHECK(Game_C02732(gptr<void>(obj)) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(obj), 0x190) == 0xffffffffu);
#endif
            field<float>(gptr<void>(obj), 0x24) = -1;
            field<float>(gptr<void>(obj), 0x20) = 4;
            ctx.pc = kAddr_Game_C03525;
            GA2T_CHECK(Game_C03525(gptr<void>(obj)) == 1);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03525 + 0x0cu && ctx.f[0] == 0.0f && ctx.f[1] == -1.0f &&
                       (ctx.fcr31 & 0x800000u) != 0);
            field<float>(gptr<void>(obj), 0x24) = 3;
            field<float>(gptr<void>(obj), 0x20) = 2;
            ctx.pc = kAddr_Game_C03525;
            GA2T_CHECK(Game_C03525(gptr<void>(obj)) == 1);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03525 + 0x0cu && ctx.f[0] == 2.0f && ctx.f[1] == 3.0f &&
                       (ctx.fcr31 & 0x800000u) != 0);
            field<float>(gptr<void>(obj), 0x24) = 3;
            field<float>(gptr<void>(obj), 0x20) = 4;
            ctx.pc = kAddr_Game_C03525;
            GA2T_CHECK(Game_C03525(gptr<void>(obj)) == 0);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03525 + 0x0cu && ctx.f[0] == 4.0f && ctx.f[1] == 3.0f &&
                       (ctx.fcr31 & 0x800000u) == 0);
            field<float>(gptr<void>(obj), 0x24) = 3;
            field<float>(gptr<void>(obj), 0x20) = 3;
            ctx.pc = kAddr_Game_C03525;
            GA2T_CHECK(Game_C03525(gptr<void>(obj)) == 0);
            GA2T_CHECK((ctx.fcr31 & 0x800000u) == 0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t bits = 0x88;
            constexpr uint64_t limit = 0x80;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t bits = 0x48;
            constexpr uint64_t limit = 0x60;
#else
            constexpr uint32_t bits = 0x28;
            constexpr uint64_t limit = 0x60;
#endif
            field<uint32_t>(gptr<void>(obj), bits) = 1u;
            ctx.pc = kAddr_Game_C01574;
            GA2T_CHECK(Game_C01574(gptr<void>(obj), 0) == 1);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01574 + 0x20u);
            ctx.pc = kAddr_Game_C01574;
            GA2T_CHECK(Game_C01574(gptr<void>(obj), 1) == 0);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[4]) == 2);
            ctx.pc = kAddr_Game_C01574;
            GA2T_CHECK(Game_C01574(gptr<void>(obj), limit) == 0);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[4]) == static_cast<int32_t>(limit + 31));
            ctx.pc = kAddr_Game_C01574;
            GA2T_CHECK(Game_C01574(gptr<void>(obj), -1) == 0);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t bits2 = 0x98;
#else
            constexpr uint32_t bits2 = 0x54;
#endif
            field<uint32_t>(gptr<void>(obj), bits2) = 2u;
            ctx.pc = kAddr_Game_C01578;
            GA2T_CHECK(Game_C01578(gptr<void>(obj), 1) == 1);
            ctx.pc = kAddr_Game_C01578;
            GA2T_CHECK(Game_C01578(gptr<void>(obj), 0) == 0);
#if GA2_DISC_IS(EIGOU_1)
            ctx.pc = kAddr_Game_C01578;
            GA2T_CHECK(Game_C01578(gptr<void>(obj), 0xb4u) == 0);
#else
            ctx.pc = kAddr_Game_C01578;
            GA2T_CHECK(Game_C01578(gptr<void>(obj), 0xa0u) == 0);
#endif
            ctx.pc = kAddr_Game_C01578;
            GA2T_CHECK(Game_C01578(gptr<void>(obj), -1) == 0);
#endif
#if !GA2_DISC_IS(EIGOU_1)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t byteoff = 0x8554;
#else
            constexpr uint32_t byteoff = 0x89e4;
#endif
            field<uint8_t>(gptr<void>(obj), byteoff + 3u) = 2;
            ctx.pc = kAddr_Game_C06797;
            GA2T_CHECK(Game_C06797(gptr<void>(obj), 1) == 1);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t mapped33 = 8u;
#else
            constexpr uint32_t mapped33 = 6u;
#endif
            field<uint8_t>(gptr<void>(obj), byteoff + mapped33 * 3u) = 2;
            ctx.pc = kAddr_Game_C06797;
            GA2T_CHECK(Game_C06797(gptr<void>(obj), 0x33) == 1);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[5]) == mapped33);
            ctx.pc = kAddr_Game_C06797;
            GA2T_CHECK(Game_C06797(gptr<void>(obj), 0x20) == 0);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == -1);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C06797 + 0x20u);
#endif
            ctx.pc = 0;
        }
    }
    int runWShortB2()
    {
        auto n = counters().failures;
        run();
        return counters().failures - n;
    }
    GA2T_REGISTER(runWShortB2);
}
GA2_END_DISC_NS
