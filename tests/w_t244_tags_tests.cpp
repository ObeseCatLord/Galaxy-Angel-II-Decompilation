// t244: packet tag words and cursor movement, using synthetic guest buffers.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "test_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kStack244 = 0x01f00000u, kBuffer244 = 0x00c00000u, kSource244 = 0x00d00000u;
        constexpr uint32_t kState244 = kData_StateBlock_7f8d20;

        uint32_t word244(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), sizeof(v));
            return v;
        }
        void put244(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, sizeof(v)); }
        void setup244()
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(kStack244);
            // Double buffering off, no open packet; current buffer is valid.
            put244(kState244 + 0x30u, 0u);
            put244(kState244 + 0x64u, kBuffer244);
        }

        void checkTag244(unsigned which, uint64_t count, uint32_t upper, uint32_t tag)
        {
            setup244();
            for (uint32_t i = 0; i < 0x40u; ++i)
                mem(kSource244)[i] = static_cast<uint8_t>(i * 7u + 3u);
            std::memset(mem(kBuffer244), 0xa5, 0x80u);
            int32_t result = 0;
            const gptr<const void> src(kSource244);
            switch (which)
            {
            case 1: result = Axl_SubmitTag1_C04610(src, count); break;
            case 2: result = Axl_SubmitTag2_C04611(src, count, upper); break;
            case 5: result = Axl_SubmitTag5_C04615(src, count, upper); break;
            case 6: result = Axl_SubmitTag6_C04616(src, count); break;
            case 7: result = Axl_SubmitTag7_C04617(src, count); break;
            }
            const uint32_t bytes = static_cast<uint32_t>(count) * 16u;
            GA2T_CHECK(result == static_cast<int32_t>(static_cast<uint32_t>(count) + 1u));
            GA2T_CHECK(word244(kBuffer244) == (static_cast<uint32_t>(count) | tag));
            GA2T_CHECK(word244(kBuffer244 + 4u) == upper);
            GA2T_CHECK(word244(kBuffer244 + 8u) == 0u && word244(kBuffer244 + 12u) == 0u);
            GA2T_CHECK(word244(kState244 + 0x64u) == kBuffer244 + 0x10u + bytes);
            GA2T_CHECK(std::memcmp(mem(kBuffer244 + 0x10u), mem(kSource244), bytes) == 0);
            GA2T_CHECK(mem(kBuffer244)[0x10u + bytes] == 0xa5u);
        }
    }

    int runW244Tags()
    {
        const int before = counters().failures;
        const unsigned ids[] = {1u, 2u, 5u, 6u, 7u};
        const uint32_t tags[] = {0x10000000u, 0x20000000u, 0x50000000u, 0x60000000u, 0x70000000u};
        for (unsigned i = 0; i < 5u; ++i)
        {
            const uint32_t upper = (ids[i] == 2u || ids[i] == 5u) ? 0x89abcdefu : 0u;
            checkTag244(ids[i], 0u, upper, tags[i]);
            checkTag244(ids[i], 1u, upper, tags[i]);
            checkTag244(ids[i], 3u, upper, tags[i]);
            // The branch tests all 64 bits even though the length uses the low word.
            checkTag244(ids[i], 0x100000000ull, upper, tags[i]);
        }
        setup244();
        Axl_SubmitFixedTag_C04640();
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t address = 0x007f8ed0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t address = 0x00516a10u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t address = 0x007fab50u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t address = 0x00525290u;
#else
        constexpr uint32_t address = 0x00517e90u;
#endif
        GA2T_CHECK(word244(kBuffer244) == 0x30000003u);
        GA2T_CHECK(word244(kBuffer244 + 4u) == address);
        GA2T_CHECK(word244(kBuffer244 + 8u) == 0x11000000u);
        GA2T_CHECK(word244(kBuffer244 + 12u) == 0x50000003u);
        GA2T_CHECK(word244(kState244 + 0x64u) == kBuffer244 + 0x10u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW244Tags);
}
GA2_END_DISC_NS
