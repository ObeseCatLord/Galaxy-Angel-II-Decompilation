// t192 tests: the display list kick (scripted register accesses, see w_t169_support.h) and the state setting for a pair of
// textures.
#include "ga2gen.h"

#include "ga2/data_addr_n4_c.h"
#include "ga2/data_addr_wave_t192.h"
#include "w_t179_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t179test;

    namespace
    {
        Effect wide192(Effect e, uint32_t bytes)
        {
            e.bytes = static_cast<decltype(e.bytes)>(bytes);
            return e;
        }

        struct Kick
        {
            int32_t count;
            uint32_t index;
            uint64_t inInterrupt;
            int32_t reset; // the word at +0x94
        };

        void kickCases()
        {
            constexpr uint32_t kChannel = 0x1000A000u, kTimerCount = 0x10000800u, kD1 = 0x10009000u;
            const Kick cases[] = {{0, 0u, 0u, 0},  {-5, 1u, 0u, 0},          {1, 0u, 0u, -1},
                                  {1, 1u, 1u, 0},  {2, 0u, 0x100000000ull, 7}, {2, 1u, 0u, -1},
                                  {3, 5u, 1u, 0x7fffffff}};
            for (const bool guest : {false, true})
                for (const Kick &k : cases)
                {
                    World world;
                    GA2T_CHECK(world.ram != nullptr);
                    const uint32_t state = kData_Obj_GsKick_t192;
                    std::memset(mem(state), 0x5a, 0x100u);
                    put32(state + 0x3cu, static_cast<uint32_t>(k.count));
                    put32(state + 0x38u, k.index);
                    const uint32_t list = 0xf0345670u + 0x100u * k.index;
                    put32(state + (k.index << 4) + 0x10u, list);
                    put32(state + 0x94u, static_cast<uint32_t>(k.reset));
                    put32(state + 0x98u + 4u, kTimerCount);
                    put32(state + 0x98u + 0x18u, 0xffffffffu);
                    put32(kData_SceTable10 + 4u, kChannel);
                    std::vector<uint8_t> want(mem(state), mem(state) + 0x100u);
                    const auto set = [&](uint32_t offset, uint32_t v) { std::memcpy(want.data() + offset, &v, 4); };

                    std::vector<Effect> script;
                    uint32_t expected = static_cast<uint32_t>(k.count);
                    if (k.count > 0)
                    {
                        const uint32_t tag = list & 0x0fffffffu;
                        append(script, {L(kD1, 0u), L(0x1000A000u, 0u), L(0x10003C00u, 0u), L(0x10003020u, 0u),
                                        S(0x1000E010u, 2u), L(kChannel, 0x1000u), S(kChannel, 0x10c0u)});
                        // the flush; a1 still holds the DMA status address, a2 and a3 are the caller's
                        script.push_back(K(k.inInterrupt == 0u ? 0x64 : -0x68, 0u, 0x1000E010u, 0x22u, 0x33u));
                        if (k.reset >= 0)
                        {
                            script.push_back(wide192(S(0x12001000u, 2u), 8u));
                            script.push_back(L(kTimerCount, 0x89abcdefu));
                            set(0xb8u, 0x89abcdefu);
                            set(0xbcu, 0u);
                        }
                        append(script, {L(kChannel, 0x10c0u), L(kChannel + 0x30u, 0u), S(kChannel + 0x30u, tag),
                                        L(kChannel, 0x10c0u), S(kChannel + 0x20u, 0u), S(kChannel, 0x11c5u)});
                        expected = 0x11c5u;
                        set(0xcu + (k.index << 4), 3u);
                        set(0x34u, k.index);
                        set(0x3cu, static_cast<uint32_t>(k.count - 1));
                        if (k.count - 1 > 0)
                            set(0x38u, k.index == 0u ? 1u : 0u);
                    }
                    R5900Context &c = world.ctx;
                    ::ga2::g_env.ctx = &c;
                    int32_t result = 0x7777;
                    const bool same = replayKernel(world, script, [&] {
                        ::ga2::abi::setScalarReg(c.r[5], 0x11u);
                        ::ga2::abi::setScalarReg(c.r[6], 0x22u);
                        ::ga2::abi::setScalarReg(c.r[7], 0x33u);
                        c.r[29] = _mm_cvtsi64_si128(kSp);
                        if (guest)
                            result = static_cast<int32_t>(
                                enter<&Gs_KickPendingList_C04576>(kAddr_Gs_KickPendingList_C04576, c, world.runtime, {k.inInterrupt}));
                        else
                        {
                            c.pc = 0x00104000u;
                            result = Gs_KickPendingList_C04576(k.inInterrupt);
                        }
                    });
                    GA2T_CHECK(same);
                    GA2T_CHECK(static_cast<uint32_t>(result) == expected);
                    GA2T_CHECK(std::memcmp(mem(state), want.data(), want.size()) == 0);
                }
        }
    }

    int runW192Kick()
    {
        const int before = ::ga2test::counters().failures;
        kickCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW192Kick);
}
GA2_END_DISC_NS
