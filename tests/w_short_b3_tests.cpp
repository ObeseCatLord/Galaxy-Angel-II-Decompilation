// Synthetic branch and memory checks for the short B3 leaf set.
#include "ga2gen.h"
#include "test_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kObj = 0xc10000u, kOut = 0xc11000u;
        void put32(uint32_t a, uint32_t v)
        {
            std::memcpy(mem(a), &v, 4);
        }
        uint32_t get32(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), 4);
            return v;
        }
        void testCursorAndByteFields()
        {
            auto *saved = ::ga2::g_env.ctx;
            ::ga2::g_env.ctx = nullptr;
            put32(kObj + 0x18, 0x30);
            put32(kObj + 0x1c, 0x10);
            ShortB3_C01411(gptr<void>(kObj));
            GA2T_CHECK(get32(kObj + 0x1c) == 0x19);
            put32(kObj + 0x18, 0x20);
            put32(kObj + 0x1c, 0x10);
            ShortB3_C01411(gptr<void>(kObj));
            GA2T_CHECK(get32(kObj + 0x1c) == 0x10);
#if GA2_DISC_IS(EIGOU_1)
            put32(kOut, 0);
            mem(kOut + 0x9345)[0] = 0x80;
            mem(kOut + 0x9346)[0] = 0x80;
            GA2T_CHECK(ShortB3_C01598(gptr<void>(kOut), 0) == -128);
            GA2T_CHECK(ShortB3_C01599(gptr<void>(kOut), 0) == -128);
#endif
            ::ga2::g_env.ctx = saved;
        }
        void testStoresAndBranches()
        {
            auto *saved = ::ga2::g_env.ctx;
            ::ga2::g_env.ctx = nullptr;
            put32(kObj + 0x60, kOut);
            ShortB3_C02270(gptr<void>(kObj), 1);
            GA2T_CHECK(get32(kOut + 0xfc) == 1 && get32(kOut + 0xf8) == 0);
            ShortB3_C02270(gptr<void>(kObj), 0);
            GA2T_CHECK(get32(kOut + 0xf8) == 0xff000000u && get32(kOut + 0xfc) == 0);
            std::memset(mem(kObj), 0xa5, 0x80);
            ShortB3_C03503(gptr<void>(kObj), 0x11, 0x22, 0x33, 0x44, 1.0f, 2.0f);
            GA2T_CHECK(get32(kObj) == 0x11 && get32(kObj + 8) == 0x44 && get32(kObj + 0x14) == 0x33 &&
                       get32(kObj + 0x1c) == 0x22 && get32(kObj + 0x20) == 0xffffffffu && get32(kObj + 0x24) == 0 &&
                       get32(kObj + 4) == 0);
            ::ga2::g_env.ctx = saved;
        }
    }
    int runShortB3Tests()
    {
        installArena();
        testCursorAndByteFields();
        testStoresAndBranches();
        return counters().failures;
    }
    GA2T_REGISTER(runShortB3Tests);
}
GA2_END_DISC_NS
