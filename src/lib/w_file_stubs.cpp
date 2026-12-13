#include "ga2gen.h"

#include "ga2/data_addr_wave_t32.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned s0 = 16u, s1 = 17u, sp = 29u, ra = 31u;

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t word(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(low(ctx, reg));
    }

    void put(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    void putWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        put(ctx, reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    void transfer(R5900Context &ctx, uint32_t from, uint32_t to)
    {
        ctx.branch_pc = from;
        ctx.pc = to;
        ctx.in_delay_slot = false;
    }

    template<uint32_t entry, uint32_t target, bool hasThreeArguments, auto callStub>
    int32_t reentrantFileCall()
    {
        constexpr uint32_t callSite = hasThreeArguments ? 0x28u : 0x20u;
        constexpr uint32_t errnoWord = kData_Word_4e6600;
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t frame = word(*ctx, sp) - 0x20u;
        putWord(*ctx, sp, frame);
        putWord(*ctx, v0, (errnoWord + 0x8000u) & 0xffff0000u);
        ::ga2::store<uint64_t>(frame, low(*ctx, s0));
        put(*ctx, s0, low(*ctx, a0));
        ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
        putWord(*ctx, s1, errnoWord);
        put(*ctx, a0, low(*ctx, a1));
        if constexpr (hasThreeArguments)
        {
            put(*ctx, a1, low(*ctx, a2));
            put(*ctx, a2, low(*ctx, a3));
        }
        ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, ra));

        putWord(*ctx, ra, entry + callSite + 8u);
        ::ga2::store<uint32_t>(errnoWord, 0u);
        transfer(*ctx, entry + callSite, target);
        ::ga2::abi::spin(8u);
        const int32_t result = callStub();
        ctx = ::ga2::g_env.ctx;

        putWord(*ctx, v0, static_cast<uint32_t>(result));
        put(*ctx, a0, low(*ctx, v0));
        putWord(*ctx, v1, UINT32_MAX);
        if (low(*ctx, a0) == low(*ctx, v1))
        {
            putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, s1)));
            if (low(*ctx, v1))
                ::ga2::store<uint32_t>(word(*ctx, s0), word(*ctx, v1));
        }
        put(*ctx, s0, ::ga2::load<uint64_t>(frame));
        put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
        put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
        putWord(*ctx, sp, frame + 0x20u);
        transfer(*ctx, entry + callSite + 0x30u, word(*ctx, ra));
        return result;
    }
}

// orig zettai 0x26fde0, mugen-1 0x28b9e0, mugen-2 0x2718a0, eigou-1 0x298760, eigou-2 0x28ca60; cluster C05798
// Reports error 5 through the default reentrant word and returns -1.
int32_t Libc_OpenStub_C05798()
{
    constexpr uint32_t entry = kAddr_Libc_OpenStub_C05798;
    constexpr uint32_t getErrno = kAddr_Common_ReadGlobalWord_C06062;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x10u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, ra));

    putWord(*ctx, ra, entry + 0x10u);
    transfer(*ctx, entry + 8u, getErrno);
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const auto address = static_cast<uint32_t>(Common_ReadGlobalWord_C06062());
    transfer(*ctx, getErrno + 4u, entry + 0x10u);
    putWord(*ctx, v0, address);
    putWord(*ctx, v1, 5u);
    put(*ctx, ra, ::ga2::load<uint64_t>(frame));
    ::ga2::store<uint32_t>(word(*ctx, v0), word(*ctx, v1));
    putWord(*ctx, v0, UINT32_MAX);
    putWord(*ctx, sp, frame + 0x10u);
    transfer(*ctx, entry + 0x20u, word(*ctx, ra));
    return -1;
}

// orig zettai 0x26fe08, mugen-1 0x28ba08, mugen-2 0x2718c8, eigou-1 0x298788, eigou-2 0x28ca88; cluster C05799
// Returns -1 in the JR delay slot.
int32_t ReturnConstant_C05799()
{
    auto &ctx = *::ga2::g_env.ctx;
    putWord(ctx, v0, UINT32_MAX);
    transfer(ctx, kAddr_ReturnConstant_C05799, word(ctx, ra));
    return -1;
}

// orig zettai 0x267588, mugen-1 0x283190, mugen-2 0x269038, eigou-1 0x28ff10, eigou-2 0x284200; cluster C05646
// Clears shared errno before open and copies back a nonzero failure errno.
int32_t Libc_OpenReentrant_C05646(::ga2::gptr<void>, ::ga2::gptr<const char>, int32_t, int32_t)
{
    return reentrantFileCall<kAddr_Libc_OpenReentrant_C05646, kAddr_Libc_OpenStub_C05798, true,
                             &Libc_OpenStub_C05798>();
}

// orig zettai 0x26dfb8, mugen-1 0x289bc0, mugen-2 0x26fa68, eigou-1 0x296940, eigou-2 0x28ac30; cluster C05704
// Forwards the descriptor, offset and origin to the stock seek leaf.
int32_t Libc_SeekReentrant_C05704(::ga2::gptr<void>, int32_t, int32_t, int32_t)
{
    return reentrantFileCall<kAddr_Libc_SeekReentrant_C05704, kAddr_ReturnConstant_C05800, true,
                             &ReturnConstant_C05800>();
}

// orig zettai 0x26c548, mugen-1 0x288150, mugen-2 0x26dff8, eigou-1 0x294ed0, eigou-2 0x2891c0; cluster C05695
// Clears shared errno and forwards the descriptor to the stock close leaf.
int32_t Libc_CloseReentrant_C05695(::ga2::gptr<void>, int32_t)
{
    return reentrantFileCall<kAddr_Libc_CloseReentrant_C05695, kAddr_ReturnConstant_C05799, false,
                             &ReturnConstant_C05799>();
}

// orig zettai 0x268950, mugen-1 0x284558, mugen-2 0x26a400, eigou-1 0x2912d8, eigou-2 0x2855c8; cluster C05666
// Updates the stream's cached position and validity flag after seek.
int32_t Libc_StreamSeek_C05666(::ga2::gptr<void>, int32_t, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_StreamSeek_C05666;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x10u;
    putWord(*ctx, sp, frame);
    put(*ctx, a3, low(*ctx, a2));
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    put(*ctx, s0, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, ra));
    put(*ctx, a2, low(*ctx, a1));
    putWord(*ctx, a0, ::ga2::load<uint32_t>(word(*ctx, s0) + 0x54u));

    putWord(*ctx, ra, entry + 0x24u);
    putWord(*ctx, a1, static_cast<uint32_t>(::ga2::load<int16_t>(word(*ctx, s0) + 0xeu)));
    transfer(*ctx, entry + 0x1cu, kAddr_Libc_SeekReentrant_C05704);
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const auto result = Libc_SeekReentrant_C05704(::ga2::gptr<void>(word(*ctx, a0)),
        static_cast<int32_t>(word(*ctx, a1)), static_cast<int32_t>(word(*ctx, a2)),
        static_cast<int32_t>(word(*ctx, a3)));
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, a0, UINT32_MAX);
    putWord(*ctx, a1, static_cast<uint32_t>(result));
    const uint32_t flagsAddress = word(*ctx, s0) + 0xcu;
    const uint16_t flags = ::ga2::load<uint16_t>(flagsAddress);
    if (result == -1)
        putWord(*ctx, v1, flags & 0xefffu);
    else
    {
        ::ga2::store<uint32_t>(word(*ctx, s0) + 0x50u, word(*ctx, a1));
        putWord(*ctx, v1, flags | 0x1000u);
    }
    ::ga2::store<uint16_t>(flagsAddress, static_cast<uint16_t>(word(*ctx, v1)));
    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 8u));
    putWord(*ctx, sp, frame + 0x10u);
    transfer(*ctx, entry + 0x5cu, word(*ctx, ra));
    return result;
}

// orig zettai 0x2689b8, mugen-1 0x2845c0, mugen-2 0x26a468, eigou-1 0x291340, eigou-2 0x285630; cluster C05667
// Tail-enters the close wrapper with the stream's signed descriptor.
int32_t Libc_StreamClose_C05667(::ga2::gptr<void>)
{
    constexpr uint32_t entry = kAddr_Libc_StreamClose_C05667;
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t frame = word(ctx, sp) - 0x10u;
    putWord(ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(ctx, ra));
    putWord(ctx, a1, static_cast<uint32_t>(::ga2::load<int16_t>(word(ctx, a0) + 0xeu)));
    put(ctx, ra, ::ga2::load<uint64_t>(frame));
    putWord(ctx, a0, ::ga2::load<uint32_t>(word(ctx, a0) + 0x54u));
    putWord(ctx, sp, frame + 0x10u);
    transfer(ctx, entry + 0x14u, kAddr_Libc_CloseReentrant_C05695);
    return Libc_CloseReentrant_C05695(::ga2::gptr<void>(word(ctx, a0)), static_cast<int32_t>(word(ctx, a1)));
}

GA2_END_DISC_NS
