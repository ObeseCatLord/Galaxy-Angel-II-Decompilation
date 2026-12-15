// C02022: normalize three RNG-derived coordinates, select a scale, and apply it to the stored vector.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ee_scheduler.h"
#include "ps2_runtime.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
void Libgcc_Extendsfdf2GuestEffects();
void Libgcc_Truncdfsf2GuestEffects();
void Libgcc_Adddf3GuestEffects();
void Libgcc_Muldf3GuestEffects();

namespace
{
    namespace vu0 = ::ga2::vu0;
    using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFloatLowerBound = 0x002cd064u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFloatLowerBound = 0x002e95ecu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFloatLowerBound = 0x002ceb84u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFloatLowerBound = 0x002f769cu;
#else
    constexpr uint32_t kFloatLowerBound = 0x002ea69cu;
#endif

    uint32_t low32(const __m128i &reg)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(reg));
    }

    uint64_t low64(const __m128i &reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(reg));
    }

    void setS32(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    void setU64(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    struct GuestCallCheckpoint
    {
        EeScheduler *scheduler = nullptr;
        uint64_t epoch = 0u;
        bool inFiber = false;
    };

    template <class Delay>
    GuestCallCheckpoint beginJal(R5900Context &ctx, uint32_t site, uint32_t target, uint32_t returnPc, Delay &&delay)
    {
        auto &runtime = *::ga2::g_env.runtime;
        auto &scheduler = runtime.eeScheduler();
        GuestCallCheckpoint checkpoint;
        checkpoint.scheduler = &scheduler;
        checkpoint.inFiber = scheduler.fiberBoundaries(&ctx);
        checkpoint.epoch = checkpoint.inFiber ? scheduler.fiberEpoch() : 0u;

        ctx.pc = site;
        setU64(ctx, 31u, returnPc);
        ctx.pc = site + 4u;
        ctx.in_delay_slot = true;
        ctx.branch_pc = site;
        delay();
        ctx.in_delay_slot = false;
        ctx.pc = target;

        // A generated JAL crosses the same 8-cycle dispatcher checkpoint before entering its target.
        ::ga2::abi::spin(8u);
        return checkpoint;
    }

    void finishJal(const GuestCallCheckpoint &checkpoint, uint32_t returnPc)
    {
        auto &ctx = *::ga2::g_env.ctx;
        auto &runtime = *::ga2::g_env.runtime;
        EeScheduler &scheduler = *checkpoint.scheduler;
        if (runtime.isStopRequested())
            throw EeDispatcherTransfer{};
        ctx.pc = returnPc;
        runtime.observeGuestReturn(&ctx, returnPc);
        if (checkpoint.inFiber && scheduler.fiberEpoch() != checkpoint.epoch && !scheduler.fiberVirtualPass(&ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    template <class Delay, class Call, class Result>
    auto guestJal(R5900Context &ctx, uint32_t site, uint32_t target, Delay &&delay, Call &&call, Result &&result)
    {
        const uint32_t returnPc = site + 8u;
        const GuestCallCheckpoint checkpoint = beginJal(ctx, site, target, returnPc, static_cast<Delay &&>(delay));
        auto value = call();
        result(value);
        finishJal(checkpoint, returnPc);
        return value;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // Preserve the nested calls and saved frame of the early discs' scale selector.
    float rangeScale(R5900Context &ctx)
    {
        constexpr auto entry = kAddr_Game_GetFloatByRange168;
        const auto object = low32(ctx.r[4]);
        const auto sp = low32(ctx.r[29]) - 16u;
        setS32(ctx, 29u, sp);
        ::ga2::store<uint64_t>(sp, low64(ctx.r[16]));
        ::ga2::store<uint64_t>(sp + 8u, low64(ctx.r[31]));
        const auto range = guestJal(ctx, entry + 0xcu, kAddr_Game_RangeBaseOfWord168,
            [&] { setU64(ctx, 16u, low64(ctx.r[4])); },
            [&] { return Game_RangeBaseOfWord168(gptr<void>(object)); },
            [&](int32_t value) {
                const auto word = ::ga2::load<uint32_t>(object + 0x168u);
                setS32(ctx, 4u, value == 70 || value < 0 ? 0xffffffffu : word);
                setS32(ctx, 3u, word == 0u ? 0xffffffffu : word == 50u ? 50u : uint32_t(value != -1));
                setS32(ctx, 2u, value);
            });
        setU64(ctx, 2u, low64(ctx.r[2]) ^ 10u);
        float scale;
        if (range == 10)
            scale = ::ga2::load<float>(object + 0x680u);
        else
        {
            const auto owner = ::ga2::load<uint32_t>(object + 0x62cu);
            const auto record = guestJal(ctx, entry + 0x20u, kAddr_Common_CurrentRecordWord4,
                [&] { setS32(ctx, 4u, owner); },
                [&] { return Common_CurrentRecordWord4(gptr<void>(owner)); },
                [&](uint32_t value) {
                    const auto slot = ::ga2::load<uint32_t>(owner + 0x44u) + 4u * ::ga2::load<uint32_t>(owner + 0x50u);
                    const auto item = ::ga2::load<uint32_t>(slot);
                    const auto index = ::ga2::load<uint32_t>(item);
                    setS32(ctx, 3u, slot);
                    setS32(ctx, 4u, item);
                    setS32(ctx, 5u, ::ga2::load<uint32_t>(::ga2::load<uint32_t>(owner + 0x24u) + 4u * index));
                    setS32(ctx, 6u, value);
                    setS32(ctx, 2u, value);
                });
            const auto source = ::ga2::load<uint32_t>(record + 0x20u);
            setS32(ctx, 3u, source);
            scale = ::ga2::load<float>(source + 0x24u);
        }
        setU64(ctx, 16u, ::ga2::load<uint64_t>(sp));
        setU64(ctx, 31u, ::ga2::load<uint64_t>(sp + 8u));
        setS32(ctx, 29u, sp + 16u);
        ctx.branch_pc = entry + 0x38u;
        return scale;
    }
#endif

    float divideWithFcr31(R5900Context &ctx, float numerator, float denominator)
    {
        if (denominator == 0.0f)
        {
            ctx.fcr31 |= numerator == 0.0f ? 0x00020040u : 0x00010020u;
            return std::copysign(3.402823466e+38f,
                                 (std::signbit(numerator) != std::signbit(denominator)) ? -1.0f : 1.0f);
        }
        return numerator / denominator;
    }

    void convertRandomToFloat(R5900Context &ctx, uint32_t conversionPc, unsigned target, uint32_t random)
    {
        ctx.f[target] = std::bit_cast<float>(random);
        ctx.pc = conversionPc;
        ctx.f[target] = static_cast<float>(static_cast<int32_t>(random));
    }
}

// orig zettai 0x00178358, mugen-1 0x001830c0, mugen-2 0x00179df8, eigou-1 0x00186fe0, eigou-2 0x00183be0; cluster C02022
// Generates a vector from four global RNG draws, uses the selected object's float scale, then applies it through VU0.
// The function's v0 residue is not caller-observable: its two direct callers overwrite or ignore v0 after the return.
void C02022(gptr<void> self)
{
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C02022;
    const uint32_t entryStack = low32(ctx.r[29]);
    const uint32_t stack = entryStack - 0x40u;

    ctx.pc = entry;
    setS32(ctx, 29u, stack);
    ctx.pc = entry + 0x04u;
    ::ga2::store<uint64_t>(stack + 0x10u, low64(ctx.r[16]));
    ctx.pc = entry + 0x08u;
    ::ga2::store<uint32_t>(stack + 0x30u, std::bit_cast<uint32_t>(ctx.f[21]));
    ctx.pc = entry + 0x0cu;
    ::ga2::store<uint32_t>(stack + 0x28u, std::bit_cast<uint32_t>(ctx.f[20]));
    ctx.pc = entry + 0x10u;
    ::ga2::store<uint64_t>(stack + 0x18u, low64(ctx.r[17]));
    ctx.pc = entry + 0x14u;
    ::ga2::store<uint64_t>(stack + 0x20u, low64(ctx.r[31]));

    const uint32_t drawX = guestJal(ctx, entry + 0x18u, kAddr_Axl_NextRandomFromGlobalState,
        [&] { setU64(ctx, 16u, low64(ctx.r[4])); },
        [] { return Axl_NextRandomFromGlobalState(); },
        [&](uint32_t value) { setS32(ctx, 2u, value); });
    ctx.pc = entry + 0x20u;
    convertRandomToFloat(ctx, entry + 0x24u, 0u, drawX);
    ctx.pc = entry + 0x28u;
    setS32(ctx, 1u, 0x4eff0000u);
    ctx.pc = entry + 0x2cu;
    setU64(ctx, 1u, low64(ctx.r[1]) | 0xffffu);
    ctx.pc = entry + 0x30u;
    ctx.f[21] = std::bit_cast<float>(low32(ctx.r[1]));
    ctx.pc = entry + 0x34u;
    setS32(ctx, 1u, 0x3f000000u);
    ctx.pc = entry + 0x38u;
    ctx.f[20] = std::bit_cast<float>(low32(ctx.r[1]));
    ctx.pc = entry + 0x44u;
    ctx.f[0] = divideWithFcr31(ctx, ctx.f[0], ctx.f[21]);
    ctx.pc = entry + 0x48u;
    ctx.f[0] = ctx.f[0] - ctx.f[20];
    const uint32_t drawY = guestJal(ctx, entry + 0x4cu, kAddr_Axl_NextRandomFromGlobalState,
        [&] { ::ga2::store<float>(stack, ctx.f[0]); },
        [] { return Axl_NextRandomFromGlobalState(); },
        [&](uint32_t value) { setS32(ctx, 2u, value); });
    ctx.pc = entry + 0x54u;
    convertRandomToFloat(ctx, entry + 0x58u, 0u, drawY);
    ctx.pc = entry + 0x64u;
    ctx.f[0] = divideWithFcr31(ctx, ctx.f[0], ctx.f[21]);
    ctx.pc = entry + 0x68u;
    ctx.f[0] = ctx.f[0] - ctx.f[20];
    const uint32_t drawZ = guestJal(ctx, entry + 0x6cu, kAddr_Axl_NextRandomFromGlobalState,
        [&] { ::ga2::store<float>(stack + 4u, ctx.f[0]); },
        [] { return Axl_NextRandomFromGlobalState(); },
        [&](uint32_t value) { setS32(ctx, 2u, value); });
    ctx.pc = entry + 0x74u;
    convertRandomToFloat(ctx, entry + 0x78u, 0u, drawZ);
    ctx.pc = entry + 0x84u;
    ctx.f[0] = divideWithFcr31(ctx, ctx.f[0], ctx.f[21]);
    ctx.pc = entry + 0x88u;
    ctx.f[0] = ctx.f[0] - ctx.f[20];
    ctx.pc = entry + 0x8cu;
    ::ga2::store<float>(stack + 8u, ctx.f[0]);

    ctx.pc = entry + 0x90u;
    vu0::set(4u, vu0::lqc2(stack));
    ctx.pc = entry + 0x94u;
    vu0::set(5u, vu0::mul<vu0::XYZ>(vu0::reg(5u), vu0::reg(4u), vu0::reg(4u)));
    ctx.pc = entry + 0x98u;
    vu0::set(5u, vu0::add<vu0::X>(vu0::reg(5u), vu0::reg(5u), vu0::bc<vu0::y>(vu0::reg(5u))));
    ctx.pc = entry + 0x9cu;
    vu0::set(5u, vu0::add<vu0::X>(vu0::reg(5u), vu0::reg(5u), vu0::bc<vu0::z>(vu0::reg(5u))));
    ctx.pc = entry + 0xa0u;
    vu0::setQ(vu0::sqrt(vu0::lane<vu0::x>(vu0::reg(5u))));
    ctx.pc = entry + 0xa8u;
    vu0::set(5u, vu0::addq<vu0::X>(vu0::reg(5u), vu0::reg(0u), vu0::q()));
    ctx.pc = entry + 0xb4u;
    vu0::setQ(vu0::div(vu0::lane<vu0::w>(vu0::reg(0u)), vu0::lane<vu0::x>(vu0::reg(5u))));
    ctx.pc = entry + 0xb8u;
    vu0::set(6u, vu0::sub<vu0::XYZW>(vu0::reg(6u), vu0::reg(0u), vu0::reg(0u)));
    ctx.pc = entry + 0xc0u;
    vu0::set(6u, vu0::mulq<vu0::XYZ>(vu0::reg(6u), vu0::reg(4u), vu0::q()));
    ctx.pc = entry + 0xc4u;
    vu0::sqc2(stack, vu0::reg(6u));

    guestJal(ctx, entry + 0xc8u, kAddr_C02026,
        [&] { setU64(ctx, 4u, low64(ctx.r[16])); },
        [&] { return C02026(self); },
        [&](gptr<void> value) { setS32(ctx, 2u, value.addr); });

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    guestJal(ctx, entry + 0xd0u, kAddr_Game_GetFloatByRange168,
        [&] { setU64(ctx, 4u, low64(ctx.r[2])); },
        [&] { return rangeScale(ctx); },
        [&](float value) { ctx.f[0] = value; });
#else
    guestJal(ctx, entry + 0xd0u, kAddr_Game_GetFloatByState16C,
        [&] { setU64(ctx, 4u, low64(ctx.r[2])); },
        [&] { return Game_GetFloatByState16C(gptr<void>(low32(ctx.r[4]))); },
        [&](float value) { ctx.f[0] = value; });
#endif

    ctx.pc = entry + 0xd8u;
    setS32(ctx, 2u, (kFloatLowerBound + 0x8000u) & 0xffff0000u);
    ctx.pc = entry + 0xdcu;
    ctx.f[12] = ::ga2::load<float>(kFloatLowerBound);
    ctx.pc = entry + 0xe0u;
    ctx.f[12] = std::max(ctx.f[0], ctx.f[12]);
    const uint64_t firstScale = guestJal(ctx, entry + 0xe4u, kAddr_Libgcc_extendsfdf2,
        [&] { setS32(ctx, 16u, low32(ctx.r[16]) + 0xe0u); },
        [&] {
            if (::ga2::g_env.runtime && ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == kAddr_Libgcc_extendsfdf2)
            {
                Libgcc_Extendsfdf2GuestEffects();
                return low64(ctx.r[2]);
            }
            return Libgcc_extendsfdf2(ctx.f[12]);
        },
        [&](uint64_t value) { setU64(ctx, 2u, value); });
    ctx.pc = entry + 0xecu;
    setU64(ctx, 17u, low64(ctx.r[2]));

    const uint32_t drawScale = guestJal(ctx, entry + 0xf0u, kAddr_Axl_NextRandomFromGlobalState,
        [] {},
        [] { return Axl_NextRandomFromGlobalState(); },
        [&](uint32_t value) { setS32(ctx, 2u, value); });
    ctx.pc = entry + 0xf8u;
    convertRandomToFloat(ctx, entry + 0xfcu, 12u, drawScale);
    ctx.pc = entry + 0x108u;
    ctx.f[12] = divideWithFcr31(ctx, ctx.f[12], ctx.f[21]);
    const uint64_t secondScale = guestJal(ctx, entry + 0x10cu, kAddr_Libgcc_extendsfdf2,
        [&] { ctx.f[12] = ctx.f[12] + ctx.f[12]; },
        [&] {
            if (::ga2::g_env.runtime && ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == kAddr_Libgcc_extendsfdf2)
            {
                Libgcc_Extendsfdf2GuestEffects();
                return low64(ctx.r[2]);
            }
            return Libgcc_extendsfdf2(ctx.f[12]);
        },
        [&](uint64_t value) { setU64(ctx, 2u, value); });

    ctx.pc = entry + 0x114u;
    setS32(ctx, 5u, 0x00008020u);
    ctx.pc = entry + 0x118u;
    setU64(ctx, 5u, low64(ctx.r[5]) << 47u);
    ctx.pc = entry + 0x11cu;
    setU64(ctx, 4u, secondScale);
    const uint64_t sum = guestJal(ctx, entry + 0x120u, kAddr_Libgcc_adddf3,
        [] {},
        [&] {
            if (::ga2::g_env.runtime && ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == kAddr_Libgcc_adddf3)
            {
                Libgcc_Adddf3GuestEffects();
                return low64(ctx.r[2]);
            }
            return Libgcc_adddf3(secondScale, 0x4010000000000000ull);
        },
        [&](uint64_t value) { setU64(ctx, 2u, value); });

    ctx.pc = entry + 0x128u;
    setU64(ctx, 4u, firstScale);
    ctx.pc = entry + 0x12cu;
    setU64(ctx, 5u, sum);
    const uint64_t product = guestJal(ctx, entry + 0x130u, kAddr_Libgcc_muldf3,
        [] {},
        [&] {
            if (::ga2::g_env.runtime && ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == kAddr_Libgcc_muldf3)
            {
                Libgcc_Muldf3GuestEffects();
                return low64(ctx.r[2]);
            }
            return Libgcc_muldf3(firstScale, sum);
        },
        [&](uint64_t value) { setU64(ctx, 2u, value); });

    ctx.pc = entry + 0x138u;
    setU64(ctx, 4u, product);
    guestJal(ctx, entry + 0x13cu, kAddr_Libgcc_truncdfsf2,
        [] {},
        [&] {
            if (::ga2::g_env.runtime && ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == kAddr_Libgcc_truncdfsf2)
            {
                Libgcc_Truncdfsf2GuestEffects();
                return ctx.f[0];
            }
            return Libgcc_truncdfsf2(product);
        },
        [&](float value) { ctx.f[0] = value; });

    ctx.pc = entry + 0x144u;
    const uint32_t scaleBits = std::bit_cast<uint32_t>(ctx.f[0]);
    setS32(ctx, 25u, scaleBits);
    ctx.pc = entry + 0x148u;
    vu0::set(4u, vu0::lqc2(stack));
    ctx.pc = entry + 0x14cu;
    vu0::set(5u, vu0::qmtc2(ctx.r[25]));
    ctx.pc = entry + 0x150u;
    vu0::set(4u, vu0::mul<vu0::XYZ>(vu0::reg(4u), vu0::reg(4u), vu0::bc<vu0::x>(vu0::reg(5u))));
    ctx.pc = entry + 0x154u;
    vu0::sqc2(low32(ctx.r[16]), vu0::reg(4u));

    ctx.pc = entry + 0x158u;
    setU64(ctx, 16u, ::ga2::load<uint64_t>(stack + 0x10u));
    ctx.pc = entry + 0x15cu;
    setU64(ctx, 17u, ::ga2::load<uint64_t>(stack + 0x18u));
    ctx.pc = entry + 0x160u;
    setU64(ctx, 31u, ::ga2::load<uint64_t>(stack + 0x20u));
    ctx.pc = entry + 0x164u;
    ctx.f[21] = std::bit_cast<float>(::ga2::load<uint32_t>(stack + 0x30u));
    ctx.pc = entry + 0x168u;
    ctx.f[20] = std::bit_cast<float>(::ga2::load<uint32_t>(stack + 0x28u));

    const uint32_t jumpTarget = low32(ctx.r[31]);
    ctx.pc = entry + 0x16cu;
    ctx.in_delay_slot = true;
    ctx.branch_pc = entry + 0x16cu;
    ctx.pc = entry + 0x170u;
    setS32(ctx, 29u, entryStack);
    ctx.in_delay_slot = false;
    ctx.pc = jumpTarget;
    ::ga2::g_env.runtime->observeGuestReturn(&ctx, jumpTarget);
}

GA2_END_DISC_NS
