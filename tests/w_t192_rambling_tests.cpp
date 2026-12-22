// t192 tests: C03913, the walking character's update.
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t192.h"
#include "w_t180_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00680000u, kTarget = 0x00681000u, kTables = 0x00682000u, kFirst = 0x00684000u,
                           kGen = 0x00685000u, kModels = 0x00690000u, kData = 0x006a0000u, kRecords = 0x006b0000u,
                           kClumps = 0x006c0000u, kNodes192 = 0x006d0000u, kRows = 0x006e0000u, kHeaps = 0x00c00000u,
                           kHandle = (0x35u << 16) | 2u, kNone = 0x12345678u;

        uint32_t model(uint32_t i) { return kModels + 0x100u * i; }
        uint32_t node192(uint32_t i) { return kNodes192 + 0x100u * i; }
        float time0(uint32_t i) { return 5.0f + 0.25f * static_cast<float>(i); }

        struct Ramble
        {
            int32_t state;
            float time;
            int32_t motion, second;       // self +0x50 / +0x54 before
            uint32_t tables;              // 0: no handle; 1: handle resolves; 2: handle, the table is made now
            int32_t targetMotion;
            bool print;
        };

        void seed(const Ramble &k)
        {
            std::memset(mem(kSelf), 0, 0x200u);
            for (uint32_t i = 0; i < 16u; ++i)
                putFloat(kSelf + 4u * i, 1.5f + 0.5f * static_cast<float>(i));
            put32(kSelf + 0x44u, k.tables != 0u ? kHandle : kNone);
            put32(kSelf + 0x50u, static_cast<uint32_t>(k.motion));
            put32(kSelf + 0x54u, static_cast<uint32_t>(k.second));
            put32(kSelf + 0x124u, static_cast<uint32_t>(k.state));
            putFloat(kSelf + 0x128u, k.time);
            put32(kSelf + 0x12cu, 0x66u);
            for (uint32_t i = 0; i < 12u; ++i)
            {
                put32(kSelf + 0x58u + 4u * i, kRecords + 0x20u * i);
                put32(kSelf + 0x88u + 4u * i, model(i));
                const uint32_t m = model(i), data = kData + 0x100u * i, header = m + 0x80u;
                std::memset(mem(m), 0, 0x100u);
                put32(m, 1u);
                putFloat(m + 4u, time0(i));
                put32(m + 0xcu, header);
                put32(header + 4u, 1u);
                put32(header + 8u, 1u);
                put32(m + 0x14u, m + 0xc0u);
                put32(m + 0x1cu, data);
                std::memset(mem(data), 0, 0x100u);
                put32(data + 0x10u + 4u, 0x10u);
                put16(data + 0x20u, 0xffffu);
                const uint32_t clump = kClumps + 0x20u * i, node = node192(i);
                put32(kRecords + 0x20u * i + 4u, clump);
                put32(clump + 0xcu, node);
                std::memset(mem(node), 0, 0x100u);
                for (uint32_t d = 0; d < 4u; ++d)
                    putFloat(node + 0x30u + 0x14u * d, 1.0f);
                std::memset(mem(node + 0x70u), 0xee, 0x40u);
            }
            put32(kData_Word_RamblingSentinel_t192, kNone);
            std::memset(mem(kTables), 0, 0x1500u);
            put32(kTables + 4u, kFirst);
            put32(kTables + 8u, kFirst + 16u);
            put32(kTables + 0x14u, kGen);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * i, i == 2u ? kTarget : 0u);
                put32(kGen + 4u * i, i == 2u ? 0x35u : 0x30u + i);
            }
            put32(kData_Ptr_RaHandleTables_t186, k.tables == 1u ? kTables : 0u);
            seedHeap(kData_Heap_C00077, kHeaps, 0x40000u);
            seedHeap(kData_Heap_t181, kHeaps, 0x40000u);
            // a table made now resolves nothing: the target is address 0
            for (const uint32_t target : {kTarget, 0u})
            {
                const float base = target == 0u ? 40.0f : 10.0f;
                for (uint32_t i = 0; i < 4u; ++i)
                    putFloat(target + 0x50u + 4u * i, base + static_cast<float>(i));
                put32(target + 0x80u, static_cast<uint32_t>(k.targetMotion));
            }
            put32(kData_Word_AnimDebugLeft_t192, 0x31u);
            put32(kData_Word_AnimDebugLeft_t192 + 4u, k.print ? 0x31u : 0x32u);
            const uint32_t text = kData_Obj_AnimDebugText_t192;
            std::memset(mem(text), 0, 0x40u);
            std::memset(mem(kRows), 0x55, 0x100u);
            put32(text + 0x0cu, 16u);
            put32(text + 0x10u, 2u);
            put32(text + 0x14u, kRows);
            put32(text + 0x1cu, 4u);
            std::memcpy(mem(kData_Str_AnimDebug_t192), "anim", 5u);
        }

        void ramble(const Ramble &k, bool guest)
        {
            constexpr float kDt = 0.125f;
            World w;
            seed(k);
            w.env.prepare();
            std::memset(mem(kStack - 0x50u - 0x480u), 0x66, 0x480u);
            std::vector<uint8_t> matrix;
            invoke<&Game_UpdateRamblingObj_C03913>(w.env, guest, kAddr_Game_UpdateRamblingObj_C03913, gptr<void>(kSelf), kDt);
            GA2T_CHECK(w.env.preserved());

            int32_t want = k.motion, second = k.second;
            if (k.tables != 0u)
                want = k.targetMotion;
            const int32_t current = k.motion;
            float first = kDt, secondStep = kDt, time = k.time;
            uint32_t state = static_cast<uint32_t>(k.state), status = 0x66u;
            bool wroteTime = false;
            if (k.state == 1)
            {
                time += kDt;
                wroteTime = true;
                status = 5u;
                second = -1;
                want = 9;
                if (time > 0.64f)
                    first = 0.0f;
                if (time > 1.5f)
                {
                    status = 1u;
                    state = 2u;
                    time = 0.0f;
                }
            }
            else if (k.state == 0)
            {
                second = -1;
                status = 0xffffffffu;
            }
            else if (k.state == 2)
            {
                want = 10;
                second = 11;
                time += kDt;
                wroteTime = true;
                if (time > 5.2f)
                {
                    time = 0.0f;
                    state = 3u;
                }
                else if (time >= 2.1f)
                    secondStep = 0.0f;
            }
            else if (k.state == 3)
            {
                want = 10;
                second = 11;
                time += kDt;
                wroteTime = true;
                if (time > 0.5f)
                {
                    state = 0u;
                    status = 0xffffffffu;
                }
            }
            (void)wroteTime;
            GA2T_CHECK(get32(kSelf + 0x124u) == state && get32(kSelf + 0x12cu) == status && isFloat(kSelf + 0x128u, time));
            GA2T_CHECK(get32(kSelf + 0x50u) == static_cast<uint32_t>(want) && get32(kSelf + 0x54u) == static_cast<uint32_t>(second));

            const bool restartFirst = want != current, restartSecond = second != k.second && second >= 0;
            for (uint32_t i = 0; i < 12u; ++i)
            {
                const bool isFirst = static_cast<int32_t>(i) == want, isSecond = static_cast<int32_t>(i) == second;
                const bool restarted = (isFirst && restartFirst) || (isSecond && restartSecond);
                float t = restarted ? 0.0f : time0(i);
                if (isFirst)
                    t += first;
                if (isSecond)
                    t += secondStep;
                GA2T_CHECK(isFloat(model(i) + 4u, t));
                GA2T_CHECK(get32(model(i)) == (restarted ? 3u : 1u));
                if (isFirst || isSecond)
                    GA2T_CHECK(std::memcmp(mem(node192(i) + 0x70u), mem(kSelf), 0x40u) == 0);
                else
                    GA2T_CHECK(get32(node192(i) + 0x70u) == 0xeeeeeeeeu);
                if (!isFloat(model(i) + 4u, t))
                    std::fprintf(stderr, "C03913 state %d model %u time %f want %f\n", k.state, i, floatOf(get32(model(i) + 4u)), t);
            }

            const uint32_t source = k.tables == 2u ? 0u : kTarget;
            const float base = k.tables == 2u ? 40.0f : 10.0f;
            if (k.tables != 0u)
            {
                GA2T_CHECK(std::memcmp(mem(kSelf + 0x30u), mem(source + 0x50u), 0x10u) == 0);
                // the copy on the stack with 1 subtracted from y, which nothing reads
                GA2T_CHECK(isFloat(kStack - 0x50u + 4u, base + 1.0f - 1.0f) && isFloat(kStack - 0x50u + 8u, base + 2.0f));
            }
            else
                GA2T_CHECK(isFloat(kSelf + 0x30u, 1.5f + 0.5f * 12.0f));
            if (k.tables == 2u)
            {
                const uint32_t tables = get32(kData_Ptr_RaHandleTables_t186);
                GA2T_CHECK(tables >= kHeaps && tables < kHeaps + 0x40000u);
            }

            const uint32_t frame = kStack - 0x50u - 0x480u;
            if (!k.print)
            {
                GA2T_CHECK(get32(kRows) == 0x55555555u); // (the callees use that stack range too)
                return;
            }
            const float shown = floatOf(get32(model(static_cast<uint32_t>(want)) + 4u));
            const double wide = shown;
            uint64_t bits;
            std::memcpy(&bits, &wide, 8);
            GA2T_CHECK(isFloat(frame + 0x430u, shown) && get64(frame + 0x450u) == bits);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(frame + 0x10u)), "anim") == 0);
            GA2T_CHECK(std::memcmp(mem(kRows), "anim", 4u) == 0);
        }
    }

    int runW192Rambling()
    {
        const int before = ::ga2test::counters().failures;
        const Ramble cases[] = {
            {0, 0.25f, 1, 2, 0u, 3, false},   {0, 0.25f, 1, -1, 0u, 3, true},    {0, 0.25f, 1, 2, 1u, 3, false},
            {0, 0.25f, 3, 2, 1u, 3, true},    {0, 0.25f, 1, 2, 2u, 4, false},    {1, 0.25f, 9, -1, 0u, 3, false},
            {1, 0.625f, 1, 2, 0u, 3, false},  {1, 1.375f, 9, 4, 1u, 3, true},    {1, 1.4375f, 1, 2, 0u, 3, false},
            {2, 0.25f, 1, 2, 0u, 3, false},   {2, 1.875f, 10, 11, 0u, 3, false}, {2, 2.0f, 10, 11, 1u, 3, true},
            {2, 5.0f, 10, 11, 0u, 3, false},  {2, 5.125f, 10, 2, 0u, 3, false},  {3, 0.25f, 10, 11, 0u, 3, false},
            {3, 0.375f, 1, 2, 0u, 3, false},  {3, 0.4375f, 10, -1, 1u, 3, true}, {4, 0.25f, 1, 2, 0u, 3, false},
            {-1, 0.25f, 1, 2, 1u, 3, false},  {4, 0.25f, 1, 5, 1u, 5, false},    {4, 0.25f, 1, -1, 1u, 6, false},
        };
        for (const bool guest : {false, true})
            for (const Ramble &k : cases)
                ramble(k, guest);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW192Rambling);
}
GA2_END_DISC_NS
