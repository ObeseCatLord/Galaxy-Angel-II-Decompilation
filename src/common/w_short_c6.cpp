#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    void setReg(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    bool entered(uint32_t entry)
    {
        const auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry;
    }

    void resumeAt(uint32_t entry, uint32_t branchOffset, uint32_t targetOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = entry + branchOffset;
        ctx->pc = entry + targetOffset;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
    }

    void checkpointAt(uint32_t targetOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = targetOffset;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
    }

    void returnAt(uint32_t entry, uint32_t jrOffset, bool direct)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (direct && ctx)
        {
            ctx->branch_pc = entry + jrOffset;
            ctx->pc = static_cast<uint32_t>(reg(31u));
            ctx->in_delay_slot = false;
        }
    }

    void finishAt(bool direct)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (direct && ctx)
        {
            ctx->pc = static_cast<uint32_t>(reg(31u));
            ctx->in_delay_slot = false;
        }
    }

    void markBranch(uint32_t entry, uint32_t branchOffset)
    {
        ::ga2::g_env.ctx->branch_pc = entry + branchOffset;
    }

    void copy8(uint32_t entry, ::ga2::gptr<void> dst, ::ga2::gptr<void> end,
               ::ga2::gptr<const void> src)
    {
        const bool direct = entered(entry);
        uint64_t cursor = direct ? reg(4u) : dst.addr;
        uint64_t limit = direct ? reg(5u) : end.addr;
        uint64_t source = direct ? reg(6u) : src.addr;
        while (cursor != limit)
        {
            const uint64_t value = ::ga2::load<uint64_t>(static_cast<uint32_t>(source));
            ::ga2::store<uint64_t>(static_cast<uint32_t>(cursor), value);
            cursor = signWord(static_cast<uint32_t>(cursor) + 8u);
            if (direct)
            {
                setReg(2u, value);
                setReg(4u, signWord(static_cast<uint32_t>(cursor)));
                if (cursor != limit)
                {
                    checkpointAt(entry + 8u);
                    cursor = reg(4u);
                    limit = reg(5u);
                    source = reg(6u);
                }
            }
        }
        finishAt(direct);
    }

    void copy20(uint32_t entry, ::ga2::gptr<void> dst, ::ga2::gptr<void> end,
                ::ga2::gptr<const void> src)
    {
        const bool direct = entered(entry);
        uint64_t cursor = direct ? reg(4u) : dst.addr;
        uint64_t limit = direct ? reg(5u) : end.addr;
        uint64_t source = direct ? reg(6u) : src.addr;
        while (cursor != limit)
        {
            const uint32_t srcAddress = static_cast<uint32_t>(source);
            const uint32_t dstAddress = static_cast<uint32_t>(cursor);
            const uint64_t first = ::ga2::load<uint64_t>(srcAddress);
            const uint64_t second = ::ga2::load<uint64_t>(srcAddress + 8u);
            const uint32_t tail = ::ga2::load<uint32_t>(srcAddress + 16u);
            ::ga2::store<uint64_t>(dstAddress, first);
            ::ga2::store<uint64_t>(dstAddress + 8u, second);
            ::ga2::store<uint32_t>(dstAddress + 16u, tail);
            cursor = signWord(static_cast<uint32_t>(cursor) + 20u);
            if (direct)
            {
                setReg(2u, first);
                setReg(3u, second);
                setReg(7u, signWord(tail));
                setReg(4u, signWord(static_cast<uint32_t>(cursor)));
                if (cursor != limit)
                {
                    checkpointAt(entry + 8u);
                    cursor = reg(4u);
                    limit = reg(5u);
                    source = reg(6u);
                }
            }
        }
        finishAt(direct);
    }

    void copy8IfNonNull(uint32_t entry, ::ga2::gptr<const void> src, ::ga2::gptr<const void> end,
                        ::ga2::gptr<void> dst)
    {
        const bool direct = entered(entry);
        uint64_t source = direct ? reg(4u) : src.addr;
        uint64_t limit = direct ? reg(5u) : end.addr;
        uint64_t destination = direct ? reg(6u) : dst.addr;
        if (direct)
        {
            setReg(2u, destination); // entry beq delay slot copies a2 to v0
            markBranch(entry, 0u);
        }
        while (source != limit)
        {
            if (destination != 0u)
            {
                const uint64_t value = ::ga2::load<uint64_t>(static_cast<uint32_t>(source));
                ::ga2::store<uint64_t>(static_cast<uint32_t>(destination), value);
                if (direct)
                    setReg(3u, value);
            }
            source = signWord(static_cast<uint32_t>(source) + 8u);
            destination = signWord(static_cast<uint32_t>(destination) + 8u);
            if (direct)
            {
                setReg(4u, signWord(source));
                setReg(2u, signWord(destination));
                markBranch(entry, 0x2cu);
                if (source != limit)
                {
                    resumeAt(entry, 0x2cu, 8u);
                    source = reg(4u);
                    limit = reg(5u);
                    destination = reg(2u);
                }
            }
        }
        finishAt(direct);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    void copy16IfNonNull(uint32_t entry, ::ga2::gptr<const void> src, ::ga2::gptr<const void> end,
                         ::ga2::gptr<void> dst)
    {
        const bool direct = entered(entry);
        uint64_t source = direct ? reg(4u) : src.addr;
        uint64_t limit = direct ? reg(5u) : end.addr;
        uint64_t destination = direct ? reg(6u) : dst.addr;
        if (direct)
        {
            setReg(2u, destination);
            markBranch(entry, 0u);
        }
        while (source != limit)
        {
            if (destination != 0u)
            {
                const uint32_t srcAddress = static_cast<uint32_t>(source);
                const uint32_t dstAddress = static_cast<uint32_t>(destination);
                const uint64_t first = ::ga2::load<uint64_t>(srcAddress);
                const uint64_t second = ::ga2::load<uint64_t>(srcAddress + 8u);
                ::ga2::store<uint64_t>(dstAddress, first);
                ::ga2::store<uint64_t>(dstAddress + 8u, second);
                if (direct)
                {
                    setReg(3u, first);
                    setReg(6u, second);
                }
            }
            source = signWord(static_cast<uint32_t>(source) + 16u);
            destination = signWord(static_cast<uint32_t>(destination) + 16u);
            if (direct)
            {
                setReg(4u, signWord(source));
                setReg(2u, signWord(destination));
                markBranch(entry, 0x3cu);
                if (source != limit)
                {
                    resumeAt(entry, 0x3cu, 8u);
                    source = reg(4u);
                    limit = reg(5u);
                    destination = reg(2u);
                }
            }
        }
        finishAt(direct);
    }
#endif
} // namespace

// orig zettai 0x002866c8, mugen-1 0x002a2528, mugen-2 0x00288188, eigou-1 0x002af478, eigou-2 0x002a35a8; cluster C06284
// Stores the value in the disc-specific object word.
void Common_C06284(::ga2::gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0x158u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t offset = 0x180u;
#else
    constexpr uint32_t offset = 0x190u;
#endif
    const uint32_t object = entered(kAddr_Common_C06284) ? static_cast<uint32_t>(reg(4u)) : self.addr;
    const uint32_t input = entered(kAddr_Common_C06284) ? static_cast<uint32_t>(reg(5u)) : value;
    ::ga2::store<uint32_t>(object + offset, input);
    returnAt(kAddr_Common_C06284, 0u, entered(kAddr_Common_C06284));
}

#if GA2_DISC_IS(MUGEN_1)
// orig mugen-1 0x0029c108; cluster C07338
// Loads the word at +0xb8; present on Mugen 1 only.
uint32_t Common_C07338(::ga2::gptr<const void> self)
{
    const uint32_t object = entered(kAddr_Common_C07338) ? static_cast<uint32_t>(reg(4u)) : self.addr;
    const uint32_t result = ::ga2::load<uint32_t>(object + 0xb8u);
    if (entered(kAddr_Common_C07338))
        setReg(2u, signWord(result));
    returnAt(kAddr_Common_C07338, 0u, entered(kAddr_Common_C07338));
    return result;
}
#endif

// orig zettai 0x00280500, mugen-1 0x0029c060, mugen-2 0x00281fc0, eigou-1 0x002a8de0, eigou-2 0x0029d0e0; cluster C06125
// Loads the word at +4 and applies the full-width AND from the JR delay slot.
uint32_t Common_C06125(::ga2::gptr<const void> self, uint32_t mask)
{
    const bool direct = entered(kAddr_Common_C06125);
    const uint32_t object = direct ? static_cast<uint32_t>(reg(4u)) : self.addr;
    const uint64_t inputMask = direct ? reg(5u) : mask;
    const uint64_t loaded = signWord(::ga2::load<uint32_t>(object + 4u));
    const uint64_t result = loaded & inputMask;
    if (direct)
        setReg(2u, result);
    returnAt(kAddr_Common_C06125, 4u, direct);
    return static_cast<uint32_t>(result);
}

// orig zettai 0x00286dc8, mugen-1 0x002a2d58, mugen-2 0x00288888, eigou-1 0x002afca8, eigou-2 0x002a3dd8; cluster C06304
// Loads the word at +0x1c.
uint32_t Common_C06304(::ga2::gptr<const void> self)
{
    const uint32_t object = entered(kAddr_Common_C06304) ? static_cast<uint32_t>(reg(4u)) : self.addr;
    const uint32_t result = ::ga2::load<uint32_t>(object + 0x1cu);
    if (entered(kAddr_Common_C06304))
        setReg(2u, signWord(result));
    returnAt(kAddr_Common_C06304, 0u, entered(kAddr_Common_C06304));
    return result;
}

// orig zettai 0x0028f1b8, mugen-1 0x002ab718, mugen-2 0x00290cc8, eigou-1 0x002b9740, eigou-2 0x002ac798; cluster C06460
// Computes base + (index << 4) + the disc's immediate.
int32_t Common_C06460(int32_t base, int32_t index)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0x980u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t offset = 0xa60u;
#else
    constexpr uint32_t offset = 0xb60u;
#endif
    const bool direct = entered(kAddr_Common_C06460);
    const uint32_t b = direct ? static_cast<uint32_t>(reg(4u)) : static_cast<uint32_t>(base);
    const uint32_t i = direct ? static_cast<uint32_t>(reg(5u)) : static_cast<uint32_t>(index);
    const uint32_t shifted = i << 4u;
    const uint32_t partial = b + shifted;
    const uint32_t result = partial + offset;
    if (direct)
    {
        setReg(5u, signWord(shifted));
        setReg(2u, signWord(result));
    }
    returnAt(kAddr_Common_C06460, 8u, direct);
    return static_cast<int32_t>(result);
}

// orig zettai 0x002857f0, mugen-1 0x002a1600, mugen-2 0x002872b0, eigou-1 0x002ae380, eigou-2 0x002a2680; cluster C06230
// Copies forward in eight-byte steps until the destination reaches the supplied end.
void Common_C06230(::ga2::gptr<void> dst, ::ga2::gptr<void> end, ::ga2::gptr<const void> src)
{
    copy8(kAddr_Common_C06230, dst, end, src);
}

// orig zettai 0x00291a00, mugen-1 0x002adeb0, mugen-2 0x00293510, eigou-1 0x002bbef8, eigou-2 0x002aef30; cluster C06531
// Same eight-byte forward copy loop as C06230.
void Common_C06531(::ga2::gptr<void> dst, ::ga2::gptr<void> end, ::ga2::gptr<const void> src)
{
    copy8(kAddr_Common_C06531, dst, end, src);
}

// orig zettai 0x002962a8, mugen-1 0x002b2760, mugen-2 0x00297db8, eigou-1 0x002c07a8, eigou-2 0x002b37e0; cluster C06623
// Same eight-byte forward copy loop as C06230.
void Common_C06623(::ga2::gptr<void> dst, ::ga2::gptr<void> end, ::ga2::gptr<const void> src)
{
    copy8(kAddr_Common_C06623, dst, end, src);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002a1500, eigou-1 0x002ae280, eigou-2 0x002a2580; cluster C06227
// Copies each 20-byte record from the fixed source to successive destination records.
void Common_C06227(::ga2::gptr<void> dst, ::ga2::gptr<void> end, ::ga2::gptr<const void> src)
{
    copy20(kAddr_Common_C06227, dst, end, src);
}
#endif

// orig zettai 0x002962e0, mugen-1 0x002b2798, mugen-2 0x00297df0, eigou-1 0x002c07e0, eigou-2 0x002b3818; cluster C06624
// Copies eight-byte elements when the output cursor is non-null; source and output advance in delay slots.
void Common_C06624(::ga2::gptr<const void> src, ::ga2::gptr<const void> end, ::ga2::gptr<void> dst)
{
    copy8IfNonNull(kAddr_Common_C06624, src, end, dst);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00285750, mugen-2 0x00287210; cluster C07272
// Copies sixteen-byte elements when the output cursor is non-null.
void Common_C07272(::ga2::gptr<const void> src, ::ga2::gptr<const void> end, ::ga2::gptr<void> dst)
{
    copy16IfNonNull(kAddr_Common_C07272, src, end, dst);
}
#endif

// orig zettai 0x00261900, mugen-1 0x0027d508, mugen-2 0x002633b0, eigou-1 0x0028a288, eigou-2 0x0027e578; cluster C05552
// Decodes the listing's unsigned LEB128 value, stores it, and returns the advanced input pointer.
::ga2::gptr<const uint8_t> Common_DecodeUleb128(::ga2::gptr<const uint8_t> src, ::ga2::gptr<uint32_t> out)
{
    const bool direct = entered(kAddr_Common_DecodeUleb128);
    uint32_t cursor = direct ? static_cast<uint32_t>(reg(4u)) : src.addr;
    const uint32_t output = direct ? static_cast<uint32_t>(reg(5u)) : out.addr;
    uint32_t byte = ::ga2::load<uint8_t>(cursor);
    cursor += 1u;
    uint32_t shift = 0u;
    uint32_t value = byte & 0x7fu;
    const uint32_t firstByte = byte;
    const bool continued = (byte & 0x80u) != 0u;
    if (direct)
    {
        setReg(3u, byte);
        setReg(4u, signWord(cursor));
        setReg(7u, 0u);
        setReg(2u, byte & 0x80u);
        setReg(6u, signWord(value));
    }
    while ((byte & 0x80u) != 0u)
    {
        byte = ::ga2::load<uint8_t>(cursor);
        cursor += 1u;
        shift += 7u;
        const uint32_t part = (byte & 0x7fu) << (shift & 0x1fu);
        value |= part;
        if (direct)
        {
            setReg(3u, byte & 0x80u);
            setReg(4u, signWord(cursor));
            setReg(7u, signWord(shift));
            setReg(2u, signWord(part));
            setReg(6u, signWord(value));
            if ((byte & 0x80u) != 0u)
            {
                resumeAt(kAddr_Common_DecodeUleb128, 0x30u, 0x18u);
                cursor = static_cast<uint32_t>(reg(4u));
                shift = static_cast<uint32_t>(reg(7u));
                value = static_cast<uint32_t>(reg(6u));
            }
        }
    }
    ::ga2::store<uint32_t>(output, value);
    if (direct)
    {
        setReg(3u, continued ? (byte & 0x80u) : firstByte);
        setReg(4u, signWord(cursor));
        setReg(7u, signWord(shift));
        setReg(2u, signWord(cursor));
        setReg(6u, signWord(value));
    }
    returnAt(kAddr_Common_DecodeUleb128, 0x3cu, direct);
    return ::ga2::gptr<const uint8_t>(cursor);
}

// orig zettai 0x0027feb0, mugen-1 0x0029ba10, mugen-2 0x00281970, eigou-1 0x002a8790, eigou-2 0x0029ca90; cluster C06116
// Finds the insertion parent in the key-ordered binary tree and stores it through out.
::ga2::gptr<void> Common_C06116(::ga2::gptr<void> out, ::ga2::gptr<void> tree,
                               ::ga2::gptr<const uint32_t> key)
{
    const bool direct = entered(kAddr_Common_C06116);
    const uint32_t output = direct ? static_cast<uint32_t>(reg(4u)) : out.addr;
    const uint32_t treeAddress = direct ? static_cast<uint32_t>(reg(5u)) : tree.addr;
    uint32_t keyPointer = direct ? static_cast<uint32_t>(reg(6u)) : key.addr;
    uint32_t parent = ::ga2::load<uint32_t>(treeAddress + 4u);
    uint32_t node = ::ga2::load<uint32_t>(parent + 4u);
    if (direct)
    {
        setReg(5u, signWord(parent));
        setReg(3u, signWord(node));
    }
    if (node == 0u)
    {
        ::ga2::store<uint32_t>(output, parent);
    }
    else
    {
        keyPointer = ::ga2::load<uint32_t>(keyPointer);
        if (direct)
            setReg(6u, signWord(keyPointer));
        uint32_t nodeKey = ::ga2::load<uint32_t>(node + 0x10u);
        while (true)
        {
            const uint32_t comparison = nodeKey < keyPointer ? 1u : 0u;
            if (direct)
                setReg(2u, comparison);
            if (comparison != 0u)
                node = ::ga2::load<uint32_t>(node + 0x0cu);
            else
            {
                parent = node;
                node = ::ga2::load<uint32_t>(node + 8u);
            }
            if (direct)
            {
                setReg(5u, signWord(parent));
                setReg(3u, signWord(node));
            }
            if (node == 0u)
                break;
            nodeKey = ::ga2::load<uint32_t>(node + 0x10u);
            if (direct)
            {
                setReg(2u, signWord(nodeKey));
                resumeAt(kAddr_Common_C06116, 0x34u, 0x18u);
                node = static_cast<uint32_t>(reg(3u));
                keyPointer = static_cast<uint32_t>(reg(6u));
                nodeKey = static_cast<uint32_t>(reg(2u));
                parent = static_cast<uint32_t>(reg(5u));
            }
        }
        ::ga2::store<uint32_t>(output, parent);
    }
    if (direct)
        setReg(3u, 0u);
    returnAt(kAddr_Common_C06116, 0x40u, direct);
    return ::ga2::gptr<void>(output);
}

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kC00984Table = 0x002dd078u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kC00984Table = 0x002f9898u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kC00984Table = 0x002dec18u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kC00984Table = 0x00307b18u;
#else
constexpr uint32_t kC00984Table = 0x002fabc8u;
#endif

// orig zettai 0x00139cd8, mugen-1 0x0013a850, mugen-2 0x0013a500, eigou-1 0x0013a9b0, eigou-2 0x0013b568; cluster C00984
// Applies the byte-indexed 256-entry permutation table to the source words.
void Common_C00984(::ga2::gptr<void> dst, ::ga2::gptr<const uint32_t> src)
{
    const bool direct = entered(kAddr_Common_C00984);
    uint64_t base = direct ? reg(4u) : dst.addr;
    uint64_t input = direct ? reg(5u) : src.addr;
    uint64_t table = kC00984Table;
    const uint64_t tableWord = signWord(kC00984Table);
    uint32_t lastInput = 0u, lastTable = table;
    uint32_t lastOutput = static_cast<uint32_t>(base), lastByte = 0u;
    uint32_t i = 0u;
    if (direct)
    {
        setReg(2u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
               signWord(0x002e0000u)
#else
               signWord(0x00300000u)
#endif
        );
        setReg(8u, base);
        setReg(9u, tableWord);
        setReg(7u, signWord(static_cast<uint32_t>(input)));
        setReg(6u, 0u);
    }
    while (i < 0x100u)
    {
        if (direct)
        {
            base = reg(8u);
            table = reg(9u);
            input = reg(7u);
            i = static_cast<uint32_t>(reg(6u));
        }
        uint32_t v0 = static_cast<int32_t>(i) >> 4;
        uint32_t v1 = i & 0x0fu;
        v0 <<= 4u;
        lastInput = ::ga2::load<uint32_t>(static_cast<uint32_t>(input));
        v1 = static_cast<uint32_t>(v1 + v0);
        ++i;
        const uint32_t tableAddress = static_cast<uint32_t>(table) + v1;
        const uint32_t continueLoop = static_cast<int32_t>(i) < 0x100 ? 1u : 0u;
        lastByte = ::ga2::load<uint8_t>(tableAddress);
        input = static_cast<uint32_t>(input) + 4u;
        lastOutput = static_cast<uint32_t>(base) + (lastByte << 2u);
        lastTable = tableAddress;
        ::ga2::store<uint32_t>(lastOutput, lastInput);
        if (direct)
        {
            setReg(2u, signWord(lastOutput));
            setReg(3u, signWord(lastTable));
            setReg(4u, continueLoop);
            setReg(5u, signWord(lastInput));
            setReg(6u, signWord(i));
            setReg(7u, signWord(static_cast<uint32_t>(input)));
            if (continueLoop != 0u)
            {
                resumeAt(kAddr_Common_C00984, 0x48u, 0x18u);
                i = static_cast<uint32_t>(reg(6u));
            }
            else
                markBranch(kAddr_Common_C00984, 0x48u);
        }
    }
    finishAt(direct);
}

GA2_END_DISC_NS
