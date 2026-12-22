// t177: the script object reset and destroy (C04502, C07246), the history statistics (C04007) and the basis turn (C02038).
// Expected values are computed from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t177.h"
#include "w_t157_support.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t177b
    {
        using namespace t57env;
        using ::ga2::gptr;
        uint64_t get64(uint32_t at)
        {
            uint64_t v;
            std::memcpy(&v, mem(at), 8u);
            return v;
        }
        constexpr uint32_t kSelf = 0x00c70000u, kWindowRows = 0x00c80000u;

        std::vector<uint8_t> bytes(uint32_t at, uint32_t n) { return std::vector<uint8_t>(mem(at), mem(at) + n); }

        std::vector<std::pair<uint32_t, uint32_t>> &callbackSeen()
        {
            static std::vector<std::pair<uint32_t, uint32_t>> v;
            return v;
        }
        void entryStub(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            callbackSeen().push_back({static_cast<uint32_t>(get(*ctx, 4u)), static_cast<uint32_t>(get(*ctx, 5u))});
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
    }

    // ---------------------------------------------------------------- C04502
    int runW177AsnReset()
    {
        using namespace t177b;
        const int before = counters().failures;
        for (const uint32_t nodes : {0u, 2u})
        {
            Env57 env;
            std::memset(mem(kSelf), 0x5a, 0x90u);
            put32(kSelf + 4u, 0x00800100u);
            put32(kSelf + 8u, 0x00002340u);
            put32(kData_Word_AsnFreeCount_t157, 100u);
            const uint32_t head = kSelf + 0x34u;
            uint32_t list[2] = {0u, 0u};
            for (uint32_t i = 0; i < nodes; ++i)
                list[i] = allocate57(0x20u).addr;
            put32(head, nodes ? list[0] : head);
            put32(head + 4u, nodes ? list[nodes - 1u] : head);
            for (uint32_t i = 0; i < nodes; ++i)
            {
                put32(list[i], i + 1u < nodes ? list[i + 1u] : head);
                put32(list[i] + 4u, i ? list[i - 1u] : head);
                put32(list[i] + 8u, allocate57(0x10u).addr);
            }
            std::vector<uint8_t> want = bytes(kSelf, 0x90u);
            const auto word = [&](uint32_t offset, uint32_t value) { std::memcpy(want.data() + offset, &value, 4u); };
            word(0x5cu, 0xffffffffu);
            word(0x64u, 0u);
            word(0x10u, 0x00802440u);
            word(0x1cu, 0u);
            word(0xcu, 0x00800100u);
            word(0x14u, 0x00800100u);
            word(0x20u, 0xffffffffu);
            word(0x2cu, 0u);
            word(0x30u, 0u);
            word(0x60u, 0u);
            word(0x34u, head);
            word(0x38u, head);
            Asn_ResetObject_C04502(gptr<void>(kSelf));
            GA2T_CHECK(bytes(kSelf, 0x90u) == want);
            GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == 100u + 2u * nodes);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177AsnReset);

    // ---------------------------------------------------------------- C07246
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW177AsnDestroy()
    {
        using namespace t177b;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kCallback = 0x00220d98u;
#else
        constexpr uint32_t kCallback = 0x00222848u;
#endif
        for (const uint32_t flags : {0u, 1u, 2u, 3u})
            for (const bool withTable : {false, true})
            {
                Env57 env;
                auto &runtime = env.scope.runtime;
                GA2T_CHECK(runtime.registerFunction(kCallback, &entryStub));
                callbackSeen().clear();
                std::memset(mem(kSelf), 0x5a, 0x90u);
                put32(kSelf, flags);
                const uint32_t owned = allocate57(0x40u).addr;
                put32(kSelf + 4u, (flags & 1u) ? owned : 0x00001234u);
                uint32_t table = 0u;
                if (withTable)
                {
                    table = allocate57(0x20u).addr;
                    const uint32_t array = allocate57(8u).addr;
                    const uint32_t first = allocate57(0x10u).addr, second = allocate57(0x10u).addr;
                    put32(table + 4u, 2u);
                    put32(table + 0xcu, array);
                    put32(array, first);
                    put32(array + 4u, second);
                    put32(first + 4u, 0x111u);
                    put32(first + 8u, 0x222u);
                    put32(first + 0xcu, 0u);
                    put32(second + 4u, 0x333u);
                    put32(second + 8u, 0x444u);
                    put32(second + 0xcu, 0u);
                }
                put32(kSelf + 0x68u, table);
                const uint32_t head = kSelf + 0x34u;
                const uint32_t node = allocate57(0x20u).addr;
                put32(head, node);
                put32(head + 4u, node);
                put32(node, head);
                put32(node + 4u, head);
                put32(node + 8u, allocate57(0x10u).addr);
                put32(kData_Word_AsnFreeCount_t157, 100u);
                std::vector<uint8_t> want = bytes(kSelf, 0x90u);
                const auto word = [&](uint32_t offset, uint32_t value) { std::memcpy(want.data() + offset, &value, 4u); };
                for (const uint32_t offset : {0x0u, 0x4u, 0x8u, 0x1cu, 0x28u, 0x68u, 0x6cu, 0x70u, 0x74u, 0x78u, 0x84u, 0x88u})
                    word(offset, 0u);
                word(0x20u, 0xffffffffu);
                word(0x34u, head);
                word(0x38u, head);
                GA2T_CHECK(Asn_DestroyObject_C07246(gptr<void>(kSelf)) == -1);
                GA2T_CHECK(bytes(kSelf, 0x90u) == want);
                const uint32_t freed = ((flags & 1u) ? 1u : 0u) + (withTable ? 4u : 0u) + 2u;
                GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == 100u + freed);
                if (withTable)
                    GA2T_CHECK((callbackSeen() ==
                                std::vector<std::pair<uint32_t, uint32_t>>{{0x111u, 0x222u}, {0x333u, 0x444u}}));
                else
                    GA2T_CHECK(callbackSeen().empty());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177AsnDestroy);
#endif

    // ---------------------------------------------------------------- C04007
    int runW177HistoryInfo()
    {
        using namespace t177b;
        const int before = counters().failures;
        constexpr uint32_t kHistory = 0x00c71000u;
        struct Numbers
        {
            uint32_t used, total;
            float percent;
        };
        const Numbers numbers[] = {{3u, 8u, 37.5f}, {0xc0000000u, 0x80000000u, 150.0f}, {0x80000000u, 0xc0000000u, 0.0f},
                                   {0x80000001u, 16u, 0.0f}};
        // stop = number of lines printed before the window's words differ (the text buffer is laid over them); 4 = all
        for (const Numbers &n : numbers)
            for (uint32_t stop = 0; stop <= 4u; ++stop)
            {
                Env57 env;
                const bool overlay = stop >= 1u && stop <= 2u;
                const uint32_t window = kData_TextWindow_t177;
                std::memset(mem(window), 0, 0x88u);
                const uint32_t width = overlay ? 16u : 48u;
                const uint32_t buffer = overlay ? kData_TextWindowWordA_t177 - (stop - 1u) * width : kWindowRows;
                put32(window + 0xcu, width);
                put32(window + 0x10u, 100u);
                put32(window + 0x14u, buffer);
                put32(window + 0x1cu, 8u);
                std::memset(mem(kWindowRows), 0, 0x400u);
                t157test::seedStdio();
                putString57(kData_StrHistoryTitle_t177, "title\n");
                putString57(kData_StrHistoryBuffer_t177, overlay ? "b %u\n" : "%u/%u %llx\n");
                putString57(kData_StrHistoryLines_t177, "lines %d\n");
                putString57(kData_StrHistoryData_t177, "data %d\n");
                if (stop == 0u)
                    put32(kData_TextWindowWordA_t177, 1u);
                put32(kSelf + 4u, kHistory);
                put32(kSelf + 0x10u, 0xfffffffbu);
                put32(kHistory + 0x38u, n.used);
                put32(kHistory + 0x2cu, n.total);
                put32(kHistory + 0x18u, 77u);
                Game_PrintHistoryInfo_C04007(gptr<void>(kSelf));
                const uint32_t printed = get32(window + 0x24u);
                // with the buffer on the words the printed line makes them differ, so nothing follows it
                const uint32_t lines = stop == 0u ? 0u : overlay ? stop : 4u;
                if (stop == 3u)
                    continue;
                GA2T_CHECK(printed == lines);
                if (stop == 2u)
                {
                    // the buffer line was the last one printed: its arguments are still in the append's frame
                    const uint32_t spill = kStack57 - 0x50u - 0x480u;
                    const float used = static_cast<float>(static_cast<double>(n.used));
                    const float total = static_cast<float>(static_cast<double>(n.total));
                    const float percent = (used / total) * 100.0f;
                    const double wide = percent;
                    uint64_t raw;
                    std::memcpy(&raw, &wide, sizeof raw);
                    GA2T_CHECK(get64(spill + 0x450u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n.used))));
                    GA2T_CHECK(get64(spill + 0x458u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n.total))));
                    GA2T_CHECK(get64(spill + 0x460u) == raw);
                    GA2T_CHECK(std::memcmp(mem(spill + 0x430u), &percent, 4u) == 0);
                }
                const auto row = [&](uint32_t i) { return std::string(reinterpret_cast<const char *>(mem(buffer + i * width))); };
                if (lines == 4u)
                {
                    char expect[64];
                    // words with bit 31 set are converted as unsigned values; the percent goes on as a double
                    const float used = static_cast<float>(static_cast<double>(n.used));
                    const float total = static_cast<float>(static_cast<double>(n.total));
                    const float percent = (used / total) * 100.0f;
                    GA2T_CHECK(n.percent == 0.0f || percent == n.percent);
                    const double wide = percent;
                    unsigned long long raw;
                    std::memcpy(&raw, &wide, sizeof raw);
                    // the guest's printf prints the low word of the double for %llx; all 64 bits are checked at stop 2
                    std::snprintf(expect, sizeof expect, "%u/%u %x", n.used, n.total, static_cast<uint32_t>(raw));
                    GA2T_CHECK(row(0) == "title" && row(1) == expect && row(2) == "lines -5" && row(3) == "data 77");
                }
                else if (lines >= 1u)
                    GA2T_CHECK(row(0) == "title");
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177HistoryInfo);

    // ---------------------------------------------------------------- C02038
    int runW177TurnBasis()
    {
        using namespace t177b;
        const int before = counters().failures;
        constexpr uint32_t kTarget = 0x00c72000u, kFrom = 0x00c72100u, kTargetModel = 0x00c72200u, kMatrix = 0x00c72300u;
        struct Case
        {
            float from[4], target[4], angle, step;
        };
        const Case cases[] = {
            {{2.0f, 0.0f, 0.0f, 7.0f}, {0.0f, 0.0f, 5.0f, 9.0f}, 0.25f, 0.5f},
            {{1.0f, 2.0f, -3.0f, 1.0f}, {-4.0f, 0.5f, 2.0f, 1.0f}, 3.0f, 2.0f},
            {{0.3f, -0.7f, 0.2f, 0.0f}, {-0.1f, 0.4f, 0.9f, 0.0f}, 0.75f, 0.125f},
        };
        for (const Case &c : cases)
        {
            Env57 env;
            float basis[4][4] = {{0.5f, 1.0f, -2.0f, 3.0f}, {4.0f, -0.25f, 8.0f, 0.5f}, {-1.5f, 6.0f, 0.75f, 2.0f},
                                 {10.0f, 20.0f, 30.0f, 40.0f}};
            std::memcpy(mem(kSelf + 0x70u), basis, sizeof basis);
            std::memcpy(mem(kSelf + 0x90u), c.from, 16u); // the direction row is also the third basis row
            std::memcpy(basis[2], c.from, 16u);
            std::memcpy(mem(kTarget), c.target, 16u);
            std::memcpy(mem(kFrom), c.from, 16u);
            std::memcpy(mem(kTargetModel), c.target, 16u);
            std::memset(mem(kMatrix), 0, 0x40u); // the native starts from the identity
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kMatrix + 20u * i, 0x3f800000u);
            const float limit = c.step * c.angle;
            (void)Common_BuildAlignRotation_C00067(gptr<float>(kMatrix), gptr<float>(kFrom), gptr<float>(kTargetModel), limit);
            float m[4][4];
            std::memcpy(m, mem(kMatrix), sizeof m);
            float want[4][4];
            for (int r = 0; r < 4; ++r)
                for (int lane = 0; lane < 4; ++lane)
                {
                    // the fourth row is (0, 0, 0, 1) while it is multiplied
                    const float x = r == 3 ? 0.0f : basis[r][0], y = r == 3 ? 0.0f : basis[r][1];
                    const float z = r == 3 ? 0.0f : basis[r][2], w = r == 3 ? 1.0f : basis[r][3];
                    float acc = m[0][lane] * x;
                    float t = m[1][lane] * y;
                    acc = acc + t;
                    t = m[2][lane] * z;
                    acc = acc + t;
                    t = m[3][lane] * w;
                    want[r][lane] = acc + t;
                }
            std::memcpy(want[3], basis[3], 16u);

            std::memcpy(mem(kSelf + 0x70u), basis, sizeof basis);
            Game_TurnBasisTowards_C02038(gptr<void>(kSelf), gptr<float>(kTarget), c.angle, c.step);
            GA2T_CHECK(std::memcmp(mem(kSelf + 0x70u), want, sizeof want) == 0);
            GA2T_CHECK(std::memcmp(mem(kTarget), mem(kTargetModel), 16u) == 0); // the target is normalised in place
            GA2T_CHECK(std::memcmp(want, basis, 0x30u) != 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177TurnBasis);
} // namespace tests
GA2_END_DISC_NS
