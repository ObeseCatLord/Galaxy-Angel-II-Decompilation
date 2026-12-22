// Wave t176: _CalcChannelQuat (name: assert-def string), the quaternion channel sampler of common/effectmodel.c (C00638) and
// of axl_anim.c (C04889). The two listings are the same code; only the assertion's strings and line differ.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // Keys are 20 bytes: +0 u16 flag, +2 u16 time in 1/60 s, +4 .. +0x10 four floats.
    void calcChannelQuat176(gptr<float> out, gptr<void> channel, gptr<void> keys, float t, const trap::Assertion &failure,
                            uint32_t breakPc)
    {
        ::ga2::GuestFrame frame(0x30u);
        ::ga2::store<uint64_t>(frame.addr() + 0x20u, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31])));
        const auto seconds = [keys](int32_t i) {
            return static_cast<float>(field<uint16_t>(keys, static_cast<uint32_t>(i) * 20u + 2u)) / 60.0f;
        };
        const auto copyWord = [](uint32_t from, uint32_t to) { ::ga2::store<uint32_t>(to, ::ga2::load<uint32_t>(from)); };

        int32_t index = 0;
        if (field<uint16_t>(channel, 2u) != 1u && !(t <= seconds(0)))
        {
            const int32_t count = field<uint16_t>(channel, 2u);
            index = count - 1;
            if (!(seconds(count - 1) <= t))
            {
                int32_t low = 0, high = count - 1;
                bool found = false;
                do
                {
                    const int32_t middle = (low + high) >> 1;
                    const float time = seconds(middle);
                    if (t < time)
                        high = middle - 1;
                    else
                    {
                        low = middle + 1;
                        if (!(time < t))
                        {
                            index = middle;
                            found = true;
                        }
                    }
                } while (!found && high >= low);
                if (!found)
                    index = low;
            }
        }

        const uint32_t to = out.addr;
        if (index == 0)
        {
            copyWord(keys.addr + 0x4u, to);
            copyWord(keys.addr + 0x8u, to + 0x10u);
            copyWord(keys.addr + 0xcu, to + 0x20u);
            copyWord(keys.addr + 0x10u, to + 0x30u);
            return;
        }
        const uint32_t next = keys.addr + static_cast<uint32_t>(index) * 20u;
        const uint32_t previous = next - 20u;
        const gptr<void> after(next), before(previous);
        float nextTime = static_cast<float>(field<uint16_t>(after, 2u));
        const uint16_t flag = field<uint16_t>(after, 0u);
        float previousTime = static_cast<float>(field<uint16_t>(before, 2u));
        nextTime = nextTime / 60.0f;
        previousTime = previousTime / 60.0f;
        // the divisor is previous - next: the factor comes out negative between the two keys, as the listing has it
        const float fraction = ::ga2::fdivS(t - previousTime, previousTime - nextTime);
        if (flag != 0u)
        {
            trap::assertionFailed(failure, breakPc);
            return;
        }
        const uint32_t sp = frame.addr();
        for (uint32_t i = 0u; i < 4u; ++i)
            copyWord(previous + 4u + 4u * i, sp + 4u * i);
        for (uint32_t i = 0u; i < 4u; ++i)
            copyWord(next + 4u + 4u * i, sp + 0x10u + 4u * i);
        Axl_QuatSlerp_C04807(out, gptr<float>(sp), gptr<float>(sp + 0x10u), fraction);
    }
}

// orig zettai 0x123f08, mugen-1 0x1241a0, mugen-2 0x123f88, eigou-1 0x1241a0, eigou-2 0x1241a0; cluster C00638
// _CalcChannelQuat of common/effectmodel.c: samples the key array at time t into out (+0, +0x10, +0x20, +0x30); channel +2 is
// the key count. The assertion is at line 0x253 (zettai, mugen-2) or 0x254.
void Common_CalcChannelQuat_C00638(::ga2::gptr<float> out, ::ga2::gptr<void> channel, ::ga2::gptr<void> keys, float t)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t line = 0x253u;
#else
    constexpr uint32_t line = 0x254u;
#endif
    calcChannelQuat176(out, channel, keys, t,
                       {kData_Str_CalcChannelQuatFormat_C00638, kData_Str_CalcChannelQuatFile_C00638, line,
                        kData_Str_CalcChannelQuatFunction_C00638, kData_Str_CalcChannelQuatExpr_C00638},
                       kAddr_Common_CalcChannelQuat_C00638 + 0x204u);
}

// orig zettai 0x23c298, mugen-1 0x255d18, mugen-2 0x23dd48, eigou-1 0x262a18, eigou-2 0x256d88; cluster C04889
// _CalcChannelQuat of axl_anim.c: the same body; line 0x736 on every disc.
void Axl_CalcChannelQuat_C04889(::ga2::gptr<float> out, ::ga2::gptr<void> channel, ::ga2::gptr<void> keys, float t)
{
    calcChannelQuat176(out, channel, keys, t,
                       {kData_Str_CalcChannelQuatFormat_C04889, kData_Str_CalcChannelQuatFile_C04889, 0x736u,
                        kData_Str_CalcChannelQuatFunction_C04889, kData_Str_CalcChannelQuatExpr_C04889},
                       kAddr_Axl_CalcChannelQuat_C04889 + 0x204u);
}
GA2_END_DISC_NS
