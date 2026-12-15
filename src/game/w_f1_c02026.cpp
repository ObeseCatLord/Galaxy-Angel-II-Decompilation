// Recovered from codex/link-exact and the later selector draft; model the guest JAL and saved frame.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/data_addr_wave_t3.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_FAMILY_IS(A)
    constexpr uint32_t kNestedCandidate = 0x2fcu;
    constexpr uint32_t kCandidateCheck = 0x364u;
    constexpr uint32_t kCandidateCount = 0x1d0u;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t kNestedCandidate = 0x360u;
    constexpr uint32_t kCandidateCheck = 0x3ecu;
    constexpr uint32_t kCandidateCount = 0x208u;
#else
    constexpr uint32_t kNestedCandidate = 0x340u;
    constexpr uint32_t kCandidateCheck = 0x3bcu;
    constexpr uint32_t kCandidateCount = 0x204u;
#endif

    uint64_t low64(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    void set64(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

#if !GA2_FAMILY_IS(A)
    // Guest side of the nested C02181 -> table-reader call.  The ordinary leaf
    // getter supplies the loaded record, while this reproduces the generated
    // frame, dispatch checkpoint, and caller-visible scratch registers.
    int32_t slotFlagGuest(gptr<void> self, int32_t idx)
    {
        constexpr uint32_t entry = kAddr_Game_IsSlotFlagA;
#if GA2_FAMILY_IS(C)
        constexpr uint32_t target = kAddr_Game_GetTableWord174;
#else
        constexpr uint32_t target = kAddr_Game_GetTableWord178;
#endif
#if GA2_FAMILY_IS(C)
        constexpr uint32_t kCheck = 0x3ecu, kTable = 0x76cu;
#else
        constexpr uint32_t kCheck = 0x3bcu, kTable = 0x6a8u;
#endif
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
            return Game_IsSlotFlagA(self, idx);

        const auto low = [](const R5900Context &c, unsigned r) {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
        };
        const auto put = [](R5900Context &c, unsigned r, uint64_t v) {
            ::ga2::abi::setScalarReg(c.r[r], v);
        };
        const uint32_t frame = static_cast<uint32_t>(low(*ctx, 29u)) - 0x20u;
        const auto sx = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
        put(*ctx, 29u, sx(frame));
        put(*ctx, 2u, sx((kData_GamePtr_2cca6c + 0x8000u) & 0xffff0000u));
        ::ga2::store<uint64_t>(frame + 8u, low(*ctx, 17u));
        put(*ctx, 17u, sx(kData_GamePtr_2cca6c));
        ::ga2::store<uint64_t>(frame, low(*ctx, 16u));
        put(*ctx, 16u, low(*ctx, 4u));

        const uint32_t game = field<uint32_t>(gptr<void>(kData_GamePtr_2cca6c), 0u);
        put(*ctx, 4u, sx(game));
        ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, 31u));
        put(*ctx, 31u, sx(entry + 0x28u));
        ctx->pc = target;
        ctx->in_delay_slot = false; // generated JAL has no delay instruction
        if (::ga2::g_env.runtime)
            ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return 0;

        // The table getter's final lw is the only body instruction.  Its
        // result is returned in v0; the C02181 caller then materializes the
        // table slot address in a1 and the loaded record in v1.
        const uint32_t record = GA2_FAMILY_IS(C)
            ? Game_GetTableWord174(gptr<void>(game), idx)
            : Game_GetTableWord178(gptr<void>(game), idx);
        put(*ctx, 2u, sx(record));
        put(*ctx, 5u, sx(game + static_cast<uint32_t>(idx) * 4u));
        put(*ctx, 3u, sx(record));

        bool flagged = false;
        if (record != 0u && field<uint32_t>(gptr<void>(record), kCheck) != 0u)
        {
            const uint32_t selfIndex = field<uint32_t>(self, 0x174u);
            const uint32_t recordIndex = field<uint32_t>(gptr<void>(record), 0x174u);
            const uint32_t slot = game + ((selfIndex * 3u + recordIndex) << 2u);
            const uint32_t flag = field<uint32_t>(gptr<void>(slot), kTable);
            put(*ctx, 4u, sx(flag));
            put(*ctx, 5u, sx(recordIndex));
            put(*ctx, 6u, sx(game));
            put(*ctx, 3u, sx(slot));
            flagged = flag != 0u;
        }

        put(*ctx, 2u, flagged ? 1u : 0u);
        put(*ctx, 16u, ::ga2::load<uint64_t>(frame));
        put(*ctx, 17u, ::ga2::load<uint64_t>(frame + 8u));
        const uint64_t ra = ::ga2::load<uint64_t>(frame + 0x10u);
        put(*ctx, 31u, ra);
        put(*ctx, 29u, sx(frame + 0x20u));
        ctx->branch_pc = entry + 0x7cu;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ra);
        return flagged ? 1 : 0;
    }
#else
    // C06895 has two table-reader calls and a path-dependent series of
    // Game_RangeBaseOfWord168 calls. Keep their dispatch checkpoints and the
    // register residue of both leaf callees visible to direct guest callers.
    int32_t rangePredicateGuest(gptr<void> self, int32_t id)
    {
        constexpr uint32_t entry = kAddr_Game_CheckRange168Transition;
        constexpr uint32_t tableEntry = kAddr_Game_GetTableWord174;
        constexpr uint32_t rangeEntry = kAddr_Game_RangeBaseOfWord168;
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
            return Game_CheckRange168Transition(self, id);

        const auto low = [&ctx](unsigned r) { return low64(*ctx, r); };
        const auto put = [&ctx](unsigned r, uint64_t value) { set64(*ctx, r, value); };
        const auto sx = [](uint32_t value) { return sign32(value); };
        const uint32_t frame = static_cast<uint32_t>(low(29u)) - 0x30u;
        put(29u, sx(frame));
        for (unsigned i = 0; i < 4; ++i)
            ::ga2::store<uint64_t>(frame + 8u * i, low(16u + i));
        ::ga2::store<uint64_t>(frame + 0x20u, low(31u));
        put(16u, low(4u));
        put(17u, low(5u));

        const auto finish = [&](bool allowed) {
            ctx = ::ga2::g_env.ctx;
            put(2u, allowed ? 1u : 0u);
            for (unsigned i = 0; i < 4; ++i)
                put(16u + i, ::ga2::load<uint64_t>(frame + 8u * i));
            const uint64_t savedRa = ::ga2::load<uint64_t>(frame + 0x20u);
            put(31u, savedRa);
            put(29u, sx(frame + 0x30u));
            ctx->branch_pc = entry + 0x1c4u;
            ctx->in_delay_slot = false;
            ctx->pc = static_cast<uint32_t>(savedRa);
            if (::ga2::g_env.runtime)
                ::ga2::g_env.runtime->observeGuestReturn(ctx, ctx->pc);
            return allowed ? 1 : 0;
        };
        const auto dispatch = [&](uint32_t target, uint32_t offset) {
            put(31u, sx(entry + offset + 8u));
            ctx->branch_pc = entry + offset;
            ctx->in_delay_slot = false;
            ctx->pc = target;
            if (::ga2::g_env.runtime)
                ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
        };
        const auto tableRecord = [&](uint32_t offset) {
            const uint32_t game = ::ga2::at<uint32_t>(kData_GamePtr_2cca6c);
            put(4u, sx(game));
            put(5u, sx(static_cast<uint32_t>(id)));
            dispatch(tableEntry, offset);
            const uint32_t record = Game_GetTableWord174(gptr<void>(game), id);
            put(5u, sx(game + (static_cast<uint32_t>(id) << 2u)));
            put(2u, sx(record));
            return record;
        };
        const auto rangeBase = [&](gptr<void> object, uint32_t offset) {
            put(4u, sx(object.addr));
            dispatch(rangeEntry, offset);
            const int32_t result = Game_RangeBaseOfWord168(object);
            const uint32_t raw = field<uint32_t>(object, 0x168u);
            const uint32_t predicate = result == 0 ? 0xffffffffu
                : result == 0x32 ? 0x32u : result < 0 ? 0u : 1u;
            put(3u, sx(predicate));
            put(4u, sx(result == 0x46 || result < 0 ? 0xffffffffu : raw));
            put(2u, sx(static_cast<uint32_t>(result)));
            return result;
        };
        const auto targetRange = [&](uint32_t tableOffset, uint32_t rangeOffset) {
            return rangeBase(gptr<void>(tableRecord(tableOffset)), rangeOffset);
        };

        const int32_t ownIndex = field<int32_t>(self, 0x168u);
        put(3u, sx(static_cast<uint32_t>(ownIndex)));
        if (ownIndex == id)
            return finish(false);
        put(19u, sx((kData_GamePtr_2cca6c + 0x8000u) & 0xffff0000u));
        put(18u, sx(kData_GamePtr_2cca6c));
        if (tableRecord(0x34u) == 0u)
            return finish(false);
        const uint32_t record = tableRecord(0x48u);
        const uint32_t checked = field<uint32_t>(gptr<void>(record), 0x364u);
        put(3u, sx(checked));
        if (checked == 0u)
            return finish(false);

        const uint32_t game = ::ga2::at<uint32_t>(kData_GamePtr_2cca6c);
        if (field<uint32_t>(gptr<void>(game), 0x54cu) != 0u)
        {
            put(19u, 1u);
            if (rangeBase(self, 0x70u) == 1 || rangeBase(self, 0x80u) == 0)
            {
                const int32_t first = targetRange(0x90u, 0x98u);
                put(3u, 50u);
                if (first == 50)
                    return finish(true);
                const int32_t second = targetRange(0xb0u, 0xb8u);
                put(3u, 51u);
                return finish(second == 51);
            }
            if (targetRange(0xc8u, 0xd0u) == 1)
                return finish(true);
            return finish(targetRange(0xe4u, 0xecu) == 0);
        }
        if (rangeBase(self, 0x108u) == 1 || rangeBase(self, 0x11cu) == 0x3c ||
            rangeBase(self, 0x130u) == 0 || rangeBase(self, 0x140u) == 0x32 ||
            rangeBase(self, 0x154u) == 0x33)
        {
            const int32_t result = targetRange(0x16cu, 0x174u);
            put(3u, 10u);
            return finish(result == 10);
        }
        const int32_t result = targetRange(0x190u, 0x198u);
        put(3u, static_cast<uint32_t>(result) ^ 10u);
        return finish(result != 10);
    }
#endif
}

// orig zettai 0x00178998, mugen-1 0x00183710, mugen-2 0x0017a438, eigou-1 0x00187630, eigou-2 0x00184230; cluster C02026
// Selects the mode-dependent candidate, validates it, then dispatches the range/table predicate.
gptr<void> C02026(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C02026;
    const bool guest = ctx && ctx->pc == entry;
    uint32_t frame = 0u;
    if (guest)
    {
        ctx->pc = entry;
        const uint32_t sp = static_cast<uint32_t>(low64(*ctx, 29u));
        frame = sp - 0x10u;
        set64(*ctx, 29u, sign32(frame));                    // addiu sp,sp,-0x10
        ::ga2::store<uint64_t>(frame, low64(*ctx, 16u));    // sd s0,0(sp)
        ::ga2::store<uint64_t>(frame + 8u, low64(*ctx, 31u)); // sd ra,8(sp)
    }

    const auto finish = [&](uint32_t result) {
        ctx = ::ga2::g_env.ctx;
        if (guest && ctx)
        {
            const uint32_t liveFrame = static_cast<uint32_t>(low64(*ctx, 29u));
            const uint64_t savedS0 = ::ga2::load<uint64_t>(liveFrame);
            const uint64_t savedRa = ::ga2::load<uint64_t>(liveFrame + 8u);
            set64(*ctx, 2u, sign32(result));
            set64(*ctx, 16u, savedS0);
            set64(*ctx, 31u, savedRa);
            set64(*ctx, 29u, sign32(liveFrame + 0x10u));
            ctx->branch_pc = entry + 0x6cu; // jr ra; addiu sp,sp,0x10 in its delay slot
            ctx->in_delay_slot = false;
            ctx->pc = static_cast<uint32_t>(savedRa);
            if (::ga2::g_env.runtime)
                ::ga2::g_env.runtime->observeGuestReturn(ctx, ctx->pc);
        }
        return gptr<void>(result);
    };

    const uint32_t mode = field<uint32_t>(self, 0x48u) - 4u;
    const uint32_t selected = mode < 3u
        ? field<uint32_t>(self, 0x64u)
        : field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x54u)), kNestedCandidate);
    if (selected == 0u)
        return finish(0u);

    const gptr<void> candidate(selected);
    if (field<uint32_t>(candidate, kCandidateCheck) == 0u)
        return finish(0u);
    const int32_t count = field<int32_t>(candidate, kCandidateCount);
    if (count <= 0)
        return finish(0u);

    const gptr<void> owner(field<uint32_t>(self, 0x54u));
    const int32_t index = field<int32_t>(candidate, 0x168u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t target = kAddr_Game_CheckRange168Transition;
#else
    constexpr uint32_t target = kAddr_Game_IsSlotFlagA;
#endif
    EeScheduler *scheduler = nullptr;
    uint64_t epoch = 0u;
    bool inFiber = false;
    if (guest)
    {
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return gptr<void>(0u);
        set64(*ctx, 16u, sign32(selected));
        set64(*ctx, 2u, sign32(static_cast<uint32_t>(count)));
        set64(*ctx, 4u, sign32(owner.addr));
        set64(*ctx, 31u, sign32(entry + 0x58u));
        set64(*ctx, 5u, sign32(static_cast<uint32_t>(index))); // lw a1,0x168(s0), JAL delay slot
        ctx->branch_pc = entry + 0x50u;
        ctx->in_delay_slot = false;
        ctx->pc = target;

        if (::ga2::g_env.runtime)
        {
            scheduler = &::ga2::g_env.runtime->eeScheduler();
            inFiber = scheduler->fiberBoundaries(ctx);
            epoch = inFiber ? scheduler->fiberEpoch() : 0u;
            ::ga2::abi::spin(8u); // generated JAL dispatch checkpoint
        }
        ctx = ::ga2::g_env.ctx; // scheduler may resume this native on a later EE turn
        if (!ctx)
            return gptr<void>(0u);
    }

    const gptr<void> liveOwner(guest ? static_cast<uint32_t>(low64(*ctx, 4u)) : owner.addr);
    const int32_t liveIndex = guest ? static_cast<int32_t>(static_cast<uint32_t>(low64(*ctx, 5u))) : index;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const int32_t allowed = guest
        ? rangePredicateGuest(liveOwner, liveIndex)
        : Game_CheckRange168Transition(liveOwner, liveIndex);
#else
    const int32_t allowed = guest
        ? slotFlagGuest(liveOwner, liveIndex)
        : Game_IsSlotFlagA(liveOwner, liveIndex);
#endif

    if (guest)
    {
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return gptr<void>(0u);
        set64(*ctx, 2u, sign32(static_cast<uint32_t>(allowed)));
        ctx->pc = entry + 0x58u; // continuation after the nested callee's JR
        if (::ga2::g_env.runtime)
        {
            auto &runtime = *::ga2::g_env.runtime;
            if (runtime.isStopRequested())
                throw EeDispatcherTransfer{};
            runtime.observeGuestReturn(ctx, entry + 0x58u);
            if (inFiber && scheduler->fiberEpoch() != epoch && !scheduler->fiberVirtualPass(ctx))
            {
                scheduler->fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
    }

    ctx = ::ga2::g_env.ctx;
    const uint32_t liveSelected = guest && ctx ? static_cast<uint32_t>(low64(*ctx, 16u)) : selected;
    return finish(allowed != 0 ? liveSelected : 0u);
}

GA2_END_DISC_NS
