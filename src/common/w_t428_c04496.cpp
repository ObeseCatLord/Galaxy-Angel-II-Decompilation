// C04496: materialize one ASN VM entry record and its bitset.
#include "ga2gen.h"
#include "common/w_t114_frame.h"


GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
int32_t roundedWords4496(int32_t value)
{
    int32_t rounded = static_cast<int32_t>(static_cast<uint32_t>(value) + 0x1fu);
    if (rounded < 0)
        rounded = static_cast<int32_t>(static_cast<uint32_t>(value) + 0x3eu);
    return rounded >> 5;
}
struct Diagnostic4496 { uint32_t first, second; };
#if GA2_DISC_IS(ZETTAI)
constexpr Diagnostic4496 diagnostics4496[]{{0x2e9548u,0x2e93e8u},{0x2e9570u,0x2e93e8u},{0x2e9598u,0x2e93e8u}};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Diagnostic4496 diagnostics4496[]{{0x306ce8u,0x306b20u},{0x306d10u,0x306b20u},{0x306d38u,0x306b20u}};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Diagnostic4496 diagnostics4496[]{{0x2eb1e8u,0x2eb088u},{0x2eb210u,0x2eb088u},{0x2eb238u,0x2eb088u}};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Diagnostic4496 diagnostics4496[]{{0x315558u,0x315390u},{0x315580u,0x315390u},{0x3155a8u,0x315390u}};
#else
constexpr Diagnostic4496 diagnostics4496[]{{0x308178u,0x307fb0u},{0x3081a0u,0x307fb0u},{0x3081c8u,0x307fb0u}};
#endif
void diagnose4496(unsigned which, uint32_t code)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4], diagnostics4496[which].first);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5], diagnostics4496[which].second);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[6], code);
    Common_C04477();
}
}

// orig zettai 0x21fda8, mugen-1 0x2397a0, mugen-2 0x221858, eigou-1 0x2464a0, eigou-2 0x23a810; cluster C04496
// Build an ASN VM entry record, initialize its values and flags, and update the VM cursor.
int32_t C04496(gptr<void> self, gptr<void> out, uint64_t capacity)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, 16u); w114::save(frame, 0x18u, 17u);
    w114::save(frame, 0x20u, 18u); w114::save(frame, 0x28u, 19u);
    w114::save(frame, 0x30u, 20u); w114::save(frame, 0x38u, 21u);
    w114::save(frame, 0x40u, 31u);
    const uint32_t sp = frame.addr();
    const int32_t valueCount = load<int32_t>(self.addr + 0x6cu);
    if (valueCount > 0xffff) diagnose4496(0u, 0x9abu);
    int32_t bitCount = load<int32_t>(self.addr + 0x70u);
    if (bitCount > 0xffff) {
        diagnose4496(1u, 0x9acu);
        bitCount = load<int32_t>(self.addr + 0x70u);
    }
    const uint32_t mode = load<uint32_t>(self.addr + 0x30u);
    const uint32_t words = static_cast<uint32_t>(roundedWords4496(bitCount));
    uint32_t requiredBits = (load<uint32_t>(self.addr + 0x6cu) + words) * 4u;
    if (mode != 0u)
        requiredBits += load<uint32_t>(self.addr + 0x0cu) - load<uint32_t>(self.addr + 4u);
    const int32_t requiredSigned = static_cast<int32_t>(requiredBits + 0x14u);
    const uint64_t required = static_cast<uint64_t>(static_cast<int64_t>(requiredSigned));
    if (capacity < required) return 0;
    if (Common_GetEntryRecord(self, out) == 0) return 0;

    const uint32_t values = out.addr + 0x14u;
    const uint16_t valueCount16 = load<uint16_t>(out.addr + 8u);
    const uint16_t bitCount16 = load<uint16_t>(out.addr + 0xau);
    const uint32_t bitset = values + static_cast<uint32_t>(valueCount16) * 4u +
        static_cast<uint32_t>(roundedWords4496(static_cast<int32_t>(bitCount16))) * 4u;
    const uint32_t initialLength = load<uint32_t>(out.addr + 0xcu);
    Libc_memset(gptr<void>(values), 0, bitset + initialLength - values);
    const uint32_t consistency = bitset + load<uint32_t>(out.addr + 0xcu) - out.addr;
    if (consistency != static_cast<uint32_t>(requiredSigned)) diagnose4496(2u, 0x9d8u);

    uint32_t valueIndex = 0u;
    while (valueIndex < load<uint16_t>(out.addr + 8u)) {
        const uint32_t callback = load<uint32_t>(self.addr + 0x88u);
        ::ga2::call<void(gptr<void>, uint64_t, gptr<void>, uint64_t)>(callback,
            self, valueIndex, gptr<void>(sp),
            static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr + 0x28u))));
        store<uint32_t>(values + valueIndex * 4u, load<uint32_t>(sp));
        ++valueIndex;
    }
    uint32_t bitIndex = 0u;
    while (bitIndex < load<uint16_t>(out.addr + 0xau)) {
        const uint32_t callback = load<uint32_t>(self.addr + 0x90u);
        ::ga2::call<void(gptr<void>, uint64_t, gptr<void>, uint64_t)>(callback,
            self, bitIndex, gptr<void>(sp + 4u),
            static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr + 0x28u))));
        const uint32_t wordAddress = values + static_cast<uint32_t>(valueCount16) * 4u +
            (bitIndex >> 5) * 4u;
        uint32_t word = load<uint32_t>(wordAddress);
        if (load<uint32_t>(sp + 4u) != 0u) word |= 1u << (bitIndex & 31u);
        store<uint32_t>(wordAddress, word);
        ++bitIndex;
    }

    const uint32_t payloadLength = load<uint32_t>(out.addr + 0xcu);
    if (payloadLength != 0u)
        Libc_memcpy(gptr<void>(bitset), gptr<const void>(load<uint32_t>(self.addr + 4u)), payloadLength);
    const uint32_t base = load<uint32_t>(self.addr + 4u);
    if (load<uint32_t>(self.addr + 0x30u) == 0u)
        store<uint32_t>(self.addr + 0x14u, base);
    else
        store<uint32_t>(self.addr + 0x14u, load<uint32_t>(self.addr + 0x0cu));
    store<uint32_t>(self.addr + 0x10u, base + load<uint32_t>(self.addr + 8u));
    return 1;
}
GA2_END_DISC_NS
