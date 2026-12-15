#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t readReg(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    void writeReg(unsigned index, uint64_t value)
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
        return ctx != nullptr && ctx->pc == entry;
    }

    void returnAt(uint32_t entry, uint32_t offset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = entry + offset;
        ctx->pc = static_cast<uint32_t>(readReg(31u));
        ctx->in_delay_slot = false;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0025a2a8, eigou-1 0x00266fa8, eigou-2 0x0025b318; cluster C04965
// Stores the selected mode and caller value in the disc-specific state words.
uint64_t Common_C04965(uint32_t value)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t globals = 0x002ebe40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t globals = 0x002f9f40u;
#else
    constexpr uint32_t globals = 0x002ecf00u;
#endif
    const bool direct = entered(kAddr_Common_C04965);
    const uint32_t input = direct ? static_cast<uint32_t>(readReg(4u)) : value;
    const uint32_t flag = input & 0x80u;
    const uint32_t mode = flag == 0u ? 1u : 2u;
    ::ga2::store<uint32_t>(globals + 8u, mode);
    ::ga2::store<uint32_t>(globals + 4u, input);
    if (direct)
    {
        writeReg(3u, signWord(globals));
        writeReg(6u, flag);
        writeReg(5u, 1u);
        writeReg(2u, 0u);
        returnAt(kAddr_Common_C04965, 0x20u);
    }
    return 0u;
}
#endif

// orig zettai 0x002287f8, mugen-1 0x00242250, mugen-2 0x0022a2a8, eigou-1 0x0024ef50, eigou-2 0x002432c0; cluster C04653
// Returns the global word at +0x84 unless status bit 0x10 is set.
uint32_t Common_C04653()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t globals = 0x007f9640u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t globals = 0x00517180u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t globals = 0x007fb2c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t globals = 0x00525a00u;
#else
    constexpr uint32_t globals = 0x00518600u;
#endif
    const uint32_t status = ::ga2::load<uint32_t>(globals + 0x50u);
    const uint32_t masked = status & 0x10u;
    const uint32_t result = masked != 0u ? 0u : ::ga2::load<uint32_t>(globals + 0x84u);
    if (entered(kAddr_Common_C04653))
    {
        writeReg(4u, signWord(globals));
        writeReg(3u, masked);
        writeReg(2u, masked != 0u ? 0u : signWord(result));
        ::ga2::g_env.ctx->branch_pc = kAddr_Common_C04653 + 0x10u;
        ::ga2::g_env.ctx->pc = static_cast<uint32_t>(readReg(31u));
        ::ga2::g_env.ctx->in_delay_slot = false;
    }
    return result;
}

// orig zettai 0x002332a0, mugen-1 0x0024cd00, mugen-2 0x00234d50, eigou-1 0x00259a00, eigou-2 0x0024dd70; cluster C04796
// Converts four signed coordinates using the disc's stored half-width and half-height, then writes the packed rectangle.
void Common_C04796(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint32_t tag)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t globalX = 0x002cf360u, globalY = 0x002cf364u, output = 0x002cf4a0u;
    constexpr uint32_t luiBase = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t globalX = 0x002eb960u, globalY = 0x002eb964u, output = 0x002ebaa0u;
    constexpr uint32_t luiBase = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t globalX = 0x002d0e60u, globalY = 0x002d0e64u, output = 0x002d0fa0u;
    constexpr uint32_t luiBase = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t globalX = 0x002f9a60u, globalY = 0x002f9a64u, output = 0x002f9ba0u;
    constexpr uint32_t luiBase = 0x00300000u;
#else
    constexpr uint32_t globalX = 0x002eca20u, globalY = 0x002eca24u, output = 0x002ecb60u;
    constexpr uint32_t luiBase = 0x002f0000u;
#endif
    const bool direct = entered(kAddr_Common_C04796);
    const uint32_t inputX0 = direct ? static_cast<uint32_t>(readReg(4u)) : static_cast<uint32_t>(static_cast<int32_t>(x0));
    const uint32_t inputY0 = direct ? static_cast<uint32_t>(readReg(5u)) : static_cast<uint32_t>(static_cast<int32_t>(y0));
    const uint32_t inputX1 = direct ? static_cast<uint32_t>(readReg(6u)) : static_cast<uint32_t>(static_cast<int32_t>(x1));
    const uint32_t inputY1 = direct ? static_cast<uint32_t>(readReg(7u)) : static_cast<uint32_t>(static_cast<int32_t>(y1));
    const uint32_t inputTag = direct ? static_cast<uint32_t>(readReg(8u)) : tag;
    const uint32_t halfX = ::ga2::load<uint32_t>(globalX) >> 1u;
    const uint32_t halfY = ::ga2::load<uint32_t>(globalY) >> 1u;
    ::ga2::store<uint32_t>(output + 0x3cu, inputTag);
    const auto transform = [](uint32_t value, uint32_t half) {
        const uint32_t centered = value - half;
        const uint32_t biased = centered + 0x800u;
        return biased << 4u;
    };
    const uint32_t outX0 = transform(inputX0, halfX);
    const uint32_t outY0 = transform(inputY0, halfY);
    const uint32_t outX1 = transform(inputX1, halfX);
    const uint32_t outY1 = transform(inputY1, halfY);
    ::ga2::store<uint16_t>(output + 0x28u, static_cast<uint16_t>(outX0));
    ::ga2::store<uint16_t>(output + 0x2au, static_cast<uint16_t>(outY0));
    ::ga2::store<uint16_t>(output + 0x38u, static_cast<uint16_t>(outX1));
    ::ga2::store<uint16_t>(output + 0x3au, static_cast<uint16_t>(outY1));
    if (direct)
    {
        writeReg(2u, signWord(halfY));
        writeReg(3u, signWord(output));
        writeReg(4u, signWord(outX0));
        writeReg(5u, signWord(outY0));
        writeReg(6u, signWord(outX1));
        writeReg(7u, signWord(outY1));
        writeReg(9u, signWord(halfX));
        writeReg(10u, signWord(luiBase));
        returnAt(kAddr_Common_C04796, 0x60u);
    }
}

// orig zettai 0x0023d440, mugen-1 0x00256ec0, mugen-2 0x0023eef0, eigou-1 0x00263bc0, eigou-2 0x00257f30; cluster C04922
// Removes the object's link from one list and inserts it at the list head.
void Common_C04922(::ga2::gptr<void> self)
{
    const bool direct = entered(kAddr_Common_C04922);
    const uint32_t object = direct ? static_cast<uint32_t>(readReg(4u)) : self.addr;
    const uint32_t node = ::ga2::load<uint32_t>(object + 0x24u);
    const uint32_t sentinel = object + 0x24u;
    if (direct)
    {
        writeReg(6u, readReg(4u));
        writeReg(5u, signWord(node));
        writeReg(2u, signWord(sentinel));
    }
    if (node != sentinel)
    {
        const uint32_t previous = ::ga2::load<uint32_t>(node);
        const uint32_t next = ::ga2::load<uint32_t>(node + 4u);
        ::ga2::store<uint32_t>(next, previous);
        if (direct)
        {
            writeReg(2u, signWord(previous));
            writeReg(3u, signWord(next));
        }
        const uint32_t previousAgain = ::ga2::load<uint32_t>(node);
        const uint32_t nextAgain = ::ga2::load<uint32_t>(node + 4u);
        ::ga2::store<uint32_t>(previousAgain + 4u, nextAgain);
        if (direct)
        {
            writeReg(4u, signWord(previousAgain));
            writeReg(2u, signWord(nextAgain));
        }
        const uint32_t headLink = ::ga2::load<uint32_t>(object + 0x20u);
        const uint32_t objectLink = object + 0x1cu;
        ::ga2::store<uint32_t>(node + 4u, headLink);
        ::ga2::store<uint32_t>(node, objectLink);
        if (direct)
        {
            writeReg(3u, signWord(headLink));
            writeReg(4u, signWord(objectLink));
        }
        const uint32_t headLinkAgain = ::ga2::load<uint32_t>(object + 0x20u);
        ::ga2::store<uint32_t>(headLinkAgain, node);
        ::ga2::store<uint32_t>(object + 0x20u, node);
        if (direct)
            writeReg(2u, signWord(headLinkAgain));
        const uint32_t count = ::ga2::load<uint32_t>(object + 4u) - 1u;
        ::ga2::store<uint32_t>(object + 4u, count);
        if (direct)
            writeReg(2u, signWord(count));
    }
    if (direct)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = static_cast<uint32_t>(readReg(31u));
        ctx->in_delay_slot = false;
    }
}

// orig zettai 0x00241b30, mugen-1 0x0025b730, mugen-2 0x002435e0, eigou-1 0x00268430, eigou-2 0x0025c7a0; cluster C04978
// Copies 64 bytes into the disc-specific output buffer and advances its cursor.
void Common_C04978(::ga2::gptr<const uint64_t> source)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t cursorAddress = 0x002cf93cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t cursorAddress = 0x002ebf3cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t cursorAddress = 0x002d143cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t cursorAddress = 0x002fa03cu;
#else
    constexpr uint32_t cursorAddress = 0x002ecffcu;
#endif
    const bool direct = entered(kAddr_Common_C04978);
    const uint32_t input = direct ? static_cast<uint32_t>(readReg(4u)) : source.addr;
    const uint32_t output = ::ga2::load<uint32_t>(cursorAddress);
    uint64_t first[4];
    uint64_t second[4];
    for (uint32_t i = 0; i < 4u; ++i)
        first[i] = ::ga2::load<uint64_t>(input + i * 8u);
    for (uint32_t i = 0; i < 4u; ++i)
        ::ga2::store<uint64_t>(output + i * 8u, first[i]);
    for (uint32_t i = 0; i < 4u; ++i)
        second[i] = ::ga2::load<uint64_t>(input + 32u + i * 8u);
    for (uint32_t i = 0; i < 4u; ++i)
        ::ga2::store<uint64_t>(output + 32u + i * 8u, second[i]);
    const uint32_t advanced = output + 0x40u;
    ::ga2::store<uint32_t>(cursorAddress, advanced);
    if (direct)
    {
        writeReg(2u, signWord(cursorAddress));
        writeReg(3u, signWord(advanced));
        writeReg(5u, signWord(output));
        writeReg(6u, second[1]);
        writeReg(7u, second[2]);
        writeReg(8u, second[3]);
        returnAt(kAddr_Common_C04978, 0x94u);
    }
}

GA2_END_DISC_NS
