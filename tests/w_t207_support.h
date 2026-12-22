// t207 test support: a native and the callee sequence of its listing are run from the same seeded state, each on a guest
// thread of a fresh runtime; everything but the dead stack and the model's scratch must come out the same.
#pragma once
#include "ga2gen.h"

#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t207test
{
    using ::ga2::gptr;
    using namespace t194test;

    constexpr uint32_t kScratch207 = 0x00aa0000u;

    inline uint64_t sx207(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    inline void readOnly207()
    {
#ifdef runNative
        // origcheck.py supplies the game's read-only data to the original: both runs of a comparison need it
        ::origcheck::readOnlyData();
#endif
    }

    // the disc's gp: sceSifCallRpc keeps the caller's gp in the client data, and an original runs with the real one
    inline constexpr uint32_t kGp207[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};

    using Seed207 = std::function<void(World &)>;
    using Body207 = std::function<uint64_t(R5900Context &, PS2Runtime &)>;
    struct Shot207
    {
        uint64_t result = 0x5a5a5a5au;
        std::vector<uint8_t> image;
    };

    inline Shot207 shot207(const Seed207 &seed, const Body207 &body)
    {
        Shot207 out;
        World world;
        readOnly207();
        seed(world);
        onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
            c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // vf0 = (0, 0, 0, 1) as the runtime's threads have it
            set(c, 29u, kSp);
            set(c, 28u, kGp207[GA2_DISC]);
            ::ga2::g_env.ctx = &c;
            out.result = body(c, rt);
        });
        out.image.assign(mem(0u), mem(0u) + 0x2000000u);
        std::memset(out.image.data() + kSp - 0x3000u, 0, 0x3100u);
        std::memset(out.image.data() + kScratch207, 0, 0x1000u);
        return out;
    }

    inline void same207(const Seed207 &seed, const Body207 &native, const Body207 &model, int line)
    {
        const Shot207 got = shot207(seed, native), want = shot207(seed, model);
        GA2T_CHECK(got.result == want.result);
        if (got.result != want.result)
            std::fprintf(stderr, "t207 line %d: result %llx want %llx\n", line,
                         static_cast<unsigned long long>(got.result), static_cast<unsigned long long>(want.result));
        const bool equal = got.image == want.image;
        GA2T_CHECK(equal);
        if (!equal)
        {
            size_t i = 0;
            while (got.image[i] == want.image[i])
                ++i;
            std::fprintf(stderr, "t207 line %d: first difference at %zx: got %02x want %02x\n", line, i, got.image[i],
                         want.image[i]);
        }
    }
}
GA2_END_DISC_NS
