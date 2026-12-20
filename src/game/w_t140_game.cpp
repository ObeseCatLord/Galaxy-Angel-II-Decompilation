// Wave t140, game: C02839.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t140.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1bcee8, mugen-1 0x1c01b8, mugen-2 0x1be988, eigou-1 0x1c7410, eigou-2 0x1c0d50; cluster C02839
// Descriptive name: Game_ClaimKeyedItemAndStoreIndex_C01724 (global object word, byte 2 of the script at index 0, table word 0) after
// Game_ReleaseFirstThreeEntriesOfGlobal_C01730 on the same global; returns 1. The byte accessor is C06694 (C00502 on eigou-1, the
// same code). The global word is read twice (the first copy is C01730's a0, which the native takes from the global itself); the
// second read follows C01730. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint32_t Game_ClaimKeyedItemFromScriptByte0_C02839(gptr<void> self)
{
    const auto gpr = [](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); };
    const auto widen = [](uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); };
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(31u));
    (void)Game_ReleaseFirstThreeEntriesOfGlobal_C01730();
    const uint32_t global = ::ga2::at<uint32_t>(kData_Ptr_C02839_Global_t140);
#if GA2_DISC_IS(EIGOU_1)
    const int32_t byte = Common_GetIndexedByte2B(self, 0u);
#else
    const int32_t byte = Common_GetIndexedByte2(self, 0u);
#endif
    const uint32_t word = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
    (void)Game_ClaimKeyedItemAndStoreIndex_C01724(gptr<void>(global), widen(static_cast<uint32_t>(byte)), widen(word));
    return 1u;
}

GA2_END_DISC_NS
