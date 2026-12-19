// Wave t134, game: three small frame wrappers around the scene object behind the pointer variable kData_Ptr_2cca6c_t114
// (the same variable Game_InitSceneChildren_C01731 reads): set/clear flag 0x40 and a state word, and the scene init call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t114.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x001bd048, mugen-1 0x001c0318, mugen-2 0x001beae8, eigou-1 0x001c7570, eigou-2 0x001c0eb0; cluster C02843
// Descriptive name: frame 0x10 (s0 at +0, ra at +8); Game_SetFlagAndRunHandlers_C01664(scene, 0x40) on the object behind the
// pointer variable (result dropped), then the variable is read again and the word +kStateWord of that object is set to 0. Returns 0.
uint64_t Game_SetFlag40AndClearStateWord_C02843()
{
    // the state word's offset differs per disc (listing: sw ..., 0x6F0 / 0xB94 / 0xD80 (mugen-1, eigou-2 / eigou-1) of the object)
    #if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kStateWord = 0xB94u;
    #elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStateWord = 0xD80u;
    #else
        constexpr uint32_t kStateWord = 0x6F0u;
    #endif
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31));
    (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t114)), 0x40u);
    field<uint32_t>(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t114)), kStateWord) = 0u;
    return 0u;
}

// orig zettai 0x001bd088, mugen-1 0x001c0358, mugen-2 0x001beb28, eigou-1 0x001c75b0, eigou-2 0x001c0ef0; cluster C02844
// Descriptive name: the same with Game_ClearFlagAndRunHandlers_C01665(scene, 0x40) and the state word set to 1.
uint64_t Game_ClearFlag40AndSetStateWord_C02844()
{
    // the state word's offset differs per disc (listing: sw ..., 0x6F0 / 0xB94 / 0xD80 (mugen-1, eigou-2 / eigou-1) of the object)
    #if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kStateWord = 0xB94u;
    #elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStateWord = 0xD80u;
    #else
        constexpr uint32_t kStateWord = 0x6F0u;
    #endif
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31));
    (void)Game_ClearFlagAndRunHandlers_C01665(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t114)), 0x40u);
    field<uint32_t>(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t114)), kStateWord) = 1u;
    return 0u;
}

// orig zettai 0x001be228, mugen-1 0x001c13d8, mugen-2 0x001bfcc8, eigou-1 0x001c8650, eigou-2 0x001c1f70; cluster C02894
// Descriptive name: frame 0x10 (ra at +0) around Game_InitSceneChildren_C01731() (the listing loads the variable into a0 but the
// callee takes no arguments and reads the variable itself); returns 0.
uint64_t Game_RunInitSceneChildren_C02894()
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    Game_InitSceneChildren_C01731();
    return 0u;
}
GA2_END_DISC_NS
