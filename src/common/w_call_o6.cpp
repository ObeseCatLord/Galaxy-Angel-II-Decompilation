#include "ga2gen.h"

#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/field.h"
#include "ps2_runtime_macros.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS

uint32_t Common_GetTableWord(::ga2::gptr<uint32_t> self, int32_t index);
float Common_GetTableFloat(::ga2::gptr<uint32_t> self, int32_t index);
void Common_SeekStream(::ga2::gptr<uint32_t> self, int32_t offset);
int32_t Common_GetIndexedByte2(::ga2::gptr<void> self, uint32_t index);
#if GA2_DISC_IS(EIGOU_1)
int32_t Common_GetIndexedByte2B(::ga2::gptr<void> self, uint32_t index);
#endif
int32_t Game_RangeBaseOfWord168(::ga2::gptr<void> self);
void Game_ClearWordArray_C02355(uint64_t unused, ::ga2::gptr<void> output, int64_t count);
uint64_t Libc_muldi3(uint64_t lhs, uint64_t rhs);

namespace
{
using ::ga2::field;
using ::ga2::gptr;

uint64_t reg(const R5900Context &ctx, unsigned index)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
}
uint32_t word(const R5900Context &ctx, unsigned index)
{
    return static_cast<uint32_t>(reg(ctx, index));
}
uint64_t sx32(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
void put(R5900Context &ctx, unsigned index, uint64_t value)
{
    ::ga2::abi::setScalarReg(ctx.r[index], value);
}
void putWord(R5900Context &ctx, unsigned index, uint32_t value)
{
    put(ctx, index, sx32(value));
}

struct Frame
{
    R5900Context *ctx = nullptr;
    uint32_t entry = 0;
    uint32_t sp = 0;
    uint32_t size = 0;

    Frame(uint32_t function, uint32_t bytes) : ctx(::ga2::g_env.ctx), entry(function), size(bytes)
    {
        if (ctx && ctx->pc == entry)
        {
            sp = word(*ctx, 29u) - size;
            putWord(*ctx, 29u, sp);
        }
        else
            ctx = nullptr;
    }
    void save(unsigned r, uint32_t offset)
    {
        if (ctx)
            ::ga2::store<uint64_t>(sp + offset, reg(*ctx, r));
    }
    void finish(uint32_t jrOffset, std::initializer_list<std::pair<unsigned, uint32_t>> restore)
    {
        if (!ctx)
            return;
        for (const auto &[r, off] : restore)
            put(*ctx, r, ::ga2::load<uint64_t>(sp + off));
        putWord(*ctx, 29u, sp + size);
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = word(*ctx, 31u);
    }
};

template <class Invoke>
void call(uint32_t entry, uint32_t jal, uint32_t resume, uint32_t target, bool hasDelayInstruction, Invoke &&invoke)
{
    auto *ctx = ::ga2::g_env.ctx;
    auto *runtime = ::ga2::g_env.runtime;
    // This helper is reached only inside a wrapper's guest-entry path. After
    // the first child call, ctx->pc is that call's resume PC, not entry.
    // Subsequent child calls in the same live wrapper still dispatch.
    if (!ctx)
    {
        invoke();
        return;
    }
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0;
    putWord(*ctx, 31u, entry + resume);
    ctx->pc = target;
    if (hasDelayInstruction)
        ctx->branch_pc = entry + jal;
    ctx->in_delay_slot = false;
    if (runtime)
        ::ga2::abi::spin(8u);
    invoke();
    ctx = ::ga2::g_env.ctx;
    if (!ctx)
        return;
    ctx->pc = entry + resume;
    if (runtime)
    {
        auto &scheduler = runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
}

uint32_t indexedByte(uint32_t entry, uint32_t jal, uint32_t resume, uint32_t target, gptr<void> self, uint32_t index)
{
    uint32_t value = 0;
    call(entry, jal, resume, target, true, [&] {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t a0 = ctx ? word(*ctx, 4u) : self.addr;
        const uint32_t a1 = ctx ? word(*ctx, 5u) : index;
#if GA2_DISC_IS(EIGOU_1)
        value = static_cast<uint32_t>(Common_GetIndexedByte2B(gptr<void>(a0), a1));
#else
            value = static_cast<uint32_t>(Common_GetIndexedByte2(gptr<void>(a0), a1));
#endif
        if (ctx && ctx->pc == target)
        {
            const uint32_t inner = field<uint32_t>(gptr<void>(a0), 0u);
            const uint32_t address = field<uint32_t>(gptr<void>(inner), 8u) + a1;
            putWord(*ctx, 2u, inner);
            putWord(*ctx, 3u, address);
            putWord(*ctx, 2u, static_cast<uint32_t>(value));
            ctx->branch_pc = target + 0x0cu;
            ctx->pc = word(*ctx, 31u);
            ctx->in_delay_slot = false;
        }
    });
    return value;
}

uint32_t tableWord(uint32_t entry, uint32_t jal, uint32_t resume, uint32_t target, bool hasDelayInstruction,
                   gptr<uint32_t> self, int32_t index)
{
    uint32_t result = 0;
    call(entry, jal, resume, target, hasDelayInstruction, [&] {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t a0 = ctx ? word(*ctx, 4u) : self.addr;
        const int32_t a1 = ctx ? static_cast<int32_t>(word(*ctx, 5u)) : index;
        result = Common_GetTableWord(gptr<uint32_t>(a0), a1);
        if (ctx && ctx->pc == target)
        {
            const uint32_t object = ::ga2::load<uint32_t>(a0);
            const uint32_t table = ::ga2::load<uint32_t>(object + 8u);
            const uint32_t scaled = static_cast<uint32_t>(a1) << 2u;
            putWord(*ctx, 2u, object);
            putWord(*ctx, 2u, result);
            putWord(*ctx, 3u, table);
            putWord(*ctx, 5u, table + scaled);
            ctx->branch_pc = target + 0x10u;
            ctx->pc = word(*ctx, 31u);
        }
    });
    return result;
}

float tableFloat(uint32_t entry, uint32_t jal, uint32_t resume, uint32_t target, gptr<uint32_t> self, int32_t index)
{
    float result = 0.0f;
    call(entry, jal, resume, target, true, [&] {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t a0 = ctx ? word(*ctx, 4u) : self.addr;
        const int32_t a1 = ctx ? static_cast<int32_t>(word(*ctx, 5u)) : index;
        result = Common_GetTableFloat(gptr<uint32_t>(a0), a1);
        if (ctx && ctx->pc == target)
        {
            const uint32_t object = ::ga2::load<uint32_t>(a0);
            const uint32_t table = ::ga2::load<uint32_t>(object + 8u);
            const uint32_t scaled = static_cast<uint32_t>(a1) << 2u;
            putWord(*ctx, 2u, object);
            putWord(*ctx, 3u, table);
            putWord(*ctx, 5u, table + scaled);
            ctx->f[0] = result;
            ctx->branch_pc = target + 0x10u;
            ctx->pc = word(*ctx, 31u);
        }
    });
    return result;
}

void seek(uint32_t entry, uint32_t jal, uint32_t resume, uint32_t target, gptr<uint32_t> self, int32_t offset)
{
    call(entry, jal, resume, target, true, [&] {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t a0 = ctx ? word(*ctx, 4u) : self.addr;
        const int32_t a1 = ctx ? static_cast<int32_t>(word(*ctx, 5u)) : offset;
        Common_SeekStream(gptr<uint32_t>(a0), a1);
        if (ctx && ctx->pc == target)
        {
            const uint32_t stream = ::ga2::load<uint32_t>(a0);
            const uint32_t base = ::ga2::load<uint32_t>(stream + 4u);
            putWord(*ctx, 3u, stream);
            putWord(*ctx, 2u, base + static_cast<uint32_t>(a1));
            ::ga2::store<uint32_t>(stream + 0x10u, 0u);
            ::ga2::store<uint32_t>(stream + 8u, base + static_cast<uint32_t>(a1));
            ctx->branch_pc = target + 0x10u;
            ctx->pc = word(*ctx, 31u);
        }
    });
}

uint32_t rootFloatOutput()
{
    uint32_t slot = kData_ObjPtr_2b6640;
    const uint32_t p = ::ga2::load<uint32_t>(slot);
    const uint32_t q = ::ga2::load<uint32_t>(p + 0xcu);
    return ::ga2::load<uint32_t>(q);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
uint32_t callRange(uint32_t entry, uint32_t jal, uint32_t resume, ::ga2::gptr<void> self)
{
    uint32_t result = 0;
    call(entry, jal, resume, kAddr_Game_RangeBaseOfWord168, true, [&] {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t a0 = ctx ? word(*ctx, 4u) : self.addr;
        result = static_cast<uint32_t>(Game_RangeBaseOfWord168(gptr<void>(a0)));
        if (ctx && ctx->pc == kAddr_Game_RangeBaseOfWord168)
        {
            const uint32_t input = ::ga2::load<uint32_t>(a0 + 0x168u);
            uint32_t lastBranch = 0x08u, v1 = input - 1u, a0Out = input;
            int32_t out = 0;
            if (input == 0u)
            {
                out = 0;
            }
            else if (v1 < 5u)
            {
                out = 1;
                lastBranch = 0x14u;
                v1 = 1u;
            }
            else
            {
                v1 = input - 10u;
                if (v1 < 0x28u)
                {
                    out = 10;
                    lastBranch = 0x24u;
                    v1 = 1u;
                }
                else if (input == 50u)
                {
                    out = 50;
                    lastBranch = 0x30u;
                    v1 = 50u;
                }
                else
                {
                    v1 = input - 51u;
                    if (v1 < 6u)
                    {
                        out = 51;
                        lastBranch = 0x40u;
                        v1 = 1u;
                    }
                    else
                    {
                        v1 = input - 60u;
                        if (v1 < 10u)
                        {
                            out = 60;
                            lastBranch = 0x50u;
                            v1 = 1u;
                        }
                        else
                        {
                            v1 = input - 70u;
                            a0Out = 0xffffffffu;
                            out = (v1 < 10u) ? 70 : -1;
                            if (v1 < 10u)
                                v1 = 1u;
                            else
                                v1 = 0u;
                            lastBranch = 0x50u;
                        }
                    }
                }
            }
            putWord(*ctx, 4u, a0Out);
            putWord(*ctx, 3u, v1);
            putWord(*ctx, 2u, static_cast<uint32_t>(out));
            ctx->branch_pc = kAddr_Game_RangeBaseOfWord168 + lastBranch;
            ctx->in_delay_slot = false;
            ctx->pc = word(*ctx, 31u);
        }
    });
    return result;
}
#endif
}

// orig mugen-1 0x001c17e0, eigou-1 0x001c8a58, eigou-2 0x001c2378; cluster C02915
// On a matching indexed byte, seek to table word zero; otherwise leave the stream unchanged.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
uint64_t Game_SeekStreamIfIndexedByteMatches_C02915(gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_SeekStreamIfIndexedByteMatches_C02915;
    Frame f(entry, 0x20u);
    if (f.ctx)
    {
        f.save(17u, 8u);
        f.save(16u, 0u);
        f.save(31u, 0x10u);
        put(*f.ctx, 17u, reg(*f.ctx, 4u));
        putWord(*f.ctx, 2u, 0x002f0000u);
        putWord(*f.ctx, 3u, ::ga2::load<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(EIGOU_1)
        putWord(*f.ctx, 16u, ::ga2::load<uint32_t>(word(*f.ctx, 3u) + 0x4f8u));
        putWord(*f.ctx, 5u, 0u);
        const uint32_t val = indexedByte(entry, 0x20u, 0x28u, kAddr_Common_GetIndexedByte2B, self, 0u);
#else
#if GA2_DISC_IS(EIGOU_2)
        putWord(*f.ctx, 16u, ::ga2::load<uint32_t>(word(*f.ctx, 3u) + 0x458u));
#else
        putWord(*f.ctx, 16u, ::ga2::load<uint32_t>(word(*f.ctx, 3u) + 0x458u));
#endif
        putWord(*f.ctx, 5u, 0u);
        const uint32_t val = indexedByte(entry, 0x20u, 0x28u, kAddr_Common_GetIndexedByte2, self, 0u);
#endif
        put(*f.ctx, 4u, reg(*f.ctx, 17u));
        putWord(*f.ctx, 5u, 0u); // bne delay slot
        if (static_cast<uint32_t>(static_cast<int32_t>(val)) == word(*f.ctx, 16u))
        {
            putWord(*f.ctx, 5u, 0u);
            f.ctx->branch_pc = entry + 0x2cu; // bne delay-slot path before the NOP-delay JAL
            const auto off =
                tableWord(entry, 0x34u, 0x3cu, kAddr_Common_GetTableWord, false, ::ga2::gptr<uint32_t>(self.addr), 0);
            put(*f.ctx, 4u, reg(*f.ctx, 17u));
            putWord(*f.ctx, 5u, off);
            seek(entry, 0x40u, 0x48u, kAddr_Common_SeekStream, ::ga2::gptr<uint32_t>(self.addr),
                 static_cast<int32_t>(off));
        }
        putWord(*f.ctx, 2u, 0u);
        f.finish(0x58u, {{16u, 0u}, {17u, 8u}, {31u, 0x10u}});
    }
    else
    {
        const uint32_t game = ::ga2::load<uint32_t>(kData_GamePtr_2cca6c);
#if GA2_DISC_IS(EIGOU_1)
        const int32_t expected = static_cast<int32_t>(::ga2::load<uint32_t>(game + 0x4f8u));
        const int32_t found = Common_GetIndexedByte2B(self, 0u);
#else
        const int32_t expected = static_cast<int32_t>(::ga2::load<uint32_t>(game + 0x458u));
        const int32_t found = Common_GetIndexedByte2(self, 0u);
#endif
        if (expected == found)
            Common_SeekStream(::ga2::gptr<uint32_t>(self.addr),
                              static_cast<int32_t>(Common_GetTableWord(::ga2::gptr<uint32_t>(self.addr), 0)));
    }
    return 0u;
}
#endif

// orig eigou-1 0x001c92c8; cluster C02936
// When the first table word intersects the mask at flags+0xe0, seek to table word one.
#if GA2_DISC_IS(EIGOU_1)
uint64_t Game_SeekStreamIfMaskMatches_C02936(::ga2::gptr<uint32_t> self, gptr<void> flags)
{
    constexpr uint32_t entry = kAddr_Game_SeekStreamIfMaskMatches_C02936;
    Frame f(entry, 0x20u);
    if (!f.ctx)
    {
        const uint32_t mask = Common_GetTableWord(self, 0);
        if ((field<uint32_t>(flags, 0xe0u) & mask) != 0u)
            Common_SeekStream(self, static_cast<int32_t>(Common_GetTableWord(self, 1)));
        return 0u;
    }
    f.save(16u, 0u);
    f.save(17u, 8u);
    f.save(31u, 0x10u);
    put(*f.ctx, 16u, reg(*f.ctx, 5u));
    put(*f.ctx, 17u, reg(*f.ctx, 4u)); // JAL delay slot: s1 = self
    putWord(*f.ctx, 5u, 0u);
    const uint32_t mask = tableWord(entry, 0x18u, 0x20u, kAddr_Common_GetTableWord, true, self, 0);
    put(*f.ctx, 4u, reg(*f.ctx, 17u));
    putWord(*f.ctx, 3u, field<uint32_t>(gptr<void>(word(*f.ctx, 16u)), 0xe0u));
    put(*f.ctx, 3u, reg(*f.ctx, 3u) & reg(*f.ctx, 2u));
    putWord(*f.ctx, 5u, 1u);
    putWord(*f.ctx, 2u, 0u); // beqz delay slot, including the taken branch
    f.ctx->branch_pc = entry + 0x30u;
    if (reg(*f.ctx, 3u) != 0u)
    {
        put(*f.ctx, 4u, reg(*f.ctx, 17u));
        putWord(*f.ctx, 5u, 1u);
        const uint32_t off = tableWord(entry, 0x38u, 0x40u, kAddr_Common_GetTableWord, false, self, 1);
        put(*f.ctx, 4u, reg(*f.ctx, 17u));
        putWord(*f.ctx, 5u, off);
        seek(entry, 0x44u, 0x4cu, kAddr_Common_SeekStream, self, static_cast<int32_t>(off));
    }
    putWord(*f.ctx, 2u, 0u);
    f.finish(0x5cu, {{16u, 0u}, {17u, 8u}, {31u, 0x10u}});
    return 0u;
}
#endif

// orig zettai 0x001bdef8, mugen-1 0x001c10a8, mugen-2 0x001bf998, eigou-1 0x001c8320, eigou-2 0x001c1c40; cluster C02884
// Copies table floats 0, 1 and 2 to the three-float buffer reached from the per-disc global pointer slot.
uint64_t Game_CopyTableFloatsToGlobal_C02884(gptr<uint32_t> self)
{
    constexpr uint32_t entry = kAddr_Game_CopyTableFloatsToGlobal_C02884;
    if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == entry)
    {
        Frame f(entry, 0x20u);
        f.save(16u, 0u);
        f.save(17u, 8u);
        f.save(31u, 0x10u);
        put(*ctx, 17u, reg(*ctx, 4u));
#if GA2_DISC_IS(MUGEN_2)
        putWord(*ctx, 2u, 0x002c0000u);
#else
        putWord(*ctx, 2u, kData_ObjPtr_2b6640 & 0xffff0000u);
#endif
        putWord(*ctx, 3u, ::ga2::load<uint32_t>(kData_ObjPtr_2b6640));
        putWord(*ctx, 2u, ::ga2::load<uint32_t>(word(*ctx, 3u) + 0xcu));
        const uint32_t out = ::ga2::load<uint32_t>(word(*ctx, 2u));
        putWord(*ctx, 16u, out);
        putWord(*ctx, 5u, 0u);
        put(*ctx, 4u, reg(*ctx, 17u));
        const float a = tableFloat(entry, 0x24u, 0x2cu, kAddr_Common_GetTableFloat, self, 0);
        ::ga2::store<float>(out, a);
        put(*ctx, 4u, reg(*ctx, 17u));
        putWord(*ctx, 5u, 1u);
        const float b = tableFloat(entry, 0x34u, 0x3cu, kAddr_Common_GetTableFloat, self, 1);
        ::ga2::store<float>(out + 4u, b);
        put(*ctx, 4u, reg(*ctx, 17u));
        putWord(*ctx, 5u, 2u);
        const float c = tableFloat(entry, 0x44u, 0x4cu, kAddr_Common_GetTableFloat, self, 2);
        putWord(*ctx, 2u, 0u);
        ::ga2::store<float>(out + 8u, c);
        f.finish(0x60u, {{16u, 0u}, {17u, 8u}, {31u, 0x10u}});
        return 0u;
    }
    const uint32_t out = rootFloatOutput();
    ::ga2::store<float>(out, Common_GetTableFloat(self, 0));
    ::ga2::store<float>(out + 4u, Common_GetTableFloat(self, 1));
    ::ga2::store<float>(out + 8u, Common_GetTableFloat(self, 2));
    return 0u;
}

// orig mugen-1 0x001c1918, eigou-1 0x001c8b90, eigou-2 0x001c24b0; cluster C02920
// If table float zero is no greater than the disc's game threshold, seek to word one.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
uint64_t Game_SeekStreamIfTableFloat0Le_C02920(gptr<uint32_t> self)
{
    constexpr uint32_t entry = kAddr_Game_SeekStreamIfTableFloat0Le_C02920;
    Frame f(entry, 0x20u);
    if (!f.ctx)
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t threshold = 0xba4u;
#else
        constexpr uint32_t threshold = 0xa98u;
#endif
        const uint32_t game = ::ga2::load<uint32_t>(kData_GamePtr_2cca6c);
        if (Common_GetTableFloat(self, 0) <= ::ga2::load<float>(game + threshold))
            Common_SeekStream(self, static_cast<int32_t>(Common_GetTableWord(self, 1)));
        return 0u;
    }
    f.save(16u, 0u);
    f.save(31u, 8u);
    ::ga2::store<float>(f.sp + 0x10u, f.ctx->f[20]);
    put(*f.ctx, 16u, reg(*f.ctx, 4u));
    putWord(*f.ctx, 2u, 0x002f0000u);
    putWord(*f.ctx, 3u, ::ga2::load<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t threshold = 0xba4u;
#else
    constexpr uint32_t threshold = 0xa98u;
#endif
    f.ctx->f[20] = ::ga2::load<float>(word(*f.ctx, 3u) + threshold);
    putWord(*f.ctx, 5u, 0u);
    put(*f.ctx, 4u, reg(*f.ctx, 16u));
    const float value = tableFloat(entry, 0x20u, 0x28u, kAddr_Common_GetTableFloat, self, 0);
    put(*f.ctx, 4u, reg(*f.ctx, 16u));
    putWord(*f.ctx, 5u, 1u);
    const bool le = FPU_C_OLE_S(value, f.ctx->f[20]);
    f.ctx->fcr31 = le ? (f.ctx->fcr31 | 0x800000u) : (f.ctx->fcr31 & ~0x800000u);
    putWord(*f.ctx, 2u, 0u); // bc1f delay slot executes on either path
    f.ctx->branch_pc = entry + 0x34u;
    if (le)
    {
        const uint32_t off = tableWord(entry, 0x3cu, 0x44u, kAddr_Common_GetTableWord, false, self, 1);
        put(*f.ctx, 4u, reg(*f.ctx, 16u));
        putWord(*f.ctx, 5u, off);
        seek(entry, 0x48u, 0x50u, kAddr_Common_SeekStream, self, static_cast<int32_t>(off));
    }
    putWord(*f.ctx, 2u, 0u);
    f.finish(0x60u, {{16u, 0u}, {31u, 8u}});
    f.ctx->f[20] = ::ga2::load<float>(f.sp + 0x10u);
    return 0u;
}
#endif

// orig zettai 0x00185c00, mugen-2 0x001876a0; cluster C06924
// Calls the range helper; on result ten, clears the caller-provided word count at self+0x650.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void Game_ClearRangeWordsWhenTen_C06924(gptr<void> self, gptr<void> outputArg, int64_t count)
{
    constexpr uint32_t entry = kAddr_Game_ClearRangeWordsWhenTen_C06924;
    Frame f(entry, 0x20u);
    if (!f.ctx)
    {
        if ((static_cast<uint32_t>(Game_RangeBaseOfWord168(self)) ^ 10u) == 0u)
            Game_ClearWordArray_C02355(self.addr + 0x650u, outputArg, count);
        return;
    }
    f.save(16u, 0u);
    f.save(17u, 8u);
    f.save(18u, 0x10u);
    f.save(31u, 0x18u);
    put(*f.ctx, 16u, reg(*f.ctx, 4u));
    put(*f.ctx, 17u, reg(*f.ctx, 5u));
    put(*f.ctx, 18u, reg(*f.ctx, 6u));
    const uint32_t result = callRange(entry, 0x1cu, 0x24u, self);
    put(*f.ctx, 2u, reg(*f.ctx, 2u) ^ 10u);
    putWord(*f.ctx, 4u, word(*f.ctx, 16u) + 0x650u);
    put(*f.ctx, 5u, reg(*f.ctx, 17u));
    put(*f.ctx, 6u, reg(*f.ctx, 18u));
    // The BNE's delay instruction copies s2 to a2.  The following JAL has a
    // NOP delay slot, so its call adapter must retain this branch checkpoint.
    f.ctx->branch_pc = entry + 0x30u;
    if ((result ^ 10u) == 0u)
    {
        call(entry, 0x38u, 0x40u, kAddr_Game_ClearWordArray_C02355, false, [&] {
            auto *ctx = ::ga2::g_env.ctx;
            const uint32_t a0 = word(*ctx, 4u), a1 = word(*ctx, 5u);
            const int64_t a2 = static_cast<int64_t>(reg(*ctx, 6u));
            Game_ClearWordArray_C02355(reg(*ctx, 4u), gptr<void>(a1), a2);
            // Direct adapter retains the wrapper's call arguments and the callee's terminal branch.
            ctx = ::ga2::g_env.ctx;
            if (a2 > 0)
                ctx->branch_pc = kAddr_Game_ClearWordArray_C02355 + 0x1cu;
            ctx->pc = word(*ctx, 31u);
            ctx->in_delay_slot = false;
            (void)a0;
        });
    }
    put(*f.ctx, 31u, ::ga2::load<uint64_t>(f.sp + 0x18u));
    put(*f.ctx, 16u, ::ga2::load<uint64_t>(f.sp));
    put(*f.ctx, 17u, ::ga2::load<uint64_t>(f.sp + 8u));
    put(*f.ctx, 18u, ::ga2::load<uint64_t>(f.sp + 0x10u));
    putWord(*f.ctx, 29u, f.sp + 0x20u);
    f.ctx->branch_pc = entry + 0x50u;
    f.ctx->in_delay_slot = false;
    f.ctx->pc = word(*f.ctx, 31u);
}
#endif

// orig zettai 0x001ecf50, mugen-1 0x00206110, mugen-2 0x001eea08, eigou-1 0x00212300, eigou-2 0x00206d78; cluster C03783
// Advances the 64-bit state by the stock multiplier and returns its new upper 31 bits.
uint32_t Game_NextRandom31_C03783(gptr<uint64_t> state)
{
    constexpr uint64_t multiplier = 0x5851f42d4c957f2dull;
    constexpr uint32_t entry = kAddr_Game_NextRandom31_C03783;
    Frame f(entry, 0x10u);
    if (!f.ctx)
    {
        const uint64_t next = Libc_muldi3(::ga2::load<uint64_t>(state.addr), multiplier) + 1u;
        ::ga2::store<uint64_t>(state.addr, next);
        return static_cast<uint32_t>((next >> 32u) & 0x7fffffffu);
    }
    f.save(16u, 0u);
    f.save(31u, 8u);
    put(*f.ctx, 16u, reg(*f.ctx, 4u));
    put(*f.ctx, 5u, multiplier);
    const uint64_t old = ::ga2::load<uint64_t>(word(*f.ctx, 16u));
    put(*f.ctx, 4u, old);
    uint64_t product = 0;
    call(entry, 0x28u, 0x30u, kAddr_Libc_muldi3, true, [&] {
        auto *ctx = ::ga2::g_env.ctx;
        const uint64_t lhs = reg(*ctx, 4u), rhs = reg(*ctx, 5u);
        product = Libc_muldi3(lhs, rhs);
        ctx = ::ga2::g_env.ctx;
        put(*ctx, 2u, product);
        ctx->pc = word(*ctx, 31u);
    });
    const uint64_t next = product + 1u;
    put(*f.ctx, 3u, next);
    put(*f.ctx, 4u, 0x7fffffffull);
    put(*f.ctx, 2u, static_cast<uint32_t>(next >> 32u) & 0x7fffffffu);
    ::ga2::store<uint64_t>(word(*f.ctx, 16u), next);
    const uint32_t result = word(*f.ctx, 2u);
    put(*f.ctx, 31u, ::ga2::load<uint64_t>(f.sp + 8u));
    put(*f.ctx, 16u, ::ga2::load<uint64_t>(f.sp));
    putWord(*f.ctx, 29u, f.sp + 0x10u);
    f.ctx->branch_pc = entry + 0x58u;
    f.ctx->in_delay_slot = false;
    f.ctx->pc = word(*f.ctx, 31u);
    return result;
}

GA2_END_DISC_NS
