// t110: art-free test of the jalr pilot C01463 (CObjBase::vfn_2). A stub handler is registered in the test function table
// (tests/w_t80_table.cpp) at an address with no function; the object's +0x4c points at it. Each case runs as a guest entry
// (registers set, ctx->pc == entry) and as a C++ call. Expected values come from the listing: the handler runs with a0 =
// the object, sp = entry sp - 0x10 and the caller's ra saved at that sp; its whole v0 is the result; sp and ra are the
// caller's again afterwards; a guest entry returns to ra.
#include "ga2gen.h"

#include "w_t36_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kObject = 0x00900400u, kHandler = 0x002bff00u;
        constexpr uint64_t kReturn = 0x0000000000401230ull, kResult = 0x8877665544332211ull;

        struct Seen
        {
            unsigned calls = 0;
            uint64_t a0 = 0, sp = 0, savedRa = 0;
        };
        Seen g_seen;

        // The handler: records what it was called with, returns kResult in v0 (all 64 bits).
        void stubHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_seen.calls;
            g_seen.a0 = get(*ctx, 4u);
            g_seen.sp = get(*ctx, 29u);
            g_seen.savedRa = ::ga2::load<uint64_t>(static_cast<uint32_t>(get(*ctx, 29u)) + 16u);
            set(*ctx, 2u, kResult);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void runCase(bool guestEntry)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            auto &runtime = scope.runtime;
            const auto old = runtime.hasFunction(kHandler) ? runtime.lookupFunction(kHandler)
                                                           : PS2Runtime::RecompiledFunction{};
            GA2T_CHECK(runtime.registerFunction(kHandler, &stubHandler));
            g_seen = Seen{};
            ::ga2::store<uint32_t>(kObject + 0x4cu, kHandler);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            uint64_t result = 0;
            if (guestEntry)
            {
                set(ctx, 4u, kObject);
                ctx.pc = kAddr_CObjBase_vfn_2;
                // the real call-in thunk (it also sets pc = ra, as jr ra does; runNative alone does not)
                ::ga2::abi::callin<&CObjBase_vfn_2, 0u>(::ga2::g_arena, &ctx, &runtime);
                result = get(ctx, 2u);
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u; // not the entry: a C++ call
                result = CObjBase_vfn_2(gptr<void>(kObject));
            }
            GA2T_CHECK(g_seen.calls == 1u);
            GA2T_CHECK(g_seen.a0 == kObject);
            // the handler runs below the 0x10-byte frame the call-out adds; the frame's base holds the caller's ra
            GA2T_CHECK(static_cast<uint32_t>(g_seen.sp) < kStack - 0x10u);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
            GA2T_CHECK(g_seen.savedRa == kReturn);
            GA2T_CHECK(result == kResult);
            GA2T_CHECK(get(ctx, 29u) == kStack);
            GA2T_CHECK(get(ctx, 31u) == kReturn);
            GA2T_CHECK(runtime.registerFunction(kHandler, old));
        }
    }

    int runW110ObjBaseTests()
    {
        const int before = counters().failures;
        runCase(true);
        runCase(false);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW110ObjBaseTests);
}
GA2_END_DISC_NS
