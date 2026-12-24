// t247: synthetic dispatch, source and state cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t237_support.h"
#include "w_t57_env.h"

#include <array>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kObj = 0x00c70000u, kBase = kObj + 0x100u, kTable = kObj + 0x200u,
                           kArg = kObj + 0x300u, kFirst = kObj + 0x400u, kSecond = kObj + 0x500u,
                           kMgr = 0x00c80000u, kStub = t237test::kStubA;
        constexpr uint32_t managers[]{0x2b6688u, 0x2d2b88u, 0x2b8188u, 0x2e0c08u, 0x2d3c08u};
        constexpr uint32_t stops[]{0x2b6684u, 0x2d2b84u, 0x2b8184u, 0x2e0c04u, 0x2d3c04u};
        constexpr uint32_t gsStates[]{0x2bca68u, 0x2d8f68u, 0x2be568u, 0x2e6fe8u, 0x2d9fe8u};
        constexpr uint32_t voices[]{0x2b68e0u, 0x2d2de0u, 0x2b83e0u, 0x2e0e60u, 0x2d3e60u};
        constexpr uint32_t tables[]{0x2d4278u, 0x2f0878u, 0x2d5d78u, 0x2fe978u, 0x2f1938u};
        std::array<uint64_t, 6> args247{};
        uint64_t result247;
        unsigned calls247;
        void callback247(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            for (unsigned i = 0; i < 6u; ++i)
                args247[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4u + i]));
            ++calls247;
            ::ga2::abi::setScalarReg(ctx->r[2], result247);
            ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        }
        void seedDispatch(t237test::World &world)
        {
            std::memset(t237test::mem(kObj), 0, 0x600u);
            GA2T_CHECK(world.runtime.registerFunction(kStub, &callback247));
            calls247 = 0u;
            result247 = 0x1234u;
        }
    }

    int runW247Dispatch()
    {
        using namespace t237test;
        const int before = counters().failures;
        {
            World world;
            seedDispatch(world);
            put32(kObj, kBase);
            put32(kBase + 0x34u, kTable);
            ::t115test::put16(kTable + 0x28u, 0xfff8u);
            put32(kTable + 0x2cu, kStub);
            go(world, [&](R5900Context &, PS2Runtime &) {
                GA2T_CHECK(Common_C00053(gptr<void>(kObj), 17u, 18u, 19u) == 0x1234u);
            });
            GA2T_CHECK(calls247 == 1u && args247[0] == kBase - 8u && args247[1] == 17u);
            GA2T_CHECK(args247[2] == kBase && args247[3] == 19u);
        }
        for (unsigned slot = 1u; slot <= 2u; ++slot)
        {
            World world;
            seedDispatch(world);
            // The first word is the callback context. The manager itself holds the function slots.
            put32(managers[GA2_DISC], kMgr);
            put32(kMgr, kBase | 0x80000000u);
            put32(kMgr + slot * 4u, kStub);
            go(world, [&](R5900Context &, PS2Runtime &) {
                const uint64_t v = slot == 1u ? Common_C00561(11u, 12u, 13u, 14u, 15u) : Common_C00562(11u, 12u, 13u);
                GA2T_CHECK(v == 0x1234u);
            });
            GA2T_CHECK(calls247 == 1u && args247[0] == (0xffffffff80000000ull | kBase) && args247[1] == 11u && args247[2] == 12u && args247[3] == 13u);
            if (slot == 1u)
                GA2T_CHECK(args247[4] == 14u && args247[5] == 15u);
        }
        for (const uint32_t value : {0u, 0x80000000u})
            for (const bool truth : {false, true})
            {
                World world;
                seedDispatch(world);
                put32(kObj + 0x28u, 0x80000049u);
                put32(kObj + 0x84u, kStub);
                put32(kObj + 0x8cu, kStub);
                put32(kArg, value);
                result247 = truth ? 1u : 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    const int32_t a = Common_C04512(gptr<void>(kObj), 0x123456780000000cull, gptr<uint32_t>(kArg));
                    GA2T_CHECK(a == (truth ? 0 : 3));
                    GA2T_CHECK(args247[0] == kObj && args247[1] == 0x123456780000000cull &&
                              args247[2] == (value ? 0xffffffff80000000ull : 0ull) && args247[3] == 0xffffffff80000049ull);
                    const int32_t b = Common_C04515(gptr<void>(kObj), 0x123456780000000cull, gptr<uint32_t>(kArg));
                    GA2T_CHECK(b == (truth ? 0 : 3));
                    GA2T_CHECK(args247[1] == 0x123456780000000cull && args247[2] == (value != 0u ? 1u : 0u) &&
                              args247[3] == 0xffffffff80000049ull);
                });
                GA2T_CHECK(calls247 == 2u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW247Dispatch);

    int runW247State()
    {
        using namespace t237test;
        const int before = counters().failures;
        for (const uint32_t state : {0u, 1u, 2u, 3u})
        {
            World world;
            put32(stops[GA2_DISC], state);
            put32(stops[GA2_DISC] - 4u, 0x55u);
            put32(voices[GA2_DISC], 0u);
            put32(gsStates[GA2_DISC], state);
            put32(gsStates[GA2_DISC] - 8u, 0xffffffffu);
            go(world, [&](R5900Context &, PS2Runtime &) {
                if (state != 0u)
                    Common_C00482(); // zero would sleep
                Common_C00655();
                GA2T_CHECK(Common_C00939() == 0u);
                GA2T_CHECK(Common_C00940() == 0u);
                GA2T_CHECK(Common_C00938(0x98765432u) == 0u);
            });
            GA2T_CHECK(get32(stops[GA2_DISC] - 4u) == 0x55u);
            GA2T_CHECK(get32(voices[GA2_DISC]) == 0u);
            GA2T_CHECK(get32(gsStates[GA2_DISC]) == state);
            GA2T_CHECK(get32(gsStates[GA2_DISC] - 4u) == 1u && get32(gsStates[GA2_DISC] + 4u) == 0x98765432u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW247State);

    int runW247Tree()
    {
        using namespace t57env;
        const int before = counters().failures;
        Env57 env;
        std::memset(mem(kObj), 0, 0x300u);
        put32(kObj + 4u, kBase);
        put32(kBase + 8u, kBase);
        put32(kBase + 0xcu, kBase);
        const uint32_t first = Common_C00135(gptr<void>(kObj), 0x80000000u);
        const uint32_t again = Common_C00135(gptr<void>(kObj), 0x80000000u);
        const uint32_t second = Common_C00135(gptr<void>(kObj), 7u);
        GA2T_CHECK(first != 0u && again == first && second != 0u && second != first);
        if (first && second)
            GA2T_CHECK(get32(first + 0x10u) == 0x80000000u && get32(second + 0x10u) == 7u);
        GA2T_CHECK(get32(kObj + 8u) == 2u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW247Tree);

    int runW247Source()
    {
        using namespace t237test;
        const int before = counters().failures;
        for (const uint32_t busy : {1u, 2u})
        {
            World world;
            std::memset(mem(kMgr), 0, 0x2000u);
            put32(kData_Ptr_HandleList_t237, kMgr);
            put32(kMgr + 8u, busy);
            go(world, [&](R5900Context &, PS2Runtime &) {
                GA2T_CHECK(Common_C00895(0u, kArg, 0u, gptr<void>(kFirst), 0u, 0u, 9u, 0.0f) == 0u);
                GA2T_CHECK(Common_C00896(0u, kArg, gptr<void>(kFirst), 0u, 0u, 0.0f) == 0u);
                GA2T_CHECK(Common_C00897(0u, kArg, 0u, gptr<void>(kFirst), 0u, 0u, 9u, 0.0f) == 0u);
                GA2T_CHECK(Common_C00898(0u, kArg, gptr<void>(kFirst), 0u, 0u, 0.0f) == 0u);
            });
        }
        // A kept source consumes a free link after the factory appends it to the handle chain.
        for (const bool second : {false, true})
        {
            World world;
            std::memset(mem(kMgr), 0, 0x2000u);
            std::memset(mem(kFirst), 0, 0x100u);
            put32(kFirst, 0xffffffffu); // no voice entry to acquire
            put32(kData_Ptr_HandleList_t237, kMgr);
            put32(kMgr + 0x20u, kMgr + 0x20u);
            put32(kMgr + 0x24u, kMgr + 0x20u);
            put32(kMgr + 0x182cu, 1u);
            put32(kMgr + 0x102cu, 0u);
            put32(kMgr + 0x82cu, kSecond);
            go(world, [&](R5900Context &, PS2Runtime &) {
                AxlFixedMemPool_Init(gptr<void>(kData_Pool_Scream_t173), kObj + 0x1000u, 0x400,
                                     GA2_FAMILY_IS(A) ? 0xc0 : 0xe0);
                const uint32_t entry = second
                    ? Common_C00897(0u, kArg, 1u, gptr<void>(kFirst), 0u, 0u, 9u, 0.0f)
                    : Common_C00895(0u, kArg, 1u, gptr<void>(kFirst), 0u, 0u, 9u, 0.0f);
                GA2T_CHECK(entry == kSecond);
            });
            const uint32_t link = get32(kMgr + 0x20u);
            GA2T_CHECK(link >= kObj + 0x1004u && link < kObj + 0x1400u);
            if (link >= kObj + 0x1004u && link < kObj + 0x1400u)
            {
                const uint32_t node = link - 4u;
                GA2T_CHECK(get32(node + 0x20u) == 9u && get32(node + 0xcu) == kSecond);
                GA2T_CHECK(get32(node + 0x10u) == kArg && get32(kMgr + 0x2cu) == node);
            }
            GA2T_CHECK(get32(kMgr + 0x182cu) == 0u);
        }
        {
            World world;
            std::memset(mem(kObj), 0, 0x600u);
            put32(kFirst, 0xffffffffu);
            put32(kSecond, 0xffffffffu);
            go(world, [&](R5900Context &, PS2Runtime &) {
                GA2T_CHECK(Common_C00872(gptr<void>(kObj), gptr<const void>(kFirst), gptr<const void>(kSecond)) == -1);
            });
            GA2T_CHECK(get32(kObj) == 0xffffffffu);
            constexpr uint32_t offset = GA2_FAMILY_IS(A) ? 0x30u : 0x40u;
            GA2T_CHECK(get32(kObj + offset) == 0xffffffffu);
        }
        {
            World world;
            put32(kObj, 0u);
            go(world, [&](R5900Context &, PS2Runtime &) { CSpaceSoundSourceControlImp_vfn_3(gptr<void>(kObj), 2u); });
            GA2T_CHECK(get32(kObj) == tables[GA2_DISC]);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW247Source);

    int runW247Voice()
    {
        using namespace t237test;
        const int before = counters().failures;
        World world;
        put32(kData_Word_VoiceManager_t227, kMgr);
        std::memset(mem(kMgr), 0, 0x100u);
        put32(kEntry, 0x100u);
        put32(kEntry + 8u, 2u);
        for (unsigned i = 0; i < 24u; ++i)
            put32(kMgr + 8u + 4u * i, kEntry);
        go(world, [&](R5900Context &, PS2Runtime &) {
            GA2T_CHECK(Common_C00842(17) == static_cast<int32_t>(kMgr)); // every voice busy
        });
        return counters().failures - before;
    }
    GA2T_REGISTER(runW247Voice);
}
GA2_END_DISC_NS
