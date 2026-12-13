#include "ga2gen.h"
#include "test_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2test::installArena;
        constexpr uint32_t kObj = 0x00100000u;
        template <class T> void put(uint32_t a, T v)
        {
            std::memcpy(::ga2test::mem(a), &v, sizeof(v));
        }
        template <class T> T get(uint32_t a)
        {
            T v{};
            std::memcpy(&v, ::ga2test::mem(a), sizeof(v));
            return v;
        }
    } // namespace
    int runShortB6()
    {
        installArena();
        ::ga2::g_env.ctx = nullptr;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t lookup = 0x2ce160, counter = 0x2ce3f8, src = 0x207edd40, dst = 0x2cdc0c,
                           negGlobal = 0x008309e4, posGlobal = 0x008309ec;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t lookup = 0x2ea760, counter = 0x2ea9f8, src = 0x2050b880, dst = 0x2ea20c,
                           negGlobal = 0x0054e524, posGlobal = 0x0054e52c;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t lookup = 0x2cfc60, counter = 0x2cfef8, src = 0x207ef9c0, dst = 0x2cf70c,
                           negGlobal = 0x00832664, posGlobal = 0x0083266c;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t lookup = 0x2f8860, counter = 0x2f8af8, src = 0x2051a100, dst = 0x2f830c,
                           negGlobal = 0x0055cda4, posGlobal = 0x0055cdac;
#else
        constexpr uint32_t lookup = 0x2eb820, counter = 0x2ebab8, src = 0x2050cd00, dst = 0x2eb2cc,
                           negGlobal = 0x0054f9a4, posGlobal = 0x0054f9ac;
#endif
        put<uint8_t>(lookup + 0, 0x80);
        put<uint8_t>(lookup + 1, 0xff);
        GA2T_CHECK(Common_C04318(0) == -128);
        GA2T_CHECK(Common_C04318(1) == -1);
        GA2T_CHECK(Common_C04318(0x30) == -2);
        put<uint32_t>(counter, 0xfffffffeu);
        GA2T_CHECK(Common_C04387() == -2);
        GA2T_CHECK(get<uint32_t>(counter) == 0u);
        put<uint32_t>(counter, 7u);
        GA2T_CHECK(Common_C04387() == 7);
        GA2T_CHECK(get<uint32_t>(counter) == 8u);
        put<uint32_t>(kObj + 0x3c, 0x12345678u);
        Common_C06091(::ga2::gptr<void>(kObj), 1);
        GA2T_CHECK(get<uint32_t>(kObj + 0x3c) == 0x12345679u);
        put<uint32_t>(kObj + 0x3c, 0x12345678u);
        Common_C06091(::ga2::gptr<void>(kObj), 0);
        GA2T_CHECK(get<uint32_t>(kObj + 0x3c) == 0x12345678u);
        put<uint32_t>(kObj + 0x10, 2);
        put<uint32_t>(kObj + 0x14, 0xabcdef01u);
        put<uint32_t>(kObj + 0x3c, 0x00100100u);
        Common_C05850(::ga2::gptr<void>(kObj), ::ga2::gptr<void>(kObj + 0x20));
        GA2T_CHECK(get<uint32_t>(0x00100108u) == 0xabcdef01u);
        put<uint16_t>(kObj + 8, 0);
        put<uint32_t>(kObj + 0xc, 0x24);
        GA2T_CHECK(static_cast<uint32_t>(Common_C04539(0, ::ga2::gptr<void>(kObj))) == kObj + 0x24u);
        put<uint16_t>(kObj + 8, 2);
        put<uint32_t>(kObj + 0x14, kObj + 0x80);
        put<uint16_t>(kObj + 0x88, 0);
        put<uint32_t>(kObj + 0x8c, 0x10);
        GA2T_CHECK(static_cast<uint32_t>(Common_C04539(0, ::ga2::gptr<void>(kObj))) == kObj + 0x90u);
        put<uint32_t>(::ga2::ramOffset(src), 0x13572468u);
        put<uint32_t>(dst, 0);
        GA2T_CHECK(Common_C04361() == 1u);
        GA2T_CHECK(get<uint32_t>(dst) == 0x13572468u);
        GA2T_CHECK(Common_C04361() == 0u);
        constexpr uint32_t posBase = kObj + 0x100u;
        constexpr uint32_t negOffset = 0x7fffffffu * 12u;
        put<uint32_t>(posGlobal, posBase - 24u);
        put<uint32_t>(negGlobal, posBase - negOffset);
        Common_C05855(2);
        GA2T_CHECK(get<uint32_t>(posBase) == 0u);
        put<uint32_t>(posBase, 0xdeadbeefu);
        Common_C05855(-1);
        GA2T_CHECK(get<uint32_t>(posBase) == 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        GA2T_CHECK(Common_C05501(0x8000000000000000ull) == 0ull);
        GA2T_CHECK(Common_C05506(0x8000000000000001ull, static_cast<int64_t>(0x8000000000000000ull)) ==
                   0x8000000000000001ull);
#endif
        GA2T_CHECK(Common_C05727(0x7ff0000000000000ull) == 0u);
        GA2T_CHECK(Common_C05726(0x7ff0000000000000ull) == 1u);
        GA2T_CHECK(Common_C05727(0x3ff0000000000000ull) == 0u);
        GA2T_CHECK(Common_C05727(0x7ff8000000000000ull) == 1u);
        GA2T_CHECK(Common_C05726(0x3ff0000000000000ull) == 0u);
        return 0;
    }
    GA2T_REGISTER(runShortB6);
} // namespace tests
GA2_END_DISC_NS
