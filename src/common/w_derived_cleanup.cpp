#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint64_t scalar(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    template<auto Base>
    void destroyDerived(gptr<void> self, uint32_t flags, uint32_t entry, uint32_t target,
                        uint32_t offset, uint32_t derivedTable)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
        {
            ::ga2::store<uint32_t>(self.addr + offset, derivedTable);
            Base(self, 0u);
            if (flags & 1u)
                C00060(self);
            return;
        }

        // Save the caller before the base destructor. Its zero flag prevents a second release.
        const uint32_t frame = static_cast<uint32_t>(scalar(*ctx, 29)) - 32u;
        const auto put = [&](unsigned r, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[r], value); };
        put(29, signWord(frame));
        ::ga2::store<uint64_t>(frame + 8u, scalar(*ctx, 17));
        put(17, scalar(*ctx, 4));
        put(2, signWord(derivedTable));
        ::ga2::store<uint64_t>(frame, scalar(*ctx, 16));
        ::ga2::store<uint64_t>(frame + 16u, scalar(*ctx, 31));
        ::ga2::store<uint32_t>(self.addr + offset, derivedTable);
        put(16, flags & 1u);
        put(31, entry + 0x30u);
        put(5, 0u);
        ctx->branch_pc = entry + 0x28u;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const auto epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        Base(gptr<void>(static_cast<uint32_t>(scalar(*ctx, 4))), static_cast<uint32_t>(scalar(*ctx, 5)));
        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }

        // The branch delay slot restores a0 on both the return and release paths.
        const bool release = scalar(*ctx, 16) != 0;
        const uint32_t liveFrame = static_cast<uint32_t>(scalar(*ctx, 29));
        put(4, scalar(*ctx, 17));
        put(16, ::ga2::load<uint64_t>(liveFrame));
        put(17, ::ga2::load<uint64_t>(liveFrame + 8u));
        put(31, ::ga2::load<uint64_t>(liveFrame + 16u));
        put(29, signWord(liveFrame + 32u));
        ctx->branch_pc = entry + (release ? 0x44u : 0x5cu);
        ctx->pc = release ? kAddr_C00060 : static_cast<uint32_t>(scalar(*ctx, 31));
        ctx->in_delay_slot = false;
        if (release)
            C00060(gptr<void>(static_cast<uint32_t>(scalar(*ctx, 4))));
    }
}

// orig zettai 0x1f0718, mugen-1 0x209b40, mugen-2 0x1f21d0, eigou-1 0x216168, eigou-2 0x20a8a0; cluster C03870
// Calls the base destructor on the object before testing the saved deletion flag.
void C03870(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d6288u, 0x2f2aa0u, 0x2d7dd0u, 0x300ce0u, 0x2f3b60u};
    destroyDerived<C00446>(self, flags, kAddr_C03870, kAddr_C00446, 0xc8u, tables[GA2_DISC]);
}

// orig zettai 0x298510, mugen-1 0x2b49c8, mugen-2 0x29a020, eigou-1 0x2c2a38, eigou-2 0x2b5a48; cluster C06662
// Calls the base destructor on the object before testing the saved deletion flag.
void C06662(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d66e0u, 0x2f2ef8u, 0x2d8228u, 0x301138u, 0x2f3fb8u};
    destroyDerived<C05570>(self, flags, kAddr_C06662, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298698, mugen-1 0x2b4b50, mugen-2 0x29a1a8, eigou-1 0x2c2bc0, eigou-2 0x2b5bd0; cluster C06665
// Calls the base destructor on the object before testing the saved deletion flag.
void C06665(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d66e0u, 0x2f2ef8u, 0x2d8228u, 0x301138u, 0x2f3fb8u};
    destroyDerived<C05570>(self, flags, kAddr_C06665, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298768, mugen-1 0x2b4c20, mugen-2 0x29a278, eigou-1 0x2c2c90, eigou-2 0x2b5ca0; cluster C06667
// Calls the base destructor on the object before testing the saved deletion flag.
void C06667(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d66e0u, 0x2f2ef8u, 0x2d8228u, 0x301138u, 0x2f3fb8u};
    destroyDerived<C05570>(self, flags, kAddr_C06667, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298960, mugen-1 0x2b4e18, mugen-2 0x29a470, eigou-1 0x2c2e88, eigou-2 0x2b5e98; cluster C06674
// Calls the base destructor on the object before testing the saved deletion flag.
void C06674(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d6838u, 0x2f3050u, 0x2d8380u, 0x301290u, 0x2f4110u};
    destroyDerived<C05570>(self, flags, kAddr_C06674, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298a18, mugen-1 0x2b4ed0, mugen-2 0x29a528, eigou-1 0x2c2f40, eigou-2 0x2b5f50; cluster C06676
// Calls the base destructor on the object before testing the saved deletion flag.
void C06676(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d6820u, 0x2f3038u, 0x2d8368u, 0x301278u, 0x2f40f8u};
    destroyDerived<C05570>(self, flags, kAddr_C06676, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298ad0, mugen-1 0x2b4f88, mugen-2 0x29a5e0, eigou-1 0x2c2ff8, eigou-2 0x2b6008; cluster C06678
// Calls the base destructor on the object before testing the saved deletion flag.
void C06678(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d6808u, 0x2f3020u, 0x2d8350u, 0x301260u, 0x2f40e0u};
    destroyDerived<C05570>(self, flags, kAddr_C06678, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298b88, mugen-1 0x2b5040, mugen-2 0x29a698, eigou-1 0x2c30b0, eigou-2 0x2b60c0; cluster C06680
// Calls the base destructor on the object before testing the saved deletion flag.
void C06680(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d67f0u, 0x2f3008u, 0x2d8338u, 0x301248u, 0x2f40c8u};
    destroyDerived<C05570>(self, flags, kAddr_C06680, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298c40, mugen-1 0x2b50f8, mugen-2 0x29a750, eigou-1 0x2c3168, eigou-2 0x2b6178; cluster C06682
// Calls the base destructor on the object before testing the saved deletion flag.
void C06682(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d67d8u, 0x2f2ff0u, 0x2d8320u, 0x301230u, 0x2f40b0u};
    destroyDerived<C05570>(self, flags, kAddr_C06682, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298cf8, mugen-1 0x2b51b0, mugen-2 0x29a808, eigou-1 0x2c3220, eigou-2 0x2b6230; cluster C06684
// Calls the base destructor on the object before testing the saved deletion flag.
void C06684(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d67c0u, 0x2f2fd8u, 0x2d8308u, 0x301218u, 0x2f4098u};
    destroyDerived<C05570>(self, flags, kAddr_C06684, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

// orig zettai 0x298db0, mugen-1 0x2b5268, mugen-2 0x29a8c0, eigou-1 0x2c32d8, eigou-2 0x2b62e8; cluster C06686
// Calls the base destructor on the object before testing the saved deletion flag.
void C06686(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t tables[]{0x2d67a8u, 0x2f2fc0u, 0x2d82f0u, 0x301200u, 0x2f4080u};
    destroyDerived<C05570>(self, flags, kAddr_C06686, kAddr_C05570, 0x4u, tables[GA2_DISC]);
}

GA2_END_DISC_NS
