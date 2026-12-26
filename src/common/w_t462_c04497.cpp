#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
struct Diagnostic4497
{
    uint32_t file;
    uint32_t format;
};

#if GA2_DISC_IS(ZETTAI)
constexpr Diagnostic4497 kDiagnostics4497[] = {
    {0x2e95e8u, 0x2e93e8u}, {0x2e9620u, 0x2e93e8u}, {0x2e9658u, 0x2e93e8u},
};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Diagnostic4497 kDiagnostics4497[] = {
    {0x306d88u, 0x306b20u}, {0x306dc0u, 0x306b20u}, {0x306df8u, 0x306b20u},
};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Diagnostic4497 kDiagnostics4497[] = {
    {0x2eb288u, 0x2eb088u}, {0x2eb2c0u, 0x2eb088u}, {0x2eb2f8u, 0x2eb088u},
};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Diagnostic4497 kDiagnostics4497[] = {
    {0x3155f8u, 0x315390u}, {0x315630u, 0x315390u}, {0x315668u, 0x315390u},
};
#else
constexpr Diagnostic4497 kDiagnostics4497[] = {
    {0x308218u, 0x307fb0u}, {0x308250u, 0x307fb0u}, {0x308288u, 0x307fb0u},
};
#endif

void diagnose4497(unsigned which, uint32_t code)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4], kDiagnostics4497[which].file);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5], kDiagnostics4497[which].format);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[6], code);
    Common_C04477();
}

uint32_t roundedWords4497(uint16_t bitCount)
{
    return (static_cast<uint32_t>(bitCount) + 0x1fu) >> 5;
}
}

// orig zettai 0x220038, mugen-1 0x239a30, mugen-2 0x221ae8, eigou-1 0x246730, eigou-2 0x23aaa0; cluster C04497
// Apply ASN VM entry values and flags, copy its payload, then resolve its nodes.
int32_t C04497(gptr<void> self, gptr<void> input)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, 16u); w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u); w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u); w114::save(frame, 0x28u, 21u);
    w114::save(frame, 0x30u, 31u);

    const uint16_t valueCount = load<uint16_t>(input.addr + 8u);
    if (static_cast<uint32_t>(valueCount) != load<uint32_t>(self.addr + 0x6cu))
        diagnose4497(0u, 0xa13u);

    const uint16_t bitCount = load<uint16_t>(input.addr + 0xau);
    if (static_cast<uint32_t>(bitCount) != load<uint32_t>(self.addr + 0x70u))
        diagnose4497(1u, 0xa14u);

    const uint32_t payloadLength = load<uint32_t>(input.addr + 0xcu);
    if (load<uint32_t>(self.addr + 8u) < payloadLength)
        diagnose4497(2u, 0xa15u);

    const uint32_t values = input.addr + 0x14u;
    const uint32_t bitWords = roundedWords4497(bitCount);
    const uint32_t bitset = values + static_cast<uint32_t>(valueCount) * 4u + bitWords * 4u;
    uint32_t index = 0u;
    while (index < valueCount)
    {
        const uint32_t callback = load<uint32_t>(self.addr + 0x84u);
        const int32_t context = load<int32_t>(self.addr + 0x28u);
        ::ga2::call<void(gptr<void>, uint64_t, uint64_t, uint64_t)>(callback, self, index,
            static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(values + index * 4u))),
            static_cast<uint64_t>(static_cast<int64_t>(context)));
        ++index;
    }

    index = 0u;
    while (index < bitCount)
    {
        const uint32_t callback = load<uint32_t>(self.addr + 0x8cu);
        const int32_t context = load<int32_t>(self.addr + 0x28u);
        const uint32_t word = load<uint32_t>(values + static_cast<uint32_t>(valueCount) * 4u + (index >> 5) * 4u);
        const uint32_t mask = word & (1u << (index & 31u));
        ::ga2::call<void(gptr<void>, uint64_t, uint64_t, uint64_t)>(callback, self, index,
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(mask))),
            static_cast<uint64_t>(static_cast<int64_t>(context)));
        ++index;
    }

    if (payloadLength != 0u)
        (void)Libc_memcpy(gptr<void>(load<uint32_t>(self.addr + 4u)), gptr<const void>(bitset), payloadLength);
    (void)C04498(self, input);
    return 1;
}
GA2_END_DISC_NS
