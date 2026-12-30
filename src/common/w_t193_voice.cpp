// t193: two voices of the sound driver are steered towards two target addresses (C07269). Not on eigou-1.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x245eb8, mugen-1 0x25fab8, mugen-2 0x247968, eigou-2 0x260b28; cluster C07269
// For the voices 0 and 1: reads the addresses 0x1180 / 0x1280 (sceSdRemote 0x8020), stores their halves in two tables,
// and where the first is below (above) the first target writes 0x802d (0xa02d) to register 0x980 and sets the voice's
// word of the first table of flags; the same with the second address, the second target and register 0xa80. The targets
// are the two arguments, stored at entry. sceSdRemote takes a3..t3 as well and only copies them into its send buffer;
// this function sets no value of its own in them beyond the ones it needed for its own work, and after the first call
// the registers in the original hold whatever the callee left. Returns 0. Frame 0x50: s0..s7 +0..+0x38, ra +0x40.
int32_t C07269(uint64_t unusedA0, uint32_t first, uint32_t second, uint64_t unusedA3, uint64_t unusedT0, uint64_t arg5,
               uint64_t arg6, uint64_t arg7)
{
    const uint32_t addressA = kData_Arr_VoiceAddrA_t193, addressB = kData_Arr_VoiceAddrB_t193;
    const uint32_t targets = kData_Arr_VoiceTarget_t193;
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40, w114::kRa);
    ::ga2::store<uint32_t>(targets, first);
    ::ga2::store<uint32_t>(targets + 4u, second);
    uint64_t a3 = addressA & 0xffff0000u, t0 = addressA & 0xffff0000u; // the lui of the two tables
    const auto remote = [&](uint32_t command, uint32_t entry, uint64_t value) {
        const int32_t result = sceSdRemote(1u, command, entry, value, t0, arg5, arg6, arg7);
        // Both commands use the blocking RPC path. Its outgoing a3..t3 survive the
        // return and supply the next request's words unless the caller overwrites them.
        a3 = kData_Buf_SdRemote_t185;
        t0 = 0x40u;
        arg5 = kData_Buf_SdRemote_t185;
        arg6 = 0x10u;
        arg7 = 0u;
        return result;
    };
    for (uint32_t voice = 0; voice < 2u; ++voice)
    {
        const uint32_t at = 4u * voice;
        const int32_t one = remote(0x8020u, voice | 0x1180u, a3);
        ::ga2::store<int32_t>(addressA + at, one >> 1);
        const int32_t two = remote(0x8020u, voice | 0x1280u, a3);
        const uint32_t current = ::ga2::load<uint32_t>(addressA + at);
        const uint32_t target = ::ga2::load<uint32_t>(targets);
        t0 = target < current ? 1u : 0u;
        const bool below = current < target;
        ::ga2::store<int32_t>(addressB + at, two >> 1);
        a3 = 0x802du;
        if (below || t0 != 0u)
        {
            if (!below)
                a3 = 0xa02du;
            (void)remote(0x8010u, voice | 0x980u, a3);
            ::ga2::store<uint32_t>(kData_Arr_VoiceMovedA_t193 + at, 1u);
        }
        const uint32_t current2 = ::ga2::load<uint32_t>(addressB + at);
        const uint32_t target2 = ::ga2::load<uint32_t>(targets + 4u);
        const bool below2 = current2 < target2;
        if (below2 || target2 < current2)
        {
            a3 = below2 ? 0x802du : 0xa02du;
            (void)remote(0x8010u, voice | 0xa80u, a3);
            ::ga2::store<uint32_t>(kData_Arr_VoiceMovedB_t193 + at, 1u);
        }
    }
    return 0;
}
#endif
GA2_END_DISC_NS
