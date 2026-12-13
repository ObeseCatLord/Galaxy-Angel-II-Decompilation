// Synthetic checks for recovered sizing and keyed-update entry points.
#include "ga2gen.h"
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
        void recoveredSetupLeaves()
        {
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(C03984(1) == 0x490u);
            GA2T_CHECK(C03984(2) == 0x1e0u);
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(C03984(1) == 0x450u);
            GA2T_CHECK(C03984(2) == 0x1d0u);
#else
            GA2T_CHECK(C03984(1) == 0x450u);
            GA2T_CHECK(C03984(2) == 0x1d0u);
#endif
            GA2T_CHECK(C03984(3) == 0x10u);
            GA2T_CHECK(C03984(4) == 0x10u);
            GA2T_CHECK(C03984(5) == 0u);
            GA2T_CHECK(C03984(6) == 0x20u);
            GA2T_CHECK(C03984(0) == 0u && C03984(14) == 0u);

#if !GA2_DISC_IS(ZETTAI)
            constexpr uint32_t obj = 0x00840000u;
            auto &ctx = installContext();
            ctx.pc = 0;
            C01449(gptr<void>(obj), 0x11223344, 0x55667788);
            uint32_t keyA, keyB, marker;
            std::memcpy(&keyA, mem(obj + 0x10u), sizeof(keyA));
            std::memcpy(&keyB, mem(obj + 0x18u), sizeof(keyB));
            std::memcpy(&marker, mem(obj + 0x1cu), sizeof(marker));
            GA2T_CHECK(keyA == 0x11223344u);
            GA2T_CHECK(keyB == 0x55667788u);
            GA2T_CHECK(marker == 1u);
            ctx.pc = 0;
#endif
        }
    }
    int runRecoveredSetupTests() { recoveredSetupLeaves(); return 0; }
    GA2T_REGISTER(runRecoveredSetupTests);
}
GA2_END_DISC_NS
